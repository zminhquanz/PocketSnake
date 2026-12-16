import assert from 'node:assert/strict';
import mod from './power-module.cjs';
for(const view of [0,1]){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(55);
  new Int32Array(g.memory.buffer,g.profile(),45)[42]=view;
  g.launch();
  function draw(ms){
    const n=g.frame(ms,1120,700);
    const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
    const tail=data.slice(-12);
    const shade=tail[6]===-1&&tail[2]>.99&&tail[3]>.99&&tail[8]===0?tail[11]:0;
    return {n,shade,data};
  }
  const settle=()=>{for(let i=0;i<5;i++)draw(100);assert.equal(draw(16).shade,0)};
  const splash=draw(16);
  assert(splash.n<10&&splash.data.includes(228),'wordmark at launch');
  settle();settle();
  function change(key,id){
    g.key(key);
    assert.equal(g.state(),id);
    const a=draw(40).shade,b=draw(40).shade;
    assert(a>0&&b>a,'outgoing screen fades');
    const c=draw(80).shade,d=draw(80).shade;
    assert(c>d&&d>0,'destination fades in');
    settle();
  }
  for(const [key,id] of [[33,11],[12,2],[11,1],[22,9],[62,12],[84,14]]){
    change(key,id);
    if(id===2){change(83,13);change(6,2)}
    change(6,0);
  }
  change(9,3);g.key(2);assert.equal(draw(16).shade,0);
  g.crashAfter(5);assert.equal(draw(16).shade,0,'impact stays visible');
  let sawFade=false;
  for(let i=0;i<45;i++)if(draw(50).shade>0)sawFade=true;
  assert(sawFade,'game over fades after impact');
  change(6,0);
  change(2,0);change(9,3);change(23,10);change(6,3);
  change(6,5);change(21,0);
  g.key(9);draw(30);g.key(2);assert.equal(draw(16).shade,0,'steering reveals board immediately');
}
console.log('PASS: launch, menus, game over, Rewind, Arena, pause and steering');
