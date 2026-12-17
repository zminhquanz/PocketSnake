// Project the scenery into the same instance stream as the game. The vertex
// shaders read the first six floats of a Face as three screen positions.
namespace lowpoly {
int shadeColor(int c,int percent){
    auto channel=[&](int shift){return min(255,((c>>shift)&255)*percent/100)<<shift;};
    return channel(16)|channel(8)|channel(0);
}
void face(Vec a,Vec b,Vec c,int tint,float opacity=1){
    if(count>=4096)return;
    quads[count++]={view.x+a.x*view.sx,view.y+a.y*view.sy,
                    view.x+b.x*view.sx,view.y+b.y*view.sy,
                    view.x+c.x*view.sx,view.y+c.y*view.sy,Face,0,
                    ((tint>>16)&255)/255.f,((tint>>8)&255)/255.f,(tint&255)/255.f,opacity};
}
void patch(Vec a,Vec b,Vec c,Vec d,int tint,float opacity=1){
    face(a,b,c,tint,opacity);
    face(c,d,a,tint,opacity);
}
void shadow(Vec base,float size){
    Vec tip=base+Vec{size*.65f,size*.38f};
    Vec width={size*.24f,-size*.15f};
    patch(base-width,base+width,tip+width,tip-width,0x172f35,.21f);
}
struct Grove {int leaf,tip,stone;};
constexpr Grove groves[]={
    {0x16725b,0x48ae68,0x82765b},{0x126460,0x4ac6a2,0x67879a},
    {0xa34929,0xf6a63b,0x98654c},{0x185e65,0x42bb91,0x40566b},
    {0xcb6483,0xffb4be,0x807c78},{0x3a8194,0xe2f6fa,0x7296b9},
    {0x6851a6,0xb78cec,0x60577f},{0xa45425,0xed9a45,0xa9603e},
    {0x0c6a7d,0x34d3bd,0x246179},{0x6f3852,0xf97950,0x493847}
};
static_assert(sizeof(groves)/sizeof(groves[0])==mapCount+premiumCount);
void pine(Vec base,float h,const Grove &colors,bool cast=true){
    if(cast)shadow(base,h*.58f);
    auto p=[&](float x,float y){return base+Vec{x*h,-y*h};};
    patch(p(-.045f,0),p(.045f,0),p(.035f,.35f),p(-.035f,.35f),0x65442e);
    for(int layer=0;layer<3;++layer){
        float w=.24f-.046f*layer,y=.23f+.185f*layer;
        Vec tip=p(-.02f,y+.41f),left=p(-w,y),right=p(w,y);
        Vec a=p(-w*.31f,y-.077f),b=p(w*.52f,y-.052f);
        int c=layer==2?colors.tip:shadeColor(colors.leaf,layer?105:80);
        face(tip,left,a,shadeColor(c,128));
        face(tip,a,b,c);
        face(tip,b,right,shadeColor(c,65));
    }
}
void sapling(Vec base,float h,const Grove &colors,bool cast=true){
    if(cast)shadow(base,h*.48f);
    auto p=[&](float x,float y){return base+Vec{x*h,-y*h};};
    patch(p(-.048f,0),p(.048f,0),p(.028f,.66f),p(-.028f,.66f),0x6b452a);
    Vec top=p(-.05f,1.03f),left=p(-.30f,.83f),right=p(.23f,.91f);
    Vec a=p(-.27f,.49f),b=p(.01f,.36f),c=p(.32f,.53f),mid=p(-.02f,.75f);
    face(top,left,mid,shadeColor(colors.tip,130));
    face(top,mid,right,colors.tip);
    face(left,a,mid,shadeColor(colors.tip,103));
    face(a,mid,b,colors.leaf);
    patch(b,mid,right,c,shadeColor(colors.leaf,79));
}
void rock(Vec base,float size,int stone,bool cast=true){
    if(cast)shadow(base,size*.77f);
    auto p=[&](float x,float y){return base+Vec{x*size,y*size};};
    Vec left=p(-.55f,-.21f),a=p(-.25f,-.62f),b=p(.28f,-.52f);
    Vec right=p(.54f,-.11f),foot=p(.23f,.09f),front=p(-.38f,.02f),mid=p(-.06f,-.22f);
    patch(left,a,b,mid,shadeColor(stone,130));
    face(left,mid,front,shadeColor(stone,102));
    patch(mid,b,right,foot,shadeColor(stone,64));
    face(mid,foot,front,shadeColor(stone,86));
}
void tuft(Vec base,float size,int leaf){
    Vec root=base+Vec{.08f*size,0};
    face(base-Vec{.13f*size,0},root,base+Vec{-.46f*size,-.62f*size},leaf);
    face(base,root+Vec{.14f*size,0},base+Vec{.10f*size,-size},shadeColor(leaf,126));
    face(base,root+Vec{.16f*size,0},base+Vec{.59f*size,-.55f*size},shadeColor(leaf,83));
}
void flowers(Vec base,float size,int leaf){
    for(int i=0;i<3;i++){
        Vec stem=base+Vec{(i-1)*.23f*size,0};
        Vec bud=stem+Vec{(i-1)*.09f*size,-size*(i==1?.74f:i?.44f:.55f)};
        Vec width={.16f*size,0},height={0,.14f*size};
        face(stem-width*.25f,stem+width*.25f,bud,leaf);
        face(bud-width,bud-height,bud+width,0xfff9d7);
        face(bud-width,bud+height,bud+width,0xffbd37);
    }
}
// A ring of clipped corners keeps the near and far shores continuous.
struct Island {
    Vec center,across,down;
    float unit;
    Vec at(float u,float v)const{return center+across*u+down*v;}
    void shelf(float width,float height,int grass,int rockColor)const{
        float x=width*.5f,y=height*.5f;
        Vec rim[]={at(-x+.52f,-y),at(x-.52f,-y),at(x,-y+.52f),at(x,y-.52f),
                   at(x-.52f,y),at(-x+.52f,y),at(-x,y-.52f),at(-x,-y+.52f)};
        for(int i=0;i<8;i++){
            Vec a=rim[i],b=rim[(i+1)%8];
            if(b.x>=a.x)continue;
            Vec lip={0,unit*.24f},base={0,unit*.88f};
            Vec footA=center+(a-center)*.96f+base,footB=center+(b-center)*.96f+base;
            int brightness=86+int(25*(a.y-b.y)/root((a-b).len2()));
            patch(a,b,b+lip,a+lip,shadeColor(grass,brightness));
            int stones=max(1,int(root((a-b).len2())/(unit*1.35f)));
            auto joint=[&](int j){
                if(j==0||j==stones)return float(j)/stones;
                return (j+((j*13+i*3)%7-3)*.092f)/stones;
            };
            for(int j=0;j<stones;j++){
                float u=joint(j),v=joint(j+1);
                Vec l=a+lip+(b-a)*u,r=a+lip+(b-a)*v;
                Vec bottom=footA+(footB-footA)*u,next=footA+(footB-footA)*v;
                int c=shadeColor(rockColor,brightness+(j*31+i*7)%23);
                if((i+j)%3==1){
                    face(l,r,next,c);
                    face(l,bottom,next,shadeColor(c,82));
                }else{
                    face(l,r,bottom,c);
                    face(r,bottom,next,shadeColor(c,86));
                }
            }
        }
        for(int i=0;i<8;i++)face(center,rim[i],rim[(i+1)%8],grass);
    }
};
Island playfield(float x,float y,float d){
    return {{x-(y-CY)*boardSkew,screenY(y)},{d,0},{-d*boardSkew,d*pitchCos},d};
}
void boardBase(float x,float y,float d,int cols,int rows){
    auto island=playfield(x+cols*d*.5f,y+rows*d*.5f,d);
    const auto &style=styles[save.map];
    island.shelf(cols+2.2f,rows+2.2f,style.wall,groves[save.map].stone);
    patch(island.at(-cols*.5f-.08f,-rows*.5f-.08f),island.at(cols*.5f+.08f,-rows*.5f-.08f),
          island.at(cols*.5f+.08f,rows*.5f+.08f),island.at(-cols*.5f-.08f,rows*.5f+.08f),
          shadeColor(style.wall,73));
}
void boardGarden(float x,float y,float d,int cols,int rows){
    auto island=playfield(x,y,d);
    const auto &grove=groves[save.map];
    for(int i=0;i<=cols;i++){
        Vec p=island.at(i,-.56f);
        if(i%7==3)sapling(p,d*1.68f,grove);
        else if(i%6==2)flowers(p,d*.62f,grove.leaf);
        else if(i%5==0||i==cols)pine(p,d*(1.7f+.23f*(i%4)),grove);
        else if(i%5==1||i%5==4)rock(p,d*.75f,grove.stone);
        else tuft(p,d*.54f,grove.leaf);
        Vec near=island.at(i,rows+.77f);
        if(i%6==2)flowers(near,d*.61f,grove.leaf);
        else if(i%4==0)rock(near,d*.86f,grove.stone);
        else if(i%3==1)tuft(near,d*.53f,grove.leaf);
    }
    for(int side=0;side<2;side++)for(int j=1;j<=rows;j++){
        Vec point=island.at(side?cols+.70f:-.66f,j-.13f);
        int step=(j+3*side)%9;
        if(j>1&&(step==2||step==6))pine(point,d*(step==2?1.93f:1.56f),grove,!side);
        else if(j>1&&step==0)sapling(point,d*1.42f,grove,!side);
        else if(step==3||step==8)rock(point,d*.84f,grove.stone,!side);
        else if(step==5)flowers(point,d*.66f,grove.leaf);
        else tuft(point,d*.57f,grove.leaf);
    }
}
float bob(int period,int offset=0){
    float t=2.f*((timeMs+offset)%period)/period-1;
    return 1-2*t*t*(3-2*absf(t));
}
void showcase(Vec center,float size){
    const auto &style=styles[save.map];
    const auto &grove=groves[uiMap];
    center.y+=bob(5100)*size*.074f;
    Island island={center,{size*.87f,size*.387f},{-size*.68f,size*.515f},size};
    island.shelf(9.6f,7.6f,style.wall,grove.stone);
    for(int row=0;row<7;row++)for(int col=0;col<9;col++){
        if((row==0||row==6)&&(col==0||col==8))continue;
        float x=col-4.5f,y=row-3.5f;
        int light=97+(row*7+col*11)%8;
        patch(island.at(x,y),island.at(x+1,y),island.at(x+1,y+1),island.at(x,y+1),
              shadeColor(style.floor,light));
    }
    for(int i=0;i<6;i++){
        float x=i*1.42f-3.8f;
        if(i==2||i==4)rock(island.at(x,-3),size*.9f,grove.stone);
        else if(i==3)sapling(island.at(x,-3),size*2.46f,grove);
        else pine(island.at(x,-3),size*(i==1?3.2f:i==5?2.5f:1.9f),grove,i!=5);
    }
    pine(island.at(-4,-1),2.1f*size,grove);
    sapling(island.at(-4,.52f),1.81f*size,grove);
    rock(island.at(-4,1.52f),size,grove.stone);
    for(int i=0;i<16;i++){
        float x=-3.45f+(i*27%68)*.1f;
        Vec base=island.at(x,i%2?3.05f:-2.47f);
        if(i%5==1)flowers(base,size*.65f,grove.leaf);
        else tuft(base,size*(.28f+.10f*(i%3)),grove.leaf);
    }
    auto apple=[&](float x,float y){
        Vec pos=island.at(x,y);
        shadow(pos,size*.86f);
        token(0,pos.x,pos.y-size*.32f,1.27f*size,style.food);
    };
    apple(-2.45f,-1.35f);
    apple(-1.3f,2.15f);
    apple(3.50f,-.12f);
    const Vec path[]={{-3,1},{-2,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},{1,0},{2,0}};
    int skin=squareSnake()?squareChoice:save.skin;
    int color=skin==squareChoice||skin==0?style.snake:skins[skin].color;
    for(Vec p:path)shadow(island.at(p.x,p.y),size*1.10f);
    for(int i=0;i<9;i++){
        Vec point=island.at(path[i].x,path[i].y);
        float lift=size*(.20f+.04f*bob(2600,145*i));
        // The fork darts toward the nearest apple, behind the snout.
        int phase=timeMs%3100;
        if(i==8&&phase<460){
            float reach=.64f+.56f*(1-absf(phase-230)/230.f);
            Vec start=point-Vec{0,lift},tip=start+island.across*reach;
            Vec side=island.down*.069f;
            patch(start-side,start+side,tip+side,tip-side,0xd8394e);
            for(int sign=-1;sign<=1;sign+=2)
                face(tip-side,tip+side,tip+island.across*.22f+side*(3*sign),0xf45264);
        }
        segment(point.x,point.y-lift,size*(i==8?1.38f:1.08f),island.across,skin,
                i==8?1:!i?2:i%2?3:0,color);
    }
    rock(island.at(3.96f,-.98f),size*.83f,grove.stone);
    pine(island.at(3.15f,3.03f),size*1.67f,grove);
    rock(island.at(3.86f,2.24f),size*.77f,grove.stone);
    pine(island.at(-3.3f,3),size*1.66f,grove);
    rock(island.at(1.4f,3.15f),size*.76f,grove.stone);
}
}
