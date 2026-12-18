// Rewind gift overlay. All coordinates use the same safe-area transform as
// the HUD. Draw the back, the rising award, then the near face of the box.
namespace giftView {
constexpr int lid=0xffb6c6,leftFace=0xd4849b,rightFace=0xa55a77;
float quarterSine(float t){
    float a=t*1.57079633f,q=a*a;
    return a*(1-q*(1.f/6-q*(1.f/120-q*(1.f/5040-q/362880))));
}
// Phaser 2 is t^0.7. Solve y^10 = t^7 on the unit interval without libm.
float rise(float t){
    if(t<=0||t>=1)return t;
    float t2=t*t,target=t2*t2*t2*t,lo=0,hi=1;
    for(int i=0;i<14;i++){
        float m=(lo+hi)*.5f,m2=m*m,m5=m2*m2*m;
        if(m5*m5<target)lo=m;else hi=m;
    }
    return (lo+hi)*.5f;
}
// The shared renderer accepts axis-aligned quads. Scan the four projected
// edges at the same row centers for every panel so adjoining faces meet.
void panel(Vec corner,Vec u,Vec v,int color){
    if(u.y<0){corner=corner+u;u=u*(-1);}
    if(v.y<0){corner=corner+v;v=v*(-1);}
    float height=u.y+v.y;
    if(height<=0)return;
    for(int y=int(corner.y+.5f);y+.5f<corner.y+height;y++){
        float h=y+.5f-corner.y;
        float a=h<u.y?u.x*h/u.y:u.x+(v.y?v.x*(h-u.y)/v.y:0);
        float b=h<v.y?v.x*h/v.y:v.x+(u.y?u.x*(h-v.y)/u.y:0);
        rect(corner.x+min(a,b),float(y),absf(b-a),1,color);
    }
}
void label(float y,float size,float opacity,bool detail){
    using grid::gift::award;
    constexpr const char* labels[]={"POINTS","FOOD","FREE REWIND","SCORE RATE","FOOD RATE"};
    float scale=2.25f*size;
    int digits=1;
    for(int n=award.amount;n>=10;n/=10)++digits;
    glow(CX,y,54*size,0x35f0dc,.64f*opacity);
    text("+",CX-digits*3*scale,y,scale,gold,true,opacity);
    number(award.amount,CX+3*scale,y,scale,gold,90*size,opacity);
    if(detail)text(labels[award.kind],CX,y+18*size,1.38f*size,0xfff8fb,true,opacity);
}
void drawOverlay(){
    using namespace grid::gift;
    if(age>=end)return;
    float scale=clamp(min(W,H)/310.f,.76f,1.18f);
    float bottom=view.local(0,1).y+62*scale;
    float y=CY;
    if(age<enter)y+=(bottom-CY)*(1-quarterSine(age/float(enter)));
    if(age>=drop&&age<fade)y+=(bottom-CY)*(1-quarterSine(1-(age-drop)/float(fade-drop)));
    float t=clamp((age-split)/float(drop-split),0.f,1.f);
    float alpha=age<fade?t:(end-age)/float(end-fade);
    float rewardY=CY+(24-48*rise(t))*scale;
    if(age>=fade){label(rewardY,scale,alpha,true);return;}

    int frame=clamp(age/frameMs-2,1,frames);
    float spin=min(frame-1,9)/18.f;
    float c=quarterSine(1-spin),s=quarterSine(spin);
    float pitch=.5f/(c*c*c*c+s*s*s*s);
    // Start face-on, then tip the square into an isometric diamond.
    float squash=1.5f-pitch;
    Vec u={c*25*scale,-s*25*scale*squash};
    Vec v={s*25*scale,c*25*scale*squash};
    Vec center={float(CX),y};
    Vec depth={0,clamp(frame-11,0,8)*4.5f*scale};
    if(depth.y>0){
        panel(center-u-v,u*2,depth,0x51263f);
        panel(center+u-v,v*2,depth,0x713552);
    }
    // Four flaps fold outward in opposing pairs. The reward passes through
    // the opening behind the front lip before the whole box sinks away.
    auto flap=[&](Vec outward,Vec across,int openFrame,bool fullWidth){
        bool open=frame>=openFrame;
        float edge=open?1.40f:1.f;
        float half=open||fullWidth?1.f:.34f;
        panel(center+outward*edge-across*half,across*(2*half),outward*(-.66f),lid);
    };
    flap(u,v,20,true);
    flap(v*(-1),u,22,false);
    if(age>=split&&age<drop)label(rewardY,scale,alpha,false);
    if(depth.y>0){
        panel(center-u-v,v*2,depth,leftFace);
        panel(center-u+v,u*2,depth,rightFace);
    }
    flap(u*(-1),v,21,true);
    flap(v,u,23,false);
    if(age>=drop)label(rewardY,scale,alpha,true);
}
void draw(){
    int start=count;
    drawOverlay();
    // Players may steer immediately. Soften the overlay as the head crosses
    // the center so the next turn and the snake's eyes remain visible.
    if(screen==Playing){
        float separation=max(absf(touchHead.x-CX),absf(touchHead.y-CY));
        float opacity=clamp((separation-45)/25.f,.23f,1.f);
        for(int i=start;i<count;i++)quads[i].a*=opacity;
    }
}
}
