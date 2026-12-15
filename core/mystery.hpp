// A single pending Rewind award. The original only offers one box per run.
// Keep the saved level from older profiles, including a subsequent shop upgrade.
bool boxOffered;
int scoreExtra,fruitExtra;
void announceAmount(const char *label,int value){
    announce(label);awardAmount=value;notice=2800;
}
void creditFruit(int count){
    save.coins=min(100000000,save.coins+count);
}
void gifts(){
    scoreExtra=fruitExtra=awardAmount=0;
    if(!save.gift)return;
    int lv=max(save.gift,strength(Mystery));save.gift=0;
    int roll=randomN(100);
    // AwardLottery uses integer rolls against thresholds scaled by 1 + 0.2*level.
    int draw=roll>20&&roll<=40?0:randomN(100)*5;
    int scale=5+lv;
    if(roll>60){
        int n=draw<2*scale?500:draw<5*scale?400:draw<10*scale?350:
              draw<25*scale?300:draw<50*scale?250:draw<80*scale?200:150;
        int added=min(2100000000LL-sessionScore,1LL*n*strength(Double));
        points(added);announceAmount("BOX / POINTS",added);
    }else if(roll>40){
        int n=draw<5*scale?250:draw<10*scale?200:draw<25*scale?150:draw<50*scale?100:50;
        creditFruit(n);announceAmount("BOX / FOOD",n);
    }else if(roll>20){
        freeRewind=true;announceAmount("BOX / REWIND",1);
    }else if(roll>5){
        scoreExtra=draw<5*scale?5:draw<15*scale?4:draw<30*scale?3:draw<60*scale?2:1;
        announceAmount("BOX / SCORE RATE",scoreExtra);
    }else{
        fruitExtra=draw<scale?3:draw<5*scale?2:1;
        announceAmount("BOX / FOOD RATE",fruitExtra);
    }
    cue(SMysteryboxAward);
}
