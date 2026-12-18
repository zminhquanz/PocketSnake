import assert from 'node:assert/strict';
import mod from './power-module.cjs';
function start(seed=124,lv=1){
 const g=new WebAssembly.Instance(mod).exports;
 g.init(seed);
 const p=new Int32Array(g.memory.buffer,g.profile(),45);
 p[30]=p[29]=lv;
 g.key(9);g.key(2);
 return {...g,p};
}
function tickReady(g,ms){
 for(;ms>0;ms-=100)g.frame(Math.min(ms,100),1120,700);
 assert.equal(g.state(),3);
}
function revive(g,moves){
 g.p[1]=5;g.crashAfter(moves);
 for(let i=0;i<13;i++)g.frame(100,1120,700);
 g.key(7);assert.equal(g.state(),7);assert.equal(g.p[1],0);
}
const checks=[];
function check(name,f){
 try{f();console.log('PASS '+name)}catch(e){checks.push(name+' '+e.stack)}
}
check('Mystery needs target 40 and appears at most once',()=>{
 const g=start();
 for(let i=1;i<=200;i++)assert.notEqual(g.special(39,i),6);
 let offered=0;
 for(let i=1;i<=200;i++)offered+=g.special(40,i)===6;
 assert.equal(offered,1);
});
check('Mystery pays next Rewind only, without magnet or timed double',()=>{
 const seen=new Set();
 for(let seed=1;seed<240;seed++){
  const g=start(seed);g.place(6);g.stepCell(2);
  assert.equal(g.p[37],1);
  g.p[9]=1;g.init(seed);g.key(9);assert.equal(g.p[37],1);
  g.p[9]=0;g.init(seed);g.key(9);
  assert.equal(g.p[37],1);tickReady(g,2600);
  assert.equal(g.p[37],0);assert.equal(g.probe(4)+g.probe(5),0);
  const cash=g.p[1],score=g.state(1);
  if(score){assert([150,200,250,300,350,400,500].includes(score));seen.add('score')}
  else if(cash>0){assert([50,100,150,200,250].includes(cash));seen.add('fruit')}
  else if(g.state(4)===1)seen.add('rewind');
  else{
   g.place(0);g.stepCell(2);
   if(g.state(1)>1)seen.add('score bonus');
   else {assert(g.p[1]>1);seen.add('fruit bonus')}
  }
  const wallet=g.p[1];
  g.init(seed);g.key(9);tickReady(g,2600);
  assert.equal(g.p[1],wallet);assert.equal(g.state(1),0);assert.equal(g.state(4),0);
 }
 assert.equal(seen.size,5);
});
function trail(g){g.place(7);g.stepCell(2)}
function fittedRoute(g){
 // Three routes have 44 cells, with different base rewards.
 const index=['7/5','20/10','27/6','44/11','44/10','44/12','60/8','49/18']
  .indexOf(g.probe(1)+'/'+g.probe(12));
 assert(index>=0,'unexpected route '+g.probe(1)+'/'+g.probe(12));
 return index;
}
check('Trail windows follow wins and losses, preserving the previous index every tenth creation',()=>{
 for(const [created,last,won,expected] of [
  [4,3,1,[4,5,6]],[7,7,1,[5,6,7]],[8,7,0,[4,5,6]],[10,2,0,[1,2,3]],
  [19,2,0,[4,5,6,7]]
 ]){
  const seen=new Set();
  for(let i=1;i<=48;i++){
   const g=start(i);g.layout(0,4);g.history(created,last,won);trail(g);
   const index=fittedRoute(g);seen.add(index);
   assert.equal(g.probe(8),created+1);
   assert.equal(g.probe(9),created===19?last:index);
  }
  assert.deepEqual([...seen].sort(),expected);
 }
});
check('Intro follows completions even on creation ten, and walls record the fitted route',()=>{
 for(let done=0;done<4;done++){
  const g=start();g.layout(0,done);g.history(9,7,0);trail(g);
  assert.equal(fittedRoute(g),done);assert.equal(g.probe(9),done);
 }
 let fallback=false;
 for(let id=1;id<=6;id++)for(let seed=1;seed<=12;seed++){
  const g=start(seed);g.layout(id,4);g.history(6,7,1);trail(g);
  const index=fittedRoute(g);fallback ||= index<5;
  assert.equal(g.probe(9),index);
 }
 assert(fallback);
});
check('Abandoning an unfinished Trail does not keep the previous win',()=>{
 const g=start();g.layout(0,4);trail(g);
 g.crashAfter(20);g.key(18);
 assert.equal(g.probe(1),0);
 assert.equal(g.probe(10),0,'no success until completion');
 const bytes=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
 const h=start();
 new Uint8Array(h.memory.buffer,h.playersData(),bytes.length).set(bytes);
 assert.equal(h.loadPlayers(23,bytes.length),1);
 for(const i of [8,9,10])assert.equal(h.probe(i),g.probe(i));
});
check('Trail arrow repeats each second until the exact entry deadline',()=>{
 const g=start();trail(g);
 function arrows(){let n=0;for(let id;(id=g.sound());)n+=id===32;return n}
 assert.equal(arrows(),1);
 for(let i=1;i<20;i++){
  g.waitItems(999);assert.equal(arrows(),0);
  g.waitItems(1);assert.equal(arrows(),1);
 }
 assert.equal(g.probe(13),3000);
 g.waitItems(999);assert.equal(g.probe(1),7);
 g.waitItems(1);assert.equal(arrows(),0);assert.equal(g.probe(1),0);
 assert.equal(g.probe(10),0);assert.equal(g.probe(11),4);
});
check('Trail accepts perpendicular entry, skips a forced U-turn and charges one deviation',()=>{
 const g=start();trail(g);
 g.approach(1,4);assert.equal(g.probe(2),0);assert.equal(g.probe(3),20000);
 g.approach(-20,3);assert.equal(g.probe(2),1);
 g.waitItems(25000);assert.equal(g.probe(2),1);
 g.stepCell(3);g.stepCell(3);assert.equal(g.probe(11),4);assert.equal(g.probe(10),0);
});
check('Trail retains progress for a two-second fade and clears it on restart',()=>{
 const fade=g=>[14,15,16].map(i=>g.probe(i));
 for(const end of ['win','leave','timeout']){
  const g=start();g.history(2,0,0);trail(g);
  const cells=()=>Array.from({length:7},(_,i)=>g.cell(i));
  const path=cells();
  if(end==='timeout')g.waitItems(20000);
  else{
   for(let i=0;i<5;i++)g.stepCell(2);
   if(end==='win')for(let i=0;i<5;i++)g.stepCell(2);
   else g.stepCell(3);
  }
  const step=end==='win'?7:end==='leave'?2:0;
  assert.equal(g.probe(10),Number(end==='win'));
  assert.deepEqual(fade(g),[2000,7,step]);
  g.waitItems(1999);assert.deepEqual(fade(g),[1,7,step]);assert.deepEqual(cells(),path);
  if(end==='timeout')trail(g);
  else if(end==='leave'){g.init(123);g.key(9)}
  else g.waitItems(1);
  assert.deepEqual(fade(g),[0,0,0]);
 }
});
check('Trail clears board, slows only after entry, pays food once after 20 seconds',()=>{
 for(const lv of [1,5]){
  const g=start(124,lv);g.place(7);g.stepCell(2);
  assert.equal(g.probe(0),0);assert.equal(g.probe(6),300);
  assert.equal(g.probe(1),7);
  const coin=g.p[1];
  for(let i=0;i<4;i++)g.stepCell(2);
  assert.equal(g.probe(2),1);assert(g.probe(6)>300);
  g.waitItems(21000);assert.equal(g.probe(2),1);assert.equal(g.probe(0),0);
  for(let i=1;i<7;i++)g.stepCell(2);
  assert.equal(g.p[1],coin+5);assert.equal(g.probe(1),0);
  assert.equal(g.probe(0),3);assert.equal(g.probe(6),300);
  g.stepCell(2);assert.equal(g.p[1],coin+5);
 }
});
check('Timeout, deviation and rewind restore a playable board',()=>{
 for(const how of ['timeout','leave','rewind']){
  const g=start();g.place(7);g.stepCell(2);
  if(how==='timeout')g.waitItems(20001);
  else if(how==='leave'){for(let i=0;i<4;i++)g.stepCell(2);g.stepCell(1)}
  else{for(let i=0;i<3;i++)g.stepCell(2);revive(g,4);for(let i=0;i<6;i++)g.frame(80,1120,700)}
  assert.equal(g.probe(1),0,how);assert.equal(g.probe(0),3,how);
  assert.equal(g.p[1],0);
 }
});
check('Level 5 box preserves award and eight 3D fragments',()=>{
 const g=start(685,5);g.p[42]=1;g.place(6);
 for(let i=0;i<3;i++)g.frame(100,1120,700);
 const n=g.frame(30,1120,700);
 const q=new Float32Array(g.memory.buffer,g.buffer(),12*n);
 assert.equal(q.filter((x,i)=>i%12===6&&x===-29).length,8);
 assert.equal(g.p[37],5);
 const sounds=()=>{const a=[];for(let f;(f=g.sound());)a.push(f);return a};
 assert(sounds().includes(16));g.init(5);g.key(9);
 tickReady(g,2599);
 assert.equal(g.p[37],5);assert(!sounds().includes(17));
 tickReady(g,1);
 assert.equal(g.p[37],0);assert.equal(sounds().filter(f=>f===17).length,1);
 tickReady(g,4500); // Finish the 7100 ms animation without paying again.
 assert(!sounds().includes(17));
});
check('Routes fit all layouts and admit the five-cell snake',()=>{
 const routes=new Set();
 for(let layout=0;layout<7;layout++)for(let count=0;count<24;count++){
  const g=start(300+count);g.layout(layout,count);g.place(7);g.stepCell(2);
  const n=g.probe(1);
  assert(n>1&&n<=80);
  const path=Array.from({length:n},(_,i)=>g.cell(i));
  assert(path.every(p=>p>=0&&p<240&&!g.isWall(p)));
  routes.add(path.join());
  g.moveToEntry();
  for(let i=1;i<n;i++){
   const dir=[0,-20,1,20,-1].indexOf(path[i]-path[i-1]);
   assert(dir>0);
   g.stepCell(dir);
   assert.equal(g.state(),4,'collision on '+path.join());
  }
  assert.equal(g.probe(1),0);
  assert(g.p[1]>1);
 }
 assert(routes.size>=8);
});
check('1.13 migration keeps 3D appearance, wallet and pending box',()=>{
 const g=start();
 g.p[42]=1;g.p[1]=312;g.p[37]=3;
 const old=new Uint8Array(g.memory.buffer,g.playersData(),1260).slice();
 new Int32Array(old.buffer)[1212/4+1]=0;
 const next=start();
 new Uint8Array(next.memory.buffer,next.playersData(),old.length).set(old);
 assert.equal(next.loadPlayers(123,old.length),1);
 assert.equal(next.state(24),0);assert.equal(next.p[1],312);assert.equal(next.p[37],3);
 next.key(9);tickReady(next,2599);
 assert.equal(next.p[37],3);assert.equal(next.p[1],312);
 tickReady(next,1);assert.equal(next.p[37],0);
});
check('Successful Trail advances only this player and survives reload',()=>{
 const g=start();
 g.place(7);g.stepCell(2);
 for(let i=0;i<10;i++)g.stepCell(2);
 const data=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
 const next=start();
 new Uint8Array(next.memory.buffer,next.playersData(),data.length).set(data);
 assert.equal(next.loadPlayers(53,data.length),1);
 next.key(9);next.place(7);next.stepCell(2);
 assert.equal(next.probe(1),20);
});
check('A mature tail advances full speed to contact then gains a cell over two moves',()=>{
 const g=start();g.isolateMeal();
 const tick=ms=>{while(ms>0){g.frame(Math.min(ms,20),1080,720);ms-=20;}return g.tail()};
 const near=(v,x)=>assert(Math.abs(v-x)<.02,v+' vs '+x);
 near(tick(150),1.5);assert.equal(g.state(2),0);
 near(tick(149),2);assert.equal(g.state(2),1);
 near(tick(150),2.25);near(tick(148),2.5);
 near(tick(150),2.75);near(tick(148),3);
 // Resolve the last millisecond of this step before simulating a collision.
 near(tick(1),3);
 assert.equal(g.state(3),7);
 revive(g,9);tick(180);near(g.tail(),3);
 assert.equal(g.state(2),1);
});
check('6 gates, 18 objectives, 19 bonus targets and saved random groups',()=>{
 const g=start();
 for(let n=1;n<=6;n++){
  assert.deepEqual([...g.p.slice(17,20)],[10*n+1,10*n+2,10*n+3]);
  g.finishGoal(1);g.finishGoal(1);g.finishGoal(2);
  assert.equal(g.p[5],(1<<n)-1);assert.equal(g.p[25],3*n-1);
  g.finishGoal(0);assert.equal(g.p[25],3*n);assert.equal(g.p[5],(1<<(n+1))-1);
 }
 const seen=new Set();let previous=[];
 for(let batch=0;batch<60;batch++){
  const ids=[...g.p.slice(17,20)];
  assert.equal(new Set(ids).size,3);
  for(const id of ids){
   assert(!previous.includes(id)&&id>=901&&id<=919);seen.add(id);
  }
  const wallet=g.p[1];g.finishGoal(0);const copy=g.p.slice();g.init(987);
  assert.deepEqual(g.p,copy);g.finishGoal(0);g.finishGoal(1);g.finishGoal(2);
  assert(g.p[1]>=wallet+30&&g.p[1]<=wallet+60);
  assert.equal(g.p[25],21+3*batch);
  previous=ids;
 }
 assert.equal(seen.size,19);
});
function stage(n){
 const g=start();g.p[5]=(1<<n)-1;g.init(160);g.key(9);g.key(2);return g;
}
check('Crash range, Mystery, Trail, clean distance and empty magnet',()=>{
 for(const [n,lo,hi] of [[3,400,600],[5,1200,1400]]){
  for(const moves of [lo-1,lo+5,hi+1]){
   const g=stage(n);g.crashAfter(moves);assert.equal(g.p[21],Number(moves===lo+5));
  }
 }
 const box=stage(3);box.place(6);box.stepCell(2);assert.equal(box.p[20],1);
 const g=stage(4);g.cleanSteps(299);g.place(1);g.stepCell(2);
 g.cleanSteps(1);assert.equal(g.p[21],299);g.waitItems(20000);assert.equal(g.p[22],1);
 g.cleanSteps(299);assert.equal(g.p[21],300);
 const t=stage(4);t.place(7);t.stepCell(2);assert.equal(t.p[20],0);
 for(let i=0;i<10;i++)t.stepCell(2);
 assert.equal(t.p[20],1);
});
check('Single-run counters never sum separate attempts and score doubles count',()=>{
 const g=stage(5);
 for(let run=0;run<2;run++){
  g.init(45);g.key(9);g.key(2);
  for(let i=0;i<3;i++){g.place(4);g.stepCell(2);}
  assert.equal(g.p[22],3);
 }
 const d=stage(6);d.place(2);d.stepCell(2);assert.equal(d.p[22],1);
});
check('Multiplier adds one for the run without awarding ordinary fruit or growth',()=>{
 const g=start();g.place(2);g.stepCell(2);
 assert.equal(g.probe(7),10,'a power-up is not a growth event');
 assert.equal(g.state(1),0);assert.equal(g.state(2),0);
 assert.equal(g.state(26),2);
 g.waitItems(60000);assert.equal(g.state(26),2);
 g.place(2);g.stepCell(2);assert.equal(g.state(26),3);
 g.place(0);g.stepCell(2);assert.equal(g.state(1),3);assert.equal(g.probe(7),11);
 g.place(4);g.stepCell(2);assert.equal(g.state(1),18);assert.equal(g.probe(7),11);
 revive(g,20);for(let i=0;i<5;i++)g.frame(100,1120,700);
 assert.equal(g.state(26),3);assert.equal(g.probe(7),11);
 g.init(42);g.key(9);assert.equal(g.state(26),1);
});
check('Power wave starts at 20s, two different drops expire separately and repeat at 15s',()=>{
 const g=start();const base=g.probe(0);
 g.waitItems(19999);assert.equal(g.probe(0),base);
 g.waitItems(1);assert.equal(g.probe(0),base+2);
 g.waitItems(7000);assert.equal(g.probe(0),base+1);
 g.waitItems(500);assert.equal(g.probe(0),base);
 g.waitItems(7500);assert.equal(g.probe(0),base+2);
});
check('Repeated meals and Trail shrink advance the tail between head steps',()=>{
 const g=start();g.isolateMeal();
 function tick(ms){while(ms>0){g.frame(Math.min(ms,10),1120,700);ms-=10;}}
 for(let i=0;i<3;i++){
  g.place(0);const x=g.tail();tick(150);assert(g.tail()>x);tick(149);
 }
 g.place(7);tick(300);const x=g.tail();
 tick(120);assert(g.tail()-x>.65,'Trail must slide the tail instead of cutting off cells');
});
check('No 1X indicator at the default rate',()=>{
 const g=start(),n=g.frame(0,1120,700);
 const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
 for(let i=0;i<n;i++)assert(!(data[i*12+4]===832&&data[i*12+5]===256&&data[i*12+1]<.15));
});
check('HUD shows actual rate above the board in both views, no countdown',()=>{
 for(const dim of [0,1])for(let lv=1;lv<=5;lv++){
  const g=start();g.p[42]=dim;g.p[15]=lv;g.p[25]=3;
  g.place(2);g.stepCell(2);
  assert.equal(g.state(26),lv+4);g.waitItems(16000);
  const n=g.frame(0,1120,700);
  const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  const quads=Array.from({length:n},(_,i)=>data.slice(12*i,12*i+12));
  const hud=quads.filter(r=>r[5]===376&&r[1]<.15&&r[11]===1&&r[0]<.27)
    .map(r=>'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'[(r[4]-512)/6]).join('');
  assert.equal(hud,'0'+(lv+4),'badge beside fruit count');
  assert(quads.some(r=>r[4]===832&&r[5]===256&&r[0]<.27&&r[1]<.15),'pixel multiplier icon');
  const score=quads.filter(r=>r[5]===376&&r[1]<.15&&r[11]===1&&r[0]>.36&&r[0]<.64);
  assert.equal(score.length,1);
  assert(Math.abs(score[0][0]+score[0][2]/2-.5)<.001);
  assert(!quads.some(r=>r[5]===392&&r[4]===512+13*16&&r[1]>.8));
  g.p[28]=2;g.place(5);g.stepCell(2);assert.equal(g.state(1),150*(lv+1));
  g.init(55);g.key(9);assert.equal(g.state(26),lv+3);
 }
});
check('Magnet and Slow Time keep the five level timer displays',()=>{
 for(const [item,times] of [[1,[13,15,18,20,25]],[3,[2,2,3,3,3]]])for(let lv=1;lv<=5;lv++){
  const g=start();g.p[13+item]=lv;g.place(item);g.stepCell(2);
  const n=g.frame(0,1120,700),data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  const rows=Array.from({length:n},(_,i)=>data.slice(12*i,12*i+12));
  const digits=rows.filter(r=>r[5]===376&&r[0]<.15&&r[1]>.8&&r[11]===1)
    .map(r=>(r[4]-512)/6-26).join('');
  assert.equal(Number(digits),times[lv-1]);
 }
});
check('Full board enters Paradise, preserving points, multiplier and the wallet',()=>{
 const g=start();g.place(2);g.stepCell(2);
 g.fillBoard();
 for(let i=0;i<10;i++)g.frame(100,1120,700);
 assert.equal(g.state(),4);
 assert.equal(g.state(1),2);assert.equal(g.state(26),2);
 assert.equal(g.p[1],1);assert.equal(g.state(16),200);
 assert.equal(g.state(3),1);assert.equal(g.itemCount(0),0);
 for(let i=0;i<148;i++)g.waitItems(100);
 assert.equal(g.itemCount(10),1);
 assert.equal(g.itemCount(0),50);assert.equal(g.itemCount(2),10);
});
// Read the sprite and glow commands at the actual board position.
function dropLayers(g,slot){
 const n=g.frame(0,1120,700),data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
 const rows=Array.from({length:n},(_,i)=>data.slice(12*i,12*i+12));
 const board=rows.find(r=>r[6]===(g.p[42]?-30:-4)&&r[4]===20);
 const at=g.itemCell(slot);assert(at>=0);
 const x=board[0]+(at%20+.5)*board[2]/20,y=board[1]+(Math.floor(at/20)+.5)*board[3]/12;
 return rows.filter(r=>Math.abs(r[0]+r[2]/2-x)<1e-5&&Math.abs(r[1]+r[3]/2-y)<1e-5&&
   (r[6]===-2||r[6]===16||r[6]===32)).map(r=>r[11]);
}
for(const view of [0,1])check('Final three seconds blink on the board in '+(view?'3D':'2D'),()=>{
 const g=start();g.p[42]=view;g.p[28]=2;g.init(124);g.key(9);g.key(2);
 g.waitItems(20000);
 const bright=dropLayers(g,3),second=dropLayers(g,4),opening=dropLayers(g,5);
 assert(bright.length>=2&&second.length>=2);
 function verify(i,base,factor){
  const values=dropLayers(g,i);
  assert.equal(values.length,base.length);
  values.forEach((v,j)=>assert(Math.abs(v-base[j]*factor)<.0001,'slot '+i+' alpha '+v+' expected '+base[j]*factor));
 }
 g.waitItems(3999);verify(3,bright,1);
 g.waitItems(1);verify(3,bright,.3);verify(4,second,1);
 g.waitItems(1);verify(3,bright,.9993);
 g.waitItems(499);verify(3,bright,.65);verify(4,second,.3);
 g.key(6);g.frame(100,1120,700);g.key(5);g.key(2);verify(3,bright,.65);
 g.waitItems(500);verify(3,bright,.3);verify(4,second,.65);
 g.waitItems(1000);verify(3,bright,.3);
 g.waitItems(999);verify(3,bright,.3007);
 g.waitItems(1);assert.equal(g.itemCell(3),-1);verify(4,second,.65);
 g.waitItems(500);assert.equal(g.itemCell(4),-1);verify(5,opening,1);
});
check('Paradise timed Slow blinks while other Paradise drops stay solid',()=>{
 const g=start();g.p[42]=1;g.fillBoard();
 for(let i=0;i<10;i++)g.frame(100,1120,700);
 g.waitItems(350);
 const timed=dropLayers(g,30),permanent=dropLayers(g,23);
 assert(timed.length>0&&permanent.length>0);
 g.waitItems(4500);
 const faded=dropLayers(g,30);
 assert(faded.at(-1)>.55&&faded.at(-1)<.76);
 assert.equal(dropLayers(g,23).at(-1),permanent.at(-1));
});
check('Growth accelerates independently of play time, never re-awards length after rewind',()=>{
 const g=start();
 for(let i=0;i<19;i++){
  g.clearLane();g.place(0);g.stepCell(2);
  const extra=Math.max(0,Math.floor((i+1-15)/2));
  assert.equal(g.probe(6),Math.floor(300*.99**extra),'at step '+(i+1));
 }
 const before=g.probe(6);
 assert(before<300);
 revive(g,20);for(let i=0;i<12;i++)g.frame(100,1120,700);
 const rewound=g.probe(6);
 assert(rewound>before);
 g.key(1);
 for(let i=0;i<5;i++){g.clearLane();g.stepCell(1);}
 assert.equal(g.probe(6),rewound,'regrowing old segments cannot accelerate twice');
 g.init(123);g.key(9);assert.equal(g.probe(6),300);
});
check('Long runs respect the 90ms floor and the starting length is free',()=>{
 const g=start();
 g.special(180,42);g.clearLane();
 // Walk a non-intersecting 240-cell cycle from the default spawn.
 let dir=1;
 for(let step=1;step<=340;step++){
  const cell=g.state(5),x=cell%20,y=Math.floor(cell/20);
  if(x===0)dir=y?1:2;
  else if(y%2===0)dir=x===19?3:2;
  else dir=x===1&&y<11?3:4;
  g.stepCell(dir);
  assert.equal(g.state(),4);
  const length=Math.floor(Math.min(step,5)+Math.max(0,step-5)*.5);
  const expected=Math.max(90,Math.floor(300*.99**Math.max(0,length-10)));
  assert.equal(g.probe(6),expected,'at step '+step);
 }
 assert.equal(g.probe(6),90);
});
assert.deepEqual(checks,[]);
