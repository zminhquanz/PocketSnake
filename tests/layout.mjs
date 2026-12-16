import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

const module=new WebAssembly.Module(readFileSync(new URL('../web/game.wasm',import.meta.url)));
const g=new WebAssembly.Instance(module).exports;
const save=new Int32Array(g.memory.buffer,g.profile(),g.profileSize()/4);
const cases=[
  [2880,1800],[1152,648],[2560,1440],[1366,768],[3840,2160],[3440,1440],
  [1024,768],[820,820],[720,1440],[320,568],[1179,2556,0,177,0,102],
  [2556,1179,177,0,177,63],[844,390,47,0,0,21],[480,320],[720,540,0,40,0,0]
];
function draw(width,height,left=0,top=0,right=0,bottom=0){
  g.insets(left,top,right,bottom);
  const n=g.frame(0,width,height);
  const data=new Float32Array(g.memory.buffer,g.buffer(),12*n);
  const quads=[];
  for(let i=0;i<data.length;i+=12){
    const [x,y,w,h,u,v,sw,sh]=data.subarray(i,i+8);
    const q={x,y,w,h,u,v,sw,sh,opacity:data[i+11]};
    quads.push(q);
    const isText=v===376&&sw===5;
    // Moving food in the arena crosses camera edges, even behind the pause panel.
    const worldFood=save[9]&&[3,4,5,6].includes(g.state())&&(u<=544||u>=768);
    const isMenuSprite=(v===392||v===416)&&sw===16&&u!==752&&!worldFood;
    const isLogo=v===256&&sw===228;
    if(isText||isMenuSprite||isLogo){
      const padding=Math.min(x*width-left,y*height-top,(1-x-w)*width-right,(1-y-h)*height-bottom);
      assert(padding>=1,JSON.stringify({width,height,q,padding}));
    }
    if(isMenuSprite)assert(Math.abs(w*width-h*height)<.01);
    if((sw===-4||sw<=-6)&&u*v===240){
      assert(Math.abs(w*width/u-h*height/v)<.01,'non-square cell');
      assert(x*width>left&&y*height>top&&(x+w)*width<width-right&&(y+h)*height<height-bottom);
    }
  }
  const bg=quads[0];
  assert(bg.x<=.0001&&bg.y<=.0001&&bg.x+bg.w>=.9999&&bg.y+bg.h>=.9999);
  if(!save[42])assert(Math.abs(bg.w*width-2*bg.h*height)<.01);
  else{
    assert.equal(bg.sw,-31,'3D uses the procedural display background');
    assert(Math.abs(bg.w*width/bg.u-bg.h*height/bg.v)<.01,'3D display aspect');
  }
  if(save[42]&&[0,1,2,9,10,11,12,13,14].includes(g.state())){
    // Procedural 3D menu grid fills the actual viewport, with square cells.
    assert(Math.abs(bg.w-1)<.0001&&Math.abs(bg.h-1)<.0001);
    const xs=quads.filter(q=>q.h>=.999&&q.w<.01);
    const ys=quads.filter(q=>q.w>=.999&&q.h<.01);
    assert(xs.length>=2&&ys.length>=2);
    assert(Math.abs((xs[1].x-xs[0].x)*width-(ys[1].y-ys[0].y)*height)<.01);
  }
  return quads;
}
function tap(q){
  assert(q);
  for(const type of [0,2])g.pointer(type,q.x+q.w/2,q.y+q.h/2);
}
const glyphs='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
function glyph(quad,char){
  return quad.v===376&&quad.u===512+glyphs.indexOf(char)*6;
}
function labels(quads){
  return quads.filter(q=>q.v===376&&q.opacity===1).map(q=>glyphs[(q.u-512)/6]).join('');
}
function checkHomeExtras(menu,dims){
  const version=menu.filter(q=>q.v===376&&q.x>.65&&q.y>.85);
  assert.equal(labels(version),'1.20.0');
  const trophy=menu.find(q=>q.u===560&&q.v===392&&q.y<.25&&q.x>.55);
  tap(trophy);assert.equal(g.state(),14);
  assert.match(labels(draw(...dims)),/FIRSTARENAK\.O\./);
  g.key(2);
  const medium=draw(...dims);
  assert.match(labels(medium),/COMPLETE6QUESTS/);
  const hard=medium.find(q=>glyph(q,'H')&&q.opacity===1&&q.x>.5);
  tap(hard);
  const rewindBest=save[2];
  save[2]=9999;
  const hardPage=draw(...dims);
  save[2]=rewindBest;
  const hardLabels=labels(hardPage);
  assert.match(hardLabels,/ARENA10000POINTS.*UNLOCKALLMAPS/);
  const rewindLabel='REWIND10000POINTS';
  assert(hardLabels.includes(rewindLabel+'9999/10000'));
  const hardGlyphs=hardPage.filter(q=>q.v===376&&q.opacity===1);
  const lastLetter=hardLabels.indexOf(rewindLabel)+rewindLabel.length-1;
  const lastGlyph=hardGlyphs[lastLetter];
  assert((hardGlyphs[lastLetter+1].x-lastGlyph.x-lastGlyph.w)*dims[0]>2);
  g.key(4);
  assert.match(labels(draw(...dims)),/COMPLETE6QUESTS/);
  g.key(6);
  const best=save[42]?menu.find(q=>glyph(q,'B')&&q.y>.65):
                       menu.find(q=>q.u===560&&q.v===392&&q.y>.65);
  tap(best);assert.equal(g.state(),14);
  assert.match(labels(draw(...dims)),/FIRSTARENAK\.O\./);
  g.key(5);
  const scroll=menu.find(q=>q.u===896&&q.v===416);
  tap(scroll);assert.equal(g.state(),9);
  assert(draw(...dims).some(q=>q.u===896&&q.v===416&&q.y<.4),'quest title shows the scroll');
  g.key(6);
}
for(const dims of cases)for(const theme of [2,3,4,5,6]){
  save.set([2,838,620,5780,127,127,theme,theme===2?0:theme,0,1,900,12,0]);
  g.init(27);
  save[42]=1;
  const home3d=draw(...dims);
  checkHomeExtras(home3d,dims);
  g.key(12);g.key(83);assert.equal(g.state(),13);draw(...dims);
  g.key(6);assert.equal(g.state(),2);g.key(6);
  g.key(33);draw(...dims);g.key(6);g.key(11);
  for(let i=0;i<8;i++){draw(...dims);g.key(2);}
  g.key(6);
  tap(home3d.find(q=>q.u===920&&q.v===448));assert.equal(g.state(),3);
  g.key(6);g.key(21);g.key(11);g.key(68);g.key(2);draw(...dims);g.key(6);
  save[42]=0;
  const menu=draw(...dims);
  checkHomeExtras(menu,dims);
  g.key(62);draw(...dims);g.key(63);draw(...dims);g.key(6);g.key(6);
  tap(menu.find(q=>q.u===624&&q.v===416));assert.equal(g.state(),11);draw(...dims);
  g.key(32);draw(...dims);g.key(6);g.key(6);
  const help=menu.find(q=>q.u===608&&q.v===392);
  tap(help);assert.equal(g.state(),2);draw(...dims);
  g.key(83);assert.equal(g.state(),13);draw(...dims);
  g.key(5);assert.equal(g.state(),2);
  g.key(6);
  // Immediately tapping a different screen must not use the old help panel's hitboxes.
  tap(menu.find(q=>q.u===896&&q.v===416));
  assert.equal(g.state(),9);draw(...dims);
  g.key(6);g.key(11);draw(...dims);g.key(3);draw(...dims);g.key(3);
  for(let i=0;i<13;i++){draw(...dims);g.key(2);}
  g.key(6);
  g.key(11);g.key(34);
  for(let i=0;i<6;i++){draw(...dims);g.key(2);}
  g.key(6);
  for(const mode of [1,0]){
    if(!mode)g.key(2);
    draw(...dims);
    g.key(5);
    const field=draw(...dims);
    save[42]=1;save[43]=63;save[44]=5;draw(...dims);save[42]=0;save[44]=0;
    if(mode){g.key(23);draw(...dims);g.key(4);draw(...dims);g.key(6);}
    else assert(field.some(q=>(q.sw===-4||q.sw<=-6)&&q.u*q.v===240));
    tap(field.find(q=>q.u===672&&q.v===392));assert.equal(g.state(),5);
    const paused=draw(...dims);
    tap(paused.find(q=>q.u===688&&q.v===392));assert.equal(g.state(),0);
  }
}
console.log('PASS: '+cases.length+' viewports, safe areas, menu, hitboxes, square cells, both modes and standings');
