// IDs follow the sorted sound bank. Keep concurrent pickup and quest cues.
enum Cue {SAllMissionsCompleted=1,
    SBlink=2,
    SButton=3,
    SCrash=4,
    SFruit=5,
    SFruitbomb=6,
    SFruitmagnet=7,
    SHeartbeat=8,
    SImpact=9,
    SLevelReward=10,
    SLevelUnlock=11,
    SLevelUnlocked=12,
    SMissionCompleted=13,
    SMultiplier=14,
    SMultipoint=15,
    SMysterybox=16,
    SMysteryboxAward=17,
    SOnetwothreetechno=18,
    SOvertake=19,
    SParadiseDelay=20,
    SParadiseEntry=21,
    SParadisebonus=22,
    SPlasmaball=23,
    SPlasmacatch=24,
    SPointcube=25,
    SPollenator=26,
    SSnail=27,
    SStash=28,
    SStashfruit=29,
    SSupersizer=30,
    STrailblazer=31,
    STrailblazerArrow=32,
    STrailblazerCompleted=33,
    STrailblazerFailed=34,
    STrailblazerStepA=35,
    STrailblazerStepAup=36,
    STrailblazerStepB=37,
    STrailblazerStepC=38,
    STrailblazerStepCup=39,
    STrailblazerStepD=40,
    STrailblazerStepDup=41,
    STrailblazerStepE=42,
    STrailblazerStepF=43,
    STrailblazerStepFup=44,
    STrailblazerStepG=45,
    STrailblazerStepGup=46,
    SUpgrade=47};
int cues[16],cueCount;
void cue(int id){
    if(save.mute||save.sfxOff||!save.sfxVolume||id<=0||id>47)return;
    for(int i=0;i<cueCount;i++)if(cues[i]==id)return;
    if(cueCount<16)cues[cueCount++]=id;
}
API(sound) int sound(){
    if(!cueCount||save.mute||save.sfxOff||!save.sfxVolume){cueCount=0;return 0;}
    int id=cues[0];--cueCount;
    for(int j=0;j<cueCount;j++)cues[j]=cues[j+1];
    return id;
}
constexpr const char* trackNames[]={"ATMOSPHERE","BUD PECULIAR","HAPPY ORGAN","LAIDBACK 1",
    "LAIDBACK 2","LAIDBACK 3","LAIDBACK 5","LIVE WIRE","MOONGAZER","OFFICE","RESCUE","SHANG"};
constexpr int trackCount=sizeof(trackNames)/sizeof(trackNames[0]);
int unlockedMap=-1;
int foodValue(){return save.completed+1;}
