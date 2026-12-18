// One instanced quad stream for WebGPU, WebGL 2, desktop GL and GLES 3.
struct Quad {float x,y,w,h,u,v,sw,sh,r,g,b,a;} quads[4096];
struct Hit {float x,y,w,h;int action;}hits[48];
int count,nHits;
Screen paintedScreen;
int paintedMode;
API(buffer) int buffer(){return (int)quads;}
constexpr int gold=0xffda61;
constexpr int questIcon=52;
namespace lowpoly {
enum Material { Landscape=-46, Floor=-47, Bevel=-48, Segment=-49, Token=-50, Face=-51 };
constexpr float boardSkew=.22f;
}
int white,ink,lavender,accent,panel,edgeColor,buttonShadow,theme,uiMap;
void lowPolyPalette();
void selectPalette(){
    bool preview=screen==Shop&&category==Themes;
    theme=preview&&!save.viewMode?choice:save.theme;
    if(save.viewMode){
        uiMap=themeMap(preview?choice:theme3D());
        if(isLowPoly())lowPolyPalette();
        else{
            const auto &p=palettes[uiMap];
            white=p.pale;ink=p.deep;lavender=p.muted;accent=p.accent;
            panel=p.panel;edgeColor=p.edge;buttonShadow=p.selected;
        }
    }else{
        const auto &t=themes[theme];
        white=0xfffae9;ink=0x110f2b;lavender=0xc2c5ff;accent=t.accent;
        panel=t.panel;edgeColor=t.edge;buttonShadow=t.shadow;
    }
}
// Orthographic camera pitched toward the near edge of the playfield.
// Project world geometry only. Implicit solids and sprite billboards keep
// their screen-space aspect ratio, with their centers on the same plane.
// The Low-poly board also shifts the far edge to the right.
float pitchCos=1;
bool projecting;
float screenY(float y){return CY+(y-CY)*pitchCos;}
void quad(float x,float y,float w,float h,float u,float v,float sw,float sh,int c,float a=1){
    if(projecting){
        if(isLowPoly()&&!save.mode)x-=(y+h*.5f-CY)*lowpoly::boardSkew;
        if(sw>0||sw==-33||sw==lowpoly::Segment||sw==lowpoly::Token)y=screenY(y+h*.5f)-h*.5f;
        else{y=screenY(y);h*=pitchCos;}
    }
    x=view.x+x*view.sx;y=view.y+y*view.sy;w*=view.sx;h*=view.sy;
    if(count>=4096||x+w<0||y+h<0||x>1||y>1||a<=0)return;
    quads[count++]={x,y,w,h,u,v,sw,sh,((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,a};
}
void rect(float x,float y,float w,float h,int c,float a=1){quad(x,y,w,h,0,0,-1,0,c,a);}
#include "lowpoly.hpp"
void shade(int c,float a){
    Vec p=view.local(0,0);
    rect(p.x,p.y,1/view.sx,1/view.sy,c,a);
}
void glow(float x,float y,float r,int c,float a){quad(x-r,y-r,2*r,2*r,0,0,-2,0,c,a);}
void ball(float x,float y,float r,int c,float alpha=1){quad(x-r,y-r,2*r,2*r,0,0,-3,0,c,alpha);}
void cut(float x,float y,float w,float h,int c){
    if(isLowPoly())lowpoly::bevel(x,y,w,h,c);
    else{rect(x+2,y,w-4,h,c);rect(x,y+2,w,h-4,c);}
}
void icon(int i,float x,float y,float size=15,int color=0xffffff,float alpha=1){
    if(isLowPoly()){
        if(i==3||i==4||i==5||i==6||i==7||i==10||i==11||i==34||i==35||i==questIcon){
            lowpoly::token(32+i,x,y,size,color==0xffffff?white:color,alpha);
            return;
        }
        if(size>=11){
            lowpoly::token(16+i%3,x,y,size,edgeColor,alpha);
            size*=.70f;
        }
    }
    quad(x-size*.5f,y-size*.5f,size,size,i<32?512+i*16:576+(i-32)*16,i<32?392:416,16,16,color,alpha);
}
float wave(int t,int period){
    float k=(t%period)*2.f/period;
    return 1-absf(1-k);
}
int length(const char*s){int i=0;while(s[i])i++;return i;}
void text(const char*s,float x,float y,float z=1,int c=white,bool shadow=true,float opacity=1){
    const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/!?+<> ";
    x-=(length(s)*6-1)*z/2;y-=3.5f*z;
    for(;*s;s++,x+=z*6){
        if(*s==' ')continue;
        int i=0;while(alphabet[i]&&alphabet[i]!=*s)i++;
        if(shadow)quad(x,y+z,5*z,7*z,512+i*6,376,5,7,ink,.85f*opacity);
        quad(x,y,5*z,7*z,512+i*6,376,5,7,c,opacity);
    }
}
void number(int n,float x,float y,float z=1,int c=white,float maxWidth=60,float opacity=1){
    char a[16];int i=15;a[i]=0;
    do{a[--i]=char('0'+n%10);n/=10;}while(n>0);
    text(a+i,x,y,min(z,maxWidth/((15-i)*6-1)),c,c!=ink,opacity);
}
void hit(float x,float y,float w,float h,int a){hits[nHits++]={x,y,w,h,a};}
void solidPanel(float x,float y,float w,float h,int color,float depth=1){
    if(isLowPoly()){lowpoly::bevel(x,y,w,h,color);return;}
    // Keep the projected solid within the space reserved by its hit rectangle.
    quad(x-2,y-2,w+4,h+4,(w+4)/(h+4),h+4,-44,depth,color);
}
void frameBox(float x,float y,float w,float h,int bg,int rim){
    if(save.viewMode){solidPanel(x,y,w,h,bg);return;}
    cut(x-2,y-2,w+4,h+6,ink);cut(x,y,w,h+2,rim);cut(x+1,y+1,w-2,h-1,bg);
}
void button(int a,int x,int y,int w,int h,const char*label,bool primary=false,int sym=-1,float z=1.4f){
    int left=x-w/2,top=y-h/2;
    hit(x,y,w+3,h+4,a);
    frameBox(left,top,w,h,primary?accent:panel,primary?buttonShadow:edgeColor);
    if(!save.viewMode)rect(left+3,top+1,w-6,1,white,primary?.75f:.22f);
    float textWidth=label?(length(label)*6-1)*z:0;
    if(label&&sym>=0){
        z=min(z,(w-26.f)/(length(label)*6-1));
        textWidth=(length(label)*6-1)*z;
    }
    float groupLeft=x-(textWidth+(sym>=0&&label?19:0))*.5f;
    if(sym>=0)icon(sym,label?groupLeft+7.5f:x,y+1,15,primary?ink:0xffffff);
    if(label)text(label,groupLeft+(sym>=0?19:0)+textWidth*.5f,y,z,primary?ink:white,!primary);
}
void currency(float x,float y,float size){
    if(isLowPoly())lowpoly::token(0,x,y,size,accent);
    else if(save.viewMode)quad(x-size*.75f,y-size*.5625f,size*1.5f,size*1.125f,512,488,32,24,accent);
    else icon(themes[theme].food,x,y,size);
}
#include "popup.hpp"
void wallet(){
    frameBox(10,10,54,18,panel,edgeColor);
    currency(21,19,14);number(save.coins,45,19,save.coins>999?1:1.3f,gold,32);
}
void premiumBackground(int id,float x,float y,float w,float h){
    quad(x,y,w,h,w/h,0,save.viewMode?-43:-42,id*4096.f+timeMs*.001f,0xffffff);
}
void mapBackground(int id,float x,float y,float w,float h){
    // Original display IDs remain distinct from the premium scenery IDs.
    quad(x,y,w,h,w/h,0,-45,id*4096.f+(timeMs%4096000)*.001f,0xffffff);
}
void landscape(){
    int tile=themes[theme].tile,u=tile%2*512,v=tile/2*256;
    Vec origin=view.local(0,0);
    if(theme>=7){premiumBackground(theme-7,origin.x,origin.y,1/view.sx,1/view.sy);return;}
    float h=max(1/view.sy,.5f/view.sx),w=h*2;
    quad(origin.x+(1/view.sx-w)/2,origin.y+(1/view.sy-h)/2,w,h,u,v,512,256,0xffffff);
    for(int i=0;i<44;i++){
        int x=(37+i*157)%W,y=(53+i*113)%H;
        float f=wave(timeMs+i*429,1900+i*61);
        if(theme==3){
            y=(y+timeMs/(10+i%6))%H;
            rect(x,y,1,3+i%6,i%2?accent:edgeColor,.19f+.29f*f);
        }else if(theme==4||theme==5){
            y=(y+timeMs/(31+i%21))%H;
            x+=int(18*f)-9;
            if(theme==4){
                rect(x,y,3,1,0xffcedc,.85f);
                rect(x+(f>.5f?1:0),y+1,2,1,0xff90a6);
            }else ball(x,y,.6f+f*.65f,white);
        }else if(theme==6&&i%9==0){
            x=(x+timeMs/12)%W;
            for(int j=0;j<12;j++)rect(x-j,y/2+x/4-j/4,1,1,white,(12-j)*.068f);
        }else if(y<H*.45f){
            if(f>.67f)icon(15,x,y,4+f*3,white,f);
        }else if(y>H*.67f){
            y-=int(f*10);glow(x,y,7,accent,f*.55f);rect(x,y,1,1,white,f);
        }
    }
}
void pixelSegment(float,float,float,Vec,int,int,int);
#include "player_ui.hpp"
void homeVersion(){
    constexpr float scale=.95f;
    float width=(length(gameVersion)*6-1)*scale;
    cut(W-width-13,H-17,width+8,13,ink);
    text(gameVersion,W-9-width*.5f,H-11,scale,lavender,false);
}
void home(){
    users::badge();
    wallet();button(OpenOptions,W-46,19,21,19,nullptr,false,35);
    button(ShowAchievements,W-73,19,21,19,nullptr,false,3);
    button(Guide,W-19,19,21,19,nullptr,false,6);
    int y=CY-(CY<151?67:72);
    float z=min(CY<151?.61f:.74f,(W-18)/256.f);
    int bob=int(wave(timeMs,2000)*3);
    quad(CX-114*z,y-52*z+bob,228*z,106*z,512,256,228,106,0xffffff);
    quad(CX+87*z,y-56*z+bob,39*z,42*z,512,416,27,29,0xffffff);
    if(timeMs%2900<680){
        rect(CX+80*z,y-30*z+bob,14*z,2,0xff6687);
        rect(CX+78*z,y-32*z+bob,3,1,0xff6687);rect(CX+78*z,y-28*z+bob,3,1,0xff6687);
    }
    currency(CX-101*z,y-29*z-bob,24*z);
    for(int i=0;i<4;i++)icon(15,CX+(i%2?113:-113)*z,y+(i<2?30:-46)*z,7+wave(timeMs+500*i,1200)*6,gold);
    int my=CY-13;
    frameBox(CX-71,my-12,142,24,0x19183a,edgeColor);
    icon(save.mode?9:8,CX-32,my+2,15,accent);
    if(!save.mode&&challenge().active){
        text("REWIND",CX+9,my-5,1.18f);
        text(challenges[challenge().active].name,CX+9,my+5,.92f,accent);
    }else text(save.mode?"ARENA":"REWIND",CX+9,my,save.mode?1.22f:1.55f);
    text("<",CX-60,my,1.45f,accent);text(">",CX+60,my,1.45f,accent);
    hit(CX,my,146,28,Mode);
    if(save.mode){
        for(int i=0;i<3;i++)
            button(Easy+i,CX+(i-1)*54,CY+15,49,18,arena::levels[i],save.difficulty==i,-1,1.05f);
    }else{
        button(Classic,CX-37,CY+15,68,18,"CLASSIC",!save.smooth,-1,1.13f);
        button(Smooth,CX+37,CY+15,68,18,"SMOOTH",save.smooth,-1,1.13f);
    }
    int py=CY+50;
    button(Start,CX,py,142,30,"PLAY",true,-1,2.35f);
    for(int i=0;i<9;i++)rect(CX-42+i,py-8+i,1,17-i*2,ink);
    button(Goals,CX-37,py+34,68,22,"QUESTS",false,questIcon,1.28f);
    button(Store,CX+37,py+34,68,22,"SHOP",false,7,1.28f);
    {
        cut(CX-46,py+51,92,17,ink);
        icon(3,CX-35,py+59,13);text("BEST",CX-11,py+59,1.1f,gold);
        number(save.record[save.mode],CX+22,py+59,1.15f,white,36);
    }
}
void achievements(){
    frameBox(CX-103,CY-112,206,221,panel,edgeColor);
    icon(3,CX-81,CY-94,16);
    text("ACHIEVEMENTS",CX+7,CY-94,1.65f,gold);
    for(int mode=0;mode<2;mode++){
        int x=CX+(mode?48:-48);
        cut(x-46,CY-79,92,34,ink);
        text(mode?"ARENA BEST":"REWIND BEST",x,CY-69,1.05f,lavender);
        number(save.record[mode],x,CY-55,1.55f,white,79);
    }
    constexpr const char* tiers[]={"EASY","MEDIUM","HARD"};
    static_assert(sizeof(tiers)/sizeof(tiers[0])==achievementTierCount);
    for(int tier=0;tier<achievementTierCount;tier++)
        button(AchievementEasy+tier,CX+(tier-1)*64,CY-29,58,20,tiers[tier],tier==achievementTier,-1,1.08f);

    int mapsUnlocked=0;
    for(int i=0;i<mapCount;i++)mapsUnlocked+=(save.maps>>i)&1;
    struct Milestone{const char* label;int value,target,trophy;};
    const Milestone milestones[achievementTierCount][4]={
        {{"COLLECT 10 FOOD",save.total,10,0},{"REWIND 100 POINTS",save.record[0],100,1},
         {"ARENA 100 POINTS",save.record[1],100,2},{"FIRST ARENA K.O.",save.kos,1,2}},
        {{"COLLECT 100 FOOD",save.total,100,0},{"REWIND 1000 POINTS",save.record[0],1000,1},
         {"10 ARENA K.O.",save.kos,10,2},{"COMPLETE 6 QUESTS",save.completed,6,3}},
        {{"COLLECT 1000 FOOD",save.total,1000,0},{"REWIND 10000 POINTS",save.record[0],10000,1},
         {"ARENA 10000 POINTS",save.record[1],10000,2},{"UNLOCK ALL MAPS",mapsUnlocked,mapCount,4}}
    };
    int y=CY-4;
    for(const auto &milestone:milestones[achievementTier]){
        int current=min(milestone.value,milestone.target);
        bool earned=current==milestone.target;
        cut(CX-94,y-8,188,17,ink);
        constexpr int trophyColors[]={0xd99b65,0xcbd9e6,0xffda61};
        icon(53+milestone.trophy,CX-85,y,13,trophyColors[achievementTier],earned?1:.55f);
        float labelWidth=length(milestone.label)*6-1;
        float labelScale=min(1.02f,90.f/labelWidth);
        text(milestone.label,CX-73+labelWidth*labelScale/2,y,labelScale,white);
        if(earned)text("EARNED",CX+61,y,1.05f,accent);
        else{
            number(current,CX+38,y,1.05f,lavender,29);
            text("/",CX+55,y,1,lavender);
            number(milestone.target,CX+75,y,1.05f,lavender,29);
        }
        y+=23;
    }
    button(Return,CX,CY+90,112,20,"DONE",true);
}
int questObjectiveIcon(quests::Event event){
    using namespace quests;
    switch(event){
    case Score:case RunScore:return 3;
    case CrashRewind:return 8;
    case Crash:case CrashRange:return powers[Helmet-1].icon;
    case Box:return powers[Mystery-1].icon;
    case FinishTrail:return powers[Trail-1].icon;
    case EmptyMagnet:case MagnetFood:return powers[Magnet-1].icon;
    case Multiplier:return powers[Double-1].icon;
    case Snail:return powers[Slow-1].icon;
    case Super:return powers[SuperSize-1].icon;
    case Multi:case RunMulti:return powers[MultiPoint-1].icon;
    case BombFood:return powers[Bomb-1].icon;
    case Pollinator:case Planted:return powers[Pollen-1].icon;
    default:return questIcon;
    }
}
void missions(){
    using namespace quests;
    wallet();
    int x=CX,y=CY;
    frameBox(x-102,y-100,204,219,panel,edgeColor);
    icon(questIcon,x-49,y-86,17);text("QUESTS",x,y-86,1.85f,gold);
    cut(x-94,y-74,188,28,ink);
    text("PTS / FOOD",x-54,y-66,1,lavender);
    number(save.mode?foodValue():foodValue()+strength(Double)-1,x-54,y-54,1.35f,accent,65);
    int next=nextMap();
    if(next<0)text("BONUS QUESTS",x+34,y-65,1.08f,white);
    else{
        text("NEXT",x+1,y-65,1,lavender);
        text(mapName(next),x+52,y-65,1,white);
    }
    for(int i=0;i<mapCount;i++){
        int left=x+1+10*i;
        bool open=save.maps&(1<<i);
        rect(left,y-56,8,5,open?accent:panel);
        if(i==next)rect(left,y-51,8,1,gold);
        if(i==0){rect(left+1,y-55,1,1,ink);rect(left+1,y-53,1,1,ink);}
    }
    for(int i=0;i<3;i++){
        int top=y-42+i*39;
        const auto &g=active(i);
        cut(x-94,top,188,36,ink);
        if(g.event==Food||g.event==RunFood)currency(x-83,top+7,11);
        else icon(questObjectiveIcon(g.event),x-83,top+7,11);
        text(complete(i)?"DONE":"REWIND ONLY",x-43,top+7,1,accent);
        text("+",x+32,top+7,1,gold);
        number(g.low,x+42,top+7,1,gold);text("-",x+52,top+7,1,gold);
        number(g.high,x+63,top+7,1,gold);currency(x+80,top+7,12);
        text(g.name,x,top+18,1.1f);
        int p=save.progress[i];
        rect(x-80,top+27,88,4,panel);if(p)rect(x-80,top+27,88.f*p/g.target,4,accent);
        number(p,x+27,top+29,1);text("/",x+47,top+29);number(g.target,x+68,top+29,1);
    }
    if(save.lastReward){
        text("LAST REWARD +",x-11,y+79,1,gold);number(save.lastReward,x+36,y+79,1.1f,gold);
        currency(x+52,y+79,12);
    }else text("EACH QUEST ADDS 1 PT / FOOD",x,y+79,1,lavender);
    button(Return,x,y+100,126,20,"DONE",true);
}
void sceneTile(int id,int material,float x,float y,float w,float h,float cols,float rows){
    if(isLowPoly()){
        if(material==-30)lowpoly::floor(id,x,y,w,h,cols,rows);
        else if(material==-33)lowpoly::token(0,x+w*.5f,y+h*.5f,w,lowpoly::styles[id].food);
        // The faceted board has no LCD raster overlay.
        return;
    }
    quad(x,y,w,h,cols,rows,material,id*4096.f+timeMs*.001f,0xffffff);
}
void floorTiles(int id,float x,float y,float w,float h,int cols,int rows){
    if(projecting){sceneTile(id,-30,x,y,w,h,cols,rows);return;}
    int material=id<Circuit?-4:-6-(id-Circuit);
    // The three basic floors share a shader. Separate time ranges carry their IDs.
    float phase=timeMs*.001f+(id<Circuit?id*4096.f:0);
    quad(x,y,w,h,cols,rows,material,phase,id==Meadow?panel:maps[id].floor);
}
#include "solids.hpp"
void mapPreview(int x,int y){
    bool obstacles=category==Obstacles;
    int map=obstacles?save.map:choice;
    if(save.viewMode&&!obstacles){mapSample(map,x,y);return;}
    int cols=obstacles||!save.mode?grid::cols:16;
    int rows=cols==16?16:grid::rows;
    float d=54.f/rows,left=x-cols*d*.5f;
    if(save.viewMode)sceneTile(map,-30,left,y-27,d*cols,54,cols,rows);
    else floorTiles(map,left,y-27,d*cols,54,cols,rows);
    if(obstacles){
        for(int b=0;b<rows;b++)for(int a=0;a<cols;a++){
            if(!grid::wall(a,b,choice))continue;
            float px=left+a*d,py=y-27+b*d;
            if(save.viewMode)raisedBlock(px,py,d,d,1.6f,map);
            else{
                rect(px,py,d,d,map?maps[map].wall:edgeColor);
                rect(px,py,d,1,map?maps[map].trim:lavender);
            }
        }
    }
    int color=playerColor(map);
    float py=y+d*.5f;
    if(isLowPoly()){
        for(int i=4;i>=0;--i)
            lowpoly::segment(x-(i+.5f)*d,py,d,{1,0},squareSnake()?squareChoice:save.skin,part(i,5),color);
    }else if(save.viewMode&&!squareSnake()){
        auto point=[&](int i){return Vec{x-(i+.5f)*d,py};};
        snake3d::sweep(5,point,{1,0},d,save.skin,color,false);
    }else for(int i=0;i<5;i++){
        float px=x-(i+.5f)*d;
        if(squareSnake())trackCell(px,py,d,Right,Right,i,4,map,color,-24);
        else pixelSegment(px,py,i?d:d*1.36f,{1,0},save.skin,part(i,5),color);
    }
    if(save.viewMode)sceneTile(map,-33,x+2*d,py-d*.5f,d,d,1,1);
    else currency(x+2.5f*d,py,d*1.45f);
}

void seconds(int ms,int x,int y,int color){
    char s[6]={char(ms>=10000?'0'+ms/10000:' '),char('0'+ms/1000%10),'.',char('0'+ms/100%10),'S',0};
    text(s,x,y,1.15f,color);
}
void powerStat(int lv,int x,int y,int c){
    auto &p=powers[choice];
    int n=valueAt(choice,lv);
    if(choice==Paradise-1){
        number(n,x-5,y,1.12f,c);
        rect(x+4,y-3,2,2,c);rect(x+9,y+2,2,2,c);
        text("/",x+7,y,.87f,c,false);
    }else if(p.base>=1000||choice==MultiPoint-1||choice==Bomb-1)seconds(n,x,y,c);
    else{
        number(n,x-12,y,1.1f,c);
        text(p.unit,x+8,y,.95f,c);
    }
}
void powerPreview(int x,int y){
    int lv=level(choice);
    const auto &power=powers[choice];
    bool discount=choice==Paradise-1;
    if(isLowPoly())lowpoly::pickup(choice+1,x-34,y-5,38);
    else{
        glow(x-34,y-5,23,power.light,.45f+.25f*wave(timeMs,1200));
        icon(44+(timeMs/95)%8,x-34,y-5,34,power.light);
        icon(discount?8:power.icon,x-34,y-6+2*wave(timeMs,1200),23);
    }
    if(choice==HeadStart-1){
        text(lv>1?"OWNED":"UNLOCK",x+13,y-6,1.2f,accent);
        text("150 PTS",x,y+15,1.1f);
        return;
    }
    text("LV",x-3,y-9,1.2f,accent);number(lv-discount,x+12,y-9,1.2f,accent);
    text("/5",x+26,y-9,1.2f);
    for(int i=0;i<5;i++)rect(x-12+i*11,y+1,9,5,i<lv-discount?accent:panel);
    if(!powerMaxed()){
        powerStat(lv,x-27,y+16,white);
        text(">",x,y+16,1,lavender);
        powerStat(lv+1,x+26,y+16,accent);
    }else powerStat(lv,x,y+16,accent);
}
namespace menu3d {void preview(int x,int y);}
void shop(){
    wallet();button(Return,W-20,19,22,19,nullptr,false,11);
    int x=CX,y=CY;
    frameBox(x-111,y-100,222,216,panel,edgeColor);
    text("SHOP",x,y-84,2.1f,gold);
    bool power=category==Powers;
    constexpr int tabs[]={ShowThemes,ShowMaps,ShowPowers,ShowSkins,ShowObstacles};
    constexpr int widths[]={38,27,38,32,54};
    const char *names[]={"THEMES","MAPS","POWERS","SKINS","OBSTACLES"};
    int left=x-104;
    for(int i=0;i<departmentCount;i++){
        button(tabs[i],left+widths[i]/2,y-60,widths[i],20,names[i],category==i,-1,.88f);
        left+=widths[i]+5;
    }
    text(category==Obstacles?challenges[choice].name:isSquareChoice()?"SQUARE":category==Skins?skins[choice].name:power?(choice==Paradise-1?"REWIND DISCOUNT":powers[choice].name):category==Maps?mapName(choice):themeShop()?themeName(choice):themes[theme].name,x,y-36,1.52f,accent);
    frameBox(x-57,y-22,114,56,ink,edgeColor);
    if(category==Skins)skinPreview(x,y+6);
    else if(power)powerPreview(x,y+6);
    else if(category==Maps||category==Obstacles)mapPreview(x,y+6);
    else if(themeShop())menu3d::preview(x,y+6);
    else{
        int tile=themes[theme].tile;
        if(theme>=7)premiumBackground(theme-7,x-56,y-21,112,54);
        else quad(x-56,y-21,112,54,(tile%2)*512,(tile/2)*256,512,256,0xffffff);
        for(int j=4;j>=0;j--){
            int a=x-7-j*7,b=y+16-int(wave(timeMs+j*170,1300)*5);
            cut(a-5,b-5,10,10,ink);cut(a-4,b-4,8,8,j%2?buttonShadow:accent);
            if(!j){rect(a+1,b-3,2,2,ink);rect(a+1,b+1,2,2,ink);}
        }
        glow(x+22,y+14,16,themes[theme].light,.7f);
        currency(x+22,y+14,17);
    }
    button(Prev,x-76,y+6,22,27,"<");button(Next,x+76,y+6,22,27,">");
    for(int i=0;i<catalogSize();i++){
        int a=x+(2*i-catalogSize()+1)*5;
        if(i==choice)rect(a-3,y+43,6,3,accent);
        else rect(a-1,y+43,2,3,!power&&unlocked(i)?white:edgeColor);
    }
    bool maxed=power&&powerMaxed();
    bool selected=power?maxed:selectedItem()==choice;
    bool lockedMap=(category==Maps||(themeShop()&&!premiumTheme(choice)))&&!unlocked();
    if(lockedMap){
        int n=3*questsLeft(themeShop()?choice-1:choice)-quests::done();
        icon(36,x-67,y+56,15);
        number(n,x-49,y+56,1.08f,gold);
        text(n==1?"QUEST TO UNLOCK":"QUESTS TO UNLOCK",x+8,y+56,1,gold);
    }
    else if(toast)text("NEED MORE FOOD",x,y+56,1.15f,0xffad94);
    else if(isSquareChoice()&&!selected)text("FREE",x,y+56,1.14f,gold);
    else if(maxed)text(choice==HeadStart-1?"OWNED":"MAX LEVEL",x,y+56,1.14f,gold);
    else if(category==Obstacles&&!choice)text(selected?"OPEN BOARD":"FREE",x,y+56,1.14f);
    else if(!power&&unlocked())text(selected?"EQUIPPED":"OWNED",x,y+56,1.14f);
    else{currency(x-15,y+56,12);number(price(),x+6,y+56,1.3f,gold);}
    button(lockedMap?Goals:selected?Return:Purchase,x,y+79,136,22,lockedMap?"VIEW QUESTS":selected?"DONE":power?(choice==HeadStart-1?"BUY":"UPGRADE"):unlocked()?"EQUIP":"BUY + EQUIP",true);
    const char *hint=category==Obstacles?"REWIND ONLY":category==Skins?(isLowPoly()?"LOW-POLY / REWIND + ARENA":save.viewMode?"3D / REWIND + ARENA":"2D / REWIND + ARENA"):power?powers[choice].effect:
        category==Maps?"APPEARANCE ONLY":themeShop()?(!choice?"FOLLOWS EQUIPPED MAP":lockedMap?"UNLOCK WITH THIS MAP":"FIXED ACROSS ALL MAPS"):"1 FOOD +1 SHOP CREDIT";
    text(hint,x,y+104,1,lavender);
}
void help(){
    frameBox(CX-104,CY-117,208,234,panel,edgeColor);
    text("HOW TO PLAY",CX,CY-96,1.8f,accent);
    const char* lines[]={"REWIND","SWIPE OR USE WASD / ARROWS","AFTER CRASH TAP OR SPACE","PAY FOOD OR USE BOX GIFT","ARENA / L FOR SCORES","DRAG OR USE MOVEMENT KEYS","HOLD SPACE OR BOOST TO DASH","CUT OFF BOTS. AVOID WALLS.","1 FOOD +1 SHOP CREDIT","TROPHY FOR ACHIEVEMENTS"};
    for(int i=0;i<10;i++)text(lines[i],CX,CY-72+i*13+(i/4)*5,1.08f,i==0||i==4?gold:white);
    for(int i=0;i<3;i++){
        icon(12+i,CX-83+i*61,CY+72,13);
        text(i==0?"MAGNET":i==1?"2X":"SLOW",CX-56+i*61,CY+72,1);
    }
    button(ShowCredits,CX-46,CY+97,86,21,"CREDITS / C",false,-1,1.05f);
    button(Return,CX+46,CY+97,86,21,"GOT IT",true);
}
void credits(){
    int x=CX,y=CY;
    frameBox(x-104,y-104,208,208,panel,edgeColor);
    text("CREDITS",x,y-84,1.85f,accent);

    cut(x-89,y-65,178,42,ink);
    text("POCKET SNAKE BY",x,y-54,1.05f,lavender);
    text("QUAN VU",x,y-37,1.75f);

    text("SPECIAL THANKS",x,y-11,1.18f,accent);
    text("SNAKE REWIND",x,y+6,1.03f,lavender);
    text("RUMILUS DESIGN / TANELI ARMANTO",x,y+20,.91f);
    text("SLITHER.IO",x,y+39,1.03f,lavender);
    text("STEVE HOWSE",x,y+53,1.24f);
    button(Guide,x,y+79,116,21,"BACK",true);
}
void sparkle(float x,float y,float z){
    for(auto &s:sparks)if(s.age>0){
        float t=1-s.age/float(s.life),d=2.f*(.75f+.25f*t);
        Vec p=save.mode?s.pos:grid::orient(s.pos);
        float px=x+p.x*z,py=y+p.y*z;
        if(!save.mode&&(px<x-z*.5f||py<y-z*.5f||
            px>x+(grid::portrait()?grid::rows:grid::cols)*z-z*.5f||
            py>y+(grid::portrait()?grid::cols:grid::rows)*z-z*.5f))continue;
        if(isLowPoly()&&!save.mode){
            px-=(py-CY)*lowpoly::boardSkew;
            py=screenY(py);
        }
        if(&s<sparks+70){
            float scale=(&s<sparks+25?4-3*t:2-2*t)*(.75f+.25f*t);
            d=z*scale/8;
            quad(px-d*.75f,py-d*.75f,d*1.5f,d*1.5f,0,0,-29,s.spin*t*s.life*.001f,s.color,4*t*(1-t));
        }else rect(px-d*.5f,py-d*.5f,d,d,s.color,4*t*(1-t));
    }
}
#include "vfx.hpp"
void fruit(int k,float x,float y,float d,float opacity=1){
    if(isLowPoly()){lowpoly::pickup(k,x,y,d,opacity);return;}
    int c=k?powers[k-1].light:themes[theme].light;
    if(projecting&&k<=Pollen){
        if(save.map!=KoiGarden)glow(x,y,d*(k?1.35f:.88f),k?c:displays[save.map].food,k?.45f*opacity:.25f);
        if(!k){
            sceneTile(save.map,-33,x-d*.5f,y-d*.5f,d,d,1,1);
        }else{
            int tint=save.map==KoiGarden?displays[save.map].food:0xffffff;
            quad(x-d*.5f,y-d*.5f,d,d,768+(k%8)*32,256+(k/8)*32,32,32,tint,opacity);
        }
        return;
    }
    if(k){
        glow(x,y,d*1.1f,c,.24f*opacity);
        icon(44+(timeMs/120)%8,x,y,d*1.22f,c,.85f*opacity);
    }
    icon(k?powers[k-1].icon:themes[theme].food,x,y,d*(k?.96f:.83f),0xffffff,opacity);
}
// ScoreDisplay formats the current run multiplier as a number followed by X.
void multiplier(int value,float x,float y,float scale,int color,float opacity=1,float width=37){
    int digits=1;
    for(int n=value;n>=10;n/=10)++digits;
    scale=min(scale,width/(6*digits+5));
    number(value,x-3*scale,y,scale,color,width,opacity);
    // The five-block cross is the same sprite as the multiplier pickup.
    float side=8*scale;
    quad(x+3*digits*scale-side/2,y-side/2,side,side,832,256,32,32,
         color==ink?ink:0xffffff,opacity);
}
// Use the same screen coordinates for touch tests and the translucent pad.
Vec touchHead;
constexpr float padRadius=16;
bool padLayout(){return !save.mode&&controlMode()==Pad;}
Vec padCenter(int d){
    Vec center=W>H?Vec{float(W-64),float(CY)}:Vec{float(CX),H-34-3*padRadius};
    return center+Vec{2*padRadius*dx[d],2*padRadius*dy[d]};
}
void directionPad(){
    // SnakeController.Draw uses the same white sprite at alpha .2 on all
    // four directions. Keep the center transparent so the board stays visible.
    constexpr float radius=padRadius,rim=3;
    for(int d=Up;d<=Left;d++){
        Vec p=padCenter(d);
        for(int row=-int(radius);row<int(radius);row++){
            float y=row+.5f;
            float outer=root(max(0.f,radius*radius-y*y));
            float inner=root(max(0.f,(radius-rim)*(radius-rim)-y*y));
            rect(p.x-outer,p.y+row,outer-inner,1,0xffffff,.2f);
            rect(p.x+inner,p.y+row,outer-inner,1,0xffffff,.2f);
        }
        // Chevron strokes have rounded ends, matching the directional guide.
        Vec forward={float(dx[d]),float(dy[d])},side={-forward.y,forward.x};
        for(int row=-4;row<=5;row++){
            int first=-7;
            for(int col=-6;col<=7;col++){
                float x=absf(col+.5f),y=row+.5f;
                float t=clamp((x-y+3)/8.f,0.f,1.f);
                float a=x-4*t,b=y-(3-4*t);
                bool inside=col<7&&a*a+b*b<=1.7f*1.7f;
                if(inside){if(first==-7)first=col;continue;}
                if(first==-7)continue;
                Vec center=p+forward*(row+.5f)+side*((first+col)*.5f);
                float span=col-first;
                float w=dx[d]?1.f:span,h=dx[d]?span:1.f;
                rect(center.x-w*.5f,center.y-h*.5f,w,h,0xffffff,.2f);
                first=-7;
            }
        }
    }
}
void drawTrail(float x,float y,float d){
    using namespace grid;
    int n=pathLength?pathLength:trailFadeLength;
    if(!n||(!pathLength&&!trailFade))return;
    int step=pathLength?pathStep:trailFadeStep;
    float alpha=pathLength?1.f:trailFade/2000.f;
    // Reveal one half-cell at a time. Keep completed dots lit behind the snake.
    int last=min(2*n-2,max(step*2,trailAge*(2*n-1)/3000));
    for(int i=0;i<=last;i++){
        Vec pt=screenCell(path[i/2]);
        if(i%2)pt=(pt+screenCell(path[i/2+1]))*.5f;
        float a=x+pt.x*d,b=y+pt.y*d;
        if(!i&&!step&&pathLength){
            float pulse=1.f-.65f*((20000-pathTime)%1000)/1000.f;
            glow(a,b,1.2f*d,gold,.7f*pulse);
            ball(a,b,d*.34f,white,pulse);
            Vec axis=screenCell(path[1])-pt;
            Vec side={-axis.y,axis.x};
            for(int k=-2;k<=2;k++){
                Vec tip=axis*((1-absf(k))*.075f*d)+side*(k*.07f*d);
                rect(a+tip.x-.05f*d,b+tip.y-.05f*d,d*.10f,d*.10f,ink);
            }
        }else{
            bool lit=i<=2*(step-1);
            ball(a,b,d*(i%2?.095f:.19f),lit?white:gold,alpha*(lit?1.f:.62f));
        }
    }
}
void board(){
    using namespace grid;
    projecting=save.viewMode;
    int nx=portrait()?rows:cols,ny=portrait()?cols:rows;
    float rim=projecting?1.f:0.f;
    bool sidePad=padLayout()&&W>H,bottomPad=padLayout()&&!sidePad;
    float width=W-(sidePad?128:0),height=H-(bottomPad?128:0);
    float d=min((width-16)/(nx+2*rim),(height-76)/(ny+2*rim));
    if(isLowPoly())d=min((width-6)/(nx+3.1f+ny*lowpoly::boardSkew),(height-75)/(ny*pitchCos+3.9f));
    float x=CX-(sidePad?64:0)-nx*d/2,y=CY-(bottomPad?64:0)-ny*d/2;
    if(isLowPoly()){
        // The projection shears around viewport CY. Compensate for moving
        // the board upward so its projected center stays inside the play area.
        if(bottomPad)x-=64*lowpoly::boardSkew;
        lowpoly::boardBase(x,y,d,nx,ny);
    }else if(projecting){
        // The 14 by 22 grid includes the outer ring of blocked cells.
        const auto &displayStyle=displays[save.map];
        for(int b=-1;b<=ny;b++)for(int a=-1;a<=nx;a++){
            if(a>=0&&a<nx&&b>=0&&b<ny)continue;
            int edge=b<0?(a<0?0:a==nx?2:1):b==ny?(a<0?5:a==nx?7:6):a<0?3:4;
            quad(x+a*d,y+b*d,d,d,768+edge*32,320,32,32,displayStyle.rim);
        }
    }else{
        frameBox(x-2,y-2,d*nx+4,d*ny+4,ink,edgeColor);
    }
    floorTiles(save.map,x,y,d*nx,d*ny,nx,ny);
    if(isLowPoly())lowpoly::boardGarden(x,y,d,nx,ny);
    Vec head=orient(display(0));
    if(projecting&&!isLowPoly()&&save.map==Meadow){
        // Dark Ages lights the dark grid around the moving head.
        glow(x+(head.x+.5f)*d,y+(head.y+.5f)*d,5*d,0xff490d,.34f);
    }
    const auto &style=maps[save.map];
    for(int i=0;i<cells;i++)if(wall(i%cols,i/cols)){
        Vec cell=screenCell(i);
        float a=cell.x,b=cell.y;
        if(projecting)raisedBlock(x+a*d,y+b*d,d,d,d*.4f,save.map);
        else if(style.sprite>=0)icon(style.sprite,x+(a+.5f)*d,y+(b+.5f)*d,d);
        else{
            cut(x+a*d,y+b*d,d,d,save.map?style.wall:edgeColor);
            rect(x+a*d+2,y+b*d+1,d-4,1,save.map?style.trim:lavender);
        }
    }
    x+=d*.5f;y+=d*.5f;
    drawTrail(x,y,d);
    for(int j=0;j<slots;j++)if(pickup[j]>=0){
        Vec pt=screenCell(pickup[j]);
        fruit(kind[j],x+pt.x*d,y+pt.y*d,d,pickupOpacity(j));
    }

    float hx=x+head.x*d,hy=y+head.y*d;
    int color=screen==Reversing?0x75ecff:playerColor(save.map);
    if(!isLowPoly()&&(magnet||(projecting&&squareSnake()&&save.map!=KoiGarden)))glow(hx,hy,d*(magnet?3.f:1.75f),color,.36f);
    drawTrack(x,y,d,color);
    if(remaining&&screen==Reversing)
        vfx::rewind(hx,hy,d,1-(remaining-elapsed/55.f)/max(1,rewindSteps));
    if(shake&&!projecting){
        Vec pt=orient({float(clamp(crashX,0,cols-1)),float(clamp(crashY,0,rows-1))});
        vfx::impact(x+pt.x*d,y+pt.y*d,d,shake);
    }
    if(magnet){
        float radius=d*root(float(magnetRange2(level(0))));
        float fade=clamp(min(magnet,strength(Magnet)-magnet)*.001f,0.f,1.f);
        if(projecting){
            radius*=fade*fade*(3-2*fade);
            int arcs=0;
            for(int p:pickup)if(p>=0&&arcs<7){
                Vec delta=(screenCell(p)-head)*d;
                if(delta.len2()<4*radius*radius){
                    vfx::bolt(hx,hy,hx+delta.x,hy+delta.y,0xfd46b0);++arcs;
                }
            }
        }
        vfx::field(hx,hy,radius,projecting?0xfd46b0:0xff8998,false);
    }
    if(shield)vfx::field(hx,hy,d*.92f,0x80fff4,true);
    if(zap)vfx::bolt(hx,hy,x+screenCell(zapCell).x*d,y+screenCell(zapCell).y*d,0xbca2ff);
    if(projecting){
        screenRaster(x-d*.5f,y-d*.5f,d*nx,d*ny,nx,ny);
        if(isLowPoly())hx-=(hy-CY)*lowpoly::boardSkew;
        hy=screenY(hy);projecting=false;
    }
    touchHead={hx,hy};
    if(save.viewMode){
        if(shake)vfx::crashWaves(hx,hy,d,shake);
        for(auto &p:indicators)if(p.remaining>0){
            Vec at=screenCell(p.cell);
            int k=p.kind;
            bool named=k&&k!=MultiPoint&&k!=Double&&k!=HeadStart;
            float u=1-p.remaining/(named?1000.f:1500.f);
            float ax=x+at.x*d,ay=y+at.y*d;
            if(isLowPoly()){ax-=(ay-CY)*lowpoly::boardSkew;ay=screenY(ay);}
            if(named){
                float scale=1+.5f*u;
                float half=length(powers[k-1].name)*3*scale;
                text(powers[k-1].name,clamp(ax,half+2,W-half-2),max(37.f,ay-.85f*d),
                     scale,white,true,1-u);
            }else{
                float scale=(k==Double?.30f:.20f)+.5f*u;
                float rise=2.5f*d*root(u)*(.6f+.4f*u);
                if(k==Double){
                    float offset=d+rise*.65f;
                    float ty=ay<50?ay+offset:max(38.f,ay-offset);
                    multiplier(p.amount,clamp(ax,20.f,W-20.f),min(H-34.f,ty),scale*d/5,gold,1-u);
                }
                else number(p.amount,ax,max(36.f,ay-rise),scale*d/5,white,35,1-u);
            }
        }
    }
    sparkle(x,y,d);
    if(shake&&save.viewMode)vfx::distort(hx,hy,d,shake);
    if(flash&&!save.viewMode){
        float ax=clamp(hx,23.f,W-23.f),ay=hy+(hy<48?1.3f:-1.3f)*d;
        if(lastKind==Double)multiplier(scoreRate(),ax,ay,1.3f,gold);
        else if(lastPoints){text("+",ax-11,ay,1,gold);number(lastPoints,ax+4,ay,1,gold,22);}
    }
    if(transition){
        rect(x-d*.5f,y-d*.5f,d*nx,d*ny,white,(1000-transition)*.00085f);
        cut(CX-46,CY-10,92,20,ink);text("PARADISE",CX,CY,1.5f,gold);
    }
    int k=0;
    const int timers[]={magnet,slow,shield,plasma,pathTime};
    const int icons[]={12,14,32,33,27};
    for(int i=0;i<5;i++)if(timers[i]){
        int a=k<3?10+k*23:W-20-(k-3)*23;
        int ty=k>=3&&pathLength?H-28:H-17;
        cut(a-6,ty-7,22,14,ink);
        icon(icons[i],a,ty,11);number((timers[i]+999)/1000,a+10,ty,.9f);k++;
    }
    if(notice&&!bonus&&screen!=Dead&&screen!=Pause){
        if(awardAmount){
            cut(CX-84,29,168,14,ink);text(message,CX-22,36,1,accent);
            text("+",CX+33,36,1,gold);number(awardAmount,CX+58,36,1,gold,39);
        }else{
            cut(CX-65,29,130,14,ink);text(message,CX,36,1,accent);
        }
    }
    if(pathLength){
        int ty=k>3?H-11:H-17;
        cut(CX+50,ty-7,52,14,ink);
        icon(27,CX+58,ty,11);number(pathStep,CX+71,ty,1,white);
        text("/",CX+81,ty,1,lavender);number(pathLength,CX+92,ty,1,gold);
    }
    if(screen==Ready&&controlMode()==Tap){
        button(Enter,CX,H-17,90,20,"STRAIGHT",true,-1,1.2f);
        return;
    }
    if(isLowPoly()&&screen==Ready)return;
    cut(CX-45,H-26,90,18,ink);
    icon(8,CX-36,H-17,12,accent);
    text("REWIND",CX-10,H-17,1);
    if(freeRewind)text("FREE",CX+26,H-17,1,accent);
    else{
        currency(CX+16,H-17,12);
        number(rewindPrice(),CX+32,H-17,1,save.coins>=rewindPrice()?gold:lavender,17);
    }
}
int wormColor(int id){
    constexpr int colors[]={0x60dbff,0xed7fff,0xff6969,0xffcc59,0x9685ff,0x41ffbc,
        0xff95bb,0x60aafa,0xff9357,0xfbe5ff,0x45e6ef,0xd7abff};
    if(!id)return accent;
    return colors[(id-1)%12];
}
void label(int id,float x,float y,float z,int color){
    if(!id){
        const char* name=users::current().name.value;
        text(name,x,y,min(z,43.f/(length(name)*6-1)),color);return;
    }
    char name[]="BOT 0000";
    name[4]+=id/1000;name[5]+=id/100%10;name[6]+=id/10%10;name[7]+=id%10;
    text(name,x,y,z,color);
}
void scoreRow(int id,int y){
    using namespace arena;
    auto &w=snakes[id];
    int c=wormColor(id);
    number(rank[id],CX-87,y,1.04f,rank[id]<=3?gold:white);
    ball(CX-65,y,2.6f,c);
    label(id,CX-36,y,1.05f,c);
    number(w.kos,CX+8,y,1,white,25);
    if(w.n)number(w.n,CX+39,y);else text("OUT",CX+39,y,.94f,lavender);
    number(w.score,CX+80,y,1.08f,id?white:accent,39);
}
void standings(){
    using namespace arena;
    frameBox(CX-108,CY-125,216,248,panel,edgeColor);
    icon(3,CX-73,CY-110,14);text("LEADERBOARD",CX,CY-110,1.75f,gold);
    text(levels[save.difficulty],CX-66,CY-93,1,accent);
    number(players-1,CX-10,CY-93,1,lavender,29);text("BOTS",CX+17,CY-93,1,lavender);
    text(previous==Dead?"FINAL":"PAUSED",CX+69,CY-93,1,lavender);
    int y=CY-77;
    text("RANK",CX-87,y,.95f,lavender);text("SNAKE",CX-36,y,1,lavender);
    text("KO",CX+8,y,1,lavender);text("SIZE",CX+39,y,1,lavender);
    text("SCORE",CX+80,y,1,lavender);
    int n=0;
    for(int i=0;i<players;i++){
        int id=order[i];
        if(!id)continue;
        int row=n++-page*pageSize;
        if(row<0||row>=pageSize)continue;
        int line=CY-63+row*13;
        if(row%2==0)rect(CX-102,line-6,204,13,ink,.42f);
        scoreRow(id,line);
    }
    cut(CX-102,CY+62,204,17,ink);scoreRow(0,CY+70);
    button(Prev,CX-87,CY+100,25,22,"<");
    number(page+1,CX-61,CY+100,1.1f,gold,19);text("/",CX-46,CY+100,1);
    number(pages,CX-31,CY+100,1,white,17);
    button(Next,CX-7,CY+100,25,22,">");
    button(Scores,CX+58,CY+100,78,22,"BACK",true);
}
void arenaHud(){
    using namespace arena;
    // Keep the middle clear for the player and the front edge of the camera.
    int right=W-8;
    bool wide=W>=350;
    int width=wide?86:78;
    int x=right-width/2;
    int lines=wide?3:1;
    int height=32+lines*12;
    cut(right-width,32,width,height,ink);
    hit(x,32+height/2,width,height,Scores);
    icon(3,x-29,40,11);text("SCORES >",x+7,40,1,gold);
    for(int i=0;i<lines;i++){
        int id=order[i];
        label(id,x-12,54+i*12,.91f,wormColor(id));
        number(snakes[id].score,x+24,54+i*12,.94f,white,width-54);
    }
    int bottom=54+lines*12;
    text("RANK",x-27,bottom,.8f,accent);
    number(rank[0],x-5,bottom,.85f,accent,21);text("/",x+10,bottom,.85f);
    number(players,x+26,bottom,.85f,white,23);
    int size=wide?57:43;
    int mx=10,my=34;
    frameBox(mx,my,size,size,ink,edgeColor);
    float scale=(size-6)/float(extent);
    for(int i=1;i<players;i++){
        Worm &w=snakes[i];
        if(w.n)rect(mx+3+w.pos[0].x*scale,my+3+w.pos[0].y*scale,1.2f,1.2f,0xe3deff,.7f);
    }
    Vec h=snakes[0].pos[0];
    ball(mx+3+h.x*scale,my+3+h.y*scale,2.4f,accent);
    cut(7,H-29,121,18,ink);
    button(Special,W-43,H-20,65,23,"BOOST",boost);
    text("SIZE",24,H-20,1.2f);number(snakes[0].n,52,H-20,1.2f,accent);
    text("K.O.",83,H-20,1.15f);number(kills,110,H-20,1.15f,gold,28);
}
void arenaView(){
    using namespace arena;
    float z=max(1.f,min(W,H-38)/230.f)*zoom;
    Vec head=snakes[0].pos[0];
    float x=CX-head.x*z,y=CY-head.y*z;
    float span=extent*z;
    shade(ink,.8f);
    projecting=save.viewMode;
    floorTiles(save.map,x,y,span,span,128,128);
    rect(x,y,span,2,0xff6666);rect(x,y+span,span,2,0xff6666);
    rect(x,y,2,span,0xff6666);rect(x+span,y,2,span,0xff6666);
    Vec low=view.local(0,0),high=view.local(1,1);
    if(projecting){
        low.y=CY+(low.y-CY)/pitchCos;high.y=CY+(high.y-CY)/pitchCos;
    }
    float rangeX=max(CX-low.x,high.x-CX),rangeY=max(CY-low.y,high.y-CY);
    near(head,(max(rangeX,rangeY)+18)/z,[&](int b){
        for(int f=foodHead[b]-1;f>=0&&count<1700;f=foodNext[f]-1){
            Vec p=food[f];fruit(0,x+p.x*z,y+p.y*z,6.5f*z);
        }
    });
    sparkle(x,y,z);
    int botDrawLimit=projecting&&!squareSnake()&&!isLowPoly()?2100:2400;
    for(int j=players-1;j>=0;--j){
        // Reserve room for the player, 1000 minimap markers and HUD controls.
        auto &w=snakes[j];if(!w.n||(j&&count>botDrawLimit))continue;
        Vec d=w.pos[0]-head;
        if(absf(d.x)>rangeX/z+7*w.n+20||absf(d.y)>rangeY/z+7*w.n+20)continue;
        float bodyZ=z*bodyScale(w.n);
        int skin=j?(save.viewMode?j%skinCount:0):save.skin;
        int color=j?wormColor(j):playerColor(save.map);
        bool square=j?projecting&&squareSnake():squareSnake();
        if(projecting&&!square&&!isLowPoly()){
            auto point=[&](int i){return Vec{x,y}+w.pos[i]*z;};
            if(w.fast)glow(point(0).x,point(0).y,12*z,color,.52f);
            snake3d::sweep(w.n,point,w.heading,9.5f*bodyZ,skin,color,screen==Playing);
            continue;
        }
        for(int i=w.n-1;i>=0;i--){
            float a=x+w.pos[i].x*z,b=y+w.pos[i].y*z;
            if(a<low.x-25||b<low.y-25||a>high.x+25||b>high.y+25)continue;
            if(!isLowPoly()&&((projecting&&!i&&save.map!=KoiGarden)||w.fast))glow(a,b,12*z,color,.52f);
            Vec dir=i?w.pos[i-1]-w.pos[min(i+1,w.n-1)]:w.heading;
            if(dir.len2()<.001f)dir=w.heading;
            dir=dir.unit();
            int role=part(i,w.n);
            if(isLowPoly()){
                lowpoly::segment(a,b,(i?9.f:10.5f)*bodyZ,dir,square?squareChoice:skin,role,color);
            }else if(square){
                quad(a-6*bodyZ,b-6*bodyZ,12*bodyZ,12*bodyZ,dir.x,dir.y,-26,4*save.map+role,color);
            }else{
                if(!j&&!i)tongue(a,b,11.f*bodyZ,dir);
                pixelSegment(a,b,(i?8.55f:11.f)*bodyZ,dir,skin,role,color);
            }
            if(!i){
                float ly=(projecting?screenY(b)-3*z:b)-11*z;
                projecting=false;
                bool underMap=a<90&&ly<102,underScores=a>W-115&&ly<107;
                if(j&&a>=22&&a<=W-22&&ly>=34&&ly<H-40&&!underMap&&!underScores)
                    label(j,a,ly,.88f,color);
                projecting=save.viewMode;
            }
        }
    }
    if(shake)vfx::impact(CX,CY,10*z,shake);
    if(projecting)screenRaster(x,y,span,span,128,128);
    projecting=false;
    arenaHud();
}
void revival(){
    int price=grid::rewindPrice();
    bool enough=save.coins>=price;
    frameBox(CX-89,CY-86,178,172,panel,edgeColor);
    text("REWIND?",CX,CY-67,2,gold);
    text("SCORE",CX-38,CY-44,1.1f);
    number(sessionScore,CX-38,CY-29,1.35f,accent);
    text("WALLET",CX+38,CY-44,1.1f);
    number(save.coins,CX+38,CY-29,1.35f,gold);
    if(freeRewind)button(Special,CX-38,CY+6,67,24,"FREE",true,8,1.15f);
    int x=CX+(freeRewind?36:0),w=freeRewind?71:142;
    if(enough)button(PayRewind,x,CY+6,w,24,nullptr,!freeRewind);
    else frameBox(x-w/2,CY-6,w,24,ink,edgeColor);
    int color=!enough?lavender:freeRewind?white:ink;
    if(!freeRewind)text(enough?"REWIND":"NEED",x-23,CY+6,1.25f,color,false);
    currency(x+(freeRewind?-20:13),CY+6,14);
    number(price,x+(freeRewind?8:42),CY+6,1.3f,color,35);
    button(Restart,CX,CY+36,142,21,"RESTART",!enough&&!freeRewind);
    button(Leave,CX,CY+63,142,20,"HOME",false,11);
}
void overlay(){
    bool paused=screen==Pause;
    shade(ink,.52f);
    if(grid::offerRewind()){revival();return;}
    frameBox(CX-89,CY-86,178,172,panel,edgeColor);
    if(paused)button(OpenOptions,CX+70,CY-66,19,18,nullptr,false,35);
    text(paused?"PAUSED":screen==Won?"CLEARED":"GAME OVER",CX,CY-65,2,paused?white:gold);
    text("SCORE",CX-32,CY-38,1.25f);number(sessionScore,CX-32,CY-20,1.5f,accent);
    text("FOOD",CX+32,CY-38,1.25f);number(eaten,CX+32,CY-20,1.5f,gold);
    if(paused&&!save.mode)button(Resume,CX,CY+7,142,23,"RESUME",true);
    if(save.mode){
        if(paused){
            button(Resume,CX-37,CY+7,68,23,"RESUME",true,-1,1.25f);
            button(Scores,CX+37,CY+7,68,23,"SCORES",false,-1,1.25f);
        }else button(Scores,CX,CY+7,142,23,"SCORES",false,3);
    }
    button(Restart,CX,CY+36,142,21,"RESTART",!paused);
    button(Leave,CX,CY+63,142,20,"HOME",false,11);
}
#include "menu3d.hpp"
void gameHud(){
    const bool compact=W<320;
    const int rate=save.mode?1:grid::scoreRate();
    const int left=compact?5:8,foodWidth=compact?43:52;
    const int badgeWidth=compact?32:44;
    const int width=foodWidth+(rate>1?badgeWidth:0);
    // The fruit total and points per fruit share a single silhouette.
    cut(left,5,width,20,ink);
    if(save.viewMode){
        if(save.map==KoiGarden&&!isLowPoly())cut(left+2,7,16,16,0xcdec87);
        sceneTile(save.map,-33,left+2,7,16,16,1,1);
    }else currency(left+10,15,compact?11:13);
    number(eaten,left+foodWidth/2+8,15,1.35f,white,foodWidth-20);
    if(rate>1){
        int x=left+foodWidth;
        cut(x,7,badgeWidth-2,16,save.viewMode?accent:gold);
        multiplier(rate,x+(badgeWidth-2)*.5f,15,1.35f,ink,1,badgeWidth-6);
    }
    const int half=compact?34:48;
    cut(CX-half,4,half*2,22,ink);
    number(sessionScore,CX,15,1.95f,white,half*2-8);
    button(PauseGame,W-18,15,20,18,nullptr,false,10);
    button(OpenOptions,W-44,15,20,18,nullptr,false,35);
}
#include "gift_view.hpp"
void paint(){
    paintedScreen=screen;paintedMode=save.mode;
    count=nHits=0;selectPalette();
    pitchCos=isLowPoly()?(save.mode?.82f:.76f):save.mode?.82f:1.f;
    if(screen==Home&&save.viewMode){menu3d::home();homeVersion();return;}
    if(!save.viewMode)landscape();
    else if(screen==Options||screen==Players||screen==Help||screen==Credits||screen==Achievements||screen==Missions||screen==Standings||screen==Shop)
        menu3d::backdrop();
    if(screen==Home){home();homeVersion();return;}
    if(screen==Players){users::popup();return;}
    if(screen==Options){options::popup();return;}
    if(screen==Standings){standings();return;}
    if(screen==Shop){shop();return;}
    if(screen==Help){help();return;}
    if(screen==Credits){credits();return;}
    if(screen==Achievements){achievements();return;}
    if(screen==Missions){missions();return;}
    if(save.viewMode)menu3d::backdrop();
    else shade(ink,.55f);
    if(save.mode)arenaView();else board();
    gameHud();
    if(!save.mode&&controlMode()==Pad&&(screen==Ready||screen==Playing))directionPad();
    if(bonus){
        cut(CX-60,29,120,unlockedMap>=0?30:16,ink);
        icon(3,CX-49,37,12);text("QUEST +",CX-12,37,1,gold);number(reward,CX+18,37,1,gold);
        currency(CX+37,37,12);
        if(unlockedMap>=0){
            icon(36+clamp((2200-bonus)/95,0,7),CX-46,51,14);
            text("OPEN",CX-26,51,1,white);
            text(mapName(unlockedMap),CX+22,51,1,accent);
        }
    }
    bool showingGift=!save.mode&&(screen==Ready||screen==Playing)&&grid::gift::age<grid::gift::end;
    if(showingGift)giftView::draw();
    if((screen==Ready&&!showingGift)||screen==Reversing){
        int promptY=isLowPoly()&&!save.mode&&screen==Ready&&controlMode()==Swipe?H-17:CY+35;
        if(!save.mode&&controlMode()==Pad&&screen==Ready)promptY=CY-37;
        if(!save.mode&&screen==Ready&&absf(touchHead.y-promptY)<24)
            promptY=touchHead.y>CY?CY-37:CY+35;
        const char *prompt=controlMode()==Pad?"PRESS A D-PAD ARROW":
            controlMode()==Tap?"TAP EITHER SIDE OF HEAD":"SWIPE OR ARROWS TO MOVE";
        int promptX=CX,promptWidth=178;
        if(padLayout()&&screen==Ready){
            bool side=W>H;
            promptX-=side?64:0;
            promptY=CY-(side?0:64);
            if(absf(touchHead.y-promptY)<24)promptY+=touchHead.y>promptY?-28:28;
            promptY=clamp(promptY,52,H-50-(side?0:128));
            promptWidth=min(178,(side?W-128:W)-20);
        }
        cut(promptX-promptWidth*.5f,promptY-11,promptWidth,23,ink);
        text(screen==Reversing?"REWINDING...":save.mode?"DRAG OR ARROWS TO STEER":prompt,
             promptX,promptY,min(1.15f,(promptWidth-8.f)/(length(prompt)*6-1)),accent);
    }
    if(showingImpact()){nHits=0;return;}
    if(screen==Pause||screen==Dead||screen==Won){nHits=0;overlay();}
}
