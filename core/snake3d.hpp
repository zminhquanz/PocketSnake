// Orthographic solids. A tile bounds a piece of the surface, not a sprite.
// Both fragment shaders reconstruct the visible hemisphere in this local frame.
namespace snake3d {
enum Material {GridTube=-36,Head=-37,Link=-38,GridShade=-39,LinkShade=-40,HeadShade=-41};
constexpr float shadeX=.055f,shadeY=.105f;
void head(Vec p,Vec axis,float d,int id,int color,bool flick,bool shade){
    float cycle=(timeMs%1160)/320.f;
    float tongue=flick&&cycle<1?min(1.f,4*min(cycle,1-cycle)):0;
    float size=d*1.7f;
    if(shade)p=p+Vec{shadeX,shadeY}*d;
    quad(p.x-size*.5f,p.y-size*.5f,size,size,axis.x,axis.y,
         shade?HeadShade:Head,id,color,1+tongue);
}

// Clip adjoining links to a shared plane bisecting the two tangents. This
// prevents beads or seams along a curved Arena path. Positions are head first.
template<class Point>
void sweep(int n,Point point,Vec forward,float d,int id,int color,bool flick){
    if(n<2)return;
    Vec path[arena::maxLength],tangent[arena::maxLength];
    float distance[arena::maxLength];
    int countPts=1;
    path[0]=point(0);distance[0]=0;
    for(int i=1;i<n;i++){
        Vec p=point(i),gap=path[countPts-1]-p;
        float len=root(gap.len2());
        if(len<d*.002f)continue;
        path[countPts]=p;
        distance[countPts]=distance[countPts-1]+len/d;
        tangent[countPts-1]=gap*(1/len);
        countPts++;
    }
    if(countPts<2)return;
    const int last=countPts-1;
    tangent[last]=tangent[last-1];
    auto slope=[](Vec a,Vec b){
        float k=(a.x*b.y-a.y*b.x)/max(.001f,1+a.x*b.x+a.y*b.y);
        return max(-.75f,min(.75f,k));
    };
    for(int pass=0;pass<2;pass++){
        bool shade=!pass;
        for(int i=last;i>0;i--){
            Vec axis=tangent[i-1],p=(path[i]+path[i-1])*.5f;
            if(shade)p=p+Vec{shadeX,shadeY}*d;
            Vec delta=(path[i-1]-path[i])*(1/d);
            float w=(absf(delta.x)+1.24f)*d,h=(absf(delta.y)+1.24f)*d;
            int before=count;
            quad(p.x-w*.5f,p.y-h*.5f,w,h,delta.x,delta.y,shade?LinkShade:Link,
                 id*512.f+distance[i-1],0,distance[last]);
            if(count==before)continue;
            // The RGB24 integer fits exactly in a float, leaving two channels
            // for the start/end plane slopes without changing the host ABI.
            auto &q=quads[before];
            q.r=slope(axis,tangent[i]);
            q.g=i==1?0:slope(axis,tangent[i-2]);
            q.b=float(color);
        }
        head(path[0],forward,d,id,color,flick,shade);
    }
}
void preview(int id,float x,float y,float scale=1,int map=save.map){
    // A relaxed S curve lets the shop show both the dorsal and flank markings.
    auto point=[&](int i){
        float t=i/22.f;
        return Vec{x+(36-82*t)*scale,y+(-8+8*t+160*t*(1-t)*(t-.22f)*(1.1f-t))*scale};
    };
    sweep(23,point,(point(0)-point(1)).unit(),21*scale,id,skinColor(id,map),true);
}
}
