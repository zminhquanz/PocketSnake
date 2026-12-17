// A single cell owns both edges of a bend. The shader sweeps the same
// cross-section around it, with the pattern advancing in path coordinates.
int cardinal(Vec v){
    return absf(v.x)>absf(v.y)?(v.x>0?Right:Left):(v.y>0?Down:Up);
}
void trackCell(float x,float y,float d,int enter,int leave,float index,float len,int id,int color,int mat){
    quad(x-d*.5f,y-d*.5f,d,d,enter,leave,mat,id*512.f+1+index,color,max(.00001f,len));
}
void drawTrack(float x,float y,float d,int color){
    using namespace grid;
    const int *cells=body;
    int n=size,facing=dir;
    float t=save.smooth?headFraction():0;
    float distance=tailDistance();
    int skipped=released(distance);
    n-=skipped;
    if(save.smooth&&travel&&!blocked)facing=travel;
    else if(save.smooth&&screen==Reversing&&remaining){
        cells=body+1;--n;
        t=1-elapsed/55.f;
        facing=cardinal(cellCenter(body[0])-cellCenter(body[1]));
    }
    facing=visibleDir(facing);
    auto at=[&](int i){return screenCell(cells[i]);};
    int behind=skipped?cells[n]:previousTail;
    Vec tailIn=behind>=0?at(n-1)-screenCell(behind):
        n>1?at(n-2)-at(n-1):Vec{float(dx[facing]),float(dy[facing])};
    bool square=squareSnake();
    float progress=distance-skipped;
    float len=n-1+t-progress;
    if(isLowPoly()){
        int skin=square?squareChoice:save.skin;
        // Sample the visible path at even intervals, including the fractional
        // cells at either end. The tail can stay still as the head advances.
        int steps=len<.4f?0:int(len+.96f);
        for(int i=steps;i>=0;--i){
            float along=steps?i*len/steps-t:-t;
            Vec axis={float(dx[facing]),float(dy[facing])};
            Vec p=at(0)-axis*along;
            if(along>0&&n>1){
                int cell=min(int(along),n-2);
                axis=at(cell)-at(cell+1);
                p=at(cell)-axis*(along-cell);
            }
            lowpoly::segment(x+p.x*d,y+p.y*d,d,axis,skin,part(i,steps+1),color);
        }
        return;
    }
    auto layer=[&](int material,float offset){
        int id=square?save.map:save.skin;
        float origin=x+(material==snake3d::GridShade?snake3d::shadeX*d:0);
        for(int i=n-1;i>=0;--i){
            Vec p=at(i);
            int out=i?cardinal(at(i-1)-p):facing;
            int in=i==n-1?cardinal(tailIn):cardinal(p-at(i+1));
            trackCell(origin+p.x*d,y+p.y*d+offset,d,in,out,i+t,len,id,color,material);
        }
        if(t>0){
            Vec p=at(0);
            trackCell(origin+(p.x+dx[facing])*d,y+(p.y+dy[facing])*d+offset,
                      d,facing,facing,t-1,len,id,color,material);
        }
    };
    if(square){
        if(projecting)layer(-27,.10f*d);
        layer(-24,0);
        return;
    }
    Vec h=orient(display(0));
    if(projecting){
        Vec axis={float(dx[facing]),float(dy[facing])};
        if(save.smooth&&n>1&&t<.5f){
            Vec in=at(0)-at(1);
            if((axis-in).len2()>1.f){
                // Stay on the same circular elbow as the neck while turning.
                Vec radius=(in*(t+.5f)-axis*(.5f-t)).unit();
                h=at(0)+(axis-in+radius)*.5f;
                float sign=in.x*axis.y-in.y*axis.x;
                axis={-sign*radius.y,sign*radius.x};
            }
        }
        Vec center={x+h.x*d,y+h.y*d},tip=h+axis*.85f;
        bool flick=screen==Playing&&tip.x>-.5f&&tip.y>-.5f&&
                   tip.x<(portrait()?rows:cols)-.5f&&tip.y<(portrait()?cols:rows)-.5f;
        layer(snake3d::GridShade,snake3d::shadeY*d);
        snake3d::head(center,axis,d,save.skin,color,false,true);
        layer(snake3d::GridTube,0);
        snake3d::head(center,axis,d,save.skin,color,flick,false);
        return;
    }
    layer(-23,0);
    if(n>1){
        Vec tip=at(n-1),axis=at(n-2)-tip;
        tip=tip+axis*progress;
        int joint=progress>.5f?n-2:n-1;
        Vec in=joint==n-1?tailIn:axis;
        Vec out=joint?at(joint-1)-at(joint):Vec{float(dx[facing]),float(dy[facing])};
        if((out-in).len2()>1.f){
            float u=progress+(joint==n-1?.5f:-.5f);
            Vec radius=(in*u-out*(1-u)).unit();
            tip=at(joint)+(out-in+radius)*.5f;
            float turn=in.x*out.y-in.y*out.x;
            axis={-turn*radius.y,turn*radius.x};
        }
        pixelSegment(x+tip.x*d,y+tip.y*d,d*(16.f/15),axis,save.skin,2,color);
    }
    Vec forward={float(dx[facing]),float(dy[facing])};
    Vec nose=h+forward*.94f;
    if(nose.x>-.5f&&nose.y>-.5f&&nose.x<(portrait()?rows:cols)-.5f&&nose.y<(portrait()?cols:rows)-.5f)
        tongue(x+h.x*d,y+h.y*d,d*1.18f,forward);
    pixelSegment(x+h.x*d,y+h.y*d,d*1.18f,forward,save.skin,1,color);
}
