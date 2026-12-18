// A single pending Rewind award. The original only offers one box per run.
bool boxOffered;
int scoreExtra,fruitExtra;
void announceAmount(const char *label,int value){
    announce(label);awardAmount=value;notice=2800;
}
void creditFruit(int count){
    save.coins=min(100000000,save.coins+count);
}
namespace gift {
// The frame counter starts at -2. Frame 01 holds until the counter catches
// up, and the lookup after frame 23 switches to the two split layers.
constexpr int enter=1500,frameMs=100,frames=23,split=(frames+3)*frameMs;
constexpr int drop=split+1500,fade=drop+1000,end=fade+2000;
int age=end;
enum Kind {Points,Food,Rewind,ScoreRate,FoodRate};
struct Award {Kind kind;int amount;};
Award award;
Award drawAward(int lv){
    int roll=randomN(100);
    // Preserve lottery order and random number consumption at level start.
    int draw=roll>20&&roll<=40?0:randomN(100)*5;
    int scale=5+lv;
    if(roll>60){
        int n=draw<2*scale?500:draw<5*scale?400:draw<10*scale?350:
              draw<25*scale?300:draw<50*scale?250:draw<80*scale?200:150;
        return {Points,n*strength(Double)};
    }
    if(roll>40)return {Food,draw<5*scale?250:draw<10*scale?200:draw<25*scale?150:draw<50*scale?100:50};
    if(roll>20)return {Rewind,1};
    if(roll>5)return {ScoreRate,draw<5*scale?5:draw<15*scale?4:draw<30*scale?3:draw<60*scale?2:1};
    return {FoodRate,draw<scale?3:draw<5*scale?2:1};
}
void start(){
    scoreExtra=fruitExtra=awardAmount=0;
    age=save.gift?0:end;
    if(save.gift)award=drawAward(max(save.gift,strength(Mystery)));
}
void update(int dt){
    if(age>=end)return;
    int before=age;
    age=min(end,age+dt);
    if(before>=split||age<split)return;
    // Keep the saved pickup pending across exits until the reveal itself.
    save.gift=0;
    switch(award.kind){
    case Points:award.amount=min(2100000000-sessionScore,award.amount);points(award.amount);break;
    case Food:creditFruit(award.amount);break;
    case Rewind:freeRewind=true;break;
    case ScoreRate:scoreExtra=award.amount;break;
    case FoodRate:fruitExtra=award.amount;break;
    }
    cue(SMysteryboxAward);
}
}
