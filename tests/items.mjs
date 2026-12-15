import mod from './power-module.cjs';
import assert from 'node:assert/strict';
const sound=[7,14,27,15,25,16,31,30,6,22,26,9,23];
function game(seed){
  const g=new WebAssembly.Instance(mod).exports;
  const p=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
  g.init(seed);
  function run(ms){
    let q=[];
    while(ms>0){
      const n=g.frame(Math.min(ms,25),1152,648);
      const data=new Float32Array(g.memory.buffer,g.buffer(),n*12);
      assert(n<4096&&data.every(Number.isFinite));
      q=Array.from({length:n},(_,i)=>data.slice(12*i,12*i+12));
      ms-=25;
    }
    return q;
  }
  function sounds(){
    const out=[];
    for(let f;(f=g.sound())!==0;){assert(f<=47&&out.length<16);out.push(f);}
    return out;
  }
  return {...g,p,run,sounds};
}
for(let i=0;i<13;i++){
  const g=game(123);
  g.p[1]=20000;g.key(11);g.key(31);
  for(let j=0;j<i;j++)g.key(2);
  g.run(1);
  const costs=i===4?[10000]:i===9?[500,1000,2000,5000,10000]:[100,180,300,480];
  for(const cost of costs){
    const before=g.p[1];g.key(5);g.run(1);
    assert.equal(g.p[1],before-cost);
  }
  assert.equal(g.p[i<3?14+i:27+i-3],costs.length+1);
  const cash=g.p[1];g.key(5);assert.equal(g.p[1],cash);g.p[1]=0;
  g.init(123);g.key(9);g.key(2);
  g.place(i+1);
  let q=g.run(299);
  const cues=g.sounds();
  assert(cues.includes(sound[i]),'pickup '+(i+1)+' got '+cues);
  assert.equal(g.p[1],g.state(2));
  switch(i){
    case 0:assert(q.some(r=>r[6]===-12));break;
    case 3:assert.equal(g.state(1),5);break;
    case 4:assert.equal(g.state(1),150);break;
    case 5:assert.equal(g.p[37],5);break;
    case 6:g.run(1250);assert(g.sounds().some(f=>f>=35&&f<=46));break;
    case 7:
      // Half-speed extension takes two moves for each additional cell.
      g.run(5200);assert(g.state(3)>11);break;
    case 8:assert.equal(g.state(2),3);break;
    case 9:assert.equal(g.state(1),0);break;
    case 10:
      q=g.run(2610);
      assert(q.filter(r=>r[4]===512&&r[5]===392).length>=9);break;
    case 11:
      assert(q.some(r=>r[6]===-13));g.run(6100);assert.equal(g.state(),3);break;
    case 12:
      q=g.run(610);assert(q.some(r=>r[6]===-14));break;
  }
}
for(const [item,count] of [[1,7],[2,5],[3,7],[4,5],[6,8],[7,5],[8,5],[10,6],[11,34]]){
  const g=game(123);g.p[42]=1;g.key(9);g.key(2);g.place(item);
  assert.equal(g.run(330).filter(r=>r[6]===-29).length,count,'particle count for item '+item);
}
const g=game(123);g.key(9);g.key(2);g.run(6050);
assert.equal(g.state(),6);assert(g.run(15).some(r=>r[6]===-10));
g.run(500);g.p[1]=5;g.key(7);assert(g.run(32).some(r=>r[6]===-11));
console.log('PASS: all 13 upgrades, pickup events, mixed SFX, collision and rewind materials');
