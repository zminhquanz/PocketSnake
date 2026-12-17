namespace vfx {
// tile.xy carry the half-size and signed offset of the nearest HUD edge.
// Keep the center fixed even when the ripple runs off the board.
void radial(float x,float y,float halfSize,int material,float phase,int color){
    if(halfSize<=0||y<=31||y>=H-34)return;
    float edge=y<CY?31-y:H-34-y;
    quad(x-halfSize,y-halfSize,2*halfSize,2*halfSize,halfSize,edge,material,phase,color);
}

void impact(float x,float y,float scale,int msLeft){
    if(msLeft<=0||scale<=0)return;
    int age=max(0,3000-msLeft);
    radial(x,y,scale*7.5f,-10,age/3000.f,0xff705c);
    if(age>=420)return;

    float t=age/420.f;
    float flash=max(0.f,1-age/135.f);
    if(flash>0)glow(x,y,scale*1.6f,white,.9f*flash*flash);
    constexpr Vec rays[]={{1,.15f},{.6f,.8f},{-.18f,1},{-.84f,.55f},
                          {-1,-.15f},{-.6f,-.8f},{.18f,-1},{.84f,-.55f}};
    float size=scale*.23f*(.75f+.25f*t);
    for(int i=0;i<8;i++){
        float r=scale*(.5f+(i%2?1.5f:2.3f)*t*(2-t));
        float px=x+r*rays[i].x,py=y+r*rays[i].y+scale*.65f*t*t;
        if(py>32&&py<H-35)rect(px-size/2,py-size/2,size,size,i%2?gold:white,4*t*(1-t));
    }
}

// Both 200px plasma rings expand linearly over three seconds.
void crashWaves(float x,float y,float cell,int left){
    float u=(3000-left)/3000.f;
    if(u<=0)return;
    for(int i=0;i<2;i++){
        float diameter=cell*(200.f/32)*(i?15:20)*u;
        quad(x-diameter/2,y-diameter/2,diameter,diameter,0,0,-25,0,0xfd46b0,.25f);
    }
}
void distort(float x,float y,float cell,int left){
    // Fullscreen command splits the world pass from the unwarped HUD.
    quads[count++]={0,0,1,1,view.x+x*view.sx,view.y+y*view.sy,-28,
        (timeMs%3600000)*.001f,cell*view.sx,cell*view.sy,float(left)/3000,1};
}
void rewind(float x,float y,float scale,float progress){
    radial(x,y,scale*3.4f,-11,clamp(progress,0.f,1.f),0x75ecff);
}

void field(float x,float y,float radius,int color,bool shield){
    if(radius<=0)return;
    radial(x,y,radius+3,shield?-13:-12,(timeMs%1200)/1200.f,color);
}

void bolt(float x1,float y1,float x2,float y2,int color){
    float dx=x2-x1,dy=y2-y1;
    if(dx==0&&dy==0)return;
    // Six units of padding on each side for the arc and its colored edge.
    if(projecting&&isLowPoly()&&!save.mode)dx-=dy*lowpoly::boardSkew;
    quad((x1+x2-absf(dx))*.5f-6,min(y1,y2)-6,absf(dx)+12,absf(dy)+12,
         dx,dy,-14,((timeMs/75)%8)/8.f,color);
}
}
