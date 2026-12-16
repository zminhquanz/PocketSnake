import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import {mkdtemp,rm} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
const {chromium}=createRequire(new URL('../.work/package.json',import.meta.url))('playwright-core');
const profile=await mkdtemp(fileURLToPath(new URL('../.work/restart-',import.meta.url)));
const origin='https://pocket.test/';
async function session(test){
  const ctx=await chromium.launchPersistentContext(profile,{channel:'chrome',headless:true});
  try{
    const page=ctx.pages()[0];
    await page.route(origin+'**',route=>{
      const file=new URL(route.request().url()).pathname.slice(1)||'index.html';
      assert(/^[a-z]+\.[a-z]+$/.test(file));
      return route.fulfill({path:fileURLToPath(new URL('../web/'+file,import.meta.url))});
    });
    await page.addInitScript(()=>{
      window.persistCalls=0;
      navigator.storage.persist=async()=>{window.persistCalls++;return false};
    });
    await page.goto(origin+'?gl');
    await page.waitForSelector('canvas[data-backend="WebGL2"]');
    await test(page);
  }finally{await ctx.close()}
}
const read=page=>page.evaluate(()=>JSON.parse(localStorage.getItem('pocket-snake-v1')));
try{
  let saved;
  await session(async page=>{
    for(const key of ['p','n','q','u','a','n','Enter'])await page.keyboard.press(key);
    await page.waitForFunction(()=>JSON.parse(localStorage.getItem('pocket-snake-v1'))?.[4]===2);
    saved=await read(page);
    assert.equal(String.fromCharCode(...saved.slice(384,388)),'QUAN');
    assert.equal(await page.evaluate(()=>window.persistCalls),1,'request durable storage once');
    // Simulate a transient write failure just before the page disappears.
    await page.evaluate(()=>{
      const write=Storage.prototype.setItem;
      Storage.prototype.setItem=function(){
        Storage.prototype.setItem=write;
        throw Error('temporary write failure');
      };
      window.onkeydown(new KeyboardEvent('keydown',{code:'ArrowRight'}));
      window.dispatchEvent(new Event('blur'));
      window.dispatchEvent(new PageTransitionEvent('pagehide'));
    });
    saved=await read(page);
    assert.equal(saved[12+192+9*4],1,'flush on pagehide despite retry delay');
  });
  await session(async page=>{
    assert.deepEqual(await read(page),saved);
    await page.keyboard.press('ArrowLeft');
    await page.waitForFunction(()=>JSON.parse(localStorage.getItem('pocket-snake-v1'))[240]===0);
    assert.equal((await read(page))[8],1,'restored player is active');
  });
  console.log('PASS: saves survive a browser restart even when persistence permission is unavailable');
}finally{await rm(profile,{recursive:true,force:true})}
