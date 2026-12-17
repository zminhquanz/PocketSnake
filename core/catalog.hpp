// IDs are persistent bit positions in profile.bin. Append new items at the end.
struct Theme {
    const char *name;
    int price,tile,food,accent,shadow,panel,edge,light;
};
constexpr Theme themes[]={
    {"MOON GROVE", 0,0, 0,0xb0f650,0x389248,0x282451,0x8474bd,0xff6172},
    {"MINT COAST",100,1, 1,0x67fdda,0x179f94,0x143752,0x4b9ca6,0xff7350},
    {"EMBER WOODS",160,2,2,0xffba57,0xe56148,0x4e244b,0xb55574,0xffedc2},
    {"NEON CITY",240,4,16,0xff71d2,0xad329e,0x29134e,0x49cfef,0x37faff},
    {"SAKURA",360,5,17,0xffb8c7,0xd45083,0x572444,0xdf809d,0xff5363},
    {"AURORA",520,6,18,0x91edff,0x2d87cc,0x133456,0x57b5e4,0xffac47},
    {"STAR VOYAGE",750,7,19,0xc9acff,0x8355eb,0x271c50,0x9788f8,0xffdf54},
    {"SUNSET DUNES",1200,-1,0,0xffd293,0x925743,0x33232c,0xa96e5b,0xffbe70},
    {"CORAL DEPTHS",2200,-2,18,0x70ead8,0x226c7e,0x112c3c,0x408b9b,0x77e9ed},
    {"EMBER PEAKS",3600,-3,16,0xffaf83,0x85423a,0x30202e,0xa86155,0xff8b58}
};
enum MapId {Meadow,Pillars,Fortress,Circuit,KoiGarden,IceFloes,LunarBase};
struct MapStyle {
    const char *name;
    int floor,wall,trim,sprite;
};
constexpr MapStyle maps[]={
    {"MEADOW",0,0,0,-1},
    {"PILLARS",0x1b3752,0x41859f,0x90edf6,-1},
    {"FORTRESS",0x362653,0x826baf,0xd2c0ff,-1},
    {"CIRCUIT",0x101539,0x20688e,0x5ff8ff,20},
    {"KOI GARDEN",0x103d45,0x318765,0x83eaa3,21},
    {"ICE FLOES",0x153654,0x3a85c0,0xb7fbff,22},
    {"LUNAR BASE",0x272644,0x705589,0xe5bcfe,23}
};
constexpr int themeCount=sizeof(themes)/sizeof(themes[0]);
constexpr int mapCount=sizeof(maps)/sizeof(maps[0]);
// Shared cosmetic unlocks. In 3D each board has a display
// treatment of its own, including the snake, food and rim colors.
struct DisplayStyle {const char *name;int snake,rim,side,food;};
// REA LevelManager.InitLevels in the supplied APK: source IDs 0,1,7,11,9,3,8.
// Assembly SHA256 b76c5051c737420751c340986f87bcc37a65390c9dc1a083b404d91ac8db322c.
// Preserve this order for each display's menu background, board and saved theme.
constexpr DisplayStyle displays[]={
    {"DARK AGES",    0xffed97,0xffdf9a,0x651725,0x94ff75},
    {"BLUE LED",     0x55fff1,0x18c8d6,0x075079,0xf4ff67},
    {"AMBER",        0xffe699,0xffaf42,0x80400d,0xffdb65},
    {"RATTLE ZONE",  0x9affa8,0x53e999,0x104532,0x82ff81},
    {"6110 CLASSIC", 0x182e23,0x50623f,0x526747,0x202815},
    {"GAMEBOY",      0xfffbef,0xf06047,0x536776,0x36c482},
    {"STAR DUST",    0xfffaff,0xb2a7ff,0x463e94,0x79fff2}
};
static_assert(sizeof(displays)/sizeof(displays[0])==mapCount);
// Interface tones pair with the seven board materials. Keep light accents
// on dark controls even on maps whose board is light (LCD and Gameboy).
struct UiPalette {int deep,panel,edge,selected,accent,muted,pale;};
constexpr UiPalette palettes[]={
    {0x18060e,0x3b111c,0x9d3445,0x711b2a,0xffda84,0xffac99,0xfff2d4},
    {0x04131d,0x092b39,0x147080,0x084d5c,0x55fff1,0x87deea,0xe4fbff},
    {0x1c0d03,0x3e200c,0xa46121,0x69370a,0xffb443,0xffcf88,0xfff1ce},
    {0x03140e,0x0b3023,0x247653,0x125337,0x69ffa1,0x9ae6bb,0xeefff0},
    {0x131f13,0x273823,0x667c43,0x435729,0xcdec87,0xb5cd92,0xf2fadb},
    {0x072639,0x114254,0x55a6a9,0x174e58,0xff987a,0x97eee3,0xfff9e9},
    {0x100d29,0x29204e,0x6950a3,0x47337d,0xc4a5ff,0x98eaff,0xf9f2ff},
    {0x170f19,0x33232c,0xa96e5b,0x744638,0xffd293,0xc79780,0xfff0db},
    {0x071921,0x112c3c,0x408b9b,0x185369,0x70ead8,0x86bbca,0xe5fff8},
    {0x180f18,0x30202e,0xa86155,0x72382e,0xffaf83,0xc28e86,0xffeddf}
};
struct PremiumTheme {const char* name;int price;};
constexpr PremiumTheme premiumThemes[]={
    {"DUNE TEMPLE",1800},{"ABYSS GARDEN",3200},{"OBSIDIAN CITADEL",5200}
};
constexpr int premiumCount=sizeof(premiumThemes)/sizeof(premiumThemes[0]);
static_assert(sizeof(palettes)/sizeof(palettes[0])==mapCount+premiumCount);
bool premiumTheme(int id){return id>mapCount&&id<=mapCount+premiumCount;}
int themeOwnershipBit(int id){return 1<<(16+id-mapCount-1);}
// 0 follows the equipped board, 1..mapCount pin a UI without equipping it.
int &theme3D();
bool canUseTheme(int id,int mapsOwned,int themesOwned){
    if(premiumTheme(id))return (themesOwned&themeOwnershipBit(id))!=0;
    return id==0||(id>0&&id<=mapCount&&(mapsOwned&(1<<(id-1))));
}
int themeMap(int id){return id?id-1:save.map;}
const char *themeName(int id){return premiumTheme(id)?premiumThemes[id-mapCount-1].name:id?displays[id-1].name:"DEFAULT";}
const char *mapName(int i){return save.viewMode?displays[i].name:maps[i].name;}
struct Skin {const char *name; int price,color,shade;};
constexpr Skin skins[]={
    {"POCKET",0,0,0},
    {"VOXEL",100,0x5cf4e7,0x1681a6},
    {"PRISM",180,0xc091ff,0x7257cf},
    {"KOI",300,0xff9552,0xdf5432},
    {"KITTY",480,0xffb2d0,0xcf6191},
    {"DRAGON",720,0x65ff99,0x29896e}
};
constexpr int skinCount=sizeof(skins)/sizeof(skins[0]);
// The free square style is a shop choice, never a paid skin or an avatar.
constexpr int squareChoice=skinCount;
int &squareSnake();
enum Layout {OpenField,Posts,Gates,Steps,Crosses,Elbows,Labyrinth,layoutCount};
struct Challenge {const char *name;int price;};
constexpr Challenge challenges[layoutCount]={
    {"OFF",0},{"POSTS",100},{"GATES",160},{"STEPS",240},
    {"CROSSES",360},{"ELBOWS",520},{"LABYRINTH",750}
};
struct ChallengeSave {int owned,active;};
ChallengeSave &challenge();
enum Department {Themes,Maps,Powers,Skins,Obstacles,departmentCount};
bool themeShop(){return save.viewMode&&category==Themes;}
constexpr int maxLevel=5;
constexpr int upgradeCosts[]={100,180,300,480};
int& level(int i){return i<3?save.level[i]:save.moreLevels[i-3];}
struct Power {
    const char *name,*effect,*unit;
    int icon,sound,light,base,step;
};
constexpr Power powers[]={
    {"MAGNET","PULL NEARBY FOOD","SEC",12,7,0xff6767,12500,2500},
    {"SCORE MULTIPLIER","STARTING MULTIPLIER","X",13,14,0xffda61,1,1},
    {"SLOW TIME","SLOW YOUR SNAKE","SEC",14,27,0x65fcff,2000,500},
    {"MULTI POINT","5X POINTS / EXTRA TIME","SEC",24,15,0xffdd52,0,1000},
    {"HEAD START","OPENING BONUS X RATE","PTS",25,25,0x80ffff,150,0},
    {"MYSTERY BOX","GIFT NEXT REWIND RUN","LV",26,16,0xeb9bff,1,1},
    {"TRAIL BLAZER","SLOW ON TRAIL","PCT",27,31,0xffb449,15,5},
    {"SUPER SIZE","GROW EXTRA SEGMENTS","SIZE",28,30,0x9ef454,5,3},
    {"FRUIT BOMB","TAKE ALL / EXTRA TIME","SEC",29,6,0xff826a,0,1000},
    {"PARADISE","SAVE FOOD ON REWIND","PCT",30,22,0xffe075,0,10},
    {"POLLENATOR","FRUIT AFTER 1 SECOND","FOOD",31,26,0xff94d9,4,1},
    {"CRASH HELMET","BLOCK ONE CRASH","SEC",32,9,0x82f2ff,8500,2000},
    {"PLASMA BALL","ZAP NEARBY FOOD","SEC",33,23,0x9eacff,5500,1500}
};
static_assert(sizeof(powers)/sizeof(powers[0])==powerCount);
int valueAt(int id,int lv){
    constexpr int growth[]={5,8,12,18,25};
    constexpr int snail[]={2000,2000,2500,2500,3000};
    constexpr int trailSlowdown[]={15,20,25,35,50};
    if(id==Trail-1)return trailSlowdown[lv-1];
    if(id==Slow-1)return snail[lv-1];
    if(id==Magnet-1&&lv==5)return 25000;
    if(id==SuperSize-1)return growth[lv-1];
    return powers[id].base+(lv-1)*powers[id].step;}
