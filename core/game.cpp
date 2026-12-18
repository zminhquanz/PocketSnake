// Freestanding wasm32. The hosts only exchange input, save data and draw commands.
#define API(name) extern "C" __attribute__((export_name(#name)))
using u32 = unsigned;
extern "C" void* memset(void* p,int c,unsigned long n){
    for(unsigned i=0;i<n;i++) ((unsigned char*)p)[i]=c;
    return p;
}
extern "C" void* memcpy(void* p,const void* q,unsigned long n){
    for(unsigned i=0;i<n;i++) ((unsigned char*)p)[i]=((const unsigned char*)q)[i];
    return p;
}
template<class T> T min(T a,T b){return a<b?a:b;}
template<class T> T max(T a,T b){return a>b?a:b;}
template<class T> T clamp(T a,T lo,T hi){return min(hi,max(lo,a));}
float absf(float x){return x<0?-x:x;}
float root(float x){return __builtin_sqrtf(x);}
struct Vec{
    float x,y;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y};}
    Vec operator*(float t)const{return {x*t,y*t};}
    float len2()const{return x*x+y*y;}
    Vec unit()const{return *this*(1.f/max(.0001f,root(len2())));}
};
u32 seed=1;
int randomN(int n){
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return int(seed%unsigned(n));
}
enum Screen {Home,Shop,Help,Ready,Playing,Pause,Dead,Reversing,Won,Missions,Standings,Options,Players,Credits,Achievements};
enum Action {Up=1,Right,Down,Left,Enter,Back,Special,Sound,Start,Mode,Store,Guide,
    Return,Prev,Next,Purchase,Tab,Restart,Resume,PauseGame,Leave,Goals,Scores,Easy,Medium,Hard,
    Classic,Smooth,ShowThemes,ShowMaps,ShowPowers,SongList,OpenOptions,ShowSkins,
    MusicSwitch,SfxSwitch,MusicVolume,SfxVolume,View2D,View3D,PickTrack,UseGL=60,UseGPU,
    OpenPlayers,NewUser,EditUser,DeleteUser,ConfirmDelete,EraseChar,ShowObstacles,PickUser=70,PrevOrientation=78,NextOrientation,PayRewind,PrevTheme,NextTheme,ShowCredits,ShowAchievements,
    AchievementEasy,AchievementMedium,AchievementHard,OpenArenaSettings,PopulationAuto,PopulationLow,PopulationMedium,PopulationHigh,OpenTouch,PickSwipe,PickPad,PickTap,ViewLowPoly=99,NameChar=100};
