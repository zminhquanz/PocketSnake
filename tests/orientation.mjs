import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const create=()=>new WebAssembly.Instance(mod).exports;
const g=create();
g.init(123);
const p=new Int32Array(g.memory.buffer,g.profile(),45);
function render(w,h){
  const n=g.frame(0,w,h);
  const data=new Float32Array(g.memory.buffer,g.buffer(),n*12);
  assert(data.every(Number.isFinite));
  return Array.from({length:n},(_,i)=>data.slice(12*i,12*i+12));
}
function board(w,h,portrait){
  const q=render(w,h).find(r=>r[6]===(p[42]?-30:-4));
  assert.deepEqual([...q.slice(4,6)],portrait?[12,20]:[20,12]);
  assert(Math.abs(q[2]*w/q[4]-q[3]*h/q[5])<.001);
  assert(q[0]>0&&q[1]>0&&q[0]+q[2]<1&&q[1]+q[3]<1);
}
const keys=(...list)=>list.forEach(n=>g.key(n));
for(const dim of [0,1]){
  p[42]=dim;g.init(123);
  g.insets(25,16,22,9);
  render(1120,700);keys(9,2);g.frame(100,1120,700);
  const fixed=g.state(5);
  for(const mode of [0,1,2]){
    if(mode){
      keys(33,1,1,1,2);
      assert.equal(g.state(25),mode);
      g.frame(100,700,1120);keys(6);
    }
    for(const [w,h] of [[1120,700],[700,1120],[900,900],[412,915],[915,412]]){
      board(w,h,mode===2||(!mode&&h>w));assert.equal(g.state(5),fixed);
    }
  }
  keys(3);g.frame(100,1120,700);g.frame(99,1120,700);
  assert.equal(g.state(5),fixed+1,'portrait down maps to forward');
  for(let i=0;i<80;i++)g.frame(100,1120,700);
  assert.equal(g.state(),6);p[1]=5;const hit=g.state(5);
  keys(7);g.frame(60,1120,700);assert.equal(g.state(5),hit-1);
}
const data=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
assert.equal(data.length,1392);
for(const bytes of [1284,1288,1312,1316,data.length]){
  const h=create();
  const buf=new Uint8Array(h.memory.buffer,h.playersData(),bytes);
  buf.set(data.slice(0,bytes));buf[1260]=4;
  assert.equal(h.loadPlayers(37,bytes),1);
  assert.equal(h.state(25),bytes===1284?0:2);
  assert.equal(buf[1260],4,'existing Trail progress');
}
g.init(123);g.insets(0,0,0,0);keys(33);render(1120,700);
function tap(x){
  for(const type of [0,2])g.pointer(type,.5+x*.93/440,.5+15*.93*1.6/440);
}
tap(82);assert.equal(g.state(25),1);
tap(-9);assert.equal(g.state(25),0);
console.log('PASS: orientation, rotation during motion, input, rewind, persistence and 1.14 upgrade');
