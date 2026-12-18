import assert from 'node:assert/strict';
import mod from './power-module.cjs';

function game(view=0,restore){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(685);
  const p=new Int32Array(g.memory.buffer,g.profile(),45);
  const save=()=>new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
  if(restore){
    new Uint8Array(g.memory.buffer,g.playersData(),restore.length).set(restore);
    assert(g.loadPlayers(685,restore.length));
  }else p[42]=view;
  const tick=(ms,w=1120,h=700)=>{
    let n;
    do{n=g.frame(Math.min(100,ms),w,h);ms-=100}while(ms>0);
    const data=new Float32Array(g.memory.buffer,g.buffer(),n*12);
    assert(n<4096&&data.every(Number.isFinite));
    return Array.from({length:n},(_,i)=>data.slice(i*12,i*12+12));
  };
  const cues=()=>{const a=[];for(let c;(c=g.sound());)a.push(c);return a};
  const keys=(...a)=>a.forEach(g.key);
  const collect=()=>{
    keys(9,2);g.place(6);g.stepCell(2);assert(p[37]>0);
    const sounds=cues();assert(sounds.includes(16)&&!sounds.includes(17));
  };
  return {...g,p,tick,cues,keys,save,collect};
}
const pink=q=>q[6]===-1&&q[8]>.94&&q[9]>.5&&q[9]<.8&&q[10]>.65;
for(const view of [0,1,2])for(const via of ['restart','home','death']){
  const g=game(view);
  g.collect();
  if(via==='restart')g.keys(20,18);
  if(via==='home')g.keys(20,21,9);
  if(via==='death'){g.crashAfter(8);g.tick(3100);g.keys(18)}
  assert.equal(g.state(),3);
  assert.equal(g.p[37],1,'the box stays pending during entry');
  const balance=g.p[1];
  const enter=g.tick(850).filter(pink);
  const middle=g.tick(650).filter(pink);
  assert(enter.length&&middle.length,'animated face visible');
  assert(enter[0][1]>middle[0][1],'box rises from below');
  g.keys(33);g.tick(3000);g.keys(6);
  g.tick(600,390,844);
  const lids=new Set();
  for(let i=0;i<4;i++){
    const frame=g.tick(100,390,844).filter(pink);
    lids.add(JSON.stringify(frame.map(q=>[q[0],q[1],q[2]])));
  }
  assert.equal(lids.size,4,'four flaps unfold in sequence');
  g.tick(99,390,844);
  assert.equal(g.p[37],1);assert.equal(g.p[1],balance);
  assert(!g.cues().includes(17));
  g.tick(1,390,844);
  assert.equal(g.p[37],0);
  assert.equal(g.cues().filter(c=>c===17).length,1,'award on split');
  assert(g.tick(900).filter(pink).length,'box halves remain during reveal');
  const reward=q=>q[6]===-2&&Math.abs(q[8]-0x35/255)<.001;
  assert.equal(g.tick(1600).filter(pink).length,0,'box leaves board');
  const glow=g.tick(1000).find(reward);
  assert(glow&&Math.abs(glow[11]-.32)<.01,'reward fades over two seconds');
  assert(!g.tick(1000).some(reward),'overlay ends at 7100 ms');
  assert(!g.cues().includes(17));
  g.keys(20,18);g.tick(7200);assert(!g.cues().includes(17),'no second payout');
}
{
  const g=game();g.collect();g.keys(20,21,10,9);
  g.tick(3000);assert(g.p[37]&&!g.cues().includes(17),'Arena preserves pending gift');
  g.keys(20,21,10,9);g.tick(1300);g.keys(20);g.tick(3000);
  assert(g.p[37]&&!g.cues().includes(17),'pause freezes opening');
  const h=game(0,g.save());h.keys(9);h.tick(2600);assert(h.cues().includes(17));
  const k=game(0,h.save());k.keys(9);k.tick(7100);assert(!k.cues().includes(17));
}
for(const view of [0,1,2]){
  const g=game(view);g.p[37]=1;g.keys(9,2);
  const panels=g.tick(2680).filter(pink);
  assert(g.state(5)>125,'the opening does not lock controls');
  assert(panels.length&&panels.every(q=>q[11]<.5),'keep the approaching head visible');
  assert.equal(g.p[37],0);
}
console.log('PASS gift pickup, restart, menu replay, death, pause, Arena, save and split timing');
