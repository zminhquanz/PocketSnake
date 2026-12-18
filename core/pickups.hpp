// Reserve separate slots for standard food, timed powers, pollen and Paradise.
int paidRewinds,shield,plasma,zap,zapCell,pollen,pollenCount,rotation,lastPoints;
int pollenInterval;
int attempts,awardAmount;
int path[80],pathLength,pathStep,pathTime,notice,rewindSteps;
const char *message;
void announce(const char *label){
    message=label;awardAmount=0;notice=1500;
}
int findItem(int p){
    for(int i=0;i<slots;i++)if(pickup[i]==p)return i;
    return -1;
}
#include "mystery.hpp"
// The warning uses the pickup lifetime, never the active effect timer.
// FruitObject.Update resets opacity each second during the last 3000 ms.
float pickupOpacity(int slot){
    int ms=expiry[slot];
    return ms>0&&ms<=3000?.3f+.7f*((ms%1000)/1000.f):1.f;
}
int rateBonus;
int powerRate(){return strength(Double)+rateBonus+scoreExtra;}
int scoreRate(){return powerRate()+foodValue()-1;}
int powerPoints(int amount){return int(min(2100000000LL,1LL*amount*powerRate()));}
void newSpecial(){
    constexpr int frequent[]={MultiPoint,MultiPoint,MultiPoint,Double,Double,Double,Magnet,SuperSize,Slow};
    int first=frequent[randomN(pace<150?9:8)];
    int choices[powerCount],n=0;
    for(int k=1;k<=powerCount;k++){
        if(k==first||k==HeadStart||k==Paradise)continue;
        if(k==Trail&&(attempts<=0||pace<=160||targetLength>80))continue;
        if(k==Mystery&&(boxOffered||targetLength<40))continue;
        if(k==Slow&&pace>220)continue;
        if((k==Bomb||k==Pollen)&&size-1>200)continue;
        choices[n++]=k;
    }
    int second=choices[randomN(n)];
    if(second==Mystery)boxOffered=true;
    for(int i=0;i<2;i++){
        int j=firstPower+i;
        kind[j]=i?second:first;
        spawn(j);
        int k=kind[j];
        int extra=k==MultiPoint||k==Bomb?strength(k):0;
        expiry[j]=7000+500*i+extra;
    }
    rotation=15000;
}
int transition,paradiseCount,bonusIndex,bonusWait;
void enterParadise(){
    constexpr int speeds[]={200,150,100,80,60,40};
    constexpr int floors[]={90,90,90,80,40,10};
    constexpr int limits[]={330,330,200,180,150,130};
    int i=min(paradiseCount++,5);
    pace=speeds[i];paceLimit=limits[i];paceFloor=floors[i];paceClock=250;
    previousTail=-1;tailPhase=tailRate=0;
    size=1;targetLength=longest=initialLength;dir=Right;body[0]=cols*6;
    elapsed=queued=travel=slow=magnet=zap=pollen=pollenCount=0;
    attempts=5;rotation=15000;
    for(int &p:pickup)p=-1;
    for(int &ms:expiry)ms=0;
    bonusIndex=bonusWait=0;
    cue(SParadiseDelay);announce("PARADISE");
}
void bonusDrops(int dt){
    if(bonusIndex>=71)return;
    bonusWait-=dt;
    while(bonusWait<=0&&bonusIndex<71){
        constexpr int first[]={Magnet,MultiPoint,MultiPoint,Magnet,MultiPoint,MultiPoint,Paradise,Slow};
        constexpr int last[]={Magnet,MultiPoint,Slow};
        int i=bonusIndex++,j=bonusSlot+i;
        kind[j]=i<8?first[i]:i>=68?last[i-68]:(i-8)%6==5?Double:Plain;
        spawn(j);
        if(kind[j]==Slow){
            expiry[j]=max(0,7000+bonusWait);
            if(!expiry[j])pickup[j]=-1;
        }
        bonusWait+=30+5*bonusIndex;
    }
}
#include "trail.hpp"
void resetItems(){
    transition=paradiseCount=0;bonusIndex=71;
    paidRewinds=0;attempts=5;boxOffered=false;
    shield=plasma=zap=pollen=pollenCount=lastPoints=0;
    pathLength=pathStep=pathTime=notice=0;
    trailAge=trailFade=trailFadeLength=trailFadeStep=0;
    rateBonus=0;rotation=20000;
    int opening=cols*4+7;
    if(level(HeadStart-1)>1){
        kind[openingSlot]=HeadStart;
        if(findItem(opening)<0&&!wall(opening%cols,opening/cols))pickup[openingSlot]=opening;
        else spawn(openingSlot,true);
    }
    gift::start();
}
int paradisePoints(){
    constexpr int rate[]={100,80,60,50,45,40,35,30,25,20,15,10};
    int pct=rate[min(paidRewinds,11)];
    return sessionScore/100*pct+(sessionScore%100)*pct/100;
}
void activate(int k){
    if(!save.viewMode&&k!=Double)announce(powers[k-1].name);
    int n=strength(k);
    switch(k){
    case Magnet: magnet=n;break;
    case Double:
        if(rateBonus<100000000)++rateBonus;
        notice=0;break;
    case Slow:{
        constexpr float damp[]={.07f,.09f,.12f,.15f,.20f};
        pace=min(paceLimit,pace*(1+damp[level(Slow-1)-1]));
        slow=n;break;
    }
    case MultiPoint:points(powerPoints(5));break;
    case HeadStart:if(level(HeadStart-1)>1)points(powerPoints(150));break;
    case Mystery: save.gift=max(save.gift,n);announce("GIFT NEXT RUN");break;
    case Trail: startPath();break;
    case SuperSize: targetLength=min(cells-1,targetLength+n);break;
    case Bomb: break; // collectItems scores each existing pickup exactly once.
    case Paradise: points(paradisePoints());break;
    case Pollen: pollen=1000;pollenInterval=200;pollenCount+=n;break;
    case Helmet: shield=n;break;
    case Plasma: plasma=n;break;
    }
}
void consume(int j){
    int k=kind[j],p=pickup[j];
    pickup[j]=-1;expiry[j]=0;
    int scoreBefore=sessionScore;
    if(k==Plain){
        targetLength=min(cells-1,targetLength+1);
        if(fruitExtra)creditFruit(fruitExtra);
        loot(1,SFruit,scoreRate()-foodValue());
    }else{
        // Only point fruit awards a normal meal, coin and length.
        cue(powers[k-1].sound);
        quests::collect(k);
    }
    Vec point={float(p%cols),float(p/cols)};
    if(save.viewMode)fragments(point,k);
    else{
        burst(point,k?powers[k-1].light:themes[save.theme].light);
        if(k==Pollen)pollenCloud(point,powers[k-1].light);
    }
    if(k)activate(k);
    if(save.viewMode){
        bool label=k&&k!=MultiPoint&&k!=HeadStart&&k!=Double;
        indicators[indicatorIndex++%12]={p,k==Double?scoreRate():sessionScore-scoreBefore,k,label?1000:1500};
    }
}
void collectItems(int j){
    int before=sessionScore;
    lastKind=kind[j];
    consume(j);
    // Walk the old board only. Respawning inside this loop would pay twice.
    if(lastKind==Bomb){
        for(int i=0;i<slots;i++)if(pickup[i]>=0){consume(i);quests::track(quests::BombFood);}
        announce("FRUIT BOMB");
    }
    lastPoints=sessionScore-before;flash=550;
    if(!pathLength)refill();
}
void afterMove(int j,int x,int y){
    if(pathLength){followPath();quests::afterCell();return;}
    if(j<0&&(magnet||(plasma&&steps%3==0))){
        int best=cells*2;
        for(int i=0;i<slots;i++)if(pickup[i]>=0){
            int a=pickup[i]%cols-x,b=pickup[i]/cols-y;
            int dist=a*a+b*b;
            if(dist<best){best=dist;j=i;}
        }
        if(j>=0&&magnet&&best<=magnetRange2(level(0)))quests::pulled();
        else if(j>=0&&plasma&&steps%3==0&&best<=81){
            zap=220;zapCell=pickup[j];cue(SPlasmacatch);
        }else j=-1;
    }
    if(j>=0)collectItems(j);else quests::afterCell();
}
void updateItems(int dt){
    if(magnet&&magnet<=dt)quests::expired();
    magnet=max(0,magnet-dt);slow=max(0,slow-dt);
    shield=max(0,shield-dt);plasma=max(0,plasma-dt);flash=max(0,flash-dt);
    notice=max(0,notice-dt);zap=max(0,zap-dt);
    if(pathLength){updatePath(dt);return;}
    trailFade=max(0,trailFade-dt);
    if(!trailFade)trailFadeLength=trailFadeStep=0;
    for(int j=firstPower;j<slots;j++)if(expiry[j]>0){
        expiry[j]=max(0,expiry[j]-dt);
        if(!expiry[j])pickup[j]=-1;
    }
    bonusDrops(dt);
    if((rotation-=dt)<=0)newSpecial();
    if(pollen&&(pollen-=dt)<=0){
        pollen=0;
        for(int i=openingSlot+1;i<bonusSlot&&pollenCount;i++)if(pickup[i]<0){
            kind[i]=Plain;spawn(i);--pollenCount;
            if(pickup[i]>=0)quests::track(quests::Planted);
            if(pollenCount){
                pollen=pollenInterval;
                pollenInterval=min(500,pollenInterval+5);
            }
            cue(SStashfruit);return;
        }
        pollenCount=0;
    }
}
