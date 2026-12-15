import assert from 'node:assert/strict';
import {createRequire} from 'node:module';

const {chromium}=createRequire(new URL('../.work/package.json',import.meta.url))('playwright-core');
const offline=new URL('../dist/PocketSnake.html?gl',import.meta.url).href;

for(const autoplay of [true,false]){
  const browser=await chromium.launch({
    channel:'chrome',args:['--autoplay-policy=no-user-gesture-required']
  });
  try{
    const page=await browser.newPage({hasTouch:!autoplay});
    const errors=[];
    page.on('pageerror',error=>errors.push(error.message));
    await page.addInitScript(autoplay=>{
      if(!autoplay){
        // Headless Chrome can allow file URLs to autoplay. Force the
        // blocked state until the browser grants real user activation.
        const Context=window.AudioContext;
        window.AudioContext=class extends Context {
          constructor(){
            super();
            this.suspend();
          }
          resume(){
            return navigator.userActivation.hasBeenActive?super.resume():Promise.resolve();
          }
        };
      }
      const start=AudioBufferSourceNode.prototype.start;
      window.menuTracks=[];
      AudioBufferSourceNode.prototype.start=function(...args){
        if(this.loop)window.menuTracks.push(this.context);
        return start.apply(this,args);
      };
    },autoplay);
    await page.goto(offline);
    await page.waitForSelector('canvas[data-backend="WebGL2"]');
    await page.waitForFunction(()=>window.menuTracks.length===1);
    if(!autoplay){
      assert.equal(await page.evaluate(()=>window.menuTracks[0].state),'suspended');
      // An empty part of the home screen has no game action.
      await page.touchscreen.tap(10,300);
    }
    await page.waitForFunction(()=>window.menuTracks[0].state==='running');
    assert.equal(await page.evaluate(()=>window.menuTracks.length),1,'menu starts exactly one music loop');
    assert.deepEqual(errors,[]);
    console.log(autoplay?'PASS: music starts on launch':'PASS: first touch enables blocked autoplay');
  }finally{
    await browser.close();
  }
}
