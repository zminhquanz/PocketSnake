import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mod=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
function game(){
  const g=new WebAssembly.Instance(mod).exports;
  g.init(123);
  const p=new Int32Array(g.memory.buffer,g.profile(),45);
  p[42]=1;p[1]=850;
  const keys=(...a)=>a.forEach(g.key);
  function draw(w=1120,h=700){
    const n=g.frame(0,w,h);
    const data=new Float32Array(g.memory.buffer,g.buffer(),n*12);
    assert(n<4096&&data.every(Number.isFinite));
    return Array.from({length:n},(_,i)=>Array.from(data.subarray(i*12,i*12+12)));
  }
  function tap(dx,dy){
    draw();for(const t of [0,2])g.pointer(t,.5+dx*.93/440,.5+dy*.93*1.6/440);
  }
  const bytes=()=>new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize()).slice();
  function load(b){
    new Uint8Array(g.memory.buffer,g.playersData(),b.length).set(b);
    assert.equal(g.loadPlayers(123,b.length),1);
  }
  return {...g,p,keys,draw,tap,bytes,load};
}
const ring=g=>g.draw().find(q=>q[6]===-35).slice(8,11).join();
test('Default follows all seven maps, including the menu and HUD, independent of 2D',()=>{
  const g=game(),colors=new Set();
  g.p[5]=g.p[4]=127;
  for(let i=0;i<7;i++){
    g.p[7]=i;
    assert.equal(g.state(28),0);assert.equal(g.state(29),i);
    colors.add(ring(g));
    for(const mode of [0,1]){
      g.p[9]=mode;
      for(const enter of [[],[33],[11],[9]]){
        g.keys(...enter);
        const original=g.draw();
        assert.equal(original[0][6],-45,'original maps use their display scene');
        assert.equal(Math.floor(original[0][7]/4096),i,'menu, preview, popup and game keep the exact map ID');
        g.p[6]=(g.p[6]+1)%7;
        assert.deepEqual(g.draw(),original,'3D leaked 2D artwork');
        if(g.state()===3)g.keys(6,21);else if(g.state())g.keys(6);
      }
    }
  }
  assert.equal(colors.size,7);
});
test('Shop previews are free and temporary, locked themes follow the matching quest',()=>{
  const g=game();g.keys(11);const start=g.bytes();
  g.keys(2,2);const preview=g.draw();
  assert(!preview.some(q=>q[6]===512&&q[7]===256));
  assert.deepEqual(g.bytes(),start);
  g.keys(5);assert.equal(g.state(),9);assert.equal(g.state(28),0);g.keys(6);
  g.p[20]=24;g.p[21]=2;g.p[22]=493;g.keys(9,2);
  for(let j=0;j<73;j++)g.frame(100,1120,700);
  assert.equal(g.p[5],3);g.keys(21);
  const before=g.p[1];
  g.keys(11,2,2,5,6);assert.equal(g.state(28),2);
  assert.equal(g.p[7],0);assert.equal(g.p[1],before);assert.equal(g.p[4],1);
  assert.equal(g.state(29),1);g.keys(11,4,4,5,6);assert.equal(g.state(28),0);
});
test('Options has no theme selector and preserves the Shop selection',()=>{
  const g=game();g.p[4]=9;g.p[6]=3;g.p[5]=65;
  g.keys(11,4,4,4,4,5,6);assert.equal(g.state(28),7);const c=ring(g);
  g.keys(33,81,82,6);assert.equal(g.state(28),7);
  g.keys(11,30,4,5,6);assert.equal(g.p[7],6);
  g.keys(11,30,2,5,6);assert.equal(g.p[7],0);assert.equal(ring(g),c);
  g.keys(33,39,6);assert.equal(g.p[6],3);assert.equal(g.p[4],9);
  g.keys(33,40,6);assert.equal(ring(g),c);
  g.keys(9,2);g.frame(100,1120,700);
  const pos=g.state(5),board=()=>g.draw().find(q=>q[6]===-30),before=board();
  g.keys(33,81,82,6);
  assert.equal(g.state(28),7);assert.equal(g.state(5),pos);assert.deepEqual(board(),before);
});
test('Choice follows profile, survives reload and deletion, migrates 1.18 and rejects corrupt data',()=>{
  const g=game();g.p[5]=127;g.keys(33,79,79,6,11,4,4,4,4,5,6);
  assert.equal(g.state(28),7);
  const old=g.bytes().slice(0,1288);g.keys(62,63,165,5);
  assert.equal(g.state(28),0);
  g.keys(33,40,6,11,2,5,6);
  assert.equal(g.state(28),1);
  const h=game();h.load(g.bytes());assert.equal(h.state(28),1);
  h.keys(62,1,5);assert.equal(h.state(28),7);
  h.keys(62,65,66);assert.equal(h.state(28),1);
  h.load(old);assert.equal(h.state(28),0);assert.equal(h.state(25),2);
  for(const invalid of [8,255,2]){
    h.p[5]=1;const bytes=h.bytes();bytes[1288]=invalid;
    h.load(bytes);assert.equal(h.state(28),0);
  }
});

test('A pinned palette keeps Pocket skin and 3D board materials independent of the HUD',()=>{
  const g=game();g.p[5]=127;
  g.keys(11,34,2,5,6);assert.equal(g.state(24),0);
  for(const mode of [0,1]){
    g.p[9]=mode;g.keys(9,2);g.frame(80,1120,700);
    const scene=()=>g.draw().filter(q=>[-30,-31,-33,-36,-37,-38].includes(q[6]));
    const before=scene();
    assert(before.some(q=>q[6]===-37));
    const palette=g.state(29);
    g.keys(33,82,82,6);assert.equal(g.state(29),palette);
    assert.deepEqual(scene(),before);
    g.keys(6,21);
  }
});

test('2D Enter after SFX volume skips the 3D selector',()=>{
  const g=game();g.p[42]=0;
  g.keys(33,1,1,1,1,5,2);assert.equal(g.state(25),1);assert.equal(g.state(28),0);
});
test('Equipped obstacle lighting belongs to the board',()=>{
  const g=game();g.p[5]=127;g.keys(11,68,2,5,6,9);
  const obstacles=()=>{
    const q=g.draw(),blocks=[];
    for(let i=0;i<q.length;i++)if(q[i][6]===-32)blocks.push(...q.slice(i-3,i+1));
    assert(blocks.length>0);return blocks;
  };
  const prev=obstacles();g.keys(33,82,82,6);
  assert.deepEqual(obstacles(),prev);
});
test('A repaired profile cannot keep a theme it no longer owns',()=>{
  const g=game();g.p[5]=127;g.keys(11,4,5,6);
  g.p[7]=77;
  const restored=game();restored.load(g.bytes());
  assert.equal(restored.p[5],1);assert.equal(restored.state(28),0);
});
