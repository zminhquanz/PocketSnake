// Exercise the packaged offline build with actual contexts and a missing adapter.
import {createRequire} from 'node:module';
import assert from 'node:assert/strict';
const {chromium}=createRequire(new URL('../.work/package.json',import.meta.url))('playwright-core');
const browser=await chromium.launch({channel:'chrome',args:['--enable-unsafe-webgpu']});
try{
  const page=await browser.newPage({viewport:{width:1120,height:700}});
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  const api=async name=>page.waitForSelector('canvas[data-backend="'+name+'"]',{timeout:12000});
  const tap=async(x,y)=>page.mouse.click(560+x*1120*.93/440,350+y*1120*.93/440);
  const url=new URL('../dist/PocketSnake.html',import.meta.url).href;
  await page.goto(url+'?gl');
  await api('WebGL2');
  await page.keyboard.press('Enter');await page.keyboard.press('ArrowRight');
  await page.keyboard.press('o');await page.waitForTimeout(200);
  const before=await page.evaluate(()=>localStorage.getItem('pocket-snake-v1'));
  await tap(60,65);await api('WebGPU');
  await page.waitForTimeout(300);
  await page.screenshot({path:'.work/Options18.png'});
  assert.equal(await page.evaluate(()=>localStorage.getItem('pocket-snake-v1')),before);
  await tap(-6,65);await api('WebGL2');
  await page.goto(url);await api('WebGL2');
  await page.keyboard.press('o');await page.keyboard.press('ArrowUp');
  await page.keyboard.press('ArrowRight');await api('WebGPU');
  await page.reload();await api('WebGPU');
  await page.setViewportSize({width:390,height:844});
  await page.addInitScript(()=>Object.defineProperty(navigator,'gpu',{value:undefined}));
  await page.reload();await api('WebGL2');await page.keyboard.press('o');
  await page.keyboard.press('ArrowUp');await page.keyboard.press('ArrowRight');
  await page.waitForTimeout(300);
  await page.screenshot({path:'.work/Fallback18.png'});
  await api('WebGL2');
  assert.deepEqual(errors,[]);
  console.log('PASS: offline switching, keyboard, pointer, persisted preferences and missing WebGPU');
}finally{await browser.close()}
