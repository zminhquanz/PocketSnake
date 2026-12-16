// Keep the last frame's draw commands during fade-out. No framebuffer readback
// or second arena simulation is needed on either host.
namespace presentation {
constexpr int hold=540,out=100,in=200;
int age,lastScene=-1,elapsed,baseCount;
int width,height;
constexpr int arenaHome=Achievements+1;
bool active;
API(launch) void launch(int loadingMs){
    active=true;age=clamp(loadingMs,0,hold);
    lastScene=-1;elapsed=out+in;
}
void skipLogo(){
    if(lastScene<0)age=hold+out;
}
float ease(float v){return v*v*(3-2*v);}
void dim(float opacity){
    if(opacity<=0)return;
    count=min(count,4095);
    shade(0,opacity);
}
void render(int dt,int w,int h){
    if(!active){paint();return;}
    if(lastScene<0&&age<hold+out){
        age+=dt;
        count=nHits=0;
        shade(0x100e35,1);
        float z=min(.70f/(240*view.sx),.8f/(240*view.sy));
        float x=CX-120*z,y=CY-54*z;
        quad(x,y+2*z,228*z,106*z,512,256,228,106,0xffffff);
        quad(x+201*z,y,39*z,42*z,512,416,27,29,0xffffff);
        icon(0,x+14*z,y+25*z,24*z);
        dim(ease(clamp((age-hold)/float(out),0.f,1.f)));
        return;
    }
    // Starting a move or rewinding is part of play. Keep input responsive
    // and let the impact effect finish before fading to the results panel.
    bool impact=showingImpact();
    int scene=screen==Ready||screen==Reversing||impact?Playing:screen;
    if(screen==Home&&save.mode)scene=arenaHome;
    bool resized=w!=width||h!=height;
    width=w;height=h;
    if(scene!=lastScene){
        elapsed=lastScene<0||resized||elapsed<out?out:0;
        lastScene=scene;
    }
    elapsed=min(out+in,elapsed+dt);
    if(screen==Playing||screen==Reversing||impact)elapsed=out+in;
    if(elapsed<out&&!resized&&baseCount){
        count=baseCount;
        dim(ease(elapsed/float(out)));
        return;
    }
    elapsed=max(out,elapsed);
    paint();
    baseCount=count;
    dim(ease((out+in-elapsed)/float(in)));
}
}
