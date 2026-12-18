import assert from 'node:assert/strict';
import test from 'node:test';
import mod from './power-module.cjs';

function game(wallet=0,seed=123,box=false){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(seed);
  const p=new Int32Array(g.memory.buffer,g.profile(),45);
  p[1]=wallet;p[37]=+box;
  g.key(9);
  const tick=ms=>{while(ms>0){g.frame(Math.min(ms,50),1152,648);ms-=50}};
  if(box){
    assert.equal(p[37],1);
    tick(2600);
    assert.equal(p[37],0);assert.equal(g.state(),3);
  }
  g.key(2);
  const crash=()=>{g.isolateMeal();g.clearLane();g.stepCell(2);g.crashAfter(30);tick(1300)};
  return {...g,p,tick,crash};
}
test('No startup credit, no live rewind, no debt or charge on give up',()=>{
  const g=game(4);
  assert.equal(g.state(4),0);
  g.tick(1250);g.key(7);assert.equal(g.state(),4);
  g.crash();g.key(7);assert.equal(g.state(),6);
  g.key(21);assert.equal(g.p[1],4);
});
test('Only length above three, one debit per accepted crash, resets per run',()=>{
  const g=game(100000);
  for(let i=0;i<3;i++)g.stepCell(2);
  g.crashAfter(3);g.tick(1500);g.key(7);assert.equal(g.state(),6);assert.equal(g.p[1],100000);
  g.key(18);g.key(2);
  for(const cost of [5,10,20,40,80,150,300,600,1200,2500,5000,10000,10000]){
    g.crash();const before=g.p[1];
    assert.equal(g.state(27),cost);
    g.key(7);g.key(7);assert.equal(g.state(),7);assert.equal(g.p[1],before-cost);
    g.tick(600);assert.equal(g.state(),3);assert.equal(g.state(3),4);g.key(2);
  }
  g.crash();g.key(18);assert.equal(g.state(27),5);
});
test('Mystery Box permits separate paid and free choices and free does not raise price',()=>{
  let g;
  for(let seed=1;seed<=200;seed++){g=game(5,seed,true);if(g.state(4)===1)break}
  assert.equal(g.state(4),1);
  g.crash();g.key(80);assert.equal(g.state(),7);assert.equal(g.state(4),1);
  assert.equal(g.p[1],0);assert.equal(g.state(27),10);
  g.tick(500);g.key(2);g.crash();g.key(7);
  assert.equal(g.state(),7);assert.equal(g.state(4),0);assert.equal(g.p[1],0);
  assert.equal(g.state(27),10);
  g.tick(500);g.key(2);g.place(4);g.stepCell(2);g.place(10);g.stepCell(2);
  assert.equal(g.state(1),9,'the free revival must preserve the 80 percent tier');
  g.crash();g.key(7);assert.equal(g.state(),6);
});
test('No unpurchased opening cube, fixed bonuses with no mission inflation',()=>{
  const g=game();
  assert.equal(g.itemCount(5),0);
  g.p[25]=9;g.p[15]=2;g.p[27]=5;g.p[28]=5;
  g.init(123);g.key(9);g.key(2);
  assert.equal(g.itemCount(5),1);
  for(const [item,score] of [[2,0],[4,15],[5,465],[0,477]]){
    g.place(item);g.stepCell(2);assert.equal(g.state(1),score);
  }
});
test('Fruit Bomb at max level scores the board contents only',()=>{
  const g=game();g.p[32]=5;g.place(9);g.stepCell(2);
  assert.equal(g.state(2),3);assert.equal(g.state(1),3);
});
test('Paradise uses current score and paid revivals only',()=>{
  const g=game(5);
  g.place(4);g.stepCell(2);g.place(10);g.stepCell(2);
  assert.equal(g.state(1),10);
  g.crash();g.key(7);g.tick(500);g.key(2);
  g.place(10);g.stepCell(2);assert.equal(g.state(1),18);
});

test('Rewind discount is rounded up, remains per player and survives reload',()=>{
  const g=game(18500);
  g.key(6);g.key(21);g.key(11);g.key(31);
  for(let i=0;i<9;i++)g.key(2);
  for(let i=0;i<5;i++)g.key(5);
  assert.equal(g.p[1],0);
  const bytes=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
  const h=game();
  new Uint8Array(h.memory.buffer,h.playersData(),h.playersSize()).set(bytes);
  assert.equal(h.loadPlayers(123,bytes.length),1);
  h.key(9);assert.equal(h.state(27),2);
  h.p[1]=2;h.key(2);h.crash();h.key(7);assert.equal(h.p[1],0);
  assert.equal(h.state(27),5);
  h.tick(500);for(const key of [6,21,62,63,165,5,9])h.key(key);
  assert.equal(h.state(27),5);assert.equal(h.state(21),2);
});
test('Mystery point amounts only use the purchased score multiplier',()=>{
  let found=false;
  for(let seed=1;seed<80;seed++){
    const a=game(0,seed,true);
    if(!a.state(1))continue;
    const b=game();b.p[25]=40;b.p[15]=4;b.p[37]=1;
    b.init(seed);b.key(9);b.tick(2600);assert.equal(b.state(1),a.state(1)*4);
    found=true;break;
  }
  assert(found);
});
test('Crash Helmet blocks the crash without spending fruit or increasing price',()=>{
  const g=game(5);g.place(12);g.tick(6500);
  assert.equal(g.state(),3);g.key(7);assert.equal(g.state(),3);
  assert.equal(g.p[1],5+g.state(2));assert.equal(g.state(27),5);
});