enum ViewMode {FlatView,DepthView,LowPolyView};
constexpr char gameVersion[]="1.23.0";
constexpr int achievementTierCount=AchievementHard-AchievementEasy+1;
int achievementTier;
enum TouchMode {Swipe,Pad,Tap};
int &touchMode();
bool androidInput;
API(touchPlatform) void touchPlatform(int android){androidInput=android!=0;}
int controlMode(){return !androidInput&&touchMode()==Pad?Swipe:touchMode();}
int &populationMode();
enum Item {Plain,Magnet,Double,Slow,MultiPoint,HeadStart,Mystery,Trail,SuperSize,Bomb,Paradise,Pollen,Helmet,Plasma};
constexpr int powerCount=Plasma;
struct Save{
    int version,coins,record[2],themes,maps,theme,map,mute,mode,total,kos,difficulty;
    int smooth,level[3],quest[3],progress[3],lastReward;
    u32 rewardSeed;
    int completed,song,moreLevels[powerCount-3],gift;
    int musicOff,sfxOff,musicVolume,sfxVolume,viewMode,skins,skin;
} save;
bool isLowPoly(){return save.viewMode==LowPolyView;}
API(profile) int profile(){return (int)&save;}
API(profileSize) int profileSize(){return sizeof(save);}
Screen screen=Home;
#include "audio.hpp"
int timeMs,sessionScore,eaten,bonus,toast,shake,boost,reward;
bool freeRewind;
int category,choice;
int W=480,H=270,CX=240,CY=135;
// The safe rectangle positions UI. The camera and scenery can fill the entire
// framebuffer. All distances use the same physical pixels per game unit.
int &orientation();
struct Viewport {
    int left,top,right,bottom;
    float x,y,sx,sy;
    void fit(int width,int height){
        float w=float(max(1,width)),h=float(max(1,height));
        float l=clamp(float(left),0.f,w*.35f),r=clamp(float(right),0.f,w*.35f);
        float t=clamp(float(top),0.f,h*.35f),b=clamp(float(bottom),0.f,h*.35f);
        float safeW=w-l-r,safeH=h-t-b;
        // Keep the same playfield and input transform even when the host
        // cannot rotate (desktop, split-screen or a locked browser tab).
        if(orientation()==1&&safeW<safeH*1.1f){
            float h1=safeW*.75f;t+=(safeH-h1)*.5f;safeH=h1;
        }else if(orientation()==2&&safeH<safeW*1.1f){
            float w1=safeH*.75f;l+=(safeW-w1)*.5f;safeW=w1;
        }
        // Near-square windows need enough height to place the logo below the toolbar.
        float innerW=safeW*(safeW>safeH?.93f:.97f),innerH=safeH*.94f;
        float scale=min(min(innerW/240,innerH/270),max(innerW/440,innerH/320));
        CX=int(.5f*innerW/scale+.0001f);CY=int(.5f*innerH/scale+.0001f);
        W=CX*2;H=CY*2;
        sx=scale/w;sy=scale/h;
        x=(l+safeW*.5f-CX*scale)/w;y=(t+safeH*.5f-CY*scale)/h;
    }
    Vec local(float u,float v)const{return {(u-x)/sx,(v-y)/sy};}
} view;
API(insets) void insets(int l,int t,int r,int b){
    view.left=l;view.top=t;view.right=r;view.bottom=b;
}
const int dx[]={0,0,1,0,-1},dy[]={0,-1,0,1,0};
#include "catalog.hpp"
int& owned(){return category==Obstacles?challenge().owned:category==Skins?save.skins:category==Maps?save.maps:save.themes;}
int& equipped(){return themeShop()?theme3D():category==Obstacles?challenge().active:category==Skins?save.skin:category==Maps?save.map:save.theme;}
bool isSquareChoice(){return category==Skins&&choice==squareChoice;}
bool unlocked(int id){
    if(themeShop())return canUseTheme(id,save.maps,save.themes);
    return (category==Skins&&id==squareChoice)||(owned()&(1<<id));
}
bool unlocked(){return unlocked(choice);}
int selectedItem(){return category==Skins&&squareSnake()?squareChoice:equipped();}
void award(int amount,bool groupDone){
    if(!bonus)unlockedMap=-1;
    if(save.completed<100000000)++save.completed;
    int map=groupDone?nextMap():-1;
    if(map>=0){
        save.maps|=1<<map;unlockedMap=map;
        cue(nextMap()==-1?SAllMissionsCompleted:SLevelUnlocked);
    }else cue(SMissionCompleted);
    reward=(bonus?reward:0)+amount;
    save.coins=min(100000000,save.coins+amount);bonus=2200;
}
#include "quests.hpp"
void points(int value){
    sessionScore+=min(value,2100000000-sessionScore);
    int &best=save.record[save.mode];
    quests::score(value);
    best=max(best,sessionScore);
}
// The pickup that crosses a quest target is scored at the previous rate.
int loot(int multiplier=1,int soundId=SFruit,int scoreExtra=0,int item=Plain){
    int value=int(min(2100000000LL,1LL*(foodValue()+scoreExtra)*multiplier));
    save.coins=min(100000000,save.coins+1);save.total=min(100000000,save.total+1);
    ++eaten;cue(soundId);quests::collect(item);points(value);
    return value;
}
struct Spark{Vec pos,velocity;int age,color,life;float spin;} sparks[176];
int sparkIndex,tailAge;
struct Indicator{int cell,amount,kind,remaining;} indicators[12];
int indicatorIndex;
// The particle stream must never advance the RNG used to place food.
u32 effectSeed;
float fxRandom(){
    effectSeed=1664525*effectSeed+1013904223;
    return (effectSeed>>8)/16777216.f;
}
Vec scatter(){
    for(int i=0;i<8;i++){
        Vec v{fxRandom()*2-1,fxRandom()*2-1};
        if(v.len2()>.001f&&v.len2()<=1)return v.unit();
    }
    return {1,0};
}
void pollenCloud(Vec center,int color){
    for(int i=25,n=30;i<70&&n;i++)if(sparks[i].age<=0){
        sparks[i]={center,scatter()*((300+100*fxRandom())/32000),2000,color,2000,0};
        --n;
    }
}
void fragments(Vec center,int kind){
    constexpr int counts[]={4,7,5,7,5,5,8,5,5,7,6,4,5,6};
    constexpr int whiteCount[]={0,2,0,1,1,0,0,0,0,1,0,2,0,0};
    constexpr int colors[]={0x90ee90,0xc93d3d,0xffa500,0xaf6161,0xc1f253,0xffffff,0xffb6c1,
                            0x12bfbf,0xd3d3d3,0xff5b1b,0xc04343,0xff6dfa,0x82f2ff,0x9eacff};
    int n=counts[kind];
    for(int i=0;i<25&&n;i++)if(sparks[i].age<=0){
        int c=n<=whiteCount[kind]?(kind==Pollen?0x69c42d:0xffffff):colors[kind];
        if(save.map==KoiGarden)c=displays[save.map].food;
        int life=500+int(1000*fxRandom());
        sparks[i]={center,scatter()*((70+10*fxRandom())/32000),life,c,life,fxRandom()*10-5};
        --n;
    }
    if(kind==Pollen)pollenCloud(center,colors[kind]);
}
void burst(Vec p,int c){
    for(int i=0;i<(save.mode?12:5);i++){
        Spark &s=sparks[70+sparkIndex++%106];
        if(save.mode)s={p,{(randomN(51)-25)*.001f,(randomN(51)-25)*.001f},250+randomN(250),c,0,0};
        else s={p,scatter()*(.002f+fxRandom()*.002f),250+int(150*fxRandom()),c,0,0};
        s.life=s.age;
    }
}
bool showingImpact(){return screen==Dead&&shake>(save.viewMode&&!save.mode?1750:2580);}
void crash(){quests::crashed();screen=Dead;shake=3000;cue(SCrash);boost=0;}
#include "rewind.hpp"
#include "arena.hpp"
int held,remainder;
bool steering;
#include "options.hpp"
#include "players.hpp"
#include "paint.hpp"
#include "presentation.hpp"
void begin(){
    freeRewind=false;
    sessionScore=eaten=bonus=shake=boost=toast=held=remainder=0;
    tailAge=indicatorIndex=sparkIndex=0;effectSeed=seed;
    for(auto &s:sparks)s.age=0;
    for(auto &p:indicators)p.remaining=0;
    if(save.mode)arena::reset();
    else{
        quests::start();
        grid::reset();
    }
    screen=Ready;cue(SButton);
}
void prepare(int n){
    cueCount=options::drag=0;steering=false;seed=n?unsigned(n):1;
    if(save.version==1){save.version=2;save.difficulty=1;}
    if((save.version<2||save.version>5)||save.theme<0||save.theme>=themeCount||save.map<0||save.map>=mapCount||
       !(save.themes&1)||!(save.maps&1)||save.coins<0||save.coins>100000000||
       save.total<0||save.total>100000000||save.kos<0||save.kos>100000000||save.record[0]<0||save.record[1]<0||
       !(save.themes&(1<<save.theme))||!(save.maps&(1<<save.map))){
        save={};save.version=2;save.themes=save.maps=save.difficulty=1;
    }
    if(save.version==2){
        // Preserve every previously owned item, including free 1.2 unlocks.
        save.version=3;save.smooth=1;
        for(int i=0;i<3;i++){
            save.level[i]=1;save.quest[i]=save.progress[i]=0;
        }
        save.rewardSeed=0;save.lastReward=0;
    }
    if(!save.rewardSeed)save.rewardSeed=seed;
    save.smooth&=1;
    for(auto &lv:save.level)lv=clamp(lv,1,maxLevel);
    if(save.version==3){
        // Older saves only record the three quest positions modulo five.
        for(int &id:save.quest)if(id<0||id>=5)id=0;
        save.completed=save.quest[0]+save.quest[1]+save.quest[2];
        if(!save.completed&&save.lastReward)save.completed=5;
        save.maps|=(1<<min(save.completed+1,mapCount))-1;
        save.song=save.gift=0;
        for(auto &lv:save.moreLevels)lv=1;
        save.version=4;
    }
    if(save.version==4){
        save.musicOff=save.sfxOff=save.viewMode=save.skin=0;
        save.skins=1;save.musicVolume=save.sfxVolume=70;save.version=5;
    }
    save.musicOff&=1;save.sfxOff&=1;
    if(save.viewMode<FlatView||save.viewMode>LowPolyView)save.viewMode=FlatView;
    save.musicVolume=clamp(save.musicVolume,0,100);
    save.sfxVolume=clamp(save.sfxVolume,0,100);
    save.skins=(save.skins&((1<<skinCount)-1))|1;
    if(save.skin<0||save.skin>=skinCount||!(save.skins&(1<<save.skin)))save.skin=0;
    quests::check();
    save.completed=clamp(save.completed,0,100000000);
    save.song=clamp(save.song,0,trackCount-1);
    save.gift=clamp(save.gift,0,maxLevel);
    for(int i=3;i<powerCount;i++)level(i)=clamp(level(i),1,max(maxLevel,powerCap(i)));
    if(save.difficulty<0||save.difficulty>2)save.difficulty=1;
    for(int i=0;i<themeCount;i++)if(!themes[i].price)save.themes|=1<<i;
    save.mode&=1;save.mute&=1;screen=Home;
}
API(state) int state(int k){
    switch(k){
        case 1:return sessionScore;
        case 2:return eaten;
        case 3:return save.mode?arena::snakes[0].n:grid::size;
        case 4:return freeRewind;
        case 5:return grid::body[0];
        case 6:return arena::living();
        case 7:return save.mode;
        case 8:return save.difficulty;
        case 9:return arena::page;
        case 10:return arena::extent;
        case 11:return save.mute||save.musicOff?0:save.song+1;
        case 12:return foodValue();
        case 13:return save.completed;
        case 14:return save.mute||save.musicOff?0:save.musicVolume;
        case 15:return save.mute||save.sfxOff?0:save.sfxVolume;
        case 16:return int(grid::pace);
        case 17:return grid::span;
        case 18:return options::request;
        case 19:return options::active;
        case 20:return users::editing();
        case 21:return users::book.count;
        case 22:return users::book.active;
        case 23:return challenge().active;
        case 24:return squareSnake();
        case 25:return orientation();
        case 26:return save.mode?foodValue():grid::scoreRate();
        case 27:return save.mode?0:grid::rewindPrice();
        case 28:return theme3D();
        case 29:return themeMap(theme3D());
        case 30:return populationMode();
        case 31:return arena::players-1;
        case 32:return int(arena::zoom*1000);
        case 33:return touchMode();
        default:return screen;
    }
}
void action(int a){
    if(screen==Players){users::handle(a);return;}
    if(a==Sound){save.mute^=1;cueCount=0;cue(SButton);return;}
    if(screen==Options){options::handle(a);return;}
    if(a==OpenOptions&&(screen==Home||screen==Ready||screen==Playing||screen==Pause)){
        options::open();return;
    }
    if(a==PauseGame){steering=false;if(screen==Playing||screen==Ready)screen=Pause;held=boost=0;return;}
    if(screen==Standings){
        if(a==Left||a==Prev)arena::page=(arena::page+arena::pages-1)%arena::pages;
        if(a==Right||a==Next)arena::page=(arena::page+1)%arena::pages;
        if(a==Back||a==Scores||a==Enter)screen=arena::previous;
        return;
    }
    if(a==Scores&&save.mode&&(screen==Ready||screen==Playing||screen==Pause||screen==Dead)){
        arena::previous=screen;arena::page=0;
        screen=Standings;held=boost=0;return;
    }
    if(screen==Playing||screen==Ready){
        if(a==Back||a==Enter){if(screen==Ready&&a==Enter)screen=Playing;else action(PauseGame);return;}
        if(a==Special&&save.mode){boost=1;screen=Playing;}
        if(a>=Up&&a<=Left){
            if(save.mode){held|=1<<a;arena::aim={(float)dx[a],(float)dy[a]};}
            else grid::turn(a);
            screen=Playing;
        }
        return;
    }
    if(screen==Reversing)return;
    if(a!=Purchase&&a!=Enter)cue(SButton);
    if(a==Return||a==Leave){screen=Home;return;}
    switch(screen){
    case Home:
        if(a==OpenPlayers)users::open();
        if(a==Start||a==Enter)begin();
        if(a==Left||a==Right||a==Mode)save.mode^=1;
        if(save.mode){
            if(a>=Easy&&a<=Hard)save.difficulty=a-Easy;
            if(a==Up||a==Down)save.difficulty=(save.difficulty+(a==Up?2:1))%3;
        }
        else if(a==Up||a==Down)save.smooth^=1;
        else if(a==Classic||a==Smooth)save.smooth=a==Smooth;
        if(a==Store||a==ShowObstacles){cue(SStash);category=a==Store?Themes:Obstacles;choice=equipped();screen=Shop;toast=0;}
        if(a==Guide)screen=Help;
        if(a==Goals)screen=Missions;
        if(a==ShowAchievements){achievementTier=0;screen=Achievements;}
        break;
    case Shop:
        toast=0;
        if(a==Goals){screen=Missions;break;}
        if(a==Back)screen=Home;
        if(a==Prev||a==Left)choice=(choice+catalogSize()-1)%catalogSize();
        if(a==Next||a==Right)choice=(choice+1)%catalogSize();
        if(a==Tab||a==Up||a==Down||a==ShowSkins||a==ShowObstacles||(a>=ShowThemes&&a<=ShowPowers)){
            category=a==ShowObstacles?Obstacles:a==ShowSkins?Skins:a>=ShowThemes?a-ShowThemes:
                     (category+(a==Up?departmentCount-1:1))%departmentCount;
            choice=category==Powers?0:selectedItem();
        }
        if(a==Purchase||a==Enter){
            if(category==Powers){
                if(powerMaxed())break;
                if(save.coins<price()){toast=1250;break;}
                save.coins-=price();level(choice)++;cue(SUpgrade);
                break;
            }
            if((category==Maps||(themeShop()&&!premiumTheme(choice)))&&!unlocked()){screen=Missions;break;}
            if(!unlocked()){
                if(save.coins<price()){toast=1250;return;}
                save.coins-=price();owned()|=themeShop()?themeOwnershipBit(choice):1<<choice;
            }
            if(category==Skins)squareSnake()=isSquareChoice();
            if(!isSquareChoice())equipped()=choice;
            cue(SStashfruit);
        }
        break;
    case Missions:if(a==Enter||a==Back)screen=Home;break;
    case Achievements:
        if(a==Enter||a==Back)screen=Home;
        else if(a>=AchievementEasy&&a<=AchievementHard)achievementTier=a-AchievementEasy;
        else if(a==Left||a==Right)
            achievementTier=clamp(achievementTier+(a==Left?-1:1),0,achievementTierCount-1);
        break;
    case Help:
        if(a==ShowCredits)screen=Credits;
        else if(a==Enter||a==Back)screen=Home;
        break;
    case Credits:
        if(a==Guide||a==Enter||a==Back)screen=Help;
        break;
    case Pause:if(a==Back||a==Enter||a==Resume)screen=Ready;
        else if(a==Restart)begin();
        break;
    case Dead:case Won:
        if(a==Special||a==PayRewind)grid::rewind(a==PayRewind||!freeRewind);
        if(a==Restart||a==Enter)begin();
        if(a==Back)screen=Home;
        break;
    default:break;
    }
}
API(key) void key(int a){
    if(a>0&&a!=PauseGame)presentation::skipLogo();
    if(a>0)action(a);
    else if(a==-Special)boost=0;
    else if(a>=-4&&a<0)held&=~(1<<(-a));
}
Vec touchOrigin;
#include "touch.hpp"
API(pointer) void pointer(int type,float x,float y){
    if(type==3){steering=false;boost=options::drag=0;return;}
    if(!view.sx||!view.sy)return;
    Vec p=view.local(x,y);
    if(screen==Options&&type&&options::drag){
        options::slide(p.x,type==2);return;
    }
    if(type==0){
        presentation::skipLogo();
        // Keyboard and touch events can both arrive between two rendered frames.
        if(!nHits||screen!=paintedScreen||save.mode!=paintedMode||screen==Shop||screen==Options||screen==Players){
            bool same=screen==paintedScreen&&save.mode==paintedMode;
            paint();
            presentation::baseCount=same?count:0;
        }
        steering=false;
        for(int i=nHits-1;i>=0;--i){
            Hit h=hits[i];
            if(absf(p.x-h.x)<=h.w/2&&absf(p.y-h.y)<=h.h/2){
                action(h.action);
                if(screen==Options&&options::drag)options::slide(p.x,false);
                return;
            }
        }
        if(screen==Options&&options::list){options::handle(Back);return;}
        steering=screen==Playing||screen==Ready;
        touchOrigin=p;
    }
    if(steering&&(screen==Playing||screen==Ready)){
        Vec delta=p-touchOrigin;
        if(save.mode){
            if(type==0)delta=p-Vec{float(CX),float(CY)};
            if(save.viewMode)delta.y/=pitchCos;
            if(delta.len2()>12){arena::aim=delta.unit();screen=Playing;}
        }else touch::input(type,p);
    }
    if(type==2){boost=0;steering=false;}
}
API(frame) int frame(int dt,int width,int height){
    view.fit(width,height);
    dt=clamp(dt,0,100);timeMs=(timeMs+dt)%3600000;
    int visualDt=dt;
    if(screen==Options)dt=0;
    bonus=max(0,bonus-dt);shake=max(0,shake-dt);toast=max(0,toast-dt);
    for(auto &p:indicators)if(p.remaining>0)p.remaining-=dt;
    for(auto &s:sparks)if(s.age>0){
        float speed=(&s<sparks+25)?(s.age-dt*.5f)/s.life:1.f;
        s.pos=s.pos+s.velocity*(dt*speed);
        s.age-=dt;
    }
    if(!save.mode&&(screen==Ready||screen==Playing))grid::gift::update(dt);
    if(screen==Reversing)grid::back(dt);
    else if(screen==Playing){
        if(save.mode){
            if(held){
                Vec v={};for(int i=1;i<=4;i++)if(held&(1<<i))v=v+Vec{float(dx[i]),float(dy[i])};
                if(v.len2()>0)arena::aim=v.unit();
            }
            remainder+=dt;
            while(remainder>=16&&screen==Playing){arena::step();remainder-=16;}
            arena::updateZoom(dt);
        }else grid::tick(dt);
        if((save.map==LunarBase||(!save.viewMode&&save.theme==6))&&screen==Playing&&(tailAge+=dt)>=63){
            tailAge-=63;
            auto &w=arena::snakes[0];
            Vec tail=save.mode?w.pos[w.n-1]:grid::display(grid::size-1);
            float drift=(sparkIndex%5-2)*(save.mode?.00085f:.00014f);
            int life=save.viewMode?5000+int(15000*fxRandom()):1200;
            sparks[70+sparkIndex++%106]={tail,{drift,-absf(drift)},life,0xb1edff,life,0};
        }
    }
    presentation::render(visualDt,width,height);
    return count;
}
