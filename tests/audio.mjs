import assert from 'node:assert/strict';
import {readFileSync,existsSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {test} from 'node:test';
import {musicTracks} from '../web/audio.js';

const file=name=>new URL('../web/'+name,import.meta.url);
const hash=data=>createHash('sha256').update(data).digest('hex');
test('all 47 effects and 12 tracks are lossless and in ABI order',()=>{
  assert.ok(existsSync(file('audio.bin')),'missing PCM bank');
  assert.equal(hash(readFileSync(file('audio.bin'))),'835fbba88138db7adc4b47c974c5e442a2b7da16913184b95a5ab033b67c5265');
  const pack=readFileSync(file('music.bin'));
  const tracks=musicTracks(pack.buffer.slice(pack.byteOffset,pack.byteOffset+pack.byteLength));
  assert.equal(hash(Buffer.concat(tracks)),'19f8e80b2bae1328814b6fb6e28eeb715b1d173e6a7c95f5083b38bc923a6d26');
});
test('music pack rejects damaged headers, offsets and lengths',()=>{
  const pack=readFileSync(file('music.bin'));
  const parse=bytes=>musicTracks(bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength));
  for(const at of [0,4,8,12,16,20]){
    const damaged=Buffer.from(pack);
    damaged[at]^=255;
    assert.throws(()=>parse(damaged));
  }
  assert.throws(()=>parse(pack.subarray(0,100)));
  assert.throws(()=>parse(pack.subarray(0,pack.length-1)));
  assert.throws(()=>parse(Buffer.concat([pack,Buffer.alloc(1)])));
});
async function setup(){
  assert.ok(existsSync(file('audio.js')),'missing web mixer');
  const {gameAudio}=await import(file('audio.js'));
  const playing=new Set(),loaded=[];
  let running=false;
  const ctx={
    resume(){running=true;return Promise.resolve()},
    suspend(){running=false;return Promise.resolve()},
    createGain(){return {gain:{},connect(){}}},
    createBuffer(ch,n,rate){
      assert.ok([1,2].includes(ch)&&n>0&&rate>=22050);
      return {getChannelData:()=>new Float32Array(n)};
    },
    async decodeAudioData(b){return {size:b.byteLength}},
    createBufferSource(){return {
      connect(output){this.output=output},start(){playing.add(this)},stop(){playing.delete(this)}
    }}
  };
  const mixer=gameAudio(async name=>{
    loaded.push(name);
    const buf=readFileSync(file(name));
    return buf.buffer.slice(buf.byteOffset,buf.byteOffset+buf.length);
  },()=>ctx);
  const state={11:1,14:70,15:70},events=[];
  const g={sound:()=>events.shift()??0,state:i=>state[i]};
  return {mixer,g,state,events,playing,loaded,running:()=>running};
}
const settle=()=>new Promise(resolve=>setImmediate(resolve));
const gain=node=>node.output.gain.value;

test('web mixer drains before unlock, overlaps effects and suspends on background',async()=>{
  const {mixer,g,events,playing,running}=await setup();
  events.push(1,47,0);
  mixer.frame(g);
  assert.equal(events.length,0);
  assert.equal(playing.size,0);
  mixer.unlock();
  mixer.frame(g);
  await settle();
  assert.ok(running());
  assert.equal(playing.size,1);
  events.push(1,47,3,0);
  mixer.frame(g);
  assert.equal(playing.size,4);
  events.push(...Array.from({length:16},(_,i)=>i+1),0);
  mixer.frame(g);
  assert.equal(playing.size,17,'one track and the full 16-cue batch');
  mixer.background(true);
  assert.ok(!running());
  events.push(2);
  mixer.frame(g);
  assert.equal(events.length,0);
  mixer.background(false);
  assert.ok(running());
  assert.equal(playing.size,1,'only music resumes');
});

test('live levels preserve the track and apply to active effects independently',async()=>{
  const {mixer,g,state,events,playing,loaded}=await setup();
  mixer.unlock();
  mixer.frame(g);
  await settle();
  events.push(1);
  mixer.frame(g);
  const [music,fx]=playing;
  assert.equal(gain(music),.14);
  assert.equal(gain(fx),.24);
  state[14]=35;state[15]=100;
  mixer.frame(g);
  assert.equal(gain(music),.07);
  assert.ok(Math.abs(gain(fx)-.24*100/70)<1e-6);
  state[14]=0;state[15]=35;
  mixer.frame(g);
  assert.equal(gain(music),0);
  assert.equal(gain(fx),.12);
  assert.ok(playing.has(fx));
  state[14]=100;state[15]=0;
  events.push(47);
  mixer.frame(g);
  assert.equal(playing.size,1);
  assert.ok(playing.has(music));
  assert.ok(Math.abs(gain(music)-.2)<1e-6);
  assert.equal(events.length,0);
  assert.equal(loaded.filter(s=>s==='music.bin').length,1);
  state[15]=70;
  events.push(2);
  mixer.frame(g);
  state[11]=12;mixer.frame(g);
  state[11]=0;state[14]=0;
  events.push(3);
  mixer.frame(g);
  await settle();
  assert.equal(playing.size,2,'music off preserves active and new effects');
  for(const node of playing)assert.ok(!node.loop);
});

test('pending cues cannot return after SFX mute or background during bank loading',async()=>{
  for(const hide of [false,true]){
    const {mixer,g,state,events,playing}=await setup();
    state[11]=0;state[14]=0;
    mixer.unlock();
    events.push(1);
    mixer.frame(g);
    if(hide){mixer.background(true);mixer.background(false)}
    else{
      state[15]=0;mixer.frame(g);
      state[15]=70;mixer.frame(g);
    }
    await settle();
    assert.equal(playing.size,0);
    events.push(47);
    mixer.frame(g);
    assert.equal(playing.size,1);
  }
});
