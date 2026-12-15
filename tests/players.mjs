import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const module=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const fresh=()=>new WebAssembly.Instance(module).exports;
const profile=g=>new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
const dump=g=>new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
function restore(bytes){
  const g=fresh();
  new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).set(bytes);
  assert.equal(g.loadPlayers(31,bytes.length),1);
  return g;
}
const old=fresh();
old.init(78);
profile(old)[1]=783;
for(const [v,size] of [0,48,52,100,152,180].entries()){
  if(!v)continue;
  profile(old)[0]=v;
  const player=restore(new Uint8Array(old.memory.buffer,old.profile(),size));
  assert.equal(profile(player)[1],783);
  assert.equal(player.state(21),1);
}
let g=restore(new Uint8Array());
let p=profile(g);
p.set([5,240,900,720,3,3,1,1,0,1,203,2,2]);
p.set([21,22,23,1,0,15],17);p[14]=4;p[25]=5;p[39]=1;p[42]=1;p[43]=3;p[44]=1;
const original=p.slice();
const key=(...seq)=>seq.forEach(n=>g.key(n));
const type=s=>key(...[...s].map(c=>100+c.charCodeAt()));
key(62,65,66);assert.equal(g.state(21),1);
key(64);type('ALEX');key(2,5,63,5);
assert.equal(g.state(20),1);
type('  ALEX ');key(5);
assert.equal(g.state(20),1);
type('SAM');key(5);
assert.equal(g.state(22),1);
assert.equal(g.state(),0);
assert.equal(p[1],0);assert.equal(p[25],0);assert.equal(p[14],1);assert.equal(p[43],1);
p[1]=175;key(11,2,16,6);assert.equal(p[1],75);
g=restore(dump(g));p=profile(g);assert.equal(g.state(22),1);
key(62,1,5);assert.deepEqual(p,original);
key(62,3,65,5);assert.equal(g.state(21),2); // Default confirmation cancels
key(65,6,5);assert.equal(p[1],75);
for(let i=2;i<6;i++){key(62,63);type('USER '+i);key(5);}
key(62,63);assert.equal(g.state(20),0);assert.equal(g.state(21),6);
key(72,65,66);assert.equal(g.state(21),5);assert.equal(g.state(22),4);
key(74,65,2,5);assert.equal(g.state(22),0);assert.deepEqual(p,original);
while(g.state(21)>1)key(71,65,66);
assert.equal(g.state(21),1);
const single=dump(g);
assert.deepEqual(profile(restore(single)),original);
single[8]=99;
const bad=fresh();
new Uint8Array(bad.memory.buffer,bad.playersData(),bad.playersSize()).set(single);
assert.equal(bad.loadPlayers(3,single.length),0);
// A second click on any part of the initiating button must not confirm.
for(let count=2;count<=6;count++){
  for(const x of [-42,-12,18]){
    g=restore(new Uint8Array());
    for(let i=1;i<count;i++){key(62,63);type('P'+i);key(5);}
    key(62);g.frame(0,1120,700);
    const y=101-Math.ceil(23*Math.max(0,5-count)/2);
    for(let i=0;i<2;i++)g.pointer(0,.5+x*.93/440,.5+y*.93*1.6/440);
    assert.equal(g.state(21),count);
  }
}
console.log('PASS: five legacy formats, six players, duplicate names, independent saves, switches, purchases and deletion');
