import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function game(w=1120,h=700,view=0){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(123);g.touchPlatform(1);
  const profile=new Int32Array(g.memory.buffer,g.profile(),45);
  profile[42]=view;
  const draw=(dt=0)=>g.frame(dt,w,h);
  const point=(type,x,y)=>g.pointer(type,x,y);
  const tap=(x,y)=>{point(0,x,y);point(2,x,y)};
  const step=()=>{
    const head=g.state(5);
    for(let i=0;i<340&&g.state(5)===head;i++)draw(1);
    return g.state(5);
  };
  const start=mode=>{
    g.key(33);g.key(93);g.key(94+mode);g.key(6);g.key(6);
    g.key(9);draw();
  };
  function pad(type,d,x=0,y=0){
    const n=draw(),b=new Float32Array(g.memory.buffer,g.buffer(),12*n);
    const q=Array.from({length:n},(_,i)=>b.slice(i*12,i*12+12)).filter(q=>q[8]===1&&q[9]===1&&q[10]===1&&Math.abs(q[11]-.2)<1e-6);
    const xx=q.map(q=>[q[0],q[0]+q[2]]).flat(),yy=q.map(q=>[q[1],q[1]+q[3]]).flat();
    const lo=Math.min(...xx),hi=Math.max(...xx),top=Math.min(...yy),bottom=Math.max(...yy);
    const rx=(hi-lo)/6,ry=(bottom-top)/6;
    point(type,(lo+hi)/2+rx*(2*[0,0,1,0,-1][d]+x),(top+bottom)/2+ry*(2*[0,-1,0,1,0][d]+y));
  }
  const padTap=d=>{pad(0,d);pad(2,d)};
  return {...g,draw,step,start,point,tap,pad,padTap};
}
{
  const g=game();
  g.key(33);g.draw();
  const menu=(x,y)=>g.tap(.5+x*.93/440,.5+y*.93*1.6/440);
  menu(-65,104);menu(0,32);
  assert.equal(g.state(33),2,'Options > Touch > Tap');
  g.key(6);g.key(88);g.key(92);g.key(6);g.key(6);
  const bytes=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
  for(const size of [1316,bytes.length]){
    const h=game();
    new Uint8Array(h.memory.buffer,h.playersData(),size).set(bytes.slice(0,size));
    assert.equal(h.loadPlayers(1,size),1);
    assert.equal(h.state(33),size===1316?0:2);
    assert.equal(h.state(30),3);
  }
}
for(const view of [0,1,2]){
  const g=game(1120,700,view);g.start(2);
  g.tap(.55,.2);assert.equal(g.step(),100,'Tap above');
  g.tap(.34,.3);assert.equal(g.step(),101,'Tap right of head, left of screen center');
  const p=game(390,844,view);p.start(2);
  p.tap(.8,.5);assert.equal(p.step(),100,'portrait right');
}
for(const [x,y,dx,dy,offset] of [[.5,.5,0,-.2,-20],[.5,.5,0,.2,20],[.5,.5,.2,0,1],
    [.5,.3,-.2,0,-20],[.5,.7,-.2,0,20]]){
  const g=game();g.start(0);g.key(2);
  for(let i=0;i<4;i++)g.step();
  g.point(0,x,y);g.point(1,x+dx,y+dy);g.point(2,x+dx,y+dy);
  assert.equal(g.step(),124+offset);
  if(dx<0)assert.equal(g.step(),123+offset,'reverse in two steps');
}
{
  const g=game();g.start(0);
  g.point(0,.5,.5);g.point(1,.5,.25);g.point(1,.65,.25);g.point(2,.65,.25);
  assert.equal(g.step(),100);assert.equal(g.step(),80,'one turn per swipe');
  g.key(2);assert.equal(g.step(),81);
}
{
  const g=game();g.start(1);
  g.tap(.2,.2);assert.equal(g.state(),3,'outside pad');
  g.padTap(1);assert.equal(g.step(),100);assert.equal(g.step(),80);
  g.padTap(2);assert.equal(g.step(),81);assert.equal(g.step(),82);
  g.padTap(3);assert.equal(g.step(),102);
  g.padTap(4);assert.equal(g.step(),101);
}
{
  const g=game();g.start(0);
  g.tap(.5,.5);assert.equal(g.step(),121,'short tap starts Swipe');
  g.key(1);
  g.point(0,.6,.5);g.point(2,.6,.7);
  assert.equal(g.step(),101);assert.equal(g.step(),81,'reverse requires two free slots');
}
{
  const g=game();g.start(0);
  const move=y=>g.point(1,.5,.5+y*.93*1.6/440);
  g.point(0,.5,.5);
  for(let i=1;i<=20;i++)move(-i*.5);
  assert.equal(g.state(),3,'slow drift leaves the ten-sample window');
  move(-15);
  assert.equal(g.step(),100,'recent movement crosses threshold');
}
{
  const g=game();g.start(1);
  g.padTap(4);assert.equal(g.state(),3,'opposite pad ignored');
  g.padTap(2);assert.equal(g.state(),3,'forward pad ignored');
  g.padTap(1);assert.equal(g.step(),100);
}
{
  const g=game();g.start(0);
  g.point(0,.5,.5);g.key(6);g.key(6);
  g.point(1,.5,.2);g.point(2,.5,.2);
  assert.equal(g.state(),3,'pause cancels the active swipe');
}
{
  const g=game();g.start(2);
  g.point(0,.55,.2);assert.equal(g.state(),4,'Tap starts on press');
  g.point(2,.55,.2);g.tap(.55,.2);
  assert.equal(g.step(),100);assert.equal(g.step(),101,'Tap follows the queued heading');
}
{
  const g=game();g.start(0);
  g.point(0,.5,.5);g.point(3,0,0);g.point(1,.5,.2);
  assert.equal(g.state(),3,'cancel clears pending swipe without turning');
  g.point(0,.5,.5);g.point(1,.5+7*.93/440,.5-7*.93*1.6/440);
  assert.equal(g.state(),3,'diagonal jitter stays below axis threshold');
  g.point(1,.65,.5);g.point(1,.65,.2);g.point(2,.65,.2);
  assert.equal(g.step(),100,'forward drift does not block a turn');
}
{
  const g=game();g.start(2);
  g.key(2);assert.equal(g.step(),121);
  g.key(6);g.key(19);g.draw();
  g.tap(.5,.5+121*.93*1.6/440);
  assert.equal(g.step(),122,'Tap can resume straight with the bottom button');
}
{
  const g=game();g.start(0);g.key(2);
  for(let i=0;i<4;i++)g.step();
  // The first touch is above the head. A slow drift moves the ten-sample
  // window below it before the reverse swipe starts.
  g.point(0,.5,.52);
  for(let i=0;i<12;i++)g.point(1,.5,.536);
  g.point(1,.3,.536);g.point(2,.3,.536);
  assert.equal(g.step(),144);assert.equal(g.step(),143);
}
console.log('PASS Touch: options, migration, Tap, D-pad, swipe, U-turn and keyboard');
