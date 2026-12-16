// Dedicated home screen for 3D. All decoration is independent of the game RNG.
namespace menu3d {
void sprite(int id,float x,float y,float w){
    quad(x-w*.5f,y-w*.375f,w,w*.75f,512+32*id,488,32,24,id==1||id==4?white:accent);
}
void plate(int x,int y,int w,int h,bool on=false){
    int a=x-w/2,b=y-h/2;
    cut(a,b+2,w,h+1,ink);
    cut(a,b,w,h,on?accent:edgeColor);
    cut(a+1,b+1,w-2,h-2,on?buttonShadow:panel);
    rect(a+3,b+1,w-6,.6f,white,on?.38f:.13f);
}
void backdrop(){
    Vec origin=view.local(0,0);
    float width=1/view.sx,height=1/view.sy;

    bool tall=width<height;
    float step=clamp((tall?width:height)/18.f,12.f,23.f);
    int col=int(.5f*width/step)+1,row=int(.5f*height/step)+1;
    sceneTile(uiMap,-31,origin.x,origin.y,width,height,width/step,height/step);
    shade(ink,uiMap==IceFloes?.36f:.16f);
    for(int i=-col;i<=col;i++)rect(CX+(i-.5f)*step,origin.y,.42f,height,edgeColor,uiMap==LunarBase?.12f:.31f);
    for(int j=-row;j<=row;j++)rect(origin.x,CY+(j-.5f)*step,width,.42f,edgeColor,uiMap==LunarBase?.12f:.31f);
    // A pair of opposed square trails follows the edges of the menu.
    // Reflect across the diagonal on phones to keep the play controls clear.
    for(int side=-1;side<=1;side+=2){
        // Leave space between the first visible bend and the profile strip.
        int flank=max(8,(tall?row:col)-(tall&&side<0?6:4));
        int bend=max(3,(tall?col:row)-5);
        auto cell=[&](int i,int j,float alpha,bool food=false){
            float x=CX+side*(tall?j:i)*step,y=CY+side*(tall?i:j)*step;
            float d=step*.94f,l=x-d/2,t=y-d/2;
            if(food){
                glow(x,y,step*1.45f,accent,.19f);
                sceneTile(uiMap,-33,l,t,d,d,1,1);
                return;
            }
            rect(l,t+1,d,d,buttonShadow,alpha);
            rect(l,t,d,d-1,accent,alpha*.77f);
            rect(l,t,d,1,white,alpha);
            rect(l,t,1,d-1,lavender,alpha);
        };
        float pulse=wave(timeMs,1800);
        for(int i=0;i<7;i++)cell(flank+3-i,bend,.08f+.04f*i);
        for(int j=bend-1;j>=1;j--)cell(flank-3,j,.33f);
        for(int i=0;i<=3;i++)cell(flank-3+i,0,.36f+.05f*i);
        for(int j=1;j<=bend;j++)cell(flank,-j,.53f+.22f*j/bend);
        cell(flank-1,-bend,.9f);
        cell(flank-2,-bend,.90f+.1f*pulse);
        cell(flank-4,-bend,1,true);
    }
}
void toggle(int id,int x,int y,int w,const char* label,bool selected){
    plate(x,y,w,20,selected);
    text(label,x,y,1.1f,selected?accent:white);
    hit(x,y,w+3,24,id);
}
void preview(int x,int y){
    sceneTile(uiMap,-31,x-56,y-27,112,54,10,5);
    plate(x,y-13,98,15);
    text(displays[uiMap].name,x,y-13,1.04f,white);
    plate(x,y+9,52,22,true);
    quad(x-9,y,18,18,960,448,-35,(timeMs%1800)*(6.283185307f/1800),accent);
    quad(x-4,y+4,10,10,920,448,32,32,0xffffff);
    sprite(4,x-39,y+9,22);sprite(3,x+39,y+9,22);
}
void title(int x,int y){
    float scale=min(.68f,(W-24)/264.f);
    float left=x-114*scale,top=y-33-106*scale;
    glow(x,top+47*scale,88*scale,accent,.26f);
    // Carry the original Pocket Snake lettering into the 3D menu.
    quad(left+2,top+4,228*scale,106*scale,512,256,228,106,ink,.82f);
    quad(left,top,228*scale,106*scale,512,256,228,106,0xffffff);
    float mascotX=x+87*scale,mascotY=top-2*scale+wave(timeMs,1900)*2;
    quad(mascotX,mascotY,39*scale,42*scale,512,416,27,29,0xffffff);
    float foodX=x-104*scale,foodY=top+28*scale;
    sceneTile(uiMap,-33,foodX-8,foodY-8,16,16,1,1);
}
void home(){
    backdrop();
    int x=CX,y=CY;
    // Top controls match the safe area on windowed and portrait displays.
    plate(34,18,56,22);
    sprite(0,18,18,24);
    number(save.coins,43,18,1.36f,white,31);
    int width=min(108,W-166),profileX=clamp(x,69+width/2,W-97-width/2);
    plate(profileX,18,width,22);
    users::avatar(users::current().avatar,profileX-width/2+12,18,16);
    const char* name=users::writeFailed?"SAVE FAILED":users::current().name.value;
    float nameWidth=length(name)*6-1;
    text(name,profileX+4,18,min(1.18f,(width-36.f)/nameWidth),white);
    text(">",profileX+width/2-9,18,1,accent);
    hit(profileX,18,width,26,OpenPlayers);
    plate(W-81,18,26,22);
    icon(3,W-81,18,17);
    hit(W-81,18,29,26,ShowAchievements);
    plate(W-50,18,26,22);
    sprite(1,W-50,18,30);
    hit(W-50,18,29,26,OpenOptions);
    plate(W-19,18,26,22);
    text("?",W-19,18,1.7f,white);
    hit(W-19,18,29,26,Guide);
    title(x,y);
    plate(x,y-18,168,24);
    text("<",x-72,y-18,1.44f,accent);text(">",x+72,y-18,1.44f,accent);
    if(!save.mode&&challenge().active){
        text("REWIND",x,y-23,1.18f,white);
        text(challenges[challenge().active].name,x,y-13,.92f,accent);
    }else text(save.mode?"ARENA":"REWIND",x,y-18,1.6f,white);
    hit(x,y-18,172,26,Mode);
    if(save.mode){
        for(int i=0;i<3;i++)toggle(Easy+i,x+58*(i-1),y+9,52,arena::levels[i],save.difficulty==i);
    }else{
        toggle(Classic,x-44,y+9,80,"CLASSIC",!save.smooth);
        toggle(Smooth,x+44,y+9,80,"SMOOTH",save.smooth);
    }
    int py=y+58;
    for(int i=0;i<2;i++){
        int bx=x+(i?72:-72);
        plate(bx,py,52,48);
        if(i)sprite(3,bx,py-6,38);
        else icon(questIcon,bx,py-6,24);
        text(i?"SHOP":"QUESTS",bx,py+13,1.06f,white);
        hit(bx,py,56,52,i?Store:Goals);
    }
    plate(x,py,76,60,true);
    // Rotate just the outer gradient. The play triangle stays centered.
    float angle=(timeMs%1800)*(6.283185307f/1800);
    quad(x-19,py-25,38,38,960,448,-35,angle,accent);
    quad(x-8,py-16,20,20,920,448,32,32,0xffffff);
    text("PLAY",x,py+21,1.24f,white);
    hit(x,py,82,66,Start);
    cut(x-61,y+98,122,20,ink);
    text("BEST",x-30,y+108,1.16f,accent);
    number(save.record[save.mode],x+21,y+108,1.24f,white,62);
    hit(x,y+108,122,22,ShowAchievements);
}
}
