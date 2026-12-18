import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
const {chromium}=createRequire(new URL('../.work/package.json',import.meta.url))('playwright-core');
const browser=await chromium.launch({channel:'chrome',headless:true});
const android='Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36 Chrome/132.0.0.0 Mobile Safari/537.36';
const windows='Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/132.0.0.0 Safari/537.36';
try{
 for(const [name,ua,w,h,enabled,dataPlatform] of [
  ['android',android,390,844,true,'Android'],
  ['android-landscape',android,844,390,true,'Android'],
  ['windows',windows,1120,700,false,'Windows'],
  ['windows-touch',windows,390,844,false,'Windows'],
  ['client-hints',windows,390,844,true,'Android']
 ]){
  const context=await browser.newContext({userAgent:ua,viewport:{width:w,height:h},hasTouch:true});
  await context.addInitScript(platform=>Object.defineProperty(navigator,'userAgentData',{value:{platform},configurable:true}),dataPlatform);
  const page=await context.newPage(),errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  await page.route('http://pocket.test/**',route=>{
   const name=new URL(route.request().url()).pathname.slice(1)||'index.html';
   const file=new URL('../web/'+name,import.meta.url);
   let body=readFileSync(file);
   if(name==='game.js')body=Buffer.from(body.toString().replace('  const atlas=new Uint8Array(data);','  globalThis.testGame=g;\n  const atlas=new Uint8Array(data);'));
   const ext=name.split('.').pop();
   return route.fulfill({body,contentType:({html:'text/html',js:'text/javascript',wasm:'application/wasm',svg:'image/svg+xml',png:'image/png'})[ext]||'application/octet-stream'});
  });
  await page.goto('http://pocket.test/?gl');
  await page.waitForSelector('canvas[data-backend="WebGL2"]');
  await page.evaluate(()=>{testGame.key(33);testGame.key(93)});
  const labels=await page.evaluate(()=>{
   const g=testGame,c=document.querySelector('canvas'),n=g.frame(0,c.width,c.height),b=new Float32Array(g.memory.buffer,g.buffer(),12*n);
   const a='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
   return Array.from({length:n},(_,i)=>b.slice(i*12,i*12+12))
    .filter(q=>q[5]===376&&q[6]===5&&q[11]===1).map(q=>a[(q[4]-512)/6]).join('');
  });
  assert.equal(labels.includes('D-PAD'),enabled,name);
  await page.waitForTimeout(350);
  await page.screenshot({path:'.work/dpad-'+name+'-options.png'});
  await page.evaluate(()=>{for(const k of [95,6,6,9])testGame.key(k)});
  await page.waitForTimeout(350);
  const selected=await page.evaluate(()=>testGame.state(33));
  assert.equal(selected,enabled?1:0);
  await page.screenshot({path:'.work/dpad-'+name+'-play.png'});
  if(enabled)for(const view of [1,2]){
   await page.evaluate(view=>{const g=testGame;new Int32Array(g.memory.buffer,g.profile(),45)[42]=view},view);
   await page.waitForTimeout(250);
   await page.screenshot({path:'.work/dpad-'+name+'-view-'+view+'.png'});
  }
  assert.deepEqual(errors,[]);
  console.log('PASS browser D-pad detection and layout',name);
  await context.close();
 }
}finally{await browser.close()}
