// Pixel landscapes baked once into the lower half of the atlas.
export function scenes({tile,box,dot,disk,tree,mix,rand}){
 const {sin,cos,abs,floor,sqrt}=Math;
 function sky(a,b,c,stars=0){
   for(let y=0;y<256;y++)box(0,y,512,1,y<100?mix(a,b,y/100):mix(b,c,Math.min(1,(y-100)/80)));
   for(let i=0;i<stars;i++){
     const x=rand(512),y=rand(164),light=mix(b,0xfffcec,.25+rand(8)/10);
     dot(x,y,light);
     if(i%39===0){box(x-1,y,3,1,light);box(x,y-2,1,5,light);dot(x,y,0xffffff)}
   }
 }
 function ridge(base,amplitude,phase,rock,snow,trees=false){
   let noise=0;
   for(let x=0;x<512;x++){
     noise=.84*noise+rand(4)-1.5;
     const t=x*.023+phase;
     const y=floor(base-amplitude*(abs(sin(t))+.25*cos(4*t))+noise);
     box(x,y,1,256-y,rock);
     if(snow)box(x,y,1,(base-y)*(.16+.09*sin(t*5)+.06*sin(t*13))+rand(3),snow);
     if(trees&&rand(4)===0)tree(x,y+3,6+rand(19),rock,trees);
   }
 }
 function lake(y0,top,bottom,light,x0){
   for(let y=y0;y<256;y++){
     const c=mix(top,bottom,(y-y0)/(256-y0));
     box(0,y,512,1,c);
     for(let i=0;i<19;i++)box(rand(512),y,2+rand(21),1,mix(c,light,.03+rand(20)/100));
     for(let j=0;j<4;j++)box(x0-29+rand(52),y,rand(14),1,mix(c,light,rand(9)/10));
   }
 }
 tile(4);
 sky(0x110d39,0x831799,0xff578a,320);
 for(let i=-37;i<=37;i++){
   if(i>1&&i%7<=floor(i/11))continue;
   const w=floor(sqrt(37*37-i*i));
   box(385-w,83+i,2*w+1,1,mix(0xffec82,0xff417a,(i+37)/74));
 }
 for(let layer=0;layer<3;layer++){
   const wall=[0x67247f,0x321565,0x120f3a][layer];
   for(let x=-4;x<512;){
     const w=7+rand(13)+layer*4;
     const y=102+layer*23-rand(39)-Math.max(0,abs(x-255)-135)*.56;
     box(x,y,w,187-y,wall);
     const neon=rand(2)?0x10e3ff:0xff4acd;
     box(x,y,1,177-y,mix(wall,neon,.68));
     if(rand(2)){box(x+3,y-7,w-6,7,wall);box(x+4,y-19,1,18,wall);dot(x+4,y-19,0xff668e)}
     for(let j=3;j<174-y;j+=4)for(let i=2;i<w-2;i+=4)
       if(rand(4))box(x+i,y+j,2,2,mix(wall,neon,rand(5)/6+.08));
     if(layer===2){
       box(x,y,w,2,neon);
       if(rand(2)){box(x+w-5,y+3,3,24,neon);box(x+w-4,y+4,1,21,0xffeaf6)}
     }
     x+=w+rand(4);
   }
 }
 for(let y=176;y<256;y++){
   const d=y-175;
   box(0,y,512,1,mix(0x551786,0x090e33,d/81));
   for(let k=-34;k<=34;k++)box(256+k*(8+d*.78),y,1+d/64,1,0x8346fa);
 }
 for(let d=0;d<81;d=1+floor(d*1.47))box(0,176+d,512,1,d%2?0x9e3cff:0xff65ce);
 for(const s of [-1,1])for(let y=177;y<256;y++){
   const x=256+s*(33+(y-177)*2.55);
   box(x-5,y,11,1,0xb62295);box(x-2,y,5,1,0xff6abd);box(x,y,2,1,0xffebe1);
 }

 tile(5);
 sky(0x88396f,0xff9d9c,0xffdb9d);
 disk(117,87,29,0xffdda1);disk(117,87,27,0xfffada);
 for(let j=0;j<52;j++){
   const x=rand(512),y=44+rand(106);
   box(x,y,rand(67),1+rand(2),0xffc8a9);box(x+14,y-2,rand(25),2,0xffdab6);
 }
 ridge(166,43,1,0xbe6083,0xffb5ad);
 for(let x=0;x<360;x++){
   const y=99+Math.max(0,abs(152-x)-6)**.8*1.38;
   box(x,y,1,177-y,0x915589);
   box(x,y,1,(124-y)*(.55+rand(7)/10),0xffedd5);
 }
 ridge(180,24,3.5,0x753e70,null,0xae547b);
 // Tiled pagoda roofs and lantern windows.
 const tower=391;
 box(tower-1,58,3,111,0x42214d);
 for(let i=0;i<4;i++){
   const y=75+i*22,w=21+i*5;
   box(tower-w+10,y+10,w*2-20,21,0x61254d);
   for(let k=13-w;k<=w-13;k+=6)box(tower+k,y+15,3,6,0xffac6e);
   for(let k=-w;k<=w;k++){
     const v=y+floor(13*sin(abs(k/w)*1.97));
     box(tower+k,v,1,4,0x3a2146);dot(tower+k,v,0xff976a);
   }
 }
 lake(177,0xf68b96,0x621e56,0xffebb5,117);
 for(const side of [0,1]){
   for(let i=0;i<32;i++){
     const x=side?512-rand(96):rand(96);
     disk(x,251+rand(25),18+rand(27),0x3e214a);
   }
   for(let j=0;j<115;j++){
     let x=side?511-j:j,y=23+floor(9*sin(j*.043+side*2));
     box(x,y,1,13-j/10,0x512049);
     if(j%6===0){
       for(let k=0;k<11;k++){
         const xx=x+rand(31)-15,yy=y+rand(41)-31,r=3+rand(9);
         disk(xx,yy,r,0xc84375);disk(xx,yy-3,r,0xf57494);disk(xx-2,yy-6,r*.7,0xffb7bd);
       }
     }
   }
 }
 for(let i=0;i<280;i++)box(rand(512),rand(256),2+rand(2),1+rand(2),0xffced0);

 tile(6);
 sky(0x0c123c,0x18497e,0xeb9def,590);
 for(let x=0;x<512;x++){
   const y0=78+22*sin(x*.03)+12*sin(x*.052)+5*cos(x*.095);
   for(let j=0;j<93;j++){
     const k=(1-j/93)**2;
     dot(x,y0-j,mix(0x0e254c,mix(0x55ffb1,0x34a9fb,.5+.5*cos(.04*x)),k*(.76+rand(24)/100)));
   }
   box(x,y0,1,2,0x7effda);
 }
 disk(382,70,19,0xdffffb);disk(388,64,17,0x16355d);
 ridge(173,54,2.2,0x4354a1,0xe3e1ff);
 ridge(182,43,5.4,0x1e377c,0x84ceff);
 ridge(191,19,3,0x102652,null,0x5399c4);
 lake(189,0x3865b3,0x142353,0x58ffe5,382);
 for(let i=0;i<180;i++){
   const x=rand(512);
   if(abs(x-256)>141){
     let y=249-abs(x-256)*.17+rand(55);
     disk(x,y+11,15,0xb2e8ff);
     tree(x,y,12+rand(76),0x0c1c46,0x6caacc);
   }
 }
 for(let i=0;i<720;i++)dot(rand(512),rand(256),0xeaf6ff);

 tile(7);
 sky(0x0b0d2d,0x352472,0x8c4d9d,1200);
 function world(cx,cy,r,c1,c2,ring){
   for(let j=-r;j<=r;j++){
     const dx=floor(sqrt(r*r-j*j));
     const c=mix(c1,c2,.5+j/(2*r));
     for(let i=-dx;i<=dx;i++){
       const lit=abs(i+dx)<2||abs(j+r)<2;
       dot(cx+i,cy+j,lit?0xffedc2:mix(c,0x1f1a60,Math.max(0,i/r*.55+.16+.1*sin(j*.6+i*i*.001))));
     }
   }
   if(ring)for(let k=0;k<18;k++){
     const radius=r*1.42+k;
     if(k===3||k===4||k===13)continue;
     for(let t=0;t<6.29;t+=.007){
       const x=radius*cos(t),y=radius*sin(t)*.22-x*.34;
       if(t<3.14||x*x+y*y>r*r)dot(cx+x,cy+y,k<10?0xffc47e:0xff8ac9);
     }
   }
 }
 world(126,81,42,0xffcb83,0xa446a9,true);
 world(390,99,24,0x9afcfd,0x5645cf,false);
 world(432,59,9,0xffcec2,0xcb68b8,false);
 ridge(211,27,3.6,0x7d5396,0xffb2ce);
 ridge(225,18,1.8,0x463675,0xb783d6);
 for(let i=0;i<160;i++){
   const x=rand(512),y=212+rand(45),r=2+rand(14);
   for(let j=-r;j<=r;j++){
     const h=floor(.28*sqrt(r*r-j*j));
     box(x+j,y-h,1,h*2+2,0x8867ac);box(x+j,y-h,1,h*2,0x282349);
   }
 }
 ridge(273,35,3,0x221939,0x624e8c);
}
