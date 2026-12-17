// Dedicated home screen for 3D. All decoration is independent of the game RNG.
namespace menu3d {
void sprite(int id,float x,float y,float w){
    if(isLowPoly()){
        if(!id)currency(x,y,w*.7f);
        else icon(id==1?35:id==3?7:questIcon,x,y,w*.72f,white);
        return;
    }
    quad(x-w*.5f,y-w*.375f,w,w*.75f,512+32*id,488,32,24,id==1||id==4?white:accent);
}
void plate(int x,int y,int w,int h,bool on=false){
    int a=x-w/2,b=y-h/2;
    solidPanel(a,b,w,h,on?buttonShadow:panel,on?1.2f:1);
}
void backdrop(){
    Vec origin=view.local(0,0);
    float width=1/view.sx,height=1/view.sy;

    if(isLowPoly())lowpoly::backdrop(uiMap,origin.x,origin.y,width,height);
    else if(uiMap>=mapCount)premiumBackground(uiMap-mapCount,origin.x,origin.y,width,height);
    else mapBackground(uiMap,origin.x,origin.y,width,height);
}
void toggle(int id,int x,int y,int w,const char* label,bool selected){
    plate(x,y,w,20,selected);
    text(label,x,y,1.1f,selected?accent:white);
    hit(x,y,w+3,24,id);
}
void preview(int x,int y){
    if(isLowPoly()){
        lowpoly::backdrop(uiMap,x-56,y-27,112,54);
        plate(x,y-14,96,15);
        text(themeName(uiMap+1),x,y-14,1.04f,white,false);
        lowpoly::snakePose(0,x-7,y+7,12,accent);
        lowpoly::token(0,x+34,y+6,16,0xffb17a);
        return;
    }
    if(uiMap>=mapCount)premiumBackground(uiMap-mapCount,x-56,y-27,112,54);
    else mapBackground(uiMap,x-56,y-27,112,54);
    plate(x,y-13,98,15);
    text(themeName(uiMap+1),x,y-13,1.04f,white);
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
    sceneTile(uiMap>=mapCount?save.map:uiMap,-33,foodX-8,foodY-8,16,16,1,1);
}
// Chiseled letter faces, in a 10 by 14 grid. Build the lower edge first.
void letter(char glyph,float x,float y,float scale,int color){
    auto point=[&](float u,float v){return Vec{x+(u+.10f*(7-v))*scale,y+v*scale};};
    auto stroke=[&](float l,float t,float r,float b){
        lowpoly::patch(point(l,t),point(r,t),point(r,b),point(l,b),color);
    };
    auto diagonal=[&](float start,float end,float top,float bottom,float width){
        lowpoly::patch(point(start,top),point(start+width,top),point(end+width,bottom),point(end,bottom),color);
    };
    auto corner=[&](float u,float v,float dx,float dy){
        lowpoly::face(point(u,v),point(u+dx,v),point(u,v+dy),color);
    };
    switch(glyph){
    case 'P':
        stroke(0,0,3.4f,14);stroke(3.4f,0,8,3);stroke(3.4f,6,8,9);
        stroke(6.7f,3,8,6);stroke(8,2,10,7);corner(8,2,2,-2);corner(8,7,2,2);
        break;
    case 'O':case 'C':
        stroke(0,2,3.4f,12);stroke(2,0,8,3);stroke(2,11,8,14);
        corner(2,2,-2,-2);corner(2,12,-2,2);corner(8,2,2,-2);corner(8,12,2,2);
        stroke(6.6f,2,10,5);stroke(6.6f,9,10,12);
        if(glyph=='O')stroke(6.6f,5,10,9);
        break;
    case 'K':
        stroke(0,0,3.4f,14);diagonal(6.5f,2,0,7.5f,3.8f);diagonal(2,6.5f,6.5f,14,3.8f);
        break;
    case 'E':
        stroke(0,0,3.4f,14);stroke(3,0,9.8f,3);stroke(3,5.5f,8.4f,8.5f);stroke(3,11,9.8f,14);
        break;
    case 'T':
        stroke(0,0,10,3.2f);stroke(3.2f,3,6.8f,14);
        break;
    case 'S':
        stroke(2,0,10,3);stroke(0,2,3.4f,6);corner(2,2,-2,-2);
        lowpoly::patch(point(0,3.45f),point(10,7.1f),point(10,10.2f),point(0,6.55f),color);
        stroke(6.6f,7,10,12);corner(8,12,2,2);stroke(0,11,8,14);
        break;
    case 'N':
        stroke(0,0,3,14);stroke(7,0,10,14);diagonal(0,7,0,14,3);
        break;
    case 'A':
        diagonal(2.4f,-.3f,0,14,3.3f);diagonal(4.3f,7,0,14,3.3f);stroke(2,8,8,10.8f);
        break;
    }
}
void islandTitle(int x,int y,float width,bool singleLine){
    const char *words[]={"POCKET","SNAKE"};
    for(int line=0;line<2;line++){
        const char *word=words[line];
        float scale=width/(singleLine?128.f:length(word)*11.4f-1.4f);
        float top=singleLine?y-7*scale:y-width*.10f+line*width*.239f;
        float left=x-width*.5f+(singleLine&&line?72*scale:0);
        for(int layer=2;layer>=0;--layer){
            int color=layer==2?ink:layer==1?(line?0xd58331:0x8cb6ac):line?accent:white;
            for(int i=0;word[i];i++)
                letter(word[i],left+11.4f*i*scale,top+layer*scale*.68f,scale,color);
        }
    }
}
void islandMenu(){
    bool wide=W>=370;
    bool compact=!wide&&H<402;
    int x=wide?int(W*.225f):CX;
    int row=wide?CY+3:H-(compact?134:145);
    int titleY=wide?row-83:50;
    float titleWidth=wide?min(145.f,W*.37f):compact?min(210.f,W*.80f):min(135.f,W*.50f);
    float top=compact?74:titleY+titleWidth*.44f+6;
    float bottom=row-16;
    float size=wide?min((W-x-93)/13.6f,(H-53)/10.6f):min((W-6)/13.6f,(bottom-top)/9.8f);
    float centerX=wide?(W+x+93)*.5f:float(CX);
    float centerY=wide?CY+17.f:(top+bottom)*.5f+size*.31f;
    lowpoly::showcase({centerX,centerY},size);
    islandTitle(x,titleY,titleWidth,compact);
    plate(x,row,160,23);
    text("<",x-70,row,1.35f,accent,false);
    text(">",x+70,row,1.35f,accent,false);
    text(save.mode?"ARENA":"REWIND",x,row,1.52f,white,false);
    hit(x,row,164,24,Mode);
    int choices=save.mode?3:2;
    for(int i=0;i<choices;i++){
        bool active=save.mode?save.difficulty==i:save.smooth==i;
        int cx=x+(choices==3?(i-1)*55:i?41:-41);
        int width=choices==3?50:78;
        lowpoly::bevel(cx-width*.5f,row+16,width,19,active?0xe3edce:panel);
        text(save.mode?arena::levels[i]:i?"SMOOTH":"CLASSIC",cx,row+25,1.07f,active?ink:white,false);
        hit(cx,row+25,width+2,21,save.mode?Easy+i:Classic+i);
    }
    int playY=row+60;
    lowpoly::bevel(x-80,playY-18,160,36,accent);
    lowpoly::token(19,x-30,playY-1,19,ink);
    text("PLAY",x+9,playY-1,1.95f,ink,false);
    hit(x,playY,164,38,Start);
    for(int i=0;i<2;i++){
        int cx=x+(i?41:-41);
        plate(cx,row+95,78,23);
        icon(i?7:questIcon,cx-24,row+94,17,accent);
        text(i?"SHOP":"QUESTS",cx+8,row+94,1.12f,white,false);
        hit(cx,row+95,80,25,i?Store:Goals);
    }
    if(!save.mode&&challenge().active)text(challenges[challenge().active].name,x,row+118,1,white);
    else{
        text("BEST",x-21,row+118,1.05f,white);
        number(save.record[save.mode],x+17,row+118,1.14f,accent,42);
    }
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
    if(isLowPoly())icon(6,W-19,18,17,white);
    else text("?",W-19,18,1.7f,white);
    hit(W-19,18,29,26,Guide);
    if(isLowPoly()){islandMenu();return;}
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
}
}
