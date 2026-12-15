import {createRequire} from 'node:module';
import assert from 'node:assert/strict';
const {chromium}=createRequire(new URL('../.work/package.json',import.meta.url))('playwright-core');
const browser=await chromium.launch({channel:'chrome'});
try{
  const page=await browser.newPage({viewport:{width:1120,height:700}});
  const errors=[];
  page.on('pageerror',err=>errors.push(err.message));
  const press=async (...keys)=>{for(const key of keys)await page.keyboard.press(key)};
  const shot=async name=>{
    await page.waitForTimeout(250);
    await page.screenshot({path:'.work/players-'+name+'.png'});
  };
  const open=async ()=>{
    await page.goto(new URL('../dist/PocketSnake.html?gl',import.meta.url).href);
    await page.waitForSelector('canvas[data-backend="WebGL2"]',{timeout:10000});
    await page.waitForTimeout(220);
  };
  const waitPlayer=async (count,index)=>page.waitForFunction(([n,i])=>{
    const a=JSON.parse(localStorage.getItem('pocket-snake-v1'));
    return a&&a[4]===n&&a[8]===i;
  },[count,index],{timeout:3500});
  await open();
  // Simulate the old single-player format before upgrading.
  await page.evaluate(()=>{
    const legacy=new Int32Array(45);
    legacy.set([5,218,560,1310,1,1,0,0,0,0,343,2,1,1]);
    legacy[25]=3;legacy[40]=legacy[41]=70;legacy[43]=1;
    localStorage.setItem('pocket-snake-v1',JSON.stringify([...new Uint8Array(legacy.buffer)]));
  });
  await page.reload();await waitPlayer(1,0);
  await page.mouse.click(560,65);
  await shot('one');
  await press('e','q','u','a','n','Enter','n','l','i','n','h','Enter');
  await waitPlayer(2,1);
  await shot('home');
  await press('p','n','m','i','n','h','Enter');
  await waitPlayer(3,2);
  await page.reload();await page.waitForSelector('canvas[data-backend="WebGL2"]');
  await waitPlayer(3,2);
  await press('p','ArrowUp','ArrowUp');
  await shot('list');
  await press('Enter');await waitPlayer(3,0);
  await page.setViewportSize({width:390,height:844});
  await shot('phone');
  await press('p','n');
  const tap=async (x,y)=>page.mouse.click(195+x*390*.97/240,422+y*390*.97/240);
  await tap(-80,29);await tap(50,9);
  await shot('create');
  await tap(49,101);await waitPlayer(4,3);
  await press('p','Delete');await shot('delete');
  await press('Escape','Escape');
  await page.reload();await waitPlayer(4,3);
  const data=await page.evaluate(()=>JSON.parse(localStorage.getItem('pocket-snake-v1')));
  const name=i=>String.fromCharCode(...data.slice(192+i*192,203+i*192)).split('\0')[0];
  assert.deepEqual([0,1,2,3].map(name),['QUAN','LINH','MINH','AI']);
  assert.equal(data[16],218);
  assert.deepEqual(errors,[]);
  console.log('PASS: offline upgrade, names, clicks, touch keyboard, switching and persistence');
}finally{await browser.close()}