int strength(int kind){return valueAt(kind-1,level(kind-1));}
float magnetRange2(int lv){
    constexpr int pixels[]={65,65,88,88,94};
    float r=pixels[lv-1]/32.f;
    return r*r;
}
int catalogSize(){return themeShop()?mapCount+1+premiumCount:category==Obstacles?layoutCount:category==Skins?skinCount+1:category==Powers?powerCount:category==Maps?mapCount:themeCount;}
// Paradise's old upgrade slot now buys the discount applied on revival.
// The pickup itself always pays the full table for the paid rewind count.
constexpr int discountCosts[]={500,1000,2000,5000,10000};
int discountPercent(){return strength(Paradise);}
int powerCap(int id){return id==Paradise-1?maxLevel+1:id==HeadStart-1?2:maxLevel;}
bool powerMaxed(){return level(choice)>=powerCap(choice);}
int price(){
    if(themeShop())return premiumTheme(choice)?premiumThemes[choice-mapCount-1].price:0;
    if(category==Skins&&choice==squareChoice)return 0;
    if(category==Obstacles)return challenges[choice].price;
    if(category==Powers){
        int lv=level(choice);
        if(powerMaxed())return 0;
        if(choice==HeadStart-1)return 10000;
        return choice==Paradise-1?discountCosts[lv-1]:upgradeCosts[lv-1];
    }
    return category==Skins?skins[choice].price:category==Maps?0:themes[choice].price;
}
int nextMap(){
    for(int i=1;i<mapCount;i++)if(!(save.maps&(1<<i)))return i;
    return -1;
}
int questsLeft(int map){
    int n=0;
    for(int i=1;i<=map;i++)if(!(save.maps&(1<<i)))++n;
    return n;
}
