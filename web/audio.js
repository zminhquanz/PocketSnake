// Matching records are written by scripts/audio.py. Keep original sample rates.
function effects(context,data){
  const view=new DataView(data),clips=[null];
  let pos=0;
  for(let i=0;i<47;i++){
    const rate=view.getUint32(pos,true),channels=view.getUint32(pos+4,true);
    const frames=view.getUint32(pos+8,true);
    pos+=12;
    if(channels<1||channels>2||!frames||frames*channels*2>data.byteLength-pos)
      throw Error('Invalid effect bank');
    const clip=context.createBuffer(channels,frames,rate);
    for(let ch=0;ch<channels;ch++){
      const channel=clip.getChannelData(ch);
      for(let j=0;j<frames;j++)channel[j]=view.getInt16(pos+2*(j*channels+ch),true)/32768;
    }
    clips.push(clip);
    pos+=2*channels*frames;
  }
  return clips;
}

export function musicTracks(data){
  if(data.byteLength<108)throw Error('Incomplete music pack');
  const view=new DataView(data);
  if(view.getUint32(0,true)!==0x504d5350||view.getUint32(4,true)!==1||
     view.getUint32(8,true)!==12)throw Error('Invalid music pack');
  const tracks=[];
  let expected=108;
  for(let i=0;i<12;i++){
    const offset=view.getUint32(12+i*8,true),size=view.getUint32(16+i*8,true);
    if(offset!==expected||size<4||size>data.byteLength-offset||
       view.getUint32(offset,false)!==0x4f676753)throw Error('Invalid music track');
    tracks.push(new Uint8Array(data,offset,size));
    expected+=size;
  }
  if(expected!==data.byteLength)throw Error('Invalid music pack length');
  return tracks;
}

export function gameAudio(fetchAsset,create=()=>new AudioContext()){
  let context,clips,music,track=0,hidden=false,loading=false;
  let musicBank;
  let musicGain,fxGain,musicLevel,fxLevel;
  const active=new Set(),pending=[];
  const report=e=>console.warn('Audio unavailable',e);
  function play(buffer,loop){
    const node=context.createBufferSource();
    node.buffer=buffer;
    node.loop=loop;
    node.connect(loop?musicGain:fxGain);
    node.start();
    return node;
  }
  function stopEffects(){
    pending.length=0;
    for(const node of active)node.stop();
    active.clear();
  }
  function effect(id){
    if(hidden||!fxLevel)return;
    if(!clips){
      if(pending.length<16)pending.push(id);
      return;
    }
    if(!clips[id])return;
    if(active.size>=16){
      const first=active.values().next().value;
      first.stop();active.delete(first);
    }
    const node=play(clips[id],false);
    active.add(node);
    node.onended=()=>active.delete(node);
  }
  // Serialize decodes so rapid menu transitions can't queue entire albums in memory.
  async function loadMusic(){
    loading=true;
    const id=track;
    try{
      if(!musicBank){
        musicBank=fetchAsset('music.bin',true).then(musicTracks).catch(error=>{
          musicBank=null;throw error;
        });
      }
      const tracks=await musicBank;
      if(track!==id)return;
      const buffer=await context.decodeAudioData(tracks[id-1].slice().buffer);
      if(track===id)music=play(buffer,true);
    }catch(e){report(e)}
    finally{
      loading=false;
      if(track&&track!==id)loadMusic();
    }
  }
  function unlock(){
    if(hidden)return;
    if(!context){
      try{context=create()}catch(e){report(e);return}
      musicGain=context.createGain();
      fxGain=context.createGain();
      musicGain.connect(context.destination);
      fxGain.connect(context.destination);
      fetchAsset('audio.bin',true).then(data=>{
        clips=effects(context,data);
        for(const id of pending.splice(0))effect(id);
      }).catch(report);
    }
    if(context.state!=='running')context.resume().catch(report);
  }
  function background(value){
    hidden=value;
    if(hidden)stopEffects();
    if(context)(hidden?context.suspend():context.resume()).catch(report);
  }
  function frame(g){
    if(context){
      const id=g.state(11),volume=g.state(14),sfx=g.state(15);
      if(musicLevel!==volume){
        musicLevel=volume;
        musicGain.gain.value=.14*(volume/70);
      }
      if(fxLevel!==sfx){
        fxLevel=sfx;
        fxGain.gain.value=.24*(sfx/70);
        if(!sfx)stopEffects();
      }
      if(track!==id){
        music?.stop();music=null;
        track=id;
        if(track&&!loading)loadMusic();
      }
    }
    for(let fx;(fx=g.sound())!==0;){
      if(context)effect(fx);
    }
  }
  return {unlock,background,frame};
}
