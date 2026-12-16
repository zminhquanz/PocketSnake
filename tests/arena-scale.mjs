import assert from 'node:assert/strict';
import mod from './power-module.cjs';

function fresh(mode){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(321);
  g.key(33);g.key(88);g.key(89+mode);g.key(6);g.key(6);
  assert.equal(g.state(30),mode);
  g.key(2);g.key(9);
  return g;
}
for(const [mode,bots] of [[1,100],[2,500],[3,1000]]){
  const g=fresh(mode);
  assert.equal(g.state(31),bots);
  assert.equal(g.state(6),bots+1,'all bots can spawn');
  const previous=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
  const restored=new WebAssembly.Instance(mod).exports;
  new Uint8Array(restored.memory.buffer,restored.playersData(),previous.length).set(previous);
  assert.equal(restored.loadPlayers(123,previous.length),1);
  assert.equal(restored.state(30),mode);
  restored.key(9);
  assert.equal(restored.standing(bots,1),0);
  g.key(2);
  for(let i=0;i<40;i++)g.frame(16,1120,700);
  const ids=new Set();
  for(let i=0;i<=bots;i++)ids.add(g.standing(i,4));
  assert.equal(ids.size,bots+1);
  assert.equal(g.standing(bots+1,0),-1);
  console.log('PASS Arena population',bots);
}
const auto=fresh(0);auto.key(2);
{
 const old=new Uint8Array(auto.memory.buffer,auto.playersData(),1312).slice();
 const restored=new WebAssembly.Instance(mod).exports;
 new Uint8Array(restored.memory.buffer,restored.playersData(),old.length).set(old);
 assert.equal(restored.loadPlayers(321,old.length),1);
 assert.equal(restored.state(30),0,'existing saves default to Auto');
}
function sampleWindow(g,cost){
 for(let i=0;i<60;i++)g.cpuSample(cost);
}
for(let i=0;i<59;i++)auto.cpuSample(2);
assert.equal(auto.state(31),100,'collect a full sample window before adapting');
auto.cpuSample(2);
assert(auto.state(31)>100&&auto.state(31)<150,'grow gradually between preset counts');
for(let i=0;i<100;i++)sampleWindow(auto,2);
assert.equal(auto.state(31),1000,'respect the maximum population');
auto.cpuSample(60);
for(let i=0;i<59;i++)auto.cpuSample(8);
assert.equal(auto.state(31),1000,'one scheduling stall cannot remove bots');
sampleWindow(auto,20);
assert(auto.state(31)<1000&&auto.state(31)>500,'reduce gradually under sustained CPU load');
for(let i=0;i<100;i++)sampleWindow(auto,20);
assert.equal(auto.state(31),100,'sustained CPU overload respects the minimum population');
for(let i=0;i<100;i++)sampleWindow(auto,2+auto.state(31)*.02);
const balanced=auto.state(31);
assert(balanced>=250&&balanced<=350,'settle at an intermediate CPU-dependent population');
for(let i=0;i<20;i++)sampleWindow(auto,2+auto.state(31)*.02);
assert.equal(auto.state(31),balanced,'stable CPU capacity does not oscillate');
for(let i=0;i<100;i++)sampleWindow(auto,2+auto.state(31)*.04);
const reduced=auto.state(31);
assert(reduced>=125&&reduced<=175,'adjust to a slower CPU without jumping to a preset');
assert.equal(auto.state(6),reduced+1);
const ranks=new Set();
for(let i=0;i<=reduced;i++){
 ranks.add(auto.standing(i,4));
 assert(auto.standing(i,0)>=1&&auto.standing(i,0)<=reduced+1);
}
assert.equal(ranks.size,reduced+1,'ranking stays complete after arbitrary population changes');
auto.key(20);
for(let i=0;i<600;i++)auto.cpuSample(2);
assert.equal(auto.state(31),reduced,'paused frame samples do not increase load');
auto.arenaLength(140);
auto.key(5);auto.key(2);
const close=auto.state(32);
auto.frame(16,1120,700);
assert(auto.state(32)<close&&auto.state(32)>close-40,'camera changes gradually');
for(let i=0;i<12;i++)auto.frame(100,1120,700);
assert(auto.state(32)<close*.7);
const far=auto.state(32);
auto.arenaLength(12);
auto.frame(16,1120,700);
assert(auto.state(32)>far,'shorter snakes zoom back in');
console.log('PASS Auto CPU adaptation, persistence, ranking and smooth camera');
