// Deterministic RGBA sprite sheet. All coordinates are in logical pixels.
import {readFileSync,writeFileSync} from 'node:fs';
import {crc32,deflateSync,inflateSync} from 'node:zlib';
import {drawSkins} from './skins.mjs';
import {scenes} from './scenes.mjs';
const pixels = new Uint8Array(1024*1024*4);
let ox=0,oy=0,seed=727;
function rand(n){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return Math.floor(n*seed/4294967296)}
function mix(a,b,f){let c=0;for(let i=0;i<24;i+=8)c|=Math.round(((a>>i)&255)*(1-f)+((b>>i)&255)*f)<<i;return c}
function dot(x,y,c){
  if(x<0||y<0||x>=512||y>=256)return;
  const i=((ox+Math.floor(x))+(oy+Math.floor(y))*1024)*4;
  pixels[i]=c>>16;pixels[i+1]=c>>8;pixels[i+2]=c;pixels[i+3]=255;
}
function box(x,y,w,h,c){for(let k=0;k<h;k++)for(let j=0;j<w;j++)dot(x+j,y+k,c)}
function disk(x,y,r,c){
  for(let k=-r;k<=r;k++){let a=Math.round(Math.sqrt(r*r-k*k));box(x-a,y+k,a*2+1,1,c)}
}
function tree(x,y,h,c,lit){
  box(x-1,y-h,2,h,c);
  for(let k=1;k<h*.85;k++){
    let b=Math.floor(k*.24*(.66+(k%Math.ceil(h/6))/h*2)+rand(h/32+1));
    box(x-b,y-h+k,2*b+1,1,c);
    if(!rand(3)) box(x+(x<256?b:-b),y-h+k,1+rand(2),1,lit);
  }
}
function landscape(p,theme){
 const [night,blue,dusk,light,cloud,rim,far,mid,pine,land,leaf,shine]=p;
 const mx=theme===1?391:112,my=83;
 for(let y=0;y<256;y++){
   let t=Math.min(1,y/166);
   let c=t<.45?mix(night,blue,t/.45):t<.8?mix(blue,dusk,(t-.45)/.35):mix(dusk,light,(t-.8)/.2);
   for(let x=0;x<512;x++){
     let d=Math.hypot(x-mx,y-my);
     dot(x,y,mix(c,light,Math.pow(Math.max(0,1-d/81),2)*.54));
   }
 }
 for(let i=0;i<430;i++){
   let x=rand(512),y=rand(125),c=mix(blue,0xfffce2,rand(8)/10+.1);
   dot(x,y,c);
   if(i%32===0){box(x-1,y,3,1,c);box(x,y-2,1,5,c);dot(x,y,0xffffff)}
 }
 disk(mx,my,20,light);disk(mx,my,18,0xfff6c9);
 for(let i=0;i<18;i++){let x=rand(28)-14,y=rand(28)-14;if(x*x+y*y<240)disk(mx+x,my+y,rand(3),0xffe3ac)}
 // Billowing clouds with a thin sunlit edge and horizontal wisps.
 for(let i=0;i<22;i++){
   let x=rand(560)-24,y=90+rand(67),r=5+rand(16);
   if(Math.abs(x-mx)<44&&y<112)continue;
   for(let a=0;a<7;a++){
     let xx=x+rand(68)-34,rr=4+rand(r),yy=y+rand(6);
     disk(xx,yy,rr,rim);disk(xx,yy+2,rr,cloud);
   }
   for(let j=0;j<8;j++)box(x+rand(80)-52,y+rand(13),rand(63),1+rand(3),rim);
 }
 for(let j=0;j<38;j++)box(rand(512),95+rand(60),4+rand(47),1,rim);
 for(let layer=0;layer<3;layer++){
   let jitter=0;
   for(let x=0;x<512;x++){
     jitter=jitter*.9+rand(4)-1.5;
     let y=Math.round(165+layer*10-47*Math.pow(Math.abs(x-256)/240,1.8)
          +10*Math.sin(x*.036+layer*10)+6*Math.cos(x*.071+layer*3)+jitter);
     box(x,y,1,204-y,[far,mid,pine][layer]);
     if(layer===2&&!rand(3))tree(x,y+3,5+rand(18),pine,mid);
   }
 }
 for(let y=192;y<256;y++){
   box(0,y,512,1,mix(mid,night,(y-192)/64));
   for(let i=0;i<25;i++)box(rand(512),y,1+rand(16),1,mix(pine,cloud,rand(6)/10));
   for(let i=0;i<3;i++)box(mx-24+rand(48),y,rand(12),1,mix(rim,mid,rand(6)/10));
 }
 for(let side=0;side<=1;side++){
   for(let i=0;i<36;i++){
     let x=rand(176);tree(side?511-x:x,203+rand(10),Math.floor((188-x)*(.15+rand(7)*.08)),pine,mid)
   }
   for(let x=0;x<228;x++){
     let h=49-Math.floor(x*.19)+Math.round(4*Math.sin(x*.07));
     box(side?511-x:x,256-h,1,h,land)
   }
   for(let i=0;i<10;i++){
     let x=rand(110);tree(side?511-x:x,224+rand(8),Math.floor((138-x)*(.48+rand(9)*.12)),land,pine)
   }
 }
 for(let x=0;x<512;x++){
   let y=240-Math.floor(29*Math.pow(Math.abs(x-256)/245,2))+Math.round(5*Math.sin(x/23));
   box(x,y,1,256-y,land);
   for(let i=0;i<3;i++){
     let h=rand(10)+3,dx=rand(3)-1,c=[leaf,pine,land][i];
     for(let j=0;j<h;j++)dot(x+Math.round(j*dx*.55),y+3-j,c)
   }
   if(rand(13)===0){box(x,y-9,1,12,leaf);disk(x,y-10,2,shine);dot(x,y-11,0xfff4aa)}
   if(!rand(6))box(x,y+rand(15),1+rand(4),1,leaf)
 }
}
landscape([0x100e35,0x30267b,0xbe66b6,0xffce99,0x864bb0,0xeb8ab9,0x673f99,0x392f7a,0x1b2158,0x0c102e,0x254275,0xff9385],0);
ox=512;
landscape([0x05182c,0x00556e,0x22aeae,0xffebac,0x399599,0xffd196,0x197884,0x105569,0x093552,0x05182b,0x196769,0x60feda],1);
ox=0;oy=256;
landscape([0x250e3e,0x7f3168,0xff785d,0xffdb6c,0xce4962,0xffbc6b,0xae4266,0x6e295b,0x441d4d,0x210e36,0x852963,0xffb533],2);
ox=512;oy=256;
const alphabet='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ';
const glyphs=[
'0e11111f111111','1e11111e11111e','0f10101010100f','1e11111111111e','1f10101e10101f','1f10101e101010',
'0f10101711110f','1111111f111111','1f04040404041f','0702020212120c','11121418141211','1010101010101f',
'111b1515111111','11191915131311','0e11111111110e','1e11111e101010','0e11111115120d','1e11111e141211',
'0f10100e01011e','1f040404040404','1111111111110e','111111110a0a04','1111111515150a','11110a040a1111',
'11110a04040404','1f01020408101f','0e11131519110e','040c040404040e','0e11010204081f','1e01010601011e',
'02060a121f0202','1f10101e01011e','0e10101e11110e','1f010204080808','0e11110e11110e','0e11110f01010e',
'00040400040400','00000000000606','0000001f000000','01010204081010','04040404040004','0e110102040004',
'0004041f040400','02040810080402','08040201020408','00000000000000'];
function glyph(ch,fn){
 let g=glyphs[alphabet.indexOf(ch)];
 for(let y=0;y<7;y++)for(let x=0;x<5;x++)if(parseInt(g.slice(y*2,y*2+2),16)&(16>>x))fn(x,y);
}
for(let j=0;j<alphabet.length;j++)glyph(alphabet[j],(x,y)=>dot(j*6+x,120+y,0xffffff));
// Heavy custom lettering, stepped outlines, shaded lower edges and bevels.
function logo(word,y,s,colors){
 let w=(word.length*6-1)*s, left=Math.floor((228-w)/2);
 let cells=[];
 [...word].forEach((ch,i)=>glyph(ch,(x,v)=>cells.push([left+(i*6+x)*s,y+v*s])));
 for(let [r,dy,c] of [[3,4,0x130e32],[3,0,0x130e32],[1,3,colors[3]],[1,0,colors[2]]])
   for(let [x,t] of cells)box(x-r,t+dy-r,s+r*2,s+r*2,c);
 for(let [x,t] of cells)box(x,t,s+1,s,colors[t-y>=s*4?1:0]);
 for(let [x,t] of cells)if(!cells.some(([a,b])=>a===x&&b===t-s))box(x,t,s+1,1,0xffffcf);
}
logo("POCKET",6,5,[0xfffbde,0xffe8aa,0xffc17b,0xb35c64]);
logo("SNAKE",49,7,[0xcaff57,0x8bef45,0x49c752,0x187565]);
const ink=0x120e2b;
function sprite(x,y,rows,palette={}){
 const pal={k:ink,w:0xfff8d8,y:0xffcf52,g:0x9bfa47,s:0x2db45d,d:0x166350,r:0xff565c,b:0xc02c55,p:0xff9cad,v:0xa576ff,t:0x4beadd,...palette};
 rows.split('/').forEach((row,j)=>[...row].forEach((c,i)=>{if(c in pal)dot(x+i,y+j,pal[c])}));
}
const icons=[
'......kk..kkk/......kk.kggk/.......kkgssk/....kkkkskkk/..kkrrrkkrrkk/.krpwwrrrrrrrk/.krwwrrrrrrrrk/krpwrrrrrrrrrbk/krrrrrrrrrrrrbk/krrrrrrrrrrrbbk/krrrrrrrrrrrbbk/.krrrrrrrrrbbk/.kbrrrrrrrbbbk/..kbbrrbbbbyk/...kkbbkkbbk/.....kk..kk',
'....kk/....kk....kkk/..kkrrk..krrrk/.krwwprkkrrrbk/.krwwprrrrbbbk/..krrrpprrbbk/.krrrpprrrrbbk/krpppppppppbbbk/krrrrrrrrrrbbbk/krkkrrkkrrkkbbk/krkwrrkwrrkwbbk/.krrrrrrrrrbbk/..kbbbbbbbbbk/...kkkkkkkkk',
'..kkk.....kkk/.kpppk...kpppk/kpwwppkkkppwppk/kpppwwwwwwwpppk/.kkwwwwwwwwwkk/..kwwwwwwwwwk/.kwwwkkwwwkkwk/.kwwwkkwwwkkwk/.kwwwwwwwwwwwk/.kwwwwwwwwwwpk/..kwwwwwwwwpk/...kpwwppwpk/....kkpppkk/......krk/.......k',
'..kkkkkkkkkkk/..kywwyyyyyyk/kkkywyyyyyyykkk/kykywyyyyyyykyk/kykywyyyyyyykyk/kykyyyyyyyyykyk/.kkyyyyyyyyykk/..kkyyyyyyykk/....kkyyykk/......kyk/......kyk/.....kkykk/....kyyyyyk/...kkkkkkkkk',
'......ww/.....www/....wwww..w/...wwwww...w/wwwwwwww.w..w/wwwwwwww..w.w/wwwwwwww..w.w/wwwwwwww.w..w/...wwwww...w/....wwww..w/.....www/......ww',
'......ww/.....www/....wwww/...wwwww/wwwwwwww..w...w/wwwwwwww...w.w/wwwwwwww....w/wwwwwwww...w.w/...wwwww..w...w/....wwww/.....www/......ww',
'.....wwwww/....ww...ww/...ww.....ww/...ww....www/........www/.......www/......www/......ww/......ww//......ww/......ww',
'....kkkkkkk/...kyyyyyyyk/..kykkkkkkkyk/..kyk.....kyk/.kkkkkkkkkkkkk/kvvvvvvvvvvvvvk/kvwwwvvvvvvvvvk/kvvwvvvvvvvwvvk/kvvwwvvvvvwwvvk/kvvvwwwwwwwvvvk/kvvvvvvvvvvvvvk/kvvvvvvvvvvvvvk/.kkkkkkkkkkkkk',
'....ww.....ww/...www....www/..wwww...wwww/.wwwww..wwwww/wwwwww.wwwwww/wwwwww.wwwwww/.wwwww..wwwww/..wwww...wwww/...www....www/....ww.....ww',
'..wwwww.wwwww/.wwwwwwwwwwwww/ww...........ww/ww..w........ww/ww.www...ww..ww/ww..w......w.ww/ww....www....ww/ww...ww.ww...ww/ww..ww...ww..ww/wwwww.....wwwww/.www.......www',
'...www...www/...www...www/...www...www/...www...www/...www...www/...www...www/...www...www/...www...www/...www...www/...www...www/...www...www',
'......www/.....wwwww/....wwwwwww/...wwwwwwwww/..wwwwwwwwwww/.wwwwwwwwwwwww/...wwwwwwwww/...www...www/...www...www/...www...www/...www...www',
'..www.....www/..www.....www/..rrr.....rrr/..rrr.....rrr/..rrr.....rrr/..rrr.....rrr/..rrr.....rrr/..rrr.....rrr/...rrr...rrr/....rrrrrrr/.....rrrrr',
'.............../..yyyy....yyyy/..yyyy....yyyy/..yyyy....yyyy/..yyyy....yyyy/......yyyy/......yyyy/......yyyy/......yyyy/..yyyy....yyyy/..yyyy....yyyy/..yyyy....yyyy/..yyyy....yyyy',
'.....ttttt/...ttwwwwttt/..ttwww.wwttt/.ttwww..wwwttt/.twwww..wwwwtt/.twwww..wwwwtt/.twwww....wwtt/.twwwwwwwwwwtt/.ttwwwwwwwwttt/..tttwwwwwttt/...ttttttttt/.....ttttt',
'......ww/......ww/......ww/.....wwww/....wwwwww/..wwwwwwwwww/....wwwwww/.....wwww/......ww/......ww/......ww',
// Crystal, cherries, goldfish and a comet.
'......kk/.....kwwk/....kwttwk/...kwttttwk/..kwttttttwk/.kwwttwwttwwk/kwttwwttwwttwk/kvttvttttvttvk/.kvttvttvttvk/..kvttvvttvk/...kvttttvk/....kvttvk/.....kvvk/......kk',
'.......kkgggg/......ksssgggg/.....ks.ksssgg/....ks...ks/....ks....ks/..kkkks...ks/.krrrrrk..ks/krwwrrrbkkkkk/krwrrrrbkrprrk/krrrrrbbkwwrrrk/.krrbbbkrrrrrbk/..kkkkk.krrrbbk/.........kbbbk/..........kkk',
'.....kkkk/....kyyyyk/..kkkyyyykk...kk/.kyyyywyyyykkkyk/kywwyywyyryykyyk/kykkyyywyyyryyrk/kykkyyywyyyyrbbk/kyyyyyywyyrrkbrk/.kwwwwwyrrkk.kbk/..kkrrrrkk....kk/....kyyrk/.....kkk',
'...........yyy/........yyywwy/.....yykwwyy/....ykkkyyykk/...ykwwwwyyyk/..ykwwwwyyyyyk/.yykwyyyyyyyrk/yyrkyyyyyyyrbk/yrkkyyyyyyrbbk/yk..krrrrbbbk/.....kkbbbkk/.......kkk',
// Obstacle tiles.
'..tttttttttttt/.tkkkkkkkkkkkkt/tkttttttttttttkt/tktkkkkkkkkkktkt/tktkvvvvvvvvktkt/tktkvkkkkkkvktkt/tktkvkttttkvktkt/tktkvktwwtkvktkt/tktkvktwwtkvktkt/tktkvkttttkvktkt/tktkvkkkkkkvktkt/tktkvvvvvvvvktkt/tktkkkkkkkkkktkt/tkttttttttttttkt/.tkkkkkkkkkkkkt/..tttttttttttt',
'.....gggggg/...ggssssssgg/..gssssssssssg/.gsssspsspssssg/.gssswppppwsssg/gssppwwwwwwppssg/gssspwwyywwpsssg/gsssppyyyyppsssg/gsssswppppwssssg/dssssssppssssssd/.dsssssssssdssd/.dssssssdsdssd/..ddssssdssdd/....dddd.dd',
'....wwwwwwww/...wttttttttw/..wttwwwwttttw/.wttwttttwwtttw/wttwtttttttwtttv/wttwtttttttwtttv/wtwtttttttttwttv/wtwtttttttttwttv/wttwtttttttwtttv/wttwtttttttwtttv/wtttwtttttwttttv/.vtttwwwwwttttv/..vttttttttttv/...vvvvvvvvvv',
'....pppppppp/..ppvvvvvvvvpp/.pvvvvvvvvvvvvp/.pvvvkkkkvvvkvp/pvvvkkkkkkvvvvvv/pvvkkkvvkkkvvvvv/pvvkkvvvvkkvvvkv/pvvvkkkkkkvvvvvv/vvvvvvvvvvvvkkvv/vvkkvvvvvvvkkkvv/vkkkkvvvkkvvkvvv/.vkkvvvvvkvvvvk/.vvvvvvvvvvvvvk/..kkvvvvvvvvkk/....kkkkkkkk',
];
icons.forEach((s,i)=>sprite(16*i,136,s));
// Power-ups, shield, plasma and playlist. The last three share the mascot row.
const newIcons=[
 '.....kkkkkk/...kkyyyyyykk/..kywwyyyyyyyk/.kywwyyyyyyyyyk/.kyykkkkkkkyyyk/kyyykwwwwwwyyyrk/kyyykwwyyyyyyyrk/kyyykwwwwwyyyyrk/kyyyyyyywwyyyyrk/kyyyyyyywwyyyyrk/.kyywwwwwwyyyrk/.kryyyyyyyyyyrk/..krryyyyyyrrk/...kkrrrrrrkk/.....kkkkkk',
 '......wwww/.....wwyyww/....wwyyyyww/...wwyyyyyyww/..wwyywwwwyyww/.wwyyww..wwyyww/.wyyww....wwyyw/..wwwwwwwwwwww/....wwyyyyww/...wwyyyyyyww/..wwyywwwwyyww/.wwyyww..wwyyww/.wyyww....wwyyw/..ww........ww',
 '.kkkkkkkkkkkkkk/kwwwwwwwwwwwwwwk/kwppvvvvvvvvvvbk/kwpvvwwwwwvvvvbk/kwpvvwwvvwwvvvbk/kwpvvvvvvwwvvvbk/kwpvvvvvwwvvvvbk/kwpvvvvwwvvvvvbk/kwpvvvvwwvvvvvbk/kwpvvvvvvvvvvvbk/kwpvvvvwwvvvvvbk/kwvvvvvwwvvvvvbk/kwvvvvvvvvvvvvbk/kbbbbbbbbbbbbbbk/.kkkkkkkkkkkkkk',
 '..........yyy/.........ywwwy/.........ywwwy/.........ywwwy/..........yyy/...........y/...yyyyyyyyy/..ywwwy/..ywwwy/..ywwwy/...yyyyyyyyy/...........yy/..........ywwy/..........ywwy/...........yy',
 '.....kkkkkk/....kggwwggk/....kggwwggk/....kggwwggk/.kkkkggwwggkkkk/kggggggwwggggggk/kgwwwwwwwwwwwwgk/kgwwwwwwwwwwwwgk/kggggggwwggggggk/kssssggwwggssssk/.kkkkggwwggkkkk/....kggwwggk/....kggwwggk/....kssssssk/.....kkkkkk',
 '............y/.........y.yyy/........rrryy/......kkkkk/....kkvvvvkk/...krrbbbbbrk/..krwwrrrbbbrk/.krwwrrrrrbbbrk/.krwrrrrrrbbbrk/.krrrrrrrrbbbrk/.krrrrrrrbbbbrk/..krrrrrbbbbbk/...krbbbbbbbk/....kkbbbbkk/......kkkk',
 '.....yyyyyy/....ywwwwwwy/...ywwppppwwy/..ywppvvvvppwy/.ywppvttttvppwy/ywppvttggttvppwy/yppvttggggttvppy/ypvttggyyggttvpy/yvttggyyyyggttvy/yvttgyy..yygttvy/yvttgy....ygttvy/www..........www/wwww........wwww/wwwwww....wwwwww',
 '......kkkk/.....kppppk/.....kpwwpk/..kkkppwwppkkk/.kppppppppppppk/kppwwpyyyypwwppk/kppwpywwyyypwppk/.kpppyyyyyypppk/..kppyyyyyyppk/.kppppyyyyppppk/.kpwwwppppwwwpk/.kpppppkkpppppk/..kkkkkggkkkkk/.......gg/.....gggg',
 '......wwww/....wwttttww/..wwttttttttww/.wtttttwwtttttw/.wtvtttwwtttvtw/.wtvwwwwwwwwvtw/.wtvwwwwwwwwvtw/.wtvtttwwtttvtw/.wtvtttwwtttvtw/..wtvttwwttvtw/..wtvvttttvvtw/...wtvvttvvtw/....wtvvvvtw/.....wttttw/......wwww',
 '......vvvv/....vvttttvv/...vttwwwwttv/..vttwwttwtttv/.vttwwttwtttttv/.vtwwttwwtttttv/vttwttwwwwwwtttv/vttttwwwwwwttttv/vtttttttwwtttttv/.vtttttwwtttttv/.vttttwwttttttv/..vttwwttttttv/...vwwttttttv/....vvttttvv/......vvvv',
 '..........wwww/......wwwwwwww/...wwwwwwwwwww/...wwww....www/...www.....www/...www.....www/...www.....www/...www.....www/...www..wwwwww/...www.wwwwwww/wwwwww.wwwwwww/wwwwww..wwwww/wwwwww/.wwww'
];
// Options cog, slot 35.
newIcons.push('......wwww/......wwww/..ww.wwwwww.ww/.wwwwwwwwwwwwww/..wwwwwwwwwwww/...www....www/wwwww......wwwww/wwwww......wwwww/wwwww......wwwww/wwwww......wwwww/...www....www/..wwwwwwwwwwww/.wwwwwwwwwwwwww/..ww.wwwwww.ww/......wwww/......wwww');
newIcons.forEach((s,i)=>sprite(i<8?384+i*16:64+(i-8)*16,i<8?136:160,s));
// A short lock-opening strip and a pixel halo for the shop and pickups.
// Keep these tile origins in sync with icon(36..51).
for(let frame=0;frame<8;frame++){
 const x=128+frame*16,up=Math.min(frame,3);
 box(x+3,7+160,10,8,ink);
 box(x+4,8+160,8,6,0xffcd53);
 box(x+7,9+160,2,4,ink);
 box(x+4,164-up,2,4,0xfff5d3);
 box(x+5,163-up,6,2,0xfff5d3);
 box(x+10,164-up,2,4+up,0xfff5d3);
 for(let i=0;i<4;i++){
   const a=Math.PI*(i/2+frame/16);
   const px=256+frame*16+Math.round(7.5+7*Math.cos(a)),py=160+Math.round(7.5+7*Math.sin(a));
   dot(px,py,0xffffff);dot(px-Math.sign(Math.sin(a)),py+Math.sign(Math.cos(a)),0xffffff);
 }
}
// Quest scroll, slot 52.
sprite(384,160,'....kkkkkkkkkk../...kwwwwwwwwyyk./...kwyyyyyyyyyk./...kwwwwwwyyyyk./..kwwwwwwyyykk../..kwwdddyyykk.../..kwwwwyyyyk..../..kwwdddyyyk..../..kwwwwyyyyk..../..kwwdddyyyk..../..kwwwwyyyyk..../.kwwyyyyyyyk..../kwwyyyyyyyyyk.../kyyyyyyyyyyyk.../.kkkkkkkkkkk....',{d:0xc49057});
// Achievement cups carry a food, rewind, arena, quest or map emblem.
for(let kind=0;kind<5;kind++){
 const x=400+kind*16;
 box(x+3,161,10,2,ink);box(x+4,163,8,6,0xffffff);
 box(x+1,163,3,5,0xffffff);box(x+12,163,3,5,0xffffff);
 box(x+4,169,8,1,0xffffff);box(x+7,170,2,3,0xffffff);
 box(x+4,173,8,2,0xffffff);
 const marks=[
  [[7,4],[8,4],[6,5],[7,5],[8,5],[9,5],[7,6],[8,6]],
  [[7,4],[6,5],[7,5],[8,5],[9,5],[7,6]],
  [[6,4],[9,4],[7,5],[8,5],[6,6],[9,6]],
  [[6,4],[7,4],[8,4],[9,4],[6,6],[7,6],[8,6]],
  [[6,4],[6,5],[7,5],[8,5],[9,5],[9,6]]
 ];
 for(const [a,b] of marks[kind])dot(x+a,160+b,ink);
}
// Curled tail and expressive mascot.
sprite(0,160,'..........kkkkkkkk/........kkggggggggkk/.......kggggggggggggk/......kgggwwgggggggggk/.....kgggwwgggggggggggk/.....kgggggggggggggggggk/....kggggggggggggggggggk/....kggggggggggggkkkggggk/....kgggggggggggkwwwkgggk/...kggggggggggggkwkkkgggk/..kgggggggggggggkkkkkgggk/.kggggggggggggggkkkkkgggk/kggggggggggggggggkkkggggk/kggkkgggkkgggggggggpppgsk/kggkkgggkkgggggggggpppssk/kggggggggggggggggggggsssk/kggggggggggggggkkgggsssdk/.kssssssssssskkgggsssssdk/..kkkkkkkkkkkggggssssssdk/....kyyyyyyyyyyyyysssssdk/.....kwwwwwwwwwwyysssssdk/......kkwwwwwwwyyssggssdk/........kkkkkwyyyssgggssdk/............kwwyyssgggssdk/............kyyyysssggssdk/............kwwwyyssssssdk/............kwwwyyssssssdk/............kyyyyyssssssdk/............kkkkkkkkkkkkkk');
sprite(32,160,'.........kkkk/.......kkgggk/......kggggsk/......kgggssk/..kkkkgggsssk/.kggggggsssdk/kggggggsssdk/kggggssssdk/ksssssssdk/kddddddkk/.kkkkkk');
drawSkins(sprite);
scenes({tile(i){ox=(i%2)*512;oy=Math.floor(i/2)*256},box,dot,disk,tree,mix,rand});
// Three rows of 32px Rewind sprites occupy the free space beside the logo.
const strip=inflateSync(readFileSync(new URL('rewind.rgba.z',import.meta.url)));
for(let i=0;i<24;i++)for(let y=0;y<32;y++){
 const offset=(i*32+y)*128;
 pixels.set(strip.subarray(offset,offset+128),4*((256+(i>>3)*32+y)*1024+768+(i%8)*32));
}
// Place only the nonempty UI pixels in the spare area between skin tiles.
const menu=inflateSync(readFileSync(new URL('menu.rgba.z',import.meta.url)));
for(let i=0;i<menu.length;i+=4)if(menu[i+3]){
  const dest=((448+Math.floor(i/2048))*1024+512+(i/4)%512)*4;
  if(pixels[dest+3])throw Error('Menu overlaps an existing sprite');
  pixels.set(menu.subarray(i,i+4),dest);
}
// Two bevelled wordmarks in the 24px strip along the lower atlas edge.
ox=736;oy=488;
for(const [word,start,face,edge] of [['POCKET',0,0xf0ffff,0x599298],['SNAKE',110,0x48ffda,0x008b84]]){
  const cells=[];
  [...word].forEach((ch,i)=>glyph(ch,(x,y)=>cells.push([start+18*i+3*x,3*y])));
  for(let [x,y] of cells)box(x+1,y+3,4,3,edge);
  for(let [x,y] of cells)box(x,y,4,3,face);
  for(let [x,y] of cells)if(!cells.some(([u,v])=>x===u&&v===y-3))box(x,y,4,1,0xffffff);
}
writeFileSync(new URL('../web/atlas.bin',import.meta.url),pixels);

