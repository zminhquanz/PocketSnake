import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const fresh=()=>new WebAssembly.Instance(mod).exports;
let g=fresh();
const p=()=>new Int32Array(g.memory.buffer,g.profile(),45);
const bytes=()=>new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
function load(data){
  g=fresh();
  new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).set(data);
  assert.equal(g.loadPlayers(123,data.length),1);
}
function frame(ms=0){
  const n=g.frame(ms,1120,700);
  const a=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  assert(a.every(Number.isFinite)&&n<4096);
  return Array.from({length:n},(_,i)=>a.slice(i*12,i*12+12));
}
const keys=(...ks)=>ks.forEach(g.key);
g.init(123);
p()[42]=1;
const menu=frame(),next=frame(90);
const ring=rows=>rows.find(q=>q[6]===-35);
const triangle=rows=>rows.find(q=>q[4]===920&&q[5]===448);
assert(ring(menu)&&triangle(menu),'3D Play has separate ring and arrow');
assert.notEqual(ring(menu)[7],ring(next)[7]);
assert.deepEqual(triangle(menu),triangle(next));
g=fresh();g.init(123);
keys(33,76);
assert.equal(g.state(24),0,'retired Square action');
keys(1,1,2); // Done -> API -> View -> 3D
assert.equal(p()[42],1);
keys(77);
assert.equal(g.state(24),1,'retired Skin action');
keys(6);
for(const mode of [0,1])for(const dim of [0,1])for(let id=0;id<6;id++){
  const start=wantSquare=>{
    g=fresh();g.init(31);
    p()[42]=dim;p()[9]=mode;p()[43]=63;p()[44]=id;p()[5]=127;p()[7]=id;
    if(wantSquare!==Boolean(dim)){
      keys(11,34);
      for(let i=0;i<(wantSquare?6-id:id+1);i++)keys(2);
      keys(5,6);
    }
    assert.equal(g.state(24),+wantSquare);
    keys(9,2);
    for(let i=0;i<4;i++)frame(100);
    return frame();
  };
  const pos=()=>mode?g.standing(0,1):g.state(5);
  const blocks=start(true);
  const before=pos();
  const snapshot=p().slice();
  assert(blocks.some(q=>q[6]===(mode?-26:-24)));
  if(!mode)assert.equal(blocks.some(q=>q[6]===-27),!!dim);
  const themed=start(false);
  assert.equal(pos(),before);
  if(dim){
    assert(!themed.some(q=>[-20,-22,-23].includes(q[6])),'no flat sprites on 3D player');
    assert(themed.some(q=>q[6]===-37&&q[7]===id),'solid head');
    assert(themed.some(q=>q[6]===(mode?-38:-36)&&Math.floor(q[7]/512)===id),'round body');
    assert(themed.some(q=>q[6]===(mode?-40:-39)),'contact shadow');
    assert(themed.some(q=>q[6]===-41),'head shadow');
  }else assert(themed.some(q=>q[6]===-20&&q[7]===id*4+1));
  if(!mode){
    assert(themed.some(q=>q[6]===(dim?-36:-23)&&Math.floor(q[7]/512)===id));
    assert(!themed.some(q=>q[6]===-24));
    assert.deepEqual(p(),snapshot);
    for(let i=0;i<70;i++)frame(100);
    assert.equal(g.state(),6);p()[1]=5;
    keys(7);assert.equal(g.state(),7);assert(frame(20).some(q=>q[6]===(dim?-36:-23)));
  }else assert.deepEqual(p(),snapshot);
}
g=fresh();g.init(42);p()[42]=1;keys(11,34);
for(let id=0;id<6;id++){
  keys(2);
  const preview=frame();
  assert(preview.some(q=>q[6]===-37&&q[7]===id));
  assert(preview.some(q=>q[6]===-38));
  assert(!preview.some(q=>q[6]===-22));
}
g=fresh();g.init(123);p()[1]=300;keys(11,68,2,5,6);
const old=bytes().slice(0,1212);
load(old);assert.equal(g.state(23),1);assert.equal(g.state(24),0);
keys(33,40);assert.equal(g.state(24),1);keys(6);
keys(11,34,2,2,5);assert.equal(p()[44],1);assert.equal(p()[1],100);
assert.equal(g.state(24),0);
keys(4,4,5);assert.equal(g.state(24),1);assert.equal(p()[44],1);
keys(2,2,5,6,33,39,6,11,34,4,4,5,6);
load(bytes());assert.equal(g.state(24),1);keys(33,40,6);assert.equal(g.state(24),0);
keys(62,63,165,5);assert.equal(g.state(24),0);keys(33,40,6);assert.equal(g.state(24),1);
keys(62,1,5);assert.equal(g.state(24),0);assert.equal(p()[44],1);
keys(62,65,66,6);assert.equal(g.state(24),1);
console.log('PASS: animated Play, Square/Skin in both views and modes, skin purchases, 1.10 saves and profiles');