// The save format stores the six players together so a switch or deletion
// commits the selected identity and all progress in a single transaction.
void prepare(int n);
namespace users {
constexpr int capacity=6, limit=10, magic=0x31555350;
struct Name {char value[limit+1];};
struct Player {Save data;Name name;unsigned char avatar;};
// Keep the 1.9 prefix byte-for-byte, including player names and offsets.
struct Appearance {int square[2]={0,1};};
struct Book {
    int tag,count,active;
    Player entries[capacity];
    ChallengeSave layouts[capacity];
    Appearance looks[capacity];
    int trails[capacity];
    int orientation;
    int uiThemes[capacity];
    int population;
    int touch;
    grid::TrailHistory history[capacity];
} book;
constexpr int populationBookSize=__builtin_offsetof(Book,touch);
constexpr int themeBookSize=__builtin_offsetof(Book,population);
constexpr int orientationBookSize=__builtin_offsetof(Book,uiThemes);
static_assert(orientationBookSize==1288);
constexpr int trailBookSize=__builtin_offsetof(Book,orientation);
constexpr int appearanceBookSize=__builtin_offsetof(Book,trails);
constexpr int oldBookSize=__builtin_offsetof(Book,layouts);
constexpr int challengeBookSize=__builtin_offsetof(Book,looks);
static_assert(oldBookSize==1164&&challengeBookSize==1212);
static_assert(sizeof(Save)==180 && sizeof(Player)==192);
enum Page {List,Create,Edit,Confirm};
Page page;
int cursor,face,used;
Name draft;
bool replaceName,writeFailed,confirmFocus;
API(storageError) void storageError(int failed){writeFailed=failed!=0;}
const char* error;
Player &current(){return book.entries[book.active];}
bool editing(){return screen==Players&&(page==Create||page==Edit);}
bool allowed(int c){return (c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-';}
bool same(Name a,Name b){
    for(int i=0;i<=limit;i++){
        if(a.value[i]!=b.value[i])return false;
        if(!a.value[i])return true;
    }
    return true;
}
bool valid(const Player &p){
    if(p.avatar>=skinCount||p.data.version!=5||p.data.theme<0||p.data.theme>=themeCount||
       p.data.coins<0||p.data.completed<0||p.data.record[0]<0||p.data.record[1]<0)return false;
    for(int i=0;i<=limit;i++){
        int c=p.name.value[i];
        if(!c)return i>0;
        if(!allowed(c))return false;
    }
    return false;
}
void activate(int id){
    book.active=id;save=current().data;
    prepare(int(seed));
    if(!canUseTheme(theme3D(),save.maps,save.themes))theme3D()=0;
    sessionScore=eaten=bonus=shake=boost=toast=held=remainder=reward=0;
    freeRewind=false;
    current().data=save;
}
void open(){
    current().data=save;
    cursor=book.active;page=List;screen=Players;
}
void editor(bool create){
    if(create&&book.count==capacity)return;
    page=create?Create:Edit;
    draft=create?Name{}:book.entries[cursor].name;
    face=create?book.count%skinCount:book.entries[cursor].avatar;
    replaceName=!create;
    used=0;while(draft.value[used])++used;
    error=nullptr;
}
void submit(){
    while(used&&draft.value[used-1]==' ')draft.value[--used]=0;
    if(!used){error="ENTER A NAME";return;}
    for(int i=0;i<book.count;++i)
        if((page==Create||i!=cursor)&&same(draft,book.entries[i].name)){
            error="NAME ALREADY TAKEN";replaceName=true;return;
        }
    if(page==Create){
        int id=book.count++;
        book.entries[id]={{},draft,(unsigned char)face};
        book.layouts[id]={1,0};book.looks[id]={};book.trails[id]=book.uiThemes[id]=0;
        book.history[id]={};
        activate(id);
    }else{
        auto &p=book.entries[cursor];p.name=draft;p.avatar=face;page=List;
    }
}
void removeSelected(){
    if(book.count<=1)return;
    bool removingCurrent=cursor==book.active;
    if(cursor<book.active)--book.active;
    --book.count;
    for(int i=cursor;i<book.count;i++){
        book.entries[i]=book.entries[i+1];
        book.layouts[i]=book.layouts[i+1];
        book.looks[i]=book.looks[i+1];book.trails[i]=book.trails[i+1];
        book.uiThemes[i]=book.uiThemes[i+1];
        book.history[i]=book.history[i+1];
    }
    book.layouts[book.count]={};book.looks[book.count]={};book.trails[book.count]=book.uiThemes[book.count]=0;
    book.history[book.count]={};
    book.entries[book.count]={};
    if(removingCurrent)activate(0);
    open();
}
void handle(int a){
    if(a==PauseGame)return;
    if(a==Back||a==OpenPlayers){
        if(page==List)screen=Home;
        else page=List;
    }else if(page==Confirm){
        // Enter and repeated taps on the original delete button cannot erase a save.
        if(a==Right||a==Left)confirmFocus=a==Right;
        if(a==ConfirmDelete||(a==Enter&&confirmFocus))removeSelected();
        else if(a==Enter)page=List;
    }else if(page==List){
        if(a==Up||a==Down)cursor=(cursor+(a==Up?book.count-1:1))%book.count;
        if(a>=PickUser&&a<PickUser+book.count)cursor=a-PickUser;
        if(a==NewUser||a==EditUser)editor(a==NewUser);
        if(a==DeleteUser&&book.count>1){confirmFocus=false;page=Confirm;}
        if(a==Enter){
            if(cursor!=book.active)activate(cursor);
            else screen=Home;
        }
    }else if(a==Enter)submit();
    else if(a==Left||a==Right)face=(face+(a==Left?skinCount-1:1))%skinCount;
    else if(a==EraseChar){
        if(used)draft.value[--used]=0;
        replaceName=false;error=nullptr;
    }else if(allowed(a-NameChar)){
        char c=char(a-NameChar);
        if(replaceName){draft={};used=0;replaceName=false;}
        if(c==' '&&(!used||draft.value[used-1]==' '))return;
        if(used==limit){error="10 CHARACTERS MAX";return;}
        draft.value[used++]=c;error=nullptr;
    }else return;
    cue(SButton);
}
}
int &theme3D(){return users::book.uiThemes[users::book.active];}
int &touchMode(){return users::book.touch;}
grid::TrailHistory &grid::trailHistory(){return users::book.history[users::book.active];}
int &orientation(){return users::book.orientation;}
int &grid::finishedTrails(){return users::book.trails[users::book.active];}
int &squareSnake(){return users::book.looks[users::book.active].square[save.viewMode!=FlatView];}
ChallengeSave &challenge(){return users::book.layouts[users::book.active];}
API(playersData) int playersData(){
    if(users::book.tag==users::magic&&users::book.active>=0&&users::book.active<users::capacity)
        users::current().data=save;
    return (int)&users::book;
}
API(playersSize) int playersSize(){return sizeof(users::book);}
API(init) void init(int n){
    prepare(n);
    users::book={users::magic,1,0,{{save,{"PLAYER 1"},0}},{{1,0}},{},{},0,{},0,0,{}};
}
API(loadPlayers) int loadPlayers(int n,int bytes){
    using namespace users;
    seed=n?unsigned(n):1;
    if(bytes==sizeof(Book)||bytes==populationBookSize||bytes==themeBookSize||bytes==orientationBookSize||bytes==trailBookSize||bytes==appearanceBookSize||bytes==challengeBookSize||bytes==oldBookSize){
        if(bytes<int(sizeof(Book))||book.touch<Swipe||book.touch>Tap)book.touch=Swipe;
        if(bytes<populationBookSize||book.population<0||book.population>3)book.population=0;
        if(bytes<orientationBookSize||book.orientation<0||book.orientation>2)book.orientation=0;
        if(book.tag!=magic||book.count<1||book.count>capacity||
           book.active<0||book.active>=book.count)return 0;
        for(int i=0;i<book.count;i++)if(!valid(book.entries[i]))return 0;
        for(int i=0;i<book.count;i++){
            if(bytes<themeBookSize||!canUseTheme(book.uiThemes[i],book.entries[i].data.maps,book.entries[i].data.themes))
                book.uiThemes[i]=0;
            if(bytes<appearanceBookSize)book.looks[i]={};
            book.trails[i]=bytes>=trailBookSize?clamp(book.trails[i],0,1000000):0;
            auto &h=book.history[i];
            if(bytes<int(sizeof(Book))||h.created<0||h.created>1000000||h.last<0||
               h.last>=int(sizeof(grid::routes)/sizeof(grid::routes[0]))||h.won<0||h.won>1)
                h={book.trails[i],min(3,max(0,book.trails[i]-1)),1};
            for(int &value:book.looks[i].square)value&=1;
            auto &entry=book.layouts[i];
            if(bytes==oldBookSize)entry={1,0};
            entry.owned=(entry.owned&((1<<layoutCount)-1))|1;
            if(entry.active<0||entry.active>=layoutCount||!(entry.owned&(1<<entry.active)))entry.active=0;
        }
        activate(book.active);
    }else{
        // Versions 1 through 5 contained just one Save.
        constexpr int sizes[]={0,48,52,100,152,180};
        if(bytes&&(book.tag<1||book.tag>5||bytes!=sizes[book.tag]))return 0;
        save={};if(bytes)memcpy(&save,&book,bytes);
        init(n);
    }
    return 1;
}
int &populationMode(){return users::book.population;}
