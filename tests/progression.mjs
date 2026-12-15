import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const module=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function game(seed=123){
  const g=new WebAssembly.Instance(module).exports;
  const save=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
  g.init(seed);
  const draw=(ms=0)=>{
    while(ms>100){g.frame(100,1200,750);ms-=100;}
    const n=g.frame(ms,1200,750);
    const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
    assert(n<4096&&data.every(Number.isFinite));
    return Array.from({length:n},(_,i)=>data.slice(i*12,i*12+12));
  };
  // Track the actual head sprite, including partial steps.
  function position(dt){
    const q=draw(dt),board=q.find(r=>r[6]<=-4&&r[4]===20),w=board[2]/20;
    const head=q.find(r=>r[6]===-20&&r[7]===1);
    return (head[0]+head[2]/2-board[0])/w-.5;
  }
  return {...g,save,draw,position};
}
{
  const g=game();
  g.save[43]=63;g.save[44]=3;
  g.key(9);g.key(2);
  const tailX=ms=>g.draw(ms).find(r=>r[6]===-20&&r[7]===14)[0];
  const atStart=tailX(1495);
  const near=tailX(90),contact=tailX(209),after=tailX(100);
  assert(near>atStart&&contact>near&&after>contact,'tail advances through the meal');
}
{
  const g=game();
  const old=[2,950,800,6080,11,13,3,3,0,0,600,15,2];
  g.save.set(old);g.init(19);
  assert.deepEqual([...g.save.slice(1,13)],old.slice(1));
  assert.deepEqual([...g.save.slice(13,17)],[1,1,1,1]);
  g.key(27);g.init(21);assert.equal(g.save[13],0);
  g.key(9);g.key(2);assert(Math.abs(g.position(90))<.001);
  assert(Math.abs(g.position(209)-1)<.001);
}
{
  const g=game();
  g.key(9);g.key(2);
  for(let i=1;i<=12;i++)assert(Math.abs(g.position(16)-(i*16/299))<.001);
  g.draw(120);g.key(1);
  const x=g.position(130);assert(x>1.4&&x<1.5);
  g.key(6);assert.equal(x,g.position(550));g.key(5);
  g.save[1]=5;g.key(7);assert.equal(g.state(),3);assert.equal(g.position(100),x);
  g.key(5);g.draw(4000);assert.equal(g.state(),6);g.key(7);assert.equal(g.state(),7);
  const y=ms=>g.draw(ms).find(r=>r[6]===-20&&r[7]===1)[1];
  const y1=y(12),y2=y(22);assert(y1<y2);
  g.draw(1000);assert.equal(g.state(),3);assert.equal(g.save[1],0);
}
{
  const g=game();
  g.key(9);g.key(2);g.draw(75);g.key(1);g.draw(523);
  assert.equal(g.state(5),5*20+1,'smooth turn uses next cell center');
}
{
  const g=game();
  g.key(11);g.key(3);g.key(3);
  for(let i=0;i<3;i++){
    for(const [k,price] of [100,180,300,480].entries()){
      g.save[1]=price-1;g.key(5);assert.equal(g.save[1],price-1);
      assert.equal(g.save[14+i],k+1);
      g.save[1]++;g.key(5);assert.equal(g.save[1],0);assert.equal(g.save[14+i],k+2);
    }
    g.save[1]=9999;g.key(5);assert.equal(g.save[1],9999);g.key(2);
  }
  g.init(8);assert.deepEqual([...g.save.slice(14,17)],[5,5,5]);
}
// Power durations and permanent multiplier HUD are covered with explicit pickups.
const rewards=new Set();
for(let seed=11;seed<41;seed++){
  const g=game(seed);g.save[20]=24;
  g.key(9);g.key(2);g.draw(1810);
  const amount=g.save[23];
  assert(amount>=6&&amount<=10);rewards.add(amount);
  assert.equal(g.save[1],g.state(2)+amount);assert.equal(g.save[17],11);
  const before=[...g.save];g.init(77);assert.deepEqual([...g.save],before);
}
assert(rewards.size>1);
{
  const g=game();g.save[22]=499;
  g.key(9);g.key(2);g.draw(300);
  assert.equal(g.save[22],500);assert(g.save[23]>=7&&g.save[23]<=12);
  g.key(7);g.draw(120);g.key(7);assert.equal(g.save[22],500);
}
console.log('PASS: continuous tail, rewind, power levels, prices, quest payouts and migration');
