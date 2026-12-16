namespace options {
Screen previous;
// Keep graphics preferences device-local and separate from progress.
// 1 = GL family, 2 = WebGPU. Only the host can confirm a working renderer.
int platform,active=1,request,failed;
API(renderer) void renderer(int host,int current,int unavailable){
    platform=host;active=current;failed=unavailable;request=0;
}
bool list,populationPanel;
int cursor,drag,focus;
constexpr int actions[]={MusicSwitch,MusicVolume,SongList,SfxSwitch,SfxVolume,NextTheme,NextOrientation,View2D,UseGL,Return};
constexpr int rows=sizeof(actions)/sizeof(actions[0]);
constexpr int trackLeft=-81,trackWidth=124;
void open(){
    previous=screen;screen=Options;list=populationPanel=false;drag=held=boost=0;steering=false;
    focus=rows-1;cue(SButton);
}
int &volume(int action){return action==MusicVolume?save.musicVolume:save.sfxVolume;}
void slide(float x,bool end){
    int &v=volume(drag);
    v=clamp(int((x-CX-trackLeft)*100/trackWidth+.5f),0,100);
    if(end){
        if(drag==SfxVolume)cue(SFruit);
        drag=0;
    }
}
void moveFocus(int step){
    do{focus=(focus+step+rows)%rows;}while(!save.threeD&&actions[focus]==NextTheme);
}
void handle(int a){
    drag=0;
    if(a==OpenArenaSettings){populationPanel=true;return;}
    if(populationPanel){
        if(a>=PopulationAuto&&a<=PopulationHigh)populationMode()=a-PopulationAuto;
        if(a==Left||a==Right)populationMode()=clamp(populationMode()+(a==Left?-1:1),0,3);
        if(a==Back||a==Return||a==Enter)populationPanel=false;
        return;
    }
    if(list){
        if(a==Up||a==Left)cursor=(cursor+trackCount-1)%trackCount;
        if(a==Down||a==Right||a==Tab)cursor=(cursor+1)%trackCount;
        if(a==Back||a==OpenOptions||a==PauseGame)list=false;
        if(a==Enter||(a>=PickTrack&&a<PickTrack+trackCount)){
            save.song=a==Enter?cursor:a-PickTrack;list=false;cue(SButton);
        }
        return;
    }
    if(a==Up||a==Down||a==Tab){
        moveFocus(a==Up?-1:1);
        return;
    }
    int current=actions[focus];
    if(a==Left||a==Right){
        if(current==MusicVolume||current==SfxVolume){
            int &v=volume(current);v=clamp(v+(a==Right?5:-5),0,100);
            if(current==SfxVolume)cue(SFruit);
            return;
        }
        if(current==Return){if(a==Right)populationPanel=true;return;}
        if(current==NextTheme)a=a==Right?NextTheme:PrevTheme;
        else if(current==NextOrientation)a=a==Right?NextOrientation:PrevOrientation;
        else if(current==UseGL)a=a==Right?UseGPU:UseGL;
        else a=current==View2D?(a==Right?View3D:View2D):current;
    }else if(a==Enter){
        if(current==MusicVolume||current==SfxVolume){moveFocus(1);return;}
        if(current==UseGL)a=active==1?UseGPU:UseGL;
        else a=current==View2D&& !save.threeD?View3D:current;
    }
    if(!save.threeD&&(a==NextTheme||a==PrevTheme))return;
    for(int i=0;i<rows;i++)if(actions[i]==a||(actions[i]==NextTheme&&a==PrevTheme)||(actions[i]==NextOrientation&&a==PrevOrientation)||(actions[i]==View2D&&a==View3D)||(actions[i]==UseGL&&a==UseGPU))focus=i;
    if(a==Back||a==Return||a==OpenOptions)screen=previous;
    else if(a==SongList){list=true;cursor=save.song;}
    else if(a==MusicSwitch||a==SfxSwitch){
        // A single channel can be restored even after using master mute.
        if(save.mute){save.mute=0;save.musicOff=save.sfxOff=1;}
        (a==MusicSwitch?save.musicOff:save.sfxOff)^=1;
        if(save.sfxOff)cueCount=0;
    }else if(a==MusicVolume||a==SfxVolume){drag=a;return;}
    else if(a==NextTheme||a==PrevTheme){
        int &id=theme3D();
        do{id=(id+(a==NextTheme?1:mapCount))%(mapCount+1);}while(!canUseTheme(id,save.maps));
    }
    else if(a==NextOrientation||a==PrevOrientation)orientation()=(orientation()+(a==PrevOrientation?2:1))%3;
    else if(a==View2D||a==View3D)save.threeD=a-View2D;
    else if(a==UseGL||a==UseGPU){
        if(request)return;
        failed=0;
        if(a-UseGL+1!=active)request=a-UseGL+1;
    }else return;
    cue(SButton);
}
}
