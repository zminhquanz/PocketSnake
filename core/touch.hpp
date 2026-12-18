namespace touch {
constexpr int window=10;
Vec samples[window];
int oldest,count;

int perpendicular(int heading,Vec p){
    if(heading==Up||heading==Down)return p.x<touchHead.x?Left:Right;
    return p.y<touchHead.y?Up:Down;
}

void input(int type,Vec p){
    int heading=grid::visibleDir(grid::plannedDir());
    if(type==0){
        if(controlMode()==Tap){
            steering=false;
            action(perpendicular(heading,p));
        }else if(controlMode()==Pad){
            steering=false;
            for(int d=Up;d<=Left;d++){
                // Only perpendicular targets participate. Their large circles
                // overlap the inactive buttons, as in ControlScheme_ButtonDPad.
                if((d-heading)%2==0)continue;
                float hitRadius=2*padRadius;
                if((p-padCenter(d)).len2()>=hitRadius*hitRadius)continue;
                action(d);break;
            }
        }else{
            samples[0]=p;oldest=0;count=1;
        }
        return;
    }

    if(count==window)oldest=(oldest+1)%window;
    else ++count;
    samples[(oldest+count-1)%window]=p;
    Vec delta=p-samples[oldest];
    float x=absf(delta.x),y=absf(delta.y);
    if(max(x,y)<=8){
        if(type==2&&screen==Ready)action(Enter);
        return;
    }
    bool horizontal=x>y||(x==y&&(heading==Right||heading==Left));
    int d=horizontal?(delta.x<0?Left:Right):(delta.y<0?Up:Down);
    if(d==heading){screen=Playing;return;}
    steering=false;
    if(absf(d-heading)==2){
        // A U-turn needs both slots, even when a previous turn is pending.
        if(grid::queued)return;
        action(perpendicular(heading,samples[oldest]));
    }
    action(d);
}
}
