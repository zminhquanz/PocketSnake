namespace options {
// One tile at two scales. The opaque edge isolates the light from the selected fill.
void touchIcon(int mode,float x,float y,float s){
    constexpr int cyan=0x65ffff,teal=0x037f89,deep=0x031422;
    y-=s;
    glow(x,y+s,8*s,0x00edff,.55f);
    for(int row=-5;row<=5;row++){
        float half=(8-absf(row)*1.25f)*s;
        rect(x-half,y+(row-.5f)*s,2*half,3*s,deep);
        rect(x-half,y+(row-.5f)*s,2*half,1.05f*s,teal);
        rect(x-half+s,y+(row-.5f)*s,2*(half-s),1.05f*s,0x073446);
    }
    glow(x,y,5*s,0x00faff,.65f);
    if(mode==Swipe){
        rect(x-5*s,y-s,7*s,2*s,cyan);
        for(int i=0;i<3;i++){
            float at=x+(1+i)*s;
            rect(at,y-(3-i)*s,2*s,(6-2*i)*s,cyan);
        }
    }else if(mode==Pad){
        for(int d=Up;d<=Left;d++){
            float a=x+3.4f*s*dx[d],b=y+2.4f*s*dy[d];
            ball(a,b,1.85f*s,cyan);
            ball(a,b,.84f*s,deep);
        }
    }else{
        ball(x,y,4*s,cyan);
        ball(x,y,2.7f*s,deep);
        ball(x,y,1.35f*s,cyan);
    }
}
void channel(int x,int y,bool music){
    bool on=!save.mute&&!(music?save.musicOff:save.sfxOff);
    int level=music?save.musicVolume:save.sfxVolume;
    icon(music?34:on?4:5,x-76,y,13,on?accent:lavender);
    text(music?"MUSIC":"SFX",x-(music?46:53),y,1.3f);
    button(music?MusicSwitch:SfxSwitch,x+64,y,42,15,on?"ON":"OFF",on,-1,1.08f);
    int start=x+trackLeft,fill=level*trackWidth/100;
    y+=save.viewMode?18:19;
    hit(start+trackWidth/2,y,trackWidth+16,save.viewMode?16:19,music?MusicVolume:SfxVolume);
    rect(start-2,y-4,trackWidth+4,8,ink);
    rect(start,y-2,trackWidth,4,edgeColor);
    if(fill)rect(start,y-2,fill,4,on?accent:lavender);
    if(save.viewMode)solidPanel(start+fill-3,y-5,6,10,on?white:lavender,.8f);
    else{
        rect(start+fill-5,y-7,10,14,ink);
        rect(start+fill-3,y-5,6,10,on?white:lavender);
    }
    number(level,x+67,y,1.15f,on?white:lavender);
    rect(x+81,y-3,2,2,lavender);rect(x+86,y+2,2,2,lavender);
    text("/",x+84,y,.87f,lavender,false);
}
void popup(){
    int x=CX,y=CY;
    shade(ink,.58f);
    frameBox(x-104,y-122,208,244,panel,edgeColor);
    if(touchPanel){
        text("REWIND TOUCH",x,y-97,1.8f,gold);
        constexpr const char* names[]={"SWIPE","D-PAD","TAP"};
        constexpr const char* help[]={"SWIPE IN FOUR DIRECTIONS","PRESS AN ARROW TO TURN","TAP EITHER SIDE OF HEAD"};
        for(int i=0;i<3;i++){
            if(i==Pad&&!androidInput)continue;
            int row=androidInput?y-56+44*i:y-28+28*i;
            button(PickSwipe+i,x,row,158,32,names[i],controlMode()==i);
            touchIcon(i,x-49,row,2);
        }
        text(help[controlMode()],x,y+69,1.1f,lavender);
        button(Return,x,y+104,144,18,"BACK",true);
        return;
    }
    if(populationPanel){
        text("ARENA BOTS",x,y-99,1.8f,gold);
        for(int i=0;i<4;i++){
            int row=y-62+i*31;
            button(PopulationAuto+i,x-25,row,113,23,arena::populationNames[i],populationMode()==i);
            number(i?arena::populations[i]:arena::autoBots,x+65,row,1.3f,white,40);
        }
        text("APPLIES NEXT MATCH",x,y+64,1.1f,lavender);
        text("AUTO ADAPTS WHILE PLAYING",x,y+80,1,lavender);
        button(Return,x,y+104,144,18,"BACK",true);
        return;
    }
    if(list){
        text("MUSIC TRACK",x-9,y-109,1.36f,gold);
        if(save.viewMode)button(Back,x+84,y-109,18,16,"X",false,-1,1.25f);
        else{text("X",x+84,y-109,1.25f);hit(x+84,y-109,24,18,Back);}
        for(int i=0;i<trackCount;i++){
            int row=y-(save.viewMode?87:91)+i*17;
            bool active=cursor==i;
            if(save.viewMode)solidPanel(x-94,row-7,188,13,active?accent:ink,.7f);
            else rect(x-94,row-8,188,16,active?accent:ink,active?1.f:i%2?.48f:.75f);
            if(save.song==i)icon(34,x-80,row,11,active?ink:accent);
            text(trackNames[i],x,row,1.15f,active?ink:white,!active);
            if(active)text("<",x+81,row,1,ink,false);
            hit(x,row,188,17,PickTrack+i);
        }
        return;
    }
    icon(35,x-51,y-109,15,accent);text("OPTIONS",x+6,y-109,1.85f,gold);
    constexpr int flat[]={-87,-68,-48,-26,-7,15,41,65,104};
    constexpr int depth[]={-91,-73,-51,-27,-9,21,45,69,104};
    static_assert(sizeof(flat)/sizeof(flat[0])==rows&&sizeof(flat)==sizeof(depth));
    const int *rowY=save.viewMode?depth:flat;
    int song=y+rowY[2],rotation=y+rowY[5],camera=y+rowY[6],api=y+rowY[7];
    cut(x-94,y+rowY[0]-10,188,rowY[2]-rowY[0]+21,ink);
    channel(x,y+rowY[0],true);
    button(SongList,x,song,166,save.viewMode?15:17,nullptr);
    icon(34,x-69,song,12,accent);
    text(trackNames[save.song],x,song,1.1f);
    for(int i=0;i<5;i++)rect(x+65+i,song-2+i,9-i*2,1,accent);
    cut(x-94,y+rowY[3]-10,188,rowY[4]-rowY[3]+19,ink);
    channel(x,y+rowY[3],false);
    auto selector=[&](int at,const char *label,const char *value,int prev,int next){
        text(label,x-56,at,1);
        button(prev,x-11,at,14,17,"<",false,-1,1.1f);
        button(next,x+84,at,14,17,">",false,-1,1.1f);
        if(save.viewMode)solidPanel(x+7,at-8,60,17,ink,.7f);
        text(value,x+37,at,min(1.06f,54.f/(length(value)*6-1)),accent);
        hit(x+37,at,60,18,next);
    };
    selector(rotation,"ORIENTATION",orientation()==1?"LANDSCAPE":orientation()==2?"PORTRAIT":"AUTO",PrevOrientation,NextOrientation);
    text("VIEW",x-64,camera,1.15f);
    button(View2D,x-18,camera,30,17,"2D",save.viewMode==FlatView,-1,1.17f);
    button(View3D,x+17,camera,30,17,"3D",save.viewMode==DepthView,-1,1.17f);
    button(ViewLowPoly,x+67,camera,60,17,"LOW-POLY",isLowPoly(),-1,1.12f);
    text("API",x-67,api,1.15f);
    button(UseGL,x-6,api,57,17,"WEBGL 2",active==1,-1,1.05f);
    button(UseGPU,x+60,api,57,17,"WEBGPU",active==2,-1,1.05f);
    const char* status=request?"SWITCHING...":failed==2?"WEBGPU UNAVAILABLE":
        failed==1?"GL UNAVAILABLE":active==2?(platform?"WGPU NATIVE":"ACTIVE / WEBGPU"):
        platform==1?"NATIVE / OPENGL 3.3":platform==2?"NATIVE / OPENGL ES 3.0":"ACTIVE / WEBGL 2";
    text(status,x,y+(save.viewMode?87:84),1,failed?gold:lavender);
    button(OpenTouch,x-65,y+104,57,18,"TOUCH",false,-1,1.14f);
    button(Return,x,y+104,57,18,"DONE",true,-1,1.18f);
    button(OpenArenaSettings,x+65,y+104,57,18,"ARENA",false,-1,1.14f);
    text(">",x-98,y+rowY[focus],.9f,gold);
}
}