// Build launcher icons from the original mascot.
function be32(n){const b=Buffer.alloc(4);b.writeUInt32BE(n);return b}
function chunk(type,data){
 const body=Buffer.concat([Buffer.from(type),data]);
 return Buffer.concat([be32(data.length),body,be32(crc32(body))]);
}
// Same atlas placements as the native splash, available before Wasm loads.
const splash=Buffer.alloc((240*4+1)*108);
function stampLogo(u,v,w,h,x,y,width,height){
 for(let j=0;j<height;j++)for(let i=0;i<width;i++){
   const src=((v+Math.floor((j+.5)*h/height))*1024+u+Math.floor((i+.5)*w/width))*4;
   if(pixels[src+3])splash.set(pixels.subarray(src,src+4),(y+j)*961+1+(x+i)*4);
 }
}
stampLogo(512,256,228,106,0,2,228,106);
stampLogo(512,416,27,29,201,0,39,42);
stampLogo(512,392,16,16,2,13,24,24);
writeFileSync(new URL('../web/logo.png',import.meta.url),Buffer.concat([
 Buffer.from('89504e470d0a1a0a','hex'),
 chunk('IHDR',Buffer.concat([be32(240),be32(108),Buffer.from([8,6,0,0,0])])),
 chunk('IDAT',deflateSync(splash)),chunk('IEND',Buffer.alloc(0))]));
const rows=[];
for(let y=0;y<256;y++){
 const row=Buffer.alloc(1025);
 for(let x=0;x<256;x++){
   const sx=Math.floor(x/6)-8,sy=Math.floor(y/6)-7;
   const i=4*((sy+416)*1024+512+sx);
   let c=mix(0x332570,0x9067c9,y/256);
   if(sx>=0&&sx<27&&sy>=0&&sy<29&&pixels[i+3])
     c=pixels[i]*65536+pixels[i+1]*256+pixels[i+2];
   row.writeUInt32BE(c*256+255,1+x*4);
 }
 rows.push(row);
}
const png=Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),
 chunk('IHDR',Buffer.concat([be32(256),be32(256),Buffer.from([8,6,0,0,0])])),
 chunk('IDAT',deflateSync(Buffer.concat(rows))),chunk('IEND',Buffer.alloc(0))]);
const header=Buffer.from('00000100010000000000010020000000000016000000','hex');
header.writeUInt32LE(png.length,14);
writeFileSync(new URL('../native/pocket.ico',import.meta.url),Buffer.concat([header,png]));
writeFileSync(new URL('../native/android/res/drawable/pocket.png',import.meta.url),png);
