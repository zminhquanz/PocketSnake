// Rebuild the packed sprite strip from the supplied Android archive.
import {readFileSync,writeFileSync} from 'node:fs';
import {createHash} from 'node:crypto';
import {inflateRawSync,deflateSync} from 'node:zlib';
const zip=readFileSync(process.argv[2]);
if(createHash('sha256').update(zip).digest('hex')!=='26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94')throw Error('Expected Snake Rewind 1.1.0.1');
const keys=['cross','magnet','x','snail','multipoint','pointcube','square','trailblazer','supersizer','smartbomb','paradisebonus','pollenator'].map(k=>'fruit_'+k);
keys.push('snake_ahead_100000','snake_left_100000','snake_right_100000','snake_body_50000');
const rows=readFileSync(new URL('../docs/rea-visuals.csv',import.meta.url),'utf8').split(/\r?\n/).map(row=>row.split(',')).filter(r=>r[1]?.includes('spritemap_game_color'));
keys.push('wall_top_left','wall_top','wall_top_right','wall_left','wall_right','wall_bottom_left','wall_bottom','wall_bottom_right');
const result=Buffer.alloc(keys.length*32*32*4);
for(let i=zip.readUInt32LE(zip.lastIndexOf(Buffer.from('504b0506','hex'))+16);zip.readUInt32LE(i)===0x02014b50;){
 const n=zip.readUInt16LE(i+28),path=zip.toString('utf8',i+46,i+46+n);
 const j=zip.readUInt32LE(i+42),start=j+30+zip.readUInt16LE(j+26)+zip.readUInt16LE(j+28);
 let b=zip.subarray(start,start+zip.readUInt32LE(i+20)),type=zip.readUInt16LE(i+10);
 i+=46+n+zip.readUInt16LE(i+30)+zip.readUInt16LE(i+32);
 if(path.endsWith('/spritesheet_ui.xnb')){
   const ui=type===8?inflateRawSync(b):b;
   const table=readFileSync(new URL('../docs/rea-visuals.csv',import.meta.url),'utf8')
     .split(/\r?\n/).map(row=>row.split(',')).filter(r=>r[1]?.endsWith('/spritemap_ui.xnb'));
   const sheet=Buffer.alloc(512*64*4);
   function place(name,x,y,w,h){
     const r=table.find(row=>row[13]===name);
     if(!r||ui.readUInt32LE(171)!==1024)throw Error(name);
     for(let j=0;j<h;j++)for(let i=0;i<w;i++){
       const sx=+r[15]+Math.floor((i+.5)*r[17]/w),sy=+r[16]+Math.floor((j+.5)*r[18]/h);
       const at=187+4*(sx+sy*1024),dst=4*(x+i+(y+j)*512);
       const alpha=sheet[dst+3]=ui[at+3];
       if(alpha)for(let c=0;c<3;c++)sheet[dst+c]=Math.min(255,Math.round(ui[at+c]*255/alpha));
     }
   }
   ['fruit','settings','credits','levels','leaderboards','1player','2player']
     .forEach((name,i)=>place(name+'_ui',32*i,40,32,24));
   place('rewind',448,0,64,64);
   place('playbutton',408,0,32,32);
   writeFileSync(new URL('menu.rgba.z',import.meta.url),deflateSync(sheet));
 }
 if(!path.endsWith('/spritesheet_game_color.xnb'))continue;
 if(type===8)b=inflateRawSync(b);
 const width=b.readUInt32LE(171);
 for(const [id,k] of keys.entries()){
   const r=rows.find(r=>r[13]===k);
   if(!r||+r[17]!==32||+r[18]!==32)throw Error(k);
   for(let y=0;y<32;y++){
     for(let x=0;x<32;x++){
       const src=187+4*((+r[16]+y)*width+(+r[15]+x)),dst=4*((32*id+y)*32+x);
       const a=result[dst+3]=b[src+3];
       if(a)for(let c=0;c<3;c++)result[dst+c]=Math.min(255,Math.round(255*b[src+c]/a));
     }
   }
 }
 writeFileSync(new URL('rewind.rgba.z',import.meta.url),deflateSync(result));
}
