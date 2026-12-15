// Mission ids are stable across saves. Completed rows stay visible until
// all three finish. Random selection never consumes the gameplay RNG.
namespace quests {
enum Event {Food,Score,RunFood,RunScore,Crash,StartGame,Objects,
    Distance,CrashRewind,Box,CrashRange,FinishTrail,Clean,EmptyMagnet,RunMulti,
    MagnetFood,Multiplier,Snail,Super,Multi,BombFood,Pollinator,Planted};
struct Goal {
    const char *name;
    Event event;
    int target,low,high;
    int from=0,to=0;
};
constexpr Goal campaign[][3]={
    {{"COLLECT FOOD",Food,25,6,10},{"CRASH",Crash,3,6,10},{"TRAVEL CELLS",Distance,500,7,12}},
    {{"REWIND AFTER A CRASH",CrashRewind,3,7,12},{"START GAMES",StartGame,5,6,10},
     {"COLLECT ITEMS",Objects,50,8,14}},
    {{"GET MYSTERY BOXES",Box,3,12,20},{"CRASH AT 400-600 CELLS",CrashRange,1,12,20,400,600},
     {"EARN POINTS",Score,1000,8,14}},
    {{"FINISH TRAILS",FinishTrail,2,12,20},{"CELLS WITHOUT ITEMS",Clean,300,12,20},
     {"LET MAGNET EXPIRE EMPTY",EmptyMagnet,1,10,17}},
    {{"COLLECT ITEMS",Objects,1000,12,20},{"CRASH AT 1200-1400 CELLS",CrashRange,1,12,20,1200,1400},
     {"MULTI POINT IN ONE RUN",RunMulti,5,12,20}},
    {{"PULL WITH MAGNET",MagnetFood,250,12,20},{"POINTS IN ONE RUN",RunScore,1000,10,16},
     {"GET SCORE MULTIPLIERS",Multiplier,15,12,20}}
};
static_assert(sizeof(campaign)/sizeof(campaign[0])==mapCount-1);
constexpr Goal rewards[]={
    {"START GAMES",StartGame,50,10,16},{"REWIND AFTER A CRASH",CrashRewind,100,12,20},
    {"GET SLOW TIME",Snail,40,12,20},{"GET SUPER SIZE",Super,200,12,20},
    {"CRASH AT 1400-1500 CELLS",CrashRange,1,12,20,1400,1500},
    {"GET MYSTERY BOXES",Box,40,12,20},{"COLLECT FOOD",Food,1500,12,20},
    {"TRAVEL CELLS",Distance,10000,12,20},{"EARN POINTS",Score,15000,12,20},
    {"GET MULTI POINT",Multi,250,12,20},{"GET SCORE MULTIPLIERS",Multiplier,50,12,20},
    {"COLLECT ITEMS",Objects,1500,12,20},{"ITEMS FROM BOMBS",BombFood,200,12,20},
    {"PULL WITH MAGNET",MagnetFood,1500,12,20},{"FINISH TRAILS",FinishTrail,30,12,20},
    {"MULTI POINT IN ONE RUN",RunMulti,20,12,20},{"FOOD IN ONE RUN",RunFood,200,12,20},
    {"GET POLLENATORS",Pollinator,75,12,20},{"PLANT WITH POLLENATOR",Planted,200,12,20}
};
constexpr int pool=sizeof(rewards)/sizeof(Goal);
int roll(int limit){
    u32 &r=save.rewardSeed;
    r^=r<<13;r^=r>>17;r^=r<<5;
    return int(r%unsigned(limit));
}
const Goal &active(int i){
    int id=save.quest[i];
    return id>=901?rewards[id-901]:campaign[id/10-1][i];
}
bool complete(int i){return save.progress[i]==active(i).target;}
int done(){return complete(0)+complete(1)+complete(2);}
bool wants(Event e){
    for(int i=0;i<3;i++)if(active(i).event==e&&!complete(i))return true;
    return false;
}
void choose(){
    int stage=nextMap();
    if(stage<0){
        int bag[pool],n=0;
        for(int id=901;id<901+pool;id++){
            if(id!=save.quest[0]&&id!=save.quest[1]&&id!=save.quest[2])bag[n++]=id;
        }
        for(int &id:save.quest){
            int j=roll(n);
            id=bag[j];bag[j]=bag[--n];
        }
    }else for(int i=0;i<3;i++)save.quest[i]=stage*10+i+1;
    for(int &p:save.progress)p=0;
}
void check(){
    if(save.lastReward<0||save.lastReward>20)save.lastReward=0;
    int stage=nextMap();
    for(int i=0;i<3;i++){
        int id=save.quest[i];
        bool valid=stage>0?id==stage*10+i+1:id>=901&&id<901+pool;
        for(int j=0;j<i;j++)if(id==save.quest[j])valid=false;
        if(!valid){
            // Carry forward compatible pre-1.15 counters, without paying
            // for an old, already completed quest a second time on load.
            int food=save.quest[0]==0||save.quest[0]==3?save.progress[0]:0;
            int travel=save.quest[1]==0?save.progress[1]:0;
            int score=save.quest[0]==1?save.progress[0]:0;
            int pulled=save.quest[1]==4?save.progress[1]:0;
            choose();
            for(int j=0;j<3;j++){
                const auto &g=active(j);
                int p=g.event==Food?food:g.event==Distance?travel:g.event==Score?score:g.event==MagnetFood?pulled:0;
                save.progress[j]=clamp(p,0,g.target-1);
            }
            return;
        }
        if(save.progress[i]<0||save.progress[i]>active(i).target)save.progress[i]=0;
    }
    if(done()==3)choose();
}
int moves,clean,runFood,runMulti;
bool caught;
void track(Event event,int amount=1){
    if(save.mode)return;
    for(int i=0;i<3;i++){
        const auto &g=active(i);
        if(g.event!=event||complete(i))continue;
        bool best=event==RunFood||event==RunMulti||event==RunScore||event==Clean;
        if(event==CrashRange&&(moves<g.from||moves>g.to))continue;
        int &p=save.progress[i];
        p=best?min(g.target,max(p,amount)):p+min(amount,g.target-p);
        if(!complete(i))continue;
        save.lastReward=g.low+roll(g.high-g.low+1);
        bool all=done()==3;
        award(save.lastReward,all);
        if(all){choose();return;}
    }
}
void start(){
    check();
    moves=clean=runFood=runMulti=0;caught=false;
    track(StartGame);
}
void move(){
    ++moves;track(Distance);
}
void afterCell(){track(Clean,++clean);}
void crashed(){
    track(Crash);
    track(CrashRange);
}
void pulled(){caught=true;track(MagnetFood);}
void expired(){if(!caught)track(EmptyMagnet);}
void collect(int item){
    clean=0;
    track(Objects);
    switch(item){
        case Plain:track(Food);track(RunFood,++runFood);break;
        case Magnet:caught=false;break;
        case Mystery:track(Box);break;
        case MultiPoint:track(Multi);track(RunMulti,++runMulti);break;
        case Slow:track(Snail);break;
        case SuperSize:track(Super);break;
        case Double:track(Multiplier);break;
        case Pollen:track(Pollinator);break;
    }
}
void score(int delta){track(Score,delta);track(RunScore,sessionScore);}
}
