namespace options {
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
    button(Return,x-26,y+104,92,18,"DONE",true,-1,1.24f);
    button(OpenArenaSettings,x+62,y+104,65,18,"ARENA",false,-1,1.14f);
    text(">",x-98,y+rowY[focus],.9f,gold);
}
}
