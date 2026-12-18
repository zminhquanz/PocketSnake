import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(process.argv[2]??new URL('../web/game.wasm',import.meta.url)));
const viewports=[[1160,1320],[1120,700],[360,740],[320,568],[844,390],[720,720]];
const overlap=(a,b)=>Math.min(a[0]+a[2],b[0]+b[2])-Math.max(a[0],b[0])>1e-6&&
  Math.min(a[1]+a[3],b[1]+b[3])-Math.max(a[1],b[1])>1e-6;
for(const [width,height] of viewports)for(const volume of [0,70,100]){
 const g=new WebAssembly.Instance(mod).exports;g.init(123);g.touchPlatform(1);
 const p=new Int32Array(g.memory.buffer,g.profile(),45);p[42]=1;p[40]=p[41]=volume;
 g.key(33);
 for(const rotation of [0,1,2]){
  if(rotation)g.key(79);
  for(const popup of ['options','music','arena','touch']){
   if(popup==='music')g.key(32);
   if(popup==='touch')g.key(93);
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
console.log('PASS Options: disjoint 3D controls in six viewports, three orientations, 0/70/100 volume, music, Arena and Touch popups');

// Compare the bright symbol geometry independently of icon scale and button fill.
function symbol(frame,label,z,reach){
 const letters=frame.filter(q=>q[5]===376&&q[6]===5&&q[11]===1);
 const alphabet='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
 const words=letters.map(q=>alphabet[(q[4]-512)/6]).join('');
 const first=letters[words.indexOf(label)];
 assert(first,label+' missing');
 const sx=first[2]/(5*z),sy=first[3]/(7*z);
 const marks=frame.filter(([x,y,w,h,,,kind,,r,g,b,a])=>
   x>=first[0]-reach*sx&&x+w<=first[0]-sx&&Math.abs(y+h/2-first[1]-first[3]/2)<7*sy&&
   kind<0&&r<.7&&g>.8&&b>.8&&a>.9);
 const left=Math.min(...marks.map(q=>q[0])),top=Math.min(...marks.map(q=>q[1]));
 const size=Math.max(...marks.map(q=>q[0]+q[2]))-left;
 assert(size>=6*sx,label+' needs a visible cyan symbol on the left');
 return JSON.stringify(marks.map(([x,y,w,h,,,kind])=>
   [kind,...[x-left,y-top,w,h].map(v=>Math.round(v/size*100))]));
}
for(const [width,height] of viewports)for(const view of [0,1,2]){
 const g=new WebAssembly.Instance(mod).exports;g.init(123);g.touchPlatform(1);
 new Int32Array(g.memory.buffer,g.profile(),45)[42]=view;
 g.key(33);
 function render(){
  const n=g.frame(0,width,height);
  assert(n<4096,'quad stream full');
  const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  return Array.from({length:n},(_,i)=>data.subarray(12*i,12*i+12));
 }
 for(let rotation=0;rotation<3;rotation++,g.key(79))for(let mode=0;mode<3;mode++){
  g.key(93);g.key(94+mode);
  const choices=render();
  const icons=['SWIPE','D-PAD','TAP'].map(label=>symbol(choices,label,1.4,60));
  assert.equal(JSON.parse(icons[1]).filter(mark=>mark[0]===-3).length,4,'four D-pad buttons');
  assert.equal(new Set(icons).size,3,'Touch choices need distinct icons');
  g.key(6);
  render();
 }
}
console.log('PASS Touch icons in flat, depth and low-poly views');
