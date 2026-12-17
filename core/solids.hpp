// The floor projects (x,y,z) to (x, y*cos(theta)-z*sin(theta)).
// Heights here are expressed in equivalent floor units before projection.
void shadow(float x,float y,float r){
    quad(x-r,y-r*.55f,2.25f*r,1.45f*r,0,0,-3,0,0x02011b,.63f);
}
int skinColor(int id,int map=save.map){
    return id?skins[id].color:isLowPoly()?lowpoly::styles[map].snake:save.viewMode?displays[map].snake:accent;
}
int playerColor(int map){
    return skinColor(squareSnake()?0:save.skin,map);
}
void pixelSegment(float x,float y,float size,Vec dir,int skin,int role,int color){
    if(dir.len2()<.001f)dir={1,0};
    dir=dir.unit();
    float w=size*1.25f;
    quad(x-w*.5f,y-w*.5f,w,w,dir.x,dir.y,-20,4*skin+role,color);
}
// The fork follows the snout, even when the player steers diagonally in Arena.
// These are purely cosmetic pixels outside the head's collision area.
void tongue(float x,float y,float size,Vec forward){
    int cycle=timeMs%1160;
    if(screen!=Playing||cycle>=320)return;
    int reach=cycle<60||cycle>=260?2:cycle<120||cycle>=200?3:4;
    float unit=size/16;
    Vec side={-forward.y,forward.x};
    auto dot=[&](int along,float across){
        Vec p=Vec{x,y}+(forward*along+side*across)*unit;
        rect(p.x-unit*.625f,p.y-unit*.625f,unit*1.25f,unit*1.25f,0xff5673);
    };
    for(int i=0;i<reach;i++)dot(8+i,0);
    dot(8+reach,1.25f);dot(8+reach,-1.25f);
}
int part(int i,int n){return !i?1:i==n-1?2:i%2?3:0;}
void skinPose(int id,int x,int y){
    quad(x-52,y-24,104,48,512+52*id,464,-22,id*4,skinColor(id));
}
#include "snake3d.hpp"
#include "track.hpp"

void raisedBlock(float x,float y,float w,float h,float rise,int map){
    if(isLowPoly()){
        rect(x+rise*.3f,y+rise*.15f,w,h,ink,.45f);
        lowpoly::bevel(x,y-rise*.35f,w,h,lowpoly::styles[map].wall);
        return;
    }
    const auto &s=displays[map];
    rect(x+rise*.44f,y+rise*.4f,w,h,palettes[map].deep,.45f);
    rect(x,y+h-rise,w,rise,s.side);
    rect(x,y+h-.75f,w,.75f,palettes[map].deep,.6f);
    sceneTile(map,-32,x,y-rise,w,h,max(1.f,w/(rise*2.5f)),max(1.f,h/(rise*2.5f)));
}
void screenRaster(float x,float y,float w,float h,float cols,float rows){
    sceneTile(save.map,-34,x,y,w,h,cols,rows);
}
void squarePose(int id,float x,float y){
    int color=save.viewMode?displays[id].snake:accent;
    for(int pass=save.viewMode?0:1;pass<2;pass++)for(int i=0;i<7;i++){
        int a=i<=2?Right:i==3?Up:Right;
        int b=i<2?Right:i==2?Up:Right;
        float px=x-36+(i<3?i:i-1)*11,py=y+(i<3?6:-5);
        trackCell(px,py+(pass?0:2),11,a,b,6-i,6,id,color,pass?-24:-27);
    }
}
void skinPreview(int x,int y){
    if(save.viewMode)sceneTile(save.map,-30,x-56,y-27,112,54,10,5);
    if(isLowPoly())lowpoly::snakePose(choice,x,y-3,15,skinColor(isSquareChoice()?0:choice));
    else if(isSquareChoice())squarePose(save.map,x+8,y);
    else if(save.viewMode)snake3d::preview(choice,x,y);
    else skinPose(choice,x,y);
    if(save.viewMode)screenRaster(x-56,y-27,112,54,10,5);
}
void mapSample(int id,int x,int y){
    sceneTile(id,-30,x-56,y-27,112,54,10,5);
    if(isLowPoly()){
        lowpoly::snakePose(squareSnake()?squareChoice:save.skin,x-12,y+3,12,playerColor(id));
        raisedBlock(x+34,y+8,12,12,3,id);
    }else if(squareSnake())squarePose(id,x,y);
    else snake3d::preview(save.skin,x-12,y+4,.75f,id);
    sceneTile(id,-33,x+31,y-13,16,16,1,1);
    sceneTile(id,-34,x-56,y-27,112,54,10,5);
}
