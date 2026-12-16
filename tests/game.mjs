import {readFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const module=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
assert.deepEqual(WebAssembly.Module.imports(module),[]);
const [home,shop,help,ready,play,pause,dead,rewinding]=[0,1,2,3,4,5,6,7];
function game(seed=123){
  const g=new WebAssembly.Instance(module).exports;
  const save=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
  const step=(ms=16,w=1152,h=648)=>{
    const n=g.frame(ms,w,h);
    assert(n>0&&n<4096);
    return n;
  };
  function advance(ms){while(ms>0){step(Math.min(ms,50));ms-=50}}
  function click(x,y){
    step(0);g.pointer(0,x/480,y/270);g.pointer(2,x/480,y/270);
  }
  g.init(seed);
  return {...g,save,step,advance,click};
}
{
  const g=game();
  assert.equal(g.state(),home);
  g.click(445,26);assert.equal(g.state(),help);
  g.key(6);g.click(203,219);assert.equal(g.state(),9);
  g.key(6);g.click(240,185);assert.equal(g.state(),ready);
  g.key(4);g.advance(300);
  assert.equal(g.state(5),6*20+1,'reverse into neck must be ignored');
  g.advance(1520);assert(g.state(2)>=1);
  assert(g.state(3)===7);
  g.save[1]=5;
  g.key(7);assert.equal(g.state(),play);assert.equal(g.save[1],5);
  g.key(6);const pos=g.state(5);
  g.advance(2000);assert.equal(g.state(),pause);assert.equal(pos,g.state(5));
  g.key(5);g.key(2);g.advance(5500);assert.equal(g.state(),dead);
  const before=g.save[1],score=g.state(1);
  g.click(240,142);assert.equal(g.state(),rewinding);g.advance(800);
  assert.equal(g.state(),ready);assert.equal(g.state(4),0);
  assert.equal(g.save[1],before-5);assert.equal(g.state(1),score);
  g.key(2);g.advance(4100);assert.equal(g.state(),dead);g.key(7);assert.equal(g.state(),dead);
}
{
  const g=game();
  g.click(277,219);assert.equal(g.state(),shop);
  g.key(2);g.key(5);assert.equal(g.save[6],0);
  g.save[1]=290;g.key(5);assert.equal(g.save[6],1);assert.equal(g.save[1],190);
  g.key(5);assert.equal(g.save[1],190);
  g.key(3);g.key(2);g.key(2);g.key(5);assert.equal(g.state(),9);
  assert.equal(g.save[7],0);assert.equal(g.save[1],190);
  const next=game();next.save.set(g.save);next.init(100);
  assert.deepEqual([...next.save],[...g.save]);
  next.save[6]=22;next.init(1);assert.equal(next.save[6],0);
}
{
  const g=game();
  g.save[10]=24;g.click(240,122);g.click(240,185);
  assert.equal(g.state(6),101);
  g.key(2);g.advance(480);assert(g.state(2)>=1);
  assert.equal(g.save[1],0,'Arena meals do not credit the shop wallet');
  g.key(-2);g.key(7);g.advance(100);g.key(-7);
  g.key(20);assert.equal(g.state(),pause);
}
// Upgrade an original 48-byte profile without resetting unlocked items or currency.
{
  const g=game();
  g.save.set([1,76,120,50,3,5,1,2,1,1,31,4]);
  g.init(8);
  assert.deepEqual([...g.save.slice(0,17)],[5,76,120,50,3,5,1,2,1,1,31,4,1,1,1,1,1]);
  g.key(3);assert.equal(g.state(8),2);
  g.init(9);assert.equal(g.state(8),2);
  g.key(1);assert.equal(g.state(8),1);
}
const standings=g=>Array.from({length:101},(_,id)=>[0,1,2,3].map(col=>g.standing(id,col)));
const samples=[];
for(let difficulty=0;difficulty<3;difficulty++){
  const g=game(123);
  g.key(2);g.click(240+54*(difficulty-1),150);
  assert.equal(g.state(8),difficulty);
  g.key(5);assert.equal(g.state(10),3840);
  assert.equal(g.state(6),101);
  for(let i=0;i<101;i++)assert.equal(g.standing(i,1),0);
  g.key(2);g.advance(1300);
  const rows=standings(g);
  samples.push(rows);
  assert.equal(rows[0][1],g.state(1));
  assert.equal(g.save[10],0,'Arena food never changes total harvested food');
  assert(rows.slice(1).some(row=>row[1]>0));
  const ids=new Set();
  let last=Infinity;
  for(let i=0;i<101;i++){
    const id=g.standing(i,4);ids.add(id);
    const [rank,score,kos,size]=rows[id];
    assert.equal(rank,i+1);
    assert(score<=last&&score>=kos*50&&size>=0);
    last=score;
  }
  assert.equal(ids.size,101);
  g.click(426,45);assert.equal(g.state(),10);
  for(let page=0;page<10;page++){
    assert.equal(g.state(9),page);
    g.advance(100);g.click(233,235);
  }
  assert.equal(g.state(9),0);
  assert.deepEqual(rows,standings(g),'reading standings pauses all participants');
  g.key(23);assert.equal(g.state(),play);
  g.key(6);g.key(23);g.key(6);assert.equal(g.state(),pause);
  g.key(18);assert.equal(g.state(),ready);
  assert(standings(g).every(row=>row[1]===0&&row[2]===0));
}
assert.notDeepEqual(samples[0],samples[1]);
assert.notDeepEqual(samples[1],samples[2]);
{
  const g=game(1);g.key(2);g.key(5);g.key(2);
  const waiting=new Map();
  let respawned=0;
  for(let j=0;j<520&&g.state()===play;j++){
    g.step();
    for(let id=1;id<=100;id++){
      if(g.standing(id,3)===0)waiting.set(id,g.standing(id,1));
      else if(waiting.has(id)){
        assert(g.standing(id,1)>=waiting.get(id));respawned++;waiting.delete(id);
      }
    }
  }
  assert(respawned>0,'bots respawn with their score');
  g.advance(32000);assert.equal(g.state(),dead);
  g.key(23);assert.equal(g.state(),10);g.key(5);assert.equal(g.state(),dead);
}
for(let i=1;i<=40;i++){
  const g=game(i);
  g.save[7]=i%7;
  if(i%2)g.key(2);
  g.key(5);g.step(0);
  g.pointer(0,.5,.5);g.pointer(1,.5,.25);g.pointer(2,.5,.25);
  assert.equal(g.state(),play);
  for(let j=0;j<140;j++){
    if(j%13===0){g.key(1+(j+i)%4);g.key(-(1+(j+i)%4));}
    const n=g.step(48,j%2?390:1152,j%2?844:648);
    if(j%25===0)assert(new Float32Array(g.memory.buffer,g.buffer(),n*12).every(Number.isFinite));
    if(g.state()===dead)break;
  }
}
console.log('PASS: 100 bots, 3 AI levels, ranking, respawns, profile migration, rewind, shop, touch and 40 seeded simulations');
