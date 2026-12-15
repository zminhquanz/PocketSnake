import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const fresh=()=>new WebAssembly.Instance(mod).exports;
let g=fresh();
const save=()=>new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
function snapshot(){return new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice()}
function restore(bytes){
  g=fresh();
  new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).set(bytes);
  assert.equal(g.loadPlayers(99,bytes.length),1);
}
function render(ms=0){
  let n=g.frame(ms,1120,700);
  const v=new Float32Array(g.memory.buffer,g.buffer(),n*12);
  assert(n<4096&&v.every(Number.isFinite));
  return Array.from({length:n},(_,i)=>v.slice(i*12,i*12+12));
}
const keys=(...a)=>a.forEach(g.key);
const walls=()=>render().filter(q=>q[6]===-32);
for(let map=0;map<7;map++)for(let mode=0;mode<2;mode++){
  g=fresh();g.init(123);save()[5]=127;save()[7]=map;save()[42]=1;save()[9]=mode;
  keys(9);assert.equal(walls().length,0,'empty by default on map '+map);
}
g=fresh();g.init(123);save()[1]=99;save()[42]=1;save()[7]=1;save()[5]=3;
const old=snapshot().slice(0,1164);restore(old);
assert.equal(save()[1],99);assert.equal(g.state(23),0);
const home=render();
assert(home.some(q=>q[6]===-35),'the 3D menu keeps its Play ring');
assert.equal(home.filter(q=>q[4]===512&&q[5]===256&&q[6]===228).length,2,
    'the Pocket Snake wordmark has a face and a depth layer in 3D');
keys(11,68);
const layouts=new Set();
for(const [index,price] of [100,160,240,360,520,750].entries()){
  keys(2);const preview=render();
  assert(preview.some(q=>q[6]===-30),'3D preview uses active map');
  assert(preview.some(q=>q[6]===-32),'3D preview shows blockers');
  save()[1]=price-1;keys(5);
  assert.equal(g.state(23),index);assert.equal(save()[1],price-1);
  save()[1]++;keys(5,5);assert.equal(save()[1],0);
  assert.equal(g.state(23),index+1);assert.equal(save()[7],1);
  keys(6,9);
  const cells=walls().map(q=>[q[0],q[1]]);
  assert(cells.length>0);layouts.add(JSON.stringify(cells));
  keys(6,21,11,68);
}
assert.equal(layouts.size,6);
keys(2,5);assert.equal(g.state(23),0);keys(2,5);assert.equal(g.state(23),1);
keys(6,62,63,165,5);assert.equal(g.state(23),0);
keys(11,68,2,5);assert.equal(g.state(23),0);
keys(6,62,1,5);restore(snapshot());assert.equal(g.state(23),1);
keys(2,9);assert.equal(walls().length,0);
keys(6,21,2,9);assert(walls().length>0);
keys(6,21,62,65,66);assert.equal(g.state(23),0);
// Reach (3,3) by turning up at column 3. Only the equipped layout blocks it.
for(const view of [0,1])for(const on of [0,1]){
  g=fresh();g.init(123);save()[1]=100;save()[42]=view;save()[5]=127;save()[7]=on?0:1;
  if(on)keys(11,68,2,5,6);
  keys(9,2);for(let i=0;i<8;i++)render(100);
  // Queue while Smooth is approaching column 3, before it commits to column 4.
  keys(1);for(let i=0;i<11;i++)render(100);
  assert.equal(g.state(),on?6:4);
  if(on){
    save()[1]=5;keys(7);assert.equal(g.state(),6,'no debit before prompt');
    assert.equal(save()[1],5);
    for(let i=0;i<13;i++)render(100);
    keys(7);assert.equal(g.state(),7);assert.equal(save()[1],0);
    render(100);render(100);assert.equal(g.state(),3);
  }
}
console.log('PASS: cosmetic maps, Rewind-only collision, all six purchases, Off, 1.9 migration and separate players');
