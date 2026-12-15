// Local coordinates run from tail to snout. In all four tiles the spine
// lies between rows 7 and 8. Keep the Pocket ramp in sync with both shaders.
const base={k:0x120e2b,w:0xfff7d5,h:0xffffff,y:0xffce59,t:0xff5673};
const palettes=[
 {g:0x9bfa47,s:0x2db45d,d:0x166350,m:0x2db45d,a:0xfff7d5},
 {g:0x53eee1,s:0x16aaa9,d:0x126381,m:0x126381,a:0xffda5c},
 {g:0xaf89ff,s:0x814ccf,d:0x452791,m:0x6436ad,a:0x83ffff},
 {g:0xfff2d4,s:0xffb674,d:0xb43b25,m:0xff6539,a:0xd44522},
 {g:0xffbfd3,s:0xf482a2,d:0xb84e7d,m:0xcc4575,a:0xfff2bd},
 {g:0x6af087,s:0x1eb975,d:0x17615f,m:0x17615f,a:0xffb141}
];
const blank=(w=16,h=16)=>Array.from({length:h},()=>Array(w).fill('.'));
function outlined(grid){
 const ink=(x,y)=>grid[y]?.[x]&&grid[y][x]!=='.';
 return grid.map((row,y)=>row.map((c,x)=>{
  if(c!=='.')return c;
  return ink(x-1,y)||ink(x+1,y)||ink(x,y-1)||ink(x,y+1)?'k':'.';
 }).join('')).join('/');
}

// Scale markings span two cells. Use the same pattern at a bend or a straight.
function scales(id,x,y){
 const r=Math.abs(y-7.5)-.5;
 const dx=Math.abs(x%16-7.5)-.5;
 const odd=x>=16;
 switch(id){
  case 0: // broken leaf chevrons
   if(r===3)return 'a';
   if(r<3&&Math.abs(x%8-5+r)<=1)return odd&&r===0?'a':'m';
   break;
  case 1: // turquoise and ochre crossbands
   if(dx<2)return 'm';
   if(dx===2)return 'a';
   if(dx>=6&&r<2)return 's';
   break;
  case 2: // iridescent diamonds
   if(dx+r<3)return 'a';
   if(dx+r<5)return 'm';
   if(dx>=6&&r===3)return 'w';
   break;
  case 3: { // asymmetrical vermilion saddles
   const v=y-(odd?9:6),u=(x%16)-7;
   if(u*u+v*v*1.4<19)return v>2?'a':'m';
   if(dx>5&&r>1&&((y<8)===odd))return 'm';
   break;
  }
  case 4: // paired tabby bars
   if(dx<2&&r>0||dx===5&&r>1)return 'm';
   if(r===0&&dx<3)return 'a';
   break;
  case 5: // amber-edged dorsal zigzag
   if(dx+r===4||dx+r===5)return 'a';
   if(dx+r<4)return 'm';
   break;
 }
 return '';
}

function trunk(id,offset){
 const g=blank();
 for(let x=0;x<16;x++)for(let y=4;y<=11;y++){
  g[y][x]=scales(id,x+offset,y)||'ssggggsd'[y-4];
  if(y===5&&x%8<3&&g[y][x]==='s')g[y][x]='w';
  if(y===11&&g[y][x]!=='d')g[y][x]='s';
 }
 return g;
}

function head(id){
 const g=blank();
 // Narrow neck, expanded jaw behind the eyes and a blunt, narrower nose.
 const radii=[3,3,4,5,5,6,6,6,6,6,5,5,4,4,3];
 for(const [x,r] of radii.entries())for(let y=8-r;y<8+r;y++){
  const side=Math.min(y,15-y),edge=side-8+r;
  let c=edge===0?(y>7?'d':'s'):edge===1&&y>7?'s':'g';
  if(x>=2&&x<=7&&Math.abs(7-x)===7-side)c='m';
  if(x>=3&&x<=5&&side===7)c='a';
  if(x>=5&&x<=7&&y===3)c='w';
  if(x>=9&&x<=11&&side>=3&&side<=5)c=side===5?'y':'k';
  if(x===10&&side===3)c='h';
  if(x===13&&side===6)c='d';
  g[y][x]=c;
 }
 return g;
}

function tail(id){
 const g=blank();
 for(let x=1;x<16;x++){
  const r=x<4?1:x<8?2:x<12?3:4;
  for(let y=8-r;y<8+r;y++){
   const edge=Math.min(y,15-y)-8+r;
   g[y][x]=y>7&&edge===0?'d':x<4?'g':scales(id,x,y)||(edge===0?'s':'g');
  }
 }
 return g;
}

// Build a single outline around the entire shop pose so the neck joins
// the body cleanly. Leave space in front of the nose for the tongue.
function pose(parts){
 const g=blank(52,24);
 for(let x=0;x<48;x++){
  const part=x<16?2:x<32?0:1;
  const top=x>=32?1:Math.round(4+3*Math.sin((x-6)*Math.PI/17));
  for(let y=0;y<16;y++)g[top+y][x]=parts[part][y][x%16];
 }
 g[9][47]=g[9][48]=g[9][49]=g[8][50]=g[10][50]='t';
 return outlined(g);
}

export function drawSkins(sprite){
 for(const [id,colors] of palettes.entries()){
  const palette={...base,...colors};
  const parts=[trunk(id,0),head(id),tail(id),trunk(id,16)];
  parts.forEach((part,role)=>sprite((id*4+role)*16,192,outlined(part),palette));
  sprite(id*52,208,pose(parts),palette);
 }
}
