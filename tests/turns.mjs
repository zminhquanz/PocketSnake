import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function start(dim,skin,mode=0,map=0,smooth=1,equip=false){
 const g=new WebAssembly.Instance(mod).exports;
 g.init(123);
 const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
 p[5]=127;p[7]=map;p[9]=mode;p[13]=smooth;p[42]=dim;p[43]=63;p[44]=skin;
 if(dim&&equip){
   g.key(11);g.key(34);
   for(let i=0;i<=skin;i++)g.key(2);
   g.key(5);g.key(6);
   assert.equal(g.state(24),0);
 }
 g.key(9);
 function step(ms){
   let n;
   do{
     n=g.frame(Math.min(ms,16),1280,800);
     ms-=16;
   }while(ms>0);
   assert(n<4096);
   const buffer=new Float32Array(g.memory.buffer,g.buffer(),12*n);
   assert(buffer.every(Number.isFinite));
   return Array.from({length:n},(_,i)=>buffer.slice(i*12,i*12+12));
 }
 return {...g,p,step};
}
// Every corner is a single stationary tile while its pattern moves through it.
const dirs=new Set();
for(const dim of [0,1])for(let skin=0;skin<6;skin++)for(const smooth of [0,1])for(const sign of [-1,1]){
 const g=start(dim,skin,0,0,smooth,true);
 function moves(n){
    while(n--){
      const start=g.state(5);
      for(let ms=0;ms<330&&start===g.state(5);ms++)g.frame(1,1280,800);
      assert.notEqual(g.state(5),start);
    }
 }
 let enter=2;g.key(enter);moves(4);
 for(let turn=0;turn<4;turn++){
   const leave=1+(enter-1+sign+4)%4;
   g.key(leave);
   const material=dim?-36:-23;
   const corner=ms=>g.step(ms).find(q=>q[6]===material&&q[4]===enter&&q[5]===leave);
   moves(1);
   const first=corner(1),second=corner(112);
   assert(first&&second,'missing turn '+enter+' to '+leave);
   assert.equal(first[0],second[0]);assert.equal(first[1],second[1]);
   assert.equal(Math.floor(first[7]/512),skin);
   if(smooth)assert(second[7]>first[7]);else assert.equal(first[7],second[7]);
   dirs.add(enter*10+leave);moves(turn===3?1:3);enter=leave;
 }
 assert.equal(g.state(),4);
 // Turn into the preceding leg, then check the curve during retraction.
 g.p[1]=5;g.key(1+(enter-1+sign+4)%4);moves(1);
 g.key(4);g.step(1800);assert.equal(g.state(),6);
 g.step(1300); // The 3D impact animation finishes before the payment prompt.
 g.key(7);assert.equal(g.state(),7);
 assert(g.step(66).some(q=>q[6]===(dim?-36:-23)&&q[4]!==q[5]));
 g.step(510);assert.equal(g.state(),3);
}
assert.equal(dirs.size,8);
// Default 3D Square appearance comes from the map, independent of the last equipped 2D skin.
for(let id=0;id<7;id++)for(const mode of [0,1]){
 const a=start(1,0,mode,id),b=start(1,5,mode,id);
 a.key(2);b.key(2);
 const q=a.step(88);
 assert.deepEqual(q,b.step(88));
 for(const mat of [-30,-33,-34]){
   assert(q.some(r=>r[6]===mat&&Math.floor(r[7]/4096)===id));
 }
 assert(q.some(r=>r[6]===(mode?-26:-24)&&Math.floor(r[7]/(mode?4:512))===id));
 assert(!q.some(r=>r[6]===-21));
 assert.equal(b.p[44],5);
}
console.log('PASS: 8 turns across 6 skins in both views, classic, smooth, rewind, 7 skin-independent 3D boards in both modes');
