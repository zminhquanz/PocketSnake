import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function game(seed=123,smooth=1){
  const g=new WebAssembly.Instance(mod).exports;
  const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
  g.init(seed);p[42]=1;p[13]=smooth;g.key(9);
  const draw=(ms=0,w=1280,h=800)=>{
    let n;
    do{n=g.frame(Math.min(ms,50),w,h);ms-=50}while(ms>0);
    const data=new Float32Array(g.memory.buffer,g.buffer(),n*12);
    assert(n<4096&&data.every(Number.isFinite));
    return Array.from({length:n},(_,i)=>data.slice(i*12,i*12+12));
  };
  return {...g,p,draw};
}
for(const smooth of [0,1]){
  const g=game(123,smooth);
  const board=(w,h)=>{
    const list=g.draw(0,w,h),q=list.find(r=>r[6]===-30);
    assert.deepEqual([...q.slice(4,6)],w>h?[20,12]:[12,20]);
    assert(Math.abs(q[2]*w/q[4]-q[3]*h/q[5])<.001);
    assert.equal(list.filter(r=>r[5]===320&&r[6]===32).length,68);
    return list;
  };
  assert.equal(g.state(16),300);
  assert.equal(board(720,1440).filter(q=>q[6]===-24).length,1);
  g.key(3);g.draw(299,720,1440);
  assert.equal(g.state(5),121);
  board(1600,900);assert.equal(g.state(5),121);
  g.draw(1501);
  assert.equal(g.state(2),1);
  assert.equal(g.state(16),297,'time-based acceleration after the first pickup');
  assert.equal(g.draw(45).filter(q=>q[6]===-29).length,4);
  g.key(6);g.draw(3000);assert.equal(g.state(16),297,'pause freezes pace');
  g.key(5);g.key(2);g.draw(3155);
  assert.equal(g.state(16),Math.floor(300*.999**20));
  g.draw(1100);assert.equal(g.state(),6);
  const crash=g.draw(60);
  const waves=crash.filter(q=>q[6]===-25);
  assert.equal(waves.length,2);
  assert(Math.abs(waves[0][2]/waves[1][2]-4/3)<.0001);
  assert.equal(crash.filter(q=>q[6]===-28).length,1);
  assert(!g.draw(3000).some(q=>[-28,-25].includes(q[6])));
  g.p[1]=5;g.key(7);g.draw(1000);assert.equal(g.state(),3);
}
// Power particle counts use deterministic placement in items.mjs.
console.log('PASS: rotate, 14x22 with border, 300ms acceleration, VFX counts and two-pass crash');
