import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function game(view=0,width=1120,height=700,rotation=0){
 const g=new WebAssembly.Instance(mod).exports;g.init(123);g.touchPlatform(1);
 new Int32Array(g.memory.buffer,g.profile(),45)[42]=view;
 g.key(33);for(let i=0;i<rotation;i++)g.key(79);
 for(const k of [93,95,6,6,9])g.key(k);
 function frame(dt=0){
  const n=g.frame(dt,width,height),b=new Float32Array(g.memory.buffer,g.buffer(),n*12);
  assert(n<4096&&b.every(Number.isFinite));
  return Array.from({length:n},(_,i)=>b.slice(12*i,12*i+12));
 }
 const q=frame();
 const rings=q.filter(q=>q[8]===1&&q[9]===1&&q[10]===1&&Math.abs(q[11]-.2)<1e-6);
 assert(rings.length);
 const x=rings.map(q=>[q[0],q[0]+q[2]]).flat(),y=rings.map(q=>[q[1],q[1]+q[3]]).flat();
 const bounds=[Math.min(...x),Math.min(...y),Math.max(...x),Math.max(...y)];
 const cx=(bounds[0]+bounds[2])/2,cy=(bounds[1]+bounds[3])/2;
 const rx=(bounds[2]-bounds[0])/6,ry=(bounds[3]-bounds[1])/6;
 const point=(type,d,x=0,y=0)=>g.pointer(type,cx+rx*(2*[0,0,1,0,-1][d]+x),cy+ry*(2*[0,-1,0,1,0][d]+y));
 const tap=(d,x=0,y=0)=>{point(0,d,x,y);point(2,d,x,y)};
 function step(){
  const p=g.state(5);for(let i=0;i<340&&g.state(5)===p;i++)frame(1);
  return g.state(5);
 }
 return {...g,frame,point,tap,step,q,bounds,rx,ry};
}
for(const v of [0,1,2]){
 const g=game(v);
 g.tap(1,0,-1.75);assert.equal(g.step(),100,'expanded touch radius');
 g.tap(2);assert.equal(g.step(),101);
 g.tap(2);assert.equal(g.step(),102,'same heading ignored');
 g.tap(4);assert.equal(g.step(),103,'opposite ignored');
 g.point(0,3,0,3);g.point(1,3);g.point(2,3);
 assert.equal(g.step(),104,'drag and release ignored');
 g.tap(3);assert.equal(g.step(),124);
 const h=game(v);
 h.tap(1,0,-2.02);assert.equal(h.state(),3,'outside radius');
 h.tap(2);assert.equal(h.state(),3,'forward press ignored');
 h.key(20);assert(!h.frame().some(q=>q[8]===1&&q[9]===1&&q[10]===1&&Math.abs(q[11]-.2)<1e-6),'hidden under pause');
 const p=game(v,390,844);
 p.tap(4);assert.equal(p.step(),140,'portrait left');
 p.tap(3);assert.equal(p.step(),141,'portrait down');
}
for(const [w,h] of [[1120,700],[844,390],[390,844],[320,568],[720,720]])for(const view of [0,1,2])for(const rotation of [0,1,2]){
 const g=game(view,w,h,rotation),[x0,y0,x1,y1]=g.bounds;
 assert(Math.abs(g.rx*w-g.ry*h)<1,'circles remain round');
 const floors=g.q.filter(q=>[-4,-30,-47].includes(q[6])&&q[4]>=12&&q[5]>=12);
 assert(floors.length,'board floor present '+[w,h,view,rotation]+' '+JSON.stringify(g.q.filter(q=>[-4,-30,-47].includes(q[6]))));
 if(view===2&&Math.abs((x0+x1)/2-.5)<.003){
  const floor=floors[0];
  assert(Math.abs(floor[0]+floor[2]/2-.5)<.003,'projected portrait floor stays centered '+[w,h,view,rotation]+' '+JSON.stringify([...floor]));
 }
 for(const f of floors)assert(x0>=f[0]+f[2]+.005||y0>=f[1]+f[3]+.005,
  'D-pad must sit in a separate region from the board '+[w,h,view,rotation]);
 assert(x0>0&&y0>0&&x1<1&&y1<1,'pad inside viewport');
}
for(const v of [0,1,2]){
 const g=game(v,390,520);
 g.key(3);for(let i=0;i<6;i++)g.step();
 g.key(20);g.key(19);
 const q=g.frame(),a='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
 const letters=q.filter(q=>q[5]===376&&q[6]===5&&q[11]===1);
 const text=letters.map(q=>a[(q[4]-512)/6]).join('');
 const i=text.indexOf('PRESSAD-PADARROW');
 assert(i>=0,'Ready prompt visible');
 const glyphs=letters.slice(i,i+15);
 assert(Math.max(...glyphs.map(q=>q[1]+q[3]))<g.bounds[1]-.01,'Ready prompt clear of Up after resume');
}
console.log('PASS D-pad input, portrait turns and separate control region across views and rotations');
