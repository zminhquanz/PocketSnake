namespace users {
void avatar(int id,int x,int y,int size){
    int color=id?skins[id].color:0xb0f650;
    if(isLowPoly())lowpoly::segment(x,y,size,{1,0},id,1,color);
    else pixelSegment(x,y,size,{1,0},id,1,color);
}
void badge(){
    int w=min(108,W-157),x=clamp(CX,69+w/2,W-88-w/2);
    frameBox(x-w/2,10,w,18,panel,edgeColor);
    hit(x,19,w+4,23,OpenPlayers);
    if(writeFailed)text("!",x-w/2+11,19,1.6f,gold);
    else avatar(current().avatar,x-w/2+11,19,15);
    const char* name=current().name.value;
    text(name,x+3,19,min(1.2f,(w-34.f)/(length(name)*6-1)));
    for(int i=0;i<4;i++)rect(x+w/2-12+i,18+i,7-2*i,1,accent);
}
void editorView(int x,int y){
    frameBox(x-111,y-123,222,245,panel,edgeColor);
    text(page==Create?"NEW PLAYER":"EDIT PLAYER",x,y-106,1.78f,gold);
    button(Left,x-34,y-81,21,17,"<");
    avatar(face,x,y-81,26);
    button(Right,x+34,y-81,21,17,">");
    cut(x-91,y-63,182,25,ink);
    if(!used)text("YOUR NAME",x,y-51,1.36f,lavender);
    else{
        if(replaceName)rect(x-used*5-2,y-59,used*10+4,17,edgeColor);
        text(draft.value,x,y-51,1.65f);
        if(!replaceName&&used<limit&&timeMs%950<600)rect(x+used*5+2,y-58,2,14,accent);
    }
    text(error?error:"A-Z / 0-9 / 10 MAX",x,y-29,1,error?gold:lavender);
    const char* keys[]={"1234567890","QWERTYUIOP","ASDFGHJKL","ZXCVBNM-"};
    for(int row=0;row<4;row++){
        const char *s=keys[row];
        for(int i=0;s[i];i++){
            int px=x+(2*i+1-length(s))*10,py=y-11+row*20;
            char label[]={s[i],0};
            if(save.viewMode)solidPanel(px-8,py-7,16,14,ink,.7f);
            else cut(px-9,py-8,18,17,ink);
            text(label,px,py,1.38f);
            hit(px,py,20,20,NameChar+s[i]);
        }
    }
    button(NameChar+' ',x-39,y+72,109,16,"SPACE",false,-1,1.1f);
    button(EraseChar,x+58,y+72,71,16,"< ERASE",false,-1,1.05f);
    button(Back,x-49,y+101,89,21,"CANCEL",false,-1,1.25f);
    button(Enter,x+49,y+101,89,21,page==Create?"CREATE":"SAVE",true,-1,1.25f);
}
void popup(){
    int x=CX,y=CY;
    shade(ink,.60f);
    if(editing()){editorView(x,y);return;}
    const auto &selected=book.entries[cursor];
    if(page==Confirm){
        frameBox(x-104,y-81,208,160,panel,edgeColor);
        text("DELETE PLAYER?",x,y-62,1.7f,gold);
        avatar(selected.avatar,x,y-36,24);
        text(selected.name.value,x,y-14,1.65f);
        text("ALL PROGRESS WILL BE LOST",x,y+10,1.04f,lavender);
        text("THIS CANNOT BE UNDONE",x,y+25,1.04f,lavender);
        button(Back,x-47,y+53,83,22,"CANCEL",!confirmFocus);
        button(ConfirmDelete,x+56,y+53,68,22,"DELETE",confirmFocus);
        return;
    }
    int spare=23*max(0,capacity-1-book.count);
    y+=spare/2;
    frameBox(x-110,y-123,220,246-spare,panel,edgeColor);
    text(writeFailed?"SAVE FAILED":"CHOOSE PLAYER",x-6,y-106,1.68f,gold);
    button(Back,x+92,y-106,17,16,"X",false,-1,1.15f);
    text("PLAYER",x-54,y-85,1,lavender);
    text("REWIND",x+26,y-85,1,lavender);
    text("ARENA",x+77,y-85,1,lavender);
    for(int i=0;i<book.count;i++){
        const auto &p=book.entries[i];
        int row=y-68+i*23;
        bool focus=i==cursor;
        if(save.viewMode)solidPanel(x-102,row-9,204,18,focus?accent:ink,.7f);
        else cut(x-102,row-10,204,21,focus?accent:ink);
        int c=focus?ink:white;
        if(i==book.active)text(">",x-96,row,1,focus?ink:accent,false);
        avatar(p.avatar,x-82,row,17);
        text(p.name.value,x-36,row,1.08f,c,!focus);
        number(p.data.record[0],x+26,row,1.1f,c,45);
        number(p.data.record[1],x+77,row,1.1f,c,45);
        hit(x,row,205,23,PickUser+i);
    }
    if(book.count<capacity){
        int row=y-68+book.count*23;
        if(save.viewMode)solidPanel(x-102,row-9,204,18,ink,.7f);
        else cut(x-102,row-10,204,21,ink);
        text("+ NEW PLAYER",x,row,1.2f,accent);
        hit(x,row,204,23,NewUser);
    }
    y-=spare;
    int line=y+73;
    rect(x-100,line-13,200,1,edgeColor);
    if(save.viewMode)currency(x-87,line,14);
    else icon(themes[selected.data.theme].food,x-87,line,14);
    number(selected.data.coins,x-52,line,1.17f,gold,51);
    text("QUESTS",x+12,line,1,lavender);
    number(selected.data.completed,x+62,line,1.14f,white,52);
    bool last=book.count==1;
    button(EditUser,x-(last?51:74),y+101,last?92:52,21,"EDIT",false,-1,1.18f);
    if(!last)button(DeleteUser,x-12,y+101,58,21,"DELETE",false,-1,1.07f);
    button(Enter,x+(last?51:63),y+101,last?92:74,21,cursor==book.active?"DONE":"SWITCH",true,-1,1.2f);
}
}
