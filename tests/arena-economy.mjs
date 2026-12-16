import assert from 'node:assert/strict';
import mod from './power-module.cjs';
for(const dimension of [0,1]){
 const g=new WebAssembly.Instance(mod).exports;
 g.init(321);
 const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
 p[1]=456;p[10]=123;p[42]=dimension;p[9]=1;
 const coins=p[1],harvested=p[10],quests=[...p.slice(17,26)];
 g.key(9);g.key(2);
 const length=g.state(3);
 g.arenaMeal();
 assert.equal(p[1],coins);
 assert.equal(p[10],harvested);
 assert.deepEqual([...p.slice(17,26)],quests);
 assert(g.state(3)>length);
 assert(g.state(1)>0&&g.state(2)>0);
 g.key(20);g.key(21);
 const saved=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
 const restored=new WebAssembly.Instance(mod).exports;
 new Uint8Array(restored.memory.buffer,restored.playersData(),saved.length).set(saved);
 assert.equal(restored.loadPlayers(321,saved.length),1);
 const profile=new Int32Array(restored.memory.buffer,restored.profile(),restored.profileSize()/4);
 assert.equal(profile[1],coins);assert.equal(profile[10],harvested);
}
const g=new WebAssembly.Instance(mod).exports;
g.init(321);
const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
p[42]=1;p[9]=1;
g.key(11);g.key(34);g.key(2);g.key(5);g.key(6);
assert.equal(g.state(24),0);
g.key(9);g.key(2);
for(let i=0;i<40;i++)g.frame(16,1120,700);
const n=g.frame(0,1120,700);
const quads=new Float32Array(g.memory.buffer,g.buffer(),n*12);
let heads=0,squares=0;
for(let i=0;i<quads.length;i+=12){
 if(quads[i+6]===-37)heads++;
 if(quads[i+6]===-26)squares++;
}
assert(heads>1,'player and nearby bots use 3D snake heads');
assert.equal(squares,0,'skin mode does not render square bots');
console.log('PASS Arena-only meals, save/reload and shared 3D bot appearance');
