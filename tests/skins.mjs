import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const atlas=readFileSync(new URL('../web/atlas.bin',import.meta.url));
const heads=new Set(),tails=new Set();
for(let id=0;id<24;id++){
 const colors=new Set(),pixels=[];
 for(let y=0;y<16;y++)for(let x=0;x<16;x++){
  const p=4*((448+y)*1024+512+id*16+x);
  const a=atlas[p+3];
  assert(a===0||a===255,'no partial opacity');
  pixels.push(atlas.readUInt32BE(p));
  if(a)colors.add(atlas.readUIntBE(p,3));
 }
 assert(colors.has(0x120e2b)&&colors.size>=4&&colors.size<=12,'ink and flat palette in tile '+id);
 assert(pixels[0]===0&&pixels[255]===0,'transparent corners');
 const at=(x,y)=>pixels[16*y+x];
 const width=x=>Array.from({length:16},(_,y)=>at(x,y)).filter(Boolean).length;
 if(id%4===1){
  heads.add(pixels.join());
  for(const y of [3,12])assert.equal(at(10,y),0xffffffff,'two eye highlights');
  assert(width(7)>width(0)&&width(7)>width(14),'neck and snout narrower than jaw');
 }else if(id%4===2){
  tails.add(pixels.join());
  for(let x=1;x<16;x++)assert(width(x)>=width(x-1),'tapered tail');
  assert(width(1)<width(15));
 }else{
  for(let x=0;x<16;x++){
   assert.equal(width(x),10,'consistent width on both body tiles');
   assert(at(x,3)&&at(x,12),'centered spine');
  }
 }
}
assert.equal(heads.size,6);assert.equal(tails.size,6);
for(let id=0;id<6;id++){
 const rgb=(x,y)=>atlas.readUIntBE(4*((464+y)*1024+512+id*52+x),3);
 assert.equal(rgb(50,8),0xff5673);
 assert.equal(rgb(50,10),0xff5673);
 assert.notEqual(rgb(50,9),0xff5673,'forked tip');
}
// Each shop pose has a continuous, outlined belly along the body.
for(let id=0;id<6;id++)for(let x=14;x<36;x++){
 let filled=false;
 for(let y=0;y<24;y++){
  const offset=4*((464+y)*1024+512+id*52+x);
  if(atlas[offset+3]&&atlas.readUIntBE(offset,3)!==0x120e2b)filled=true;
 }
 assert(filled,'missing body column in shop pose '+id);
}
console.log('PASS: six head and tail designs, 24 pixel sprites with hard edges');
