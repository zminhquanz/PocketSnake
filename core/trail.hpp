// A trail replaces the board. Its 20-second clock is for entry only.
// Local patterns use signed runs along X, Y, X, ... in landscape cells.
// Rotate only during display and input. Do not move a trail on resize.
struct Route {int food;int runs[10];};
constexpr Route routes[]={
    {5,{6}}, {10,{5,5,-5,-4}}, {6,{9,9,8}}, {11,{13,4,-9,4,13}},
    {10,{7,-7,-11,11,3,-4}}, {12,{11,11,-11,-10}},
    {8,{19,11,-19,-10}}, {18,{2,-3,-3,3,-2,-5,7,7,-9,-7}}
};
int trailReward,trailAge;
int trailFade,trailFadeLength,trailFadeStep;
struct TrailHistory {int created,last,won;};
TrailHistory &trailHistory();
int &finishedTrails();
void refill(){
    int food=0;
    for(int i=0;i<slots;i++)if(pickup[i]>=0&&kind[i]==Plain)++food;
    for(int i=0;i<foodSlots&&food<foodSlots;i++)if(pickup[i]<0){
        kind[i]=Plain;spawn(i);
        if(pickup[i]>=0)++food;
    }
    for(int p:pickup)if(p>=0)return;
    transition=1000;cue(SParadiseEntry);
}
void endPath(bool success){
    if(!pathLength)return;
    trailHistory().won=success;
    trailFade=2000;trailFadeLength=pathLength;trailFadeStep=pathStep;
    pathTime=pathLength=pathStep=0;
    if(success){
        quests::track(quests::FinishTrail);
        attempts=0;
        if(finishedTrails()<1000000)++finishedTrails();
        creditFruit(trailReward);
        cue(STrailblazerCompleted);announceAmount("TRAIL / FOOD",trailReward);
    }else{
        attempts=max(0,attempts-1);
        cue(STrailblazerFailed);announce("TRAIL ENDED");
    }
    refill();
}
// Fit either orientation of the route without cutting through purchased walls.
// A blocked layout may fall back to a shorter route, never a truncated prize.
bool fitRoute(const Route &route){
    int px[80]={},py[80]={},n=1,x=0,y=0;
    int x0=0,x1=0,y0=0,y1=0;
    for(int i=0;i<10&&route.runs[i];i++){
        int delta=route.runs[i];
        while(delta){
            if(n>=80)return false;
            int step=delta>0?1:-1;
            delta-=step;
            if(i%2)y+=step;else x+=step;
            x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);
            px[n]=x;py[n++]=y;
        }
    }
    int best=10000;
    for(int sx=1;sx>=-1;sx-=2)for(int sy=1;sy>=-1;sy-=2){
        int ax=sx>0?-x0:x1,ay=sy>0?-y0:y1;
        for(int b=ay;b<ay+rows-y1+y0;b++)for(int a=ax;a<ax+cols-x1+x0;a++){
            int p=b*cols+a;
            int dx0=a-body[0]%cols,dy0=b-body[0]/cols;
            int cost=dx0*dx0+dy0*dy0;
            if(cost<9||occupied(p,size)||wall(a,b))continue;
            // First run is horizontal. Allow either side approach or straight ahead.
            if(wall(a-sx,b)&&wall(a,b-1)&&wall(a,b+1))continue;
            int rank=int(absf(cost-16)+absf(dy0)*3)+(dx0*sx<0?20:0);
            if(rank>=best)continue;
            bool fits=true;
            for(int i=1;i<n;i++)if(wall(a+sx*px[i],b+sy*py[i])){fits=false;break;}
            if(!fits)continue;
            best=rank;
            for(int i=0;i<n;i++)path[i]=(b+sy*py[i])*cols+a+sx*px[i];
        }
    }
    if(best==10000)return false;
    pathLength=n;trailReward=route.food*(1+fruitExtra);return true;
}
void startPath(){
    constexpr int total=sizeof(routes)/sizeof(routes[0]);
    int done=finishedTrails();
    auto &history=trailHistory();
    bool special=done>=4&&history.created%10==9;
    int index=done;
    if(special)index=total/2+randomN(total-total/2);
    else if(done>=4){
        int first=history.won?clamp(history.last+1,0,total-3):clamp(history.last-3,1,total-3);
        index=first+randomN(3);
    }
    while(index>=0&&!fitRoute(routes[index]))--index;
    if(index<0){announce("NO CLEAR TRAIL");return;}
    if(history.created<1000000)++history.created;
    if(!special)history.last=index;
    // A crash, restart or exit can skip endPath(). Only completion records a win.
    history.won=0;
    trailFade=trailFadeLength=trailFadeStep=0;
    for(int &p:pickup)p=-1;
    magnet=pollen=pollenCount=zap=0;bonusIndex=71;
    pathStep=trailAge=0;pathTime=20000;
    announce("FIND THE ARROW");cue(STrailblazerArrow);
}
void followPath(){
    if(body[0]!=path[pathStep]){
        if(pathStep)endPath(false);
        return;
    }
    // Crossing from the second cell would require an immediate reversal.
    if(!pathStep&&size>1&&body[1]==path[1])return;
    constexpr int notes[]={38,39,40,41,42,43,44,45,46,35,36,37};
    cue(notes[pathStep%12]);
    if(!pathStep){pathTime=0;notice=0;}
    if(++pathStep==pathLength)endPath(true);
}
void updatePath(int dt){
    trailAge=min(3000,trailAge+dt);
    if(pathStep)return;
    int prior=pathTime;
    pathTime-=dt;
    if(pathTime<=0)endPath(false);
    else if((prior-1)/1000!=(pathTime-1)/1000)cue(STrailblazerArrow);
}
