namespace lowpoly {
// Menu colors apply to the scenery independently of the equipped board.
struct Style {int world,floor,wall,snake,food,accent;};
constexpr Style styles[]={
    {0x32778a,0xdbe5a8,0x9cbd6a,0x70be31,0xf55136,0xffca54},
    {0x477fac,0x9cded6,0x62ada1,0x3169bc,0xff683d,0x8cf5de},
    {0x915d59,0xf0cb91,0xc1865f,0x885089,0xd83143,0xffbf5d},
    {0x335672,0x66a79b,0x357c79,0xc6fd52,0xff7955,0x9ff7c7},
    {0x5b9890,0xc3dba3,0x72b78e,0x218273,0xff506a,0xffbdb7},
    {0x7eb6ca,0xceecf1,0x80bdd4,0x407dcc,0xf56b36,0xa5eeff},
    {0x414579,0xafa5cf,0x7677a2,0x522e88,0xffc05a,0xddc3ff},
    {0xba6f4e,0,0,0,0,0xffd78b},
    {0x196284,0,0,0,0,0x7df2dc},
    {0x763f54,0,0,0,0,0xffb583},
};
static_assert(sizeof(styles)/sizeof(styles[0])==mapCount+premiumCount);

void backdrop(int id,float x,float y,float w,float h){
    quad(x,y,w,h,w/h,(timeMs%160000)*.001f,Landscape,id,styles[id].world);
}
void floor(int id,float x,float y,float w,float h,float cols,float rows){
    quad(x,y,w,h,cols,rows,Floor,id+(projecting&&!save.mode?10:0),styles[id].floor);
}
void bevel(float x,float y,float w,float h,int color){
    quad(x,y,w,h,w/h,h,Bevel,0,color);
}
void segment(float x,float y,float size,Vec direction,int skin,int role,int color){
    if(direction.len2()<.001f)direction={1,0};
    direction=direction.unit();
    float width=size*1.49f;
    quad(x-width*.5f,y-width*.5f,width,width,direction.x,direction.y,Segment,skin*4+role,color);
}
void token(int kind,float x,float y,float size,int color,float alpha=1){
    quad(x-size*.5f,y-size*.5f,size,size,0,0,Token,kind,color,alpha);
}
void pickup(int kind,float x,float y,float size,float opacity=1){
    token(kind,x,y,size*(kind?1.10f:1.18f),kind?powers[kind-1].light:styles[save.map].food,opacity);
    if(!kind)return;
    int glyph=kind==Paradise?8:powers[kind-1].icon;
    float d=size*.50f;
    quad(x-d*.5f,y-d*.5f-d*.12f,d,d,glyph<32?512+glyph*16:576+(glyph-32)*16,
         glyph<32?392:416,16,16,0xf8f4e8,opacity);
}
void snakePose(int skin,float x,float y,float size,int color){
    for(int i=6;i>=0;--i){
        float a=x+(3-i)*size*.75f,b=y+(i>3?1.f:0.f)*size*.65f;
        Vec direction=i==4?Vec{1,-1}:Vec{1,0};
        segment(a,b,size,direction,skin,i==0?1:i==6?2:i%2?3:0,color);
    }
}
}
#include "island.hpp"
void lowPolyPalette(){
    white=0xfffae9;
    ink=0x102c32;
    lavender=0xbad9cf;
    accent=lowpoly::styles[uiMap].accent;
    panel=0x20474a;
    edgeColor=0x45706b;
    buttonShadow=0x30635a;
}
