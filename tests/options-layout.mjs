import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const viewports=[[1160,1320],[1120,700],[360,740],[320,568],[844,390],[720,720]];
const overlap=(a,b)=>Math.min(a[0]+a[2],b[0]+b[2])-Math.max(a[0],b[0])>1e-6&&
  Math.min(a[1]+a[3],b[1]+b[3])-Math.max(a[1],b[1])>1e-6;
for(const [width,height] of viewports)for(const volume of [0,70,100]){
 const g=new WebAssembly.Instance(mod).exports;g.init(123);
 const p=new Int32Array(g.memory.buffer,g.profile(),45);p[42]=1;p[40]=p[41]=volume;
 g.key(33);
 for(const rotation of [0,1,2]){
  if(rotation)g.key(79);
  for(const popup of ['options','music','arena']){
   if(popup==='music')g.key(32);
   if(popup==='arena')g.key(88);
   const n=g.frame(0,width,height);
   const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
   const quads=Array.from({length:n},(_,i)=>[...data.slice(12*i,12*i+12)]);
   const [panel,...controls]=quads.filter(q=>q[6]===-44);
   assert(panel&&controls.length>0);
   for(const [i,a] of controls.entries()){
    assert(a[0]>=panel[0]&&a[1]>=panel[1]&&a[0]+a[2]<=panel[0]+panel[2]+1e-6&&
      a[1]+a[3]<=panel[1]+panel[3]+1e-6,'3D control escaped Options');
    for(const b of controls.slice(i+1))assert(!overlap(a,b),
      JSON.stringify({message:'Options controls overlap',width,height,volume,rotation,popup,a:a.slice(0,8),b:b.slice(0,8)}));
   }
   if(popup!=='options')g.key(6);
  }
 }
}
console.log('PASS Options: disjoint 3D controls in six viewports, three orientations, 0/70/100 volume, music and Arena popups');
