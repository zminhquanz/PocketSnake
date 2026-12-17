// Run with Node, playwright-core and Chrome. Only the two renderers are loaded.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {createRequire} from 'node:module';

const require=createRequire(new URL('../.work/package.json',import.meta.url));
const {chromium}=require('playwright-core');
const asset=name=>readFileSync(new URL('../web/'+name,import.meta.url),'utf8');
const host=asset('game.js').split('async function start(')[0].replace(/^import .*$/gm,'');
const browser=await chromium.launch({channel:'chrome',args:['--enable-unsafe-webgpu']});
try{
  for(const renderer of ['glRenderer','gpuRenderer']){
    const page=await browser.newPage();
    await page.route('http://localhost/**',route=>{
      const file=new URL(route.request().url()).pathname.slice(1);
      if(file.startsWith('scene.'))return route.fulfill({body:asset(file)});
      return route.fulfill({contentType:'text/html',body:'<canvas width="96" height="96"></canvas>'});
    });
    await page.goto('http://localhost/');
    await page.addScriptTag({content:host+'\nwindow.renderTest='+renderer+';'});
    const strip=readFileSync(new URL('../web/atlas.bin',import.meta.url)).subarray(256*4096,512*4096);
    const samples=await page.evaluate(async bytes=>{
      const atlas=new Uint8Array(1024*1024*4);
      atlas.set(bytes,256*4096);
      const draw=await window.renderTest(atlas);
      const copy=new OffscreenCanvas(96,96).getContext('2d',{willReadFrequently:true});
      function sample(material,phase,x=48,y=48,len=1){
        draw(new Float32Array([0,0,1,1,0,0,-1,0,0,0,0,1,
          0,0,1,1,x,y,material,phase,1,1,1,len]),2);
        copy.drawImage(document.querySelector('canvas'),0,0);
        const pixels=copy.getImageData(0,0,96,96).data;
        const at=(x,y)=>pixels[(y*96+x)*4];
        const row=Array.from({length:48},(_,i)=>at(48+i,48));
        let signature=0;
        for(const byte of pixels)signature=(Math.imul(31,signature)+byte)>>>0;
        const shades=new Set();
        for(let i=0;i<pixels.length;i+=4)shades.add(pixels.slice(i,i+3).join());
        return {arc:at(34,34),outside:at(87,87),inside:at(4,4),square:at(14,14),inlet:at(1,48),outlet:at(48,1),
          shades:shades.size,signature,center:at(48,48),corner:at(0,0),peak:Math.max(...row),row,
          top:at(48,3),bottom:at(48,92),a:at(6,89),b:at(89,6),
          middle:Math.max(...Array.from({length:16},(_,i)=>at(40+i,48)))};
      }
      return [sample(-10,.12),sample(-10,.45),sample(-10,1),
        sample(-11,.2),sample(-11,.8),sample(-12,.35),sample(-13,.35,48,-16),
        sample(-14,.5,84,-84),sample(-12,.15),
        ...Array.from({length:6},(_,i)=>sample(-20,i*4+1,1,0)),sample(-20,1,-1,0),
        ...Array.from({length:6},(_,i)=>sample(-22,i*4,512+i*52,464)),
        ...Array.from({length:6},(_,i)=>sample(-23,512*i+4.25,2,1,7)),
        ...Array.from({length:7},(_,i)=>sample(-24,512*i+4.25,2,1,7)),
        ...Array.from({length:7},(_,i)=>sample(-30,4096*i,8,8)),
        sample(-35,0,960,448),sample(-35,Math.PI,960,448),
        ...Array.from({length:6},(_,i)=>sample(-36,512*i+4.25,2,1,7)),
        ...Array.from({length:6},(_,i)=>sample(-37,i,1,0)),
        sample(-39,4.25,2,1,7),sample(-41,0,1,0),
        ...[0,.25,.5,.75,.99].map(t=>sample(-24,5+t,2,1,4)),
        ...[0,4096,8192,3].map(t=>sample(-43,t,1.6,0)),
        sample(-44,.7,1.6,30),sample(-44,1.2,1.6,30),sample(-44,1,1,244),
        ...Array.from({length:7},(_,i)=>sample(-45,4096*i,1.6,0)),sample(-45,3,1.6,0),
        sample(-46,0,1.6),sample(-46,1,1.6),sample(-47,0,8,8),sample(-48,0,1.6,24),
        sample(-49,1,1,0),sample(-49,17,1,0),sample(-50,0),sample(-50,1),sample(-50,67)];
    },[...strip]);
    const [hit,echo,end,back,near,magnet,shield,bolt,earlier]=samples;
    for(const s of samples.slice(0,22))assert.equal(s.corner,0,renderer+' leaked into quad corners');
    const outer=s=>s.row.findLastIndex(v=>v>15);
    assert(hit.peak>echo.peak && echo.peak>15 && end.peak===0,'impact fades');
    assert(outer(hit)<outer(echo),'impact travels outward');
    const crests=echo.row.filter((v,i)=>v>20 && echo.row[i-1]<=20);
    assert(crests.length>=2,'impact leaves a distinct trailing wave');
    assert(outer(back)>outer(near) && near.peak>40,'rewind travels inward');
    assert(magnet.center===0 && magnet.peak>15 && outer(magnet)<47,'magnet leaves head clear');
    const strongest=s=>s.row.indexOf(s.peak);
    assert(strongest(earlier)>strongest(magnet),'magnet draws inward');
    assert(shield.center===0 && shield.top===0 && shield.bottom>40,'shield respects HUD edge');
    assert(bolt.a>70 && bolt.b>70 && bolt.middle>40,'bolt connects both endpoints');
    const unique=group=>new Set(group.map(s=>s.signature)).size;
    const skins=samples.slice(9,15);
    assert(skins.every(s=>s.shades<=13&&s.peak>60),'visible, limited palette');
    assert.notEqual(skins[0].signature,samples[15].signature,'mirror on left');
    assert.equal(unique(skins),6);
    const poses=samples.slice(16,22);
    assert.equal(unique(poses),6);
    assert(poses.every(s=>s.shades>=5&&s.shades<=13),'flat shop palettes');
    const bends=samples.slice(22,28);
    for(const [i,s] of bends.entries()){
      assert(s.arc>0&&s.inlet>0&&s.outlet>0,'unbroken path '+i);
      assert(s.outside===0&&s.inside===0,'corner trimmed '+i);
    }
    for(const corner of samples.slice(28,35)){
      assert(corner.inlet>0&&corner.outlet>0&&corner.square>0&&corner.outside===0,'square elbow');
    }
    assert.equal(unique(samples.slice(35,42)),7,'seven display floors');
    const [ring,opposite]=samples.slice(42);
    assert.equal(ring.center+ring.corner+opposite.center+opposite.corner,0);
    assert(ring.peak>40&&opposite.peak>ring.peak*2,'rotating gradient, unchanged center');
    const tubes=samples.slice(44,50),heads=samples.slice(50,56);
    assert.equal(unique(tubes),6);
    assert.equal(unique(heads),6);
    for(const part of [...tubes,...heads]){
      assert(part.shades>100&&part.corner===0,'shaded surface with clear background');
    }
    for(const part of tubes)assert(part.arc&&part.inlet&&part.outlet,'continuous curved tube');
    for(const part of heads)assert(part.center>0&&part.top===0&&part.bottom===0);
    for(const shade of samples.slice(56,58))assert(shade.peak>0&&shade.peak<10&&shade.corner===0);
    const exiting=samples.slice(58,63);
    assert.equal(exiting[0].inlet,0,'the incoming edge must be cleared when the tail reaches a bend');
    assert(exiting[0].outlet>0&&exiting[2].outlet>0&&exiting[4].outlet===0);
    assert.equal(unique(exiting),5,'tail advances along the exit of a square turn');
    const worlds=samples.slice(63,67),controls=samples.slice(67,70);
    assert.equal(unique(worlds),4,'three solid worlds and perspective camera motion');
    assert(worlds.every(s=>s.shades>100&&s.center>0),'lit, visible scene geometry');
    assert.equal(unique(controls),3,'control depth and panel size affect the projected solid');
    assert(controls.every(s=>s.center>50&&s.corner===0),'solid face with transparent corners');
    const displays=samples.slice(70,77);
    assert.equal(unique(displays),7,'original display materials never collapse into three premium scenes');
    assert(displays.every(s=>s.shades>40),'lit display face, bezel and surroundings');
    assert.notEqual(displays[0].signature,samples[77].signature,'3D display camera moves in world space');
    const [ridge,otherRidge,facetedFloor,bevel,head,kitty,fruit,power,gear]=samples.slice(78);
    assert.notEqual(ridge.signature,otherRidge.signature,'Low-poly scenery varies with the selected theme');
    assert(facetedFloor.shades>=6&&facetedFloor.peak>100,'Low-poly floor has lit faces and grid seams');
    assert(bevel.corner===0&&bevel.top>bevel.bottom,'Low-poly control has clipped corners and shaded edges');
    assert(head.corner===0&&unique([head,kitty])===2,'Low-poly skins have distinct head silhouettes');
    assert(fruit.corner===0&&power.corner===0&&gear.center===0&&unique([fruit,power,gear])===3,
      'Low-poly food, power and gear all have distinct silhouettes');
    console.log(renderer+' effects, 3D surfaces and Low-poly materials passed');
    await page.close();
  }
}finally{await browser.close()}
