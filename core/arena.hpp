namespace arena {
constexpr int bots=100,players=bots+1,extent=1920,center=extent/2;
constexpr int maxLength=140,pellets=2400,cell=48,side=extent/cell;
constexpr int pageSize=10,pages=bots/pageSize;
struct Worm {
    Vec pos[maxLength],heading,wanted;
    int n,score,kos,respawn;
    bool fast,dash;
} snakes[players];
Vec food[pellets],aim;
int elapsed,spare,kills,page,order[players],rank[players];
Screen previous;
const char* levels[]={"EASY","MEDIUM","HARD"};
// Only the outer boundary blocks movement. Map selection is cosmetic.
bool wall(Vec v,float r=0){
    return v.x<r||v.y<r||v.x>=extent-r||v.y>=extent-r;
}
Vec scatter(){
    Vec v;
    do v={float(10+randomN(extent-20)),float(10+randomN(extent-20))};while(wall(v,5));
    return v;
}

// Food moves only when consumed or dropped. Bodies are indexed after each motion step.
// One-based links leave zero as the end marker, including after a bulk clear.
int segmentHead[side*side],segmentNext[players*maxLength],foodHead[side*side],foodNext[pellets];
int bin(float a){return clamp(int(a)/cell,0,side-1);}
int bucket(Vec p){return bin(p.y)*side+bin(p.x);}
template<class F> void near(Vec p,float radius,F visit){
    int left=bin(p.x-radius),right=bin(p.x+radius),end=bin(p.y+radius);
    for(int y=bin(p.y-radius);y<=end;y++)
        for(int x=left;x<=right;x++)visit(y*side+x);
}
void indexWorm(int id){
    Worm &w=snakes[id];
    for(int k=0;k<w.n;k++){
        int b=bucket(w.pos[k]),s=id*maxLength+k;
        segmentNext[s]=segmentHead[b];segmentHead[b]=s+1;
    }
}
void setFood(int i,Vec p,bool fresh=false){
    if(!fresh){
        int *link=&foodHead[bucket(food[i])];
        while(*link!=i+1)link=&foodNext[*link-1];
        *link=foodNext[i];
    }
    int b=bucket(p);food[i]=p;foodNext[i]=foodHead[b];foodHead[b]=i+1;
}
void drop(Vec p){if(!wall(p,3))setFood(spare++%pellets,p);}
int living(){int n=0;for(auto &s:snakes)if(s.n)n++;return n;}
void sortRanks(){
    // Reuse last order. Most ticks only a handful of scores change.
    for(int i=1;i<players;i++){
        int j=i,id=order[i];
        while(j>0){
            int prev=order[j-1];
            if(snakes[prev].score>snakes[id].score||
                (snakes[prev].score==snakes[id].score&&prev<id))break;
            order[j--]=prev;
        }
        order[j]=id;
    }
    for(int i=0;i<players;i++)rank[order[i]]=i+1;
}
void place(int id){
    Worm &w=snakes[id];
    Vec p={center,center};
    if(id){
        // Keep an empty buffer around the whole new body, even on respawn.
        bool valid=false;
        for(int tries=0;tries<120&&!valid;tries++){
            p=scatter();
            if(wall(p,46)||(p-snakes[0].pos[0]).len2()<130*130)continue;
            valid=true;
            near(p,53,[&](int b){
                for(int s=segmentHead[b]-1;s>=0&&valid;s=segmentNext[s]-1)
                    if((p-snakes[s/maxLength].pos[s%maxLength]).len2()<53*53)valid=false;
            });
        }
        if(!valid){w.respawn=1;return;}
    }
    w.heading=w.wanted={p.x>center?-1.f:1.f,0};
    w.n=id?10:12;w.fast=w.dash=false;w.respawn=0;
    for(int k=0;k<w.n;k++)w.pos[k]=p-w.heading*(k*4.f);
    indexWorm(id);
}
void reset(){
    elapsed=spare=kills=page=0;aim={1,0};
    memset(segmentHead,0,sizeof(segmentHead));memset(foodHead,0,sizeof(foodHead));
    for(int i=0;i<players;i++){
        order[i]=i;snakes[i].score=snakes[i].kos=snakes[i].n=0;place(i);
    }
    sortRanks();
    for(int i=0;i<pellets;i++)
        setFood(i,i<3?Vec{center+30.f*(i+1),center}:scatter(),true);
}
float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y;}
void think(int id){
    Worm &w=snakes[id];
    int level=save.difficulty;
    Vec h=w.pos[0],forward=w.heading,left={-forward.y,forward.x};
    Vec goal=forward,prey={},avoid={};
    float best=1e9,intercept=1e9;
    const float vision[]={52,82,106};
    float range=vision[level];
    near(h,range,[&](int b){
        for(int i=foodHead[b]-1;i>=0;i=foodNext[i]-1){
            Vec d=food[i]-h;
            float cost=d.len2();
            if(cost>range*range)continue;
            if(dot(d,forward)<0)cost+=level?1300:180;
            if(cost<best){best=cost;goal=d.unit();}
        }
        for(int s=segmentHead[b]-1;s>=0;s=segmentNext[s]-1){
            int j=s/maxLength,k=s%maxLength;
            if(j==id)continue;
            Worm &o=snakes[j];if(!o.n)continue;
            Vec delta=o.pos[k]-h;
            float ahead=dot(forward,delta);
            if(ahead<0)continue;
            if(level==2&&!k&&w.n>10){
                // Lead the other head and cut across its route if we can arrive first.
                Vec crossing=delta+o.heading*29;
                float d=crossing.len2();
                if(d>16*16&&d<47*47&&d<intercept&&dot(crossing,forward)>0
                    &&!wall(h+crossing,12)){
                    intercept=d;prey=crossing.unit();
                }
            }
            float look=level==0?9.f:level==1?17.f:24.f;
            if(ahead>look+6)continue;
            if(level==2&&k==0)delta=delta+o.heading*min(12.f,ahead);
            float sideDist=dot(left,delta);
            if(absf(sideDist)<(level==0?7.f:11.f))
                avoid=avoid+left*(sideDist>=0?-1.f:1.f);
        }
    });
    w.dash=false;
    if(intercept<1e9){goal=prey;w.dash=true;}
    else if(level==1&&w.n>15&&best>900&&best<2600&&dot(goal,forward)>.9f)w.dash=true;
    if(avoid.len2()>.1f){goal=avoid.unit();w.dash=false;}
    float look=level==0?13.f:level==1?21.f:31.f;
    if(wall(h+forward*look,6)||wall(h+goal*look,6)){
        bool goLeft=!wall(h+left*look,7);
        if(goLeft&&!wall(h-left*look,7))goLeft=dot(goal,left)>0;
        goal=left*(goLeft?1.f:-1.f);w.dash=false;
    }
    if(!level)goal=goal+left*((randomN(19)-9)*.04f);
    w.wanted=goal;
}
void step(){
    elapsed++;
    const int delay[]={15,7,3};
    for(int i=1;i<players;i++){
        Worm &w=snakes[i];
        if(!w.n&&--w.respawn<=0)place(i);
        if(w.n&&(elapsed+i)%delay[save.difficulty]==0)think(i);
    }
    memset(segmentHead,0,sizeof(segmentHead));
    for(int i=0;i<players;i++){
        Worm &w=snakes[i];if(!w.n)continue;
        Vec wanted=i?w.wanted:aim;
        Vec left={-w.heading.y,w.heading.x};
        float cross=dot(left,wanted);
        float turn=dot(w.heading,wanted)<0?(cross<0?-.157f:.157f):clamp(cross,-.157f,.157f);
        w.heading=(w.heading+left*turn).unit();
        w.fast=(i?w.dash:boost!=0)&&w.n>6;
        if(w.fast&&elapsed%30==0){
            drop(w.pos[--w.n]);
        }
        w.pos[0]=w.pos[0]+w.heading*(w.fast?1.84f:(i?1.01f:1.15f));
        for(int k=1;k<w.n;k++){
            Vec gap=w.pos[k-1]-w.pos[k];
            if(gap.len2()>16)w.pos[k]=w.pos[k-1]-gap.unit()*4;
        }
        indexWorm(i);
    }
    // Resolve hits simultaneously. A head-on collision eliminates both without a KO.
    int enemy[players];
    for(int i=0;i<players;i++){
        Vec h=snakes[i].pos[0];
        enemy[i]=-1;
        if(!snakes[i].n)continue;
        if(wall(h,3)){enemy[i]=i;continue;}
        near(h,7,[&](int b){
            for(int s=segmentHead[b]-1;s>=0&&enemy[i]<0;s=segmentNext[s]-1){
                int j=s/maxLength;
                if(j!=i&&(snakes[j].pos[s%maxLength]-h).len2()<38)enemy[i]=j;
            }
        });
    }
    for(int i=0;i<players;i++){
        int j=enemy[i];
        if(j>=0&&enemy[j]<0){
            snakes[j].score+=50;snakes[j].kos++;
            if(!j){points(50);kills++;save.kos++;cue(SOvertake);}
        }
    }
    for(int i=0;i<players;i++){
        Worm &w=snakes[i];if(!w.n)continue;
        Vec h=w.pos[0];
        if(enemy[i]>=0){
            if(!i){crash();continue;}
            for(int k=0;k<w.n;k+=2)drop(w.pos[k]);
            if((h-snakes[0].pos[0]).len2()<300*300)burst(h,0xffb869);
            w.n=0;w.respawn=190;continue;
        }
        near(h,7,[&](int b){
            for(int f=foodHead[b]-1;f>=0;){
                int next=foodNext[f]-1;
                if((food[f]-h).len2()<38){
                    if(i)++w.score;
                    else{loot();w.score=sessionScore;burst(food[f],save.threeD?displays[save.map].food:themes[save.theme].light);}
                    setFood(f,scatter());
                    if(w.n<maxLength){w.pos[w.n]=w.pos[w.n-1];w.n++;}
                }
                f=next;
            }
        });
    }
    sortRanks();
}
}
// Read-only standings for host tests and match statistics. Index 0 is the player.
API(standing) int standing(int id,int column){
    using namespace arena;
    if(id<0||id>=players)return -1;
    const auto &s=snakes[id];
    switch(column){
        case 0:return rank[id];
        case 1:return s.score;
        case 2:return s.kos;
        case 3:return s.n;
        case 4:return order[id];
        default:return -1;
    }
}
