import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

const module=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const atlas=readFileSync(new URL('../web/atlas.bin',import.meta.url));
assert.equal(atlas.length,1024*1024*4);
const prices=[[0,100,160,240,360,520,750],[0,0,0,0,0,0,0]];
const food=[0,1,2,16,17,18,19];
const g=new WebAssembly.Instance(module).exports;
const save=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
function render(ms=0){
  const n=g.frame(ms,1440,900);
  assert(n>0&&n<4096);
  const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  assert(data.every(Number.isFinite));
  const list=[];
  for(let i=0;i<data.length;i+=12){
    const [x,y,w,h,u,v,sw,sh]=data.subarray(i,i+8);
    if(sw>0)assert(u>=0&&v>=0&&u+sw<=1024&&v+sh<=1024);
    list.push({x,y,w,h,u,v,sw,sh});
  }
  return list;
}
g.init(10);
assert.deepEqual([...save.slice(4,8)],[1,1,0,0]);
for(const tab of [0,1]){
  save[1]=0;
  g.key(11);if(tab)g.key(17);
  g.key(4);g.key(5);assert.equal(save[6+tab],0);
  if(tab){
    assert.equal(g.state(),9);g.key(6);save[5]=127;
    g.key(11);g.key(17);g.key(4);
  }
  g.key(2);
  save[1]=prices[tab].reduce((a,b)=>a+b);
  for(let i=1;i<7;i++){
    const before=[...save];
    g.key(2);render();
    assert.deepEqual([...save],before,'preview changed profile');
    g.key(5);
    assert.equal(save[6+tab],i);
    assert.equal(save[1],before[1]-prices[tab][i]);
    g.key(5);assert.equal(save[1],before[1]-prices[tab][i]);
  }
  assert.equal(save[4+tab],127);
  for(let i=0;i<(tab?1:4);i++)g.key(2);
  g.key(5);assert.equal(save[6+tab],0);
  g.key(6);
}

save[5]=127;g.init(23); // Start a stable bonus batch before comparing previews.
for(const mode of [0,1])for(let theme=0;theme<7;theme++)for(let map=0;map<7;map++){
  save.set([5,87,123,45,127,127,theme,map,0,mode,80,2,1]);
  const before=[...save];g.init(23);
  assert.deepEqual([...save],before);
  g.key(11);g.key(17);
  const preview=render();
  const tile=preview.find(q=>q.sw===-4||q.sw<=-6);
  assert.equal(tile.u,mode?16:20);
  if(!theme){
    const walls=preview.filter(q=>q.sw===-1&&q.x>=tile.x-.0001&&q.y>=tile.y-.0001&&
      q.x+q.w<=tile.x+tile.w+.0001&&q.y+q.h<=tile.y+tile.h+.0001);
    assert.equal(walls.length,0,'map preview must be free of obstacles');
  }
  assert.deepEqual([...save],before);
  g.key(6);g.key(9);
  const field=render();
  assert.equal(g.state(),3);
  assert(field.some(q=>q.sw===(map<3?-4:-3-map)&&q.u===(mode?128:20)));
  assert(field.filter(q=>q.u===512+food[theme]*16&&q.v===392).length>=2);
  if(mode)assert.equal(g.state(6),101);
  g.key(2);
  for(let i=0;i<(mode?25:37);i++)render(50);
  assert.equal(g.state(),4);
  assert(g.state(2)>0);
}

console.log('PASS: 49 theme/map pairs in both modes, open boards, shop, purchases, previews, saves and starts');
