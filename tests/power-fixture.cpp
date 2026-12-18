// Isolated Wasm test build. Never linked into the shipped game.
#include "../core/game.cpp"
API(special) int special(int length,int rng){
    grid::targetLength=length;seed=rng;grid::newSpecial();return grid::kind[4];
}
API(place) void place(int item){
    int cell=grid::body[0]+1;
    int slot=grid::findItem(cell);
    if(slot<0)slot=4;
    grid::kind[slot]=item;grid::pickup[slot]=cell;
}
API(probe) int probe(int i){
    using namespace grid;
    int present=0;
    for(int p:pickup)present+=p>=0;
    int values[]={present,pathLength,pathStep,pathTime,magnet,rateBonus,interval(),targetLength,
        trailHistory().created,trailHistory().last,trailHistory().won,attempts,trailReward,trailAge,
        trailFade,trailFadeLength,trailFadeStep};
    return values[i];
}
API(cell) int cell(int i){return grid::path[i];}
API(waitItems) void waitItems(int ms){grid::updateItems(ms);}
API(stepCell) void stepCell(int d){grid::advance(d);}

API(layout) void layout(int id,int finished){
    challenge().active=id;grid::finishedTrails()=finished;
    grid::trailHistory()={finished,clamp(finished-1,0,3),1};
}
API(history) void history(int created,int last,int won){
    grid::trailHistory()={created,last,won};
}
API(approach) void approach(int offset,int direction){
    using namespace grid;
    size=1;body[0]=path[0]+offset;dir=direction;advance(direction);
}
API(isWall) int isWall(int p){return grid::wall(p%grid::cols,p/grid::cols);}
API(moveToEntry) void moveToEntry(){
    // Start at the entry so each course can be driven
    // through the actual collision code, independent of the initial spawn.
    using namespace grid;
    size=1;body[0]=path[0];followPath();
}

API(crashAfter) void crashAfter(int distance){quests::moves=distance;crash();}
API(cleanSteps) void cleanSteps(int count){
    while(count-->0){quests::move();quests::afterCell();}
}
API(finishGoal) void finishGoal(int row){
    auto goal=quests::active(row);
    quests::moves=goal.from;
    quests::track(goal.event,goal.target);
}
API(isolateMeal) void isolateMeal(){
    using namespace grid;
    for(int &p:pickup)p=-1;
    size=6;targetLength=5;tailPhase=tailRate=0;
    for(int i=0;i<size;i++)body[i]=cols*6+6-i;
    kind[0]=Plain;pickup[0]=body[0]+1;
}
API(tail) float tail(){return grid::display(grid::size-1).x;}

API(fillBoard) void fillBoard(){
    using namespace grid;
    size=cells-1;targetLength=cells-1;
    for(int i=0;i<size;i++)body[i]=size-1-i;
    for(int &p:pickup)p=-1;
    pickup[0]=cells-1;kind[0]=Plain;
    advance(Right);
}
API(itemCount) int itemCount(int k){
    int count=0;
    for(int i=0;i<grid::slots;i++)if(grid::pickup[i]>=0&&grid::kind[i]==k)++count;
    return count;
}

API(itemCell) int itemCell(int slot){return grid::pickup[slot];}
API(clearLane) void clearLane(){
    for(int &p:grid::pickup)p=-1;
}
API(arenaLength) void arenaLength(int n){arena::snakes[0].n=clamp(n,1,arena::maxLength);}
API(arenaMeal) void arenaMeal(){arena::setFood(0,arena::snakes[0].pos[0]);arena::step();}
