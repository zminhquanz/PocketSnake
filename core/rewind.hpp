namespace grid {
constexpr int cols=20,rows=12,cells=cols*rows;
int body[cells],size,dir,turns[2],queued,elapsed,magnet,slow,flash,steps,remaining;
constexpr int foodSlots=3,firstPower=3,openingSlot=5,bonusSlot=23,slots=bonusSlot+71;
int pickup[slots],kind[slots],expiry[slots],lastKind;
int crashX,crashY;
// Store positions in landscape coordinates. Rotate only at the input and
// rendering boundaries, so a resize never invalidates a snapshot or trail.
bool portrait(){return orientation()?orientation()==2:H>W;}
Vec orient(Vec p){return portrait()?Vec{rows-1-p.y,p.x}:p;}
int visibleDir(int d){return portrait()?d%4+1:d;}
Vec screenCell(int p){return orient({float(p%cols),float(p/cols)});}
float pace,paceLimit,paceFloor;
int paceClock;
void advancePace(){
    if(paceClock==0){
        pace=clamp(pace*.999f,paceFloor,paceLimit);
        paceClock=250;
    }
}
constexpr int initialLength=10;
int targetLength,longest;
// Fraction of the last occupied cell already vacated by the tail.
// Keep its incoming cell even after releasing it, for the elbow tangent.
float tailPhase,tailRate;
int previousTail;
void accelerateGrowth(){
    // Count fully extended cells once. A Trail or rewind may shorten the
    // live body, but restoring it must not grant the same speedup twice.
    int length=int(size-1-tailPhase);
    if(length>longest){
        longest=length;
        pace=max(paceFloor,pace*.99f);
    }
}

// Lock the direction for a segment once its motion is visible. Buffered
// turns start at the next center, even when a frame spans two segments.
int travel,span;
bool blocked;
bool wall(int x,int y,int layout=challenge().active){
    if(x<0||y<0||x>=cols||y>=rows)return true;
    // Mirror the obstacle motifs about the two center lines. Keep the
    // starting corridor clear in every layout.
    int a=min(x,cols-1-x),b=min(y,rows-1-y);
    if(layout==Posts)return a==3&&b>=1&&b<=3;
    if(layout==Gates)return (a==5&&b>=2&&b<=3)||(b==1&&a>=8);
    if(layout==Elbows)return (b==2&&a>=2&&a<=5)||(a==2&&b==3)||(a==9&&b<2);
    if(layout==Crosses)return (a==5&&b>=2&&b<=3)||(b==2&&a==4)||(a==9&&b==1);
    if(layout==Steps)return (a==b+2&&b>=1&&b<=3)||(a==9&&b==2);
    if(layout==Labyrinth)return (a==3&&b>=1&&b<=3)||(b==1&&a==4)||(b==3&&a>=8);
    return false;
}
bool occupied(int p,int n){
    for(int i=0;i<n;i++)if(body[i]==p)return true;
    return false;
}
void spawn(int j,bool opening=false){
    pickup[j]=-1;expiry[j]=0;
    int start=randomN(cells);
    for(int i=0;i<cells;i++){
        int p=(start+i)%cells;
        if(opening&&p>body[0]&&p<pickup[0])continue;
        if(wall(p%cols,p/cols)||occupied(p,size))continue;
        bool used=false;for(int a:pickup)if(p==a)used=true;
        if(!used){pickup[j]=p;return;}
    }
}
#include "pickups.hpp"
void reset(){
    tailPhase=tailRate=0;previousTail=-1;paceLimit=330;paceFloor=90;size=1;targetLength=longest=initialLength;dir=Right;
    pace=300;paceClock=remaining=lastKind=0;
    travel=span=0;blocked=false;
    queued=elapsed=magnet=slow=flash=steps=0;
    body[0]=cols*6;
    for(int &a:pickup)a=-1;
    for(int &a:kind)a=0;
    for(int &ms:expiry)ms=0;
    // Leave enough runway for the first five body cells to emerge.
    pickup[0]=body[0]+6;
    for(int j=1;j<foodSlots;j++)spawn(j,true);
    resetItems();
}
int plannedDir(){return queued?turns[queued-1]:(travel?travel:dir);}
void turn(int d){
    if(portrait())d=d==Up?Left:d-1;
    // No distance has been covered toward an obstacle. A last-moment
    // turn may still leave this center, but never reverse into the neck.
    if(travel&&blocked&&!queued&&d!=travel&&d!=((dir+1)%4+1)){
        travel=elapsed=0;
    }
    int prev=plannedDir();
    if(queued<2&&d!=prev&&((d+2-1)%4+1)!=prev)turns[queued++]=d;
}
constexpr int minRewindLength=3;
int rewindPrice(){
    constexpr int prices[]={5,10,20,40,80,150,300,600,1200,2500,5000,10000};
    int full=prices[min(paidRewinds,11)];
    // Subtract the ceiling of the discount, including odd fruit amounts.
    return full-(full*discountPercent()+99)/100;
}
bool offerRewind(){
    return screen==Dead&&!showingImpact()&&!save.mode&&!transition&&size-1>minRewindLength;
}
void rewind(bool pay){
    if(!offerRewind())return;
    if(pay){
        int cost=rewindPrice();
        if(save.coins<cost)return;
        save.coins-=cost;
        ++paidRewinds;
    }else{
        if(!freeRewind)return;
        freeRewind=false;
    }
    quests::track(quests::CrashRewind);
    if(pathLength)endPath(false);
    // Pull the head down the live body, preserving meals and the tail.
    remaining=min(20,size-1-minRewindLength);
    travel=queued=elapsed=shake=0;
    rewindSteps=remaining;pathTime=pathLength=pathStep=zap=0;
    screen=Reversing;cue(SHeartbeat);
}
void back(int dt){
    elapsed+=dt;
    while(remaining&&elapsed>=55){
        elapsed-=55;--remaining;--size;
        for(int i=0;i<size;i++)body[i]=body[i+1];
        if(size>1){
            int delta=body[0]-body[1];
            dir=delta==1?Right:delta==-1?Left:delta==cols?Down:Up;
        }else tailPhase=0;
    }
    if(!remaining){
        paceLimit=max(pace,max(100.f,paceLimit-10));
        pace=min(paceLimit,pace*1.1f);
        elapsed=0;screen=Ready;
    }
}
int interval(){
    float u=1.f-float(slow)/strength(Slow);
    float rate=.5f+.5f*u*u*u*u;
    if(pathStep)rate*=1-strength(Trail)*.01f;
    return int(int(pace)/rate);
}
// Length measures the path between the two ends, not the number of
// occupied squares. A cell vacated halfway still contributes half a cell.
float tailSpeed(){
    float len=size-1-tailPhase;
    int target=pathLength?5:targetLength;
    if(len<target)return len<5?0.f:1-min(.5f,target-len);
    if(len>target)return 1+min(len-target,float(int(len)/target));
    return 1;
}
int released(float distance){
    return min(size-1,int(distance));
}
bool collision(int x,int y,float distance){
    if(wall(x,y))return true;
    int p=y*cols+x;
    // MoveHead permits entry into the departing tail at 75% clearance.
    return occupied(p,size-released(distance+.25f));
}
int takeTurn(){
    int d=queued?turns[0]:dir;
    if(queued){turns[0]=turns[1];--queued;}
    return d;
}
void startMotion(){
    span=interval();travel=takeTurn();
    int x=body[0]%cols+dx[travel],y=body[0]/cols+dy[travel];
    tailRate=tailSpeed();
    blocked=collision(x,y,tailPhase+tailRate);
}
void advance(int d){
    int x=body[0]%cols+dx[d],y=body[0]/cols+dy[d],p=y*cols+x;
    int j=wall(x,y)?-1:findItem(p);
    float distance=tailPhase+(travel?tailRate:tailSpeed());
    if(collision(x,y,distance)){
        if(shield){
            shield=queued=elapsed=0;screen=Ready;cue(SImpact);
            announce("HELMET SAVED YOU");return;
        }
        crashX=x;crashY=y;crash();return;
    }
    int drop=released(distance);
    if(drop<size-1&&body[size-1-drop]==p&&distance-drop>=.75f){
        ++drop;distance=float(drop);
    }
    if(drop)previousTail=body[size-drop];
    tailPhase=distance-drop;
    size+=1-drop;
    accelerateGrowth();
    for(int i=size-1;i>0;i--)body[i]=body[i-1];
    body[0]=p;dir=d;++steps;quests::move();
    afterMove(j,x,y);
}
void tick(int dt){
    while(dt>0&&screen==Playing){
        if(transition){
            int used=min(dt,transition);
            transition-=used;dt-=used;
            if(!transition)enterParadise();
            continue;
        }
        // Match the managed countdown, including the first update at t>0.
        advancePace();
        if(save.smooth&&!travel)startMotion();
        span=interval();
        // Recompute the snail's continuous ramp at fixed time slices.
        int slice=slow?min(5,paceClock):paceClock;
        int used=min(dt,min(slice,max(1,span-elapsed)));
        paceClock-=used;
        updateItems(used);
        dt-=used;elapsed+=used;
        if(elapsed<span)continue;
        elapsed-=span;
        int d=travel?travel:takeTurn();
        advance(d);
        travel=0;
    }
}
Vec cellCenter(int p){return {float(p%cols),float(p/cols)};}
float headFraction(){
    return travel&&!blocked?elapsed/float(span):0.f;
}
float tailDistance(){
    return save.smooth?tailPhase+tailRate*headFraction():0;
}
Vec display(int i){
    Vec here=cellCenter(body[i]);
    if(!save.smooth)return here;
    if(i&&i==size-1){
        float distance=tailDistance();
        int offset=released(distance),j=i-offset;
        here=cellCenter(body[j]);
        return j?here+(cellCenter(body[j-1])-here)*(distance-offset):here;
    }
    if(travel){
        if(blocked)return here;
        Vec next=i?cellCenter(body[i-1]):here+Vec{float(dx[travel]),float(dy[travel])};
        return here+(next-here)*headFraction();
    }
    if(screen==Reversing&&remaining){
        Vec next=cellCenter(body[min(i+1,size-1)]);
        return here+(next-here)*(elapsed/55.f);
    }
    return here;
}
}
