import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const letters='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
function text(g){
 const n=g.frame(0,1120,700),b=new Float32Array(g.memory.buffer,g.buffer(),12*n);
 return Array.from({length:n},(_,i)=>b.subarray(i*12,i*12+12))
 .filter(q=>q[5]===376&&q[6]===5&&q[11]===1).map(q=>letters[(q[4]-512)/6]).join('');
}
for(const android of [0,1])for(const host of [0,1,2]){
 const g=new WebAssembly.Instance(mod).exports;g.init(123);
 g.touchPlatform?.(android);
 g.renderer(host,1,0);
 g.key(33);g.key(93);
 const labels=text(g);
 assert.equal(labels.includes('D-PAD'),!!android,'D-pad only offered with Android input');
 g.key(95);assert.equal(g.state(33),android?1:0,'hidden action cannot select D-pad');
 g.key(94);g.key(2);assert.equal(g.state(33),android?1:2,'keyboard skips hidden choice');
}
{
 const g=new WebAssembly.Instance(mod).exports;g.init(123);
 const bytes=new Int32Array(g.memory.buffer,g.playersData(),g.playersSize()/4);
 bytes[1316/4]=1;
 assert(g.loadPlayers(123,g.playersSize()));
 g.touchPlatform?.(0);g.key(9);
 const n=g.frame(0,1120,700),b=new Float32Array(g.memory.buffer,g.buffer(),12*n);
 assert.equal(g.state(33),1,'device restriction preserves saved preference');
 assert(!Array.from({length:n},(_,i)=>b.subarray(i*12,i*12+12)).some(q=>q[8]===1&&q[9]===1&&q[10]===1&&Math.abs(q[11]-.2)<1e-6),'saved pad cannot appear on desktop');
 g.pointer(0,.5,.5);g.pointer(1,.5,.25);g.pointer(2,.5,.25);
 for(let i=0;i<320&&g.state(5)===120;i++)g.frame(1,1120,700);
 assert.equal(g.state(5),100,'saved pad falls back to swipe on desktop');
}
console.log('PASS Android-only D-pad, hidden keyboard actions and legacy preference fallback');
