import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const g=new WebAssembly.Instance(new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)))).exports;
const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
const key=(...keys)=>keys.forEach(g.key);
function draw(ms=0){
  const n=g.frame(ms,1120,700);
  const q=new Float32Array(g.memory.buffer,g.buffer(),n*12);
  assert(q.every(Number.isFinite)&&n<4096);
  return Array.from({length:n},(_,i)=>q.slice(i*12,i*12+12));
}
const point=(t,x,y)=>g.pointer(t,.5+x*.93/440,.5+y*.93*1.6/440);
function tap(x,y){point(0,x,y);point(2,x,y)}
p.set([4,120,120,50,3,5,1,2,0,0,31,4,1,1,1,1,1]);
p[25]=13;p[26]=2;g.init(9);
assert.equal(p[0],5);assert.equal(g.state(12),14);
assert.deepEqual([...p.slice(38)],[0,0,70,70,0,1,0]);
draw();tap(174,-119);assert.equal(g.state(),11);
tap(66,-87);assert.equal(g.state(11),0);assert.equal(g.state(15),70);
tap(66,-87);assert.equal(g.state(11),3);
tap(66,-26);assert.equal(g.state(15),0);assert.equal(g.state(14),70);
tap(66,-26);point(0,-81,-68);assert.equal(g.state(14),0);
point(1,100,-68);assert.equal(g.state(14),100);
point(2,-19,-68);assert.equal(g.state(14),50);
tap(-50,-7);assert.equal(g.state(15),25);
tap(0,-48);key(3,6);assert.equal(g.state(11),3);assert.equal(g.state(),11);
for(let i=0;i<12;i++){
  tap(0,-48);tap(0,-91+i*17);assert.equal(g.state(11),i+1);
}
key(8);assert.equal(g.state(15),0);assert.equal(g.state(11),0);key(8);
tap(60,41);
for(let host=0;host<3;host++){
  g.renderer(host,1,0);draw();tap(60,65);
  assert.equal(g.state(18),2);assert.equal(g.state(19),1);
  g.renderer(host,1,2);draw();assert.equal(g.state(18),0);
  key(2);assert.equal(g.state(18),2);
  g.renderer(host,2,0);tap(-6,65);assert.equal(g.state(18),1);
  g.renderer(host,1,0);
}
tap(0,104);assert.equal(g.state(),0);assert.equal(p[42],1);
const saved=[...p];g.init(57);assert.deepEqual([...p],saved);
key(11,34); // 3D starts on Square. Move to the free Pocket skin.
assert(draw().some(q=>q[6]===-24));key(2,5);assert.equal(g.state(24),0);
const prices=[100,180,300,480,720];
for(const [i,cost] of prices.entries()){
  p[1]=cost-1;key(2);draw();key(5);assert.equal(p[44],i);assert.equal(p[1],cost-1);
  p[1]++;key(5);assert.equal(p[44],i+1);assert.equal(p[1],0);
  key(5);assert.equal(p[1],0);
}
assert.equal(p[43],63);key(6);
for(const mode of [0,1])for(const dim of [0,1])for(const skin of [0,1,2,3,4,5]){
  p[9]=mode;p[42]=dim;p[44]=skin;g.init(93);key(9,2);
  const world=draw(75);
  const floor=world.find(r=>r[6]===(dim?-30:-4));
  const ratio=(floor[3]*700/floor[5])/(floor[2]*1120/floor[4]);
  assert(Math.abs(ratio-(dim&&mode?.82:1))<.001);
  assert(!world.some(r=>r[6]===-21),'retired glossy material');
  if(dim){
    assert(world.some(r=>r[6]===(mode?-26:-24)),'display-specific snake');
    assert(!world.some(r=>r[6]===-20||r[6]===-23),'no 2D skin over the 3D map');
  }else assert(world.some(r=>r[6]===-20&&r[7]===skin*4+1));
  const prior=mode?g.standing(0,1):g.state(5);
  key(33);for(let i=0;i<20;i++)draw(90);
  assert.equal(g.state(),11);assert.equal(mode?g.standing(0,1):g.state(5),prior);
  key(6);assert.equal(g.state(),4);
}
console.log('PASS: options, independent volume, song selection, v4 migration, 6 skins and 2 cameras in both modes');
