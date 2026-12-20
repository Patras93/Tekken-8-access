#pragma once
// WBP_UI_Lobby_Friend_List_Button: actual displayed player/lobby strings,
// copied at Conv_StringToText before the native converter consumes input.
// The shared PlayAnimation observer only accepts this widget's Anim_Hover.
struct LoungeJoinRow {void*widget;const void*owner;WCHAR name[512];WCHAR lounge[256];};
static LoungeJoinRow g_loungeJoinRows[64]={};
static ExtendedLock g_loungeJoinRowsLock={0};
static void*g_loungeJoinFocusedWidget=0;
static const void*g_loungeJoinFocusedOwner=0;
static i32 g_loungeJoinFocusedIndex=-1;
static WCHAR g_loungeJoinPending[896]={0};
static u64 g_loungeJoinPendingDue=0;
static unsigned int g_loungeJoinTextEvents=0,g_loungeJoinFocusEvents=0;
static BOOL loungeJoinTextSite(const void*frame,void**widget,const void**owner,BOOL*lounge){
    const u8*code=0;void*instance=0;
    if(!frame||!rd((const u8*)frame+0x20,&code)||!rd((const u8*)frame+0x18,&instance)||!instance)return FALSE;
    const unsigned int ends[4]={0x11B,0x1EC,0x272,0xC0};
    for(int i=0;i<4;i++){
        unsigned int end=ends[i];if((u64)code<end)continue;const u8*s=code-end;
        const u8 math[]={0x68},last[]={0x16},member[]={0x42},inst[]={0x01};
        if(!ghostFocusBytes(s,end-(i==3?19:28),math,1)||!ghostFocusBytes(s,end-1,last,1))continue;
        const void*info=0;const void*tb=0;const void*infoOwner=0;const void*tbOwner=0;i32 off=0,size=0;
        if(i<3){
            const u8 start[]={0x4C,0x8E,2,0,0,0x0F};
            const u8 context[]={0x4D,0x19,0x01};
            if(!ghostFocusBytes(s,0,start,6)||!ghostFocusBytes(s,end-19,member,1)||
               !ghostFocusBytes(s,end-10,inst,1)||!ghostFocusBytes(s,0x136,context,3)||
               !rd(s+end-9,&info)||!rd(s+0x139,&tb)||!info||
               !rd((const u8*)info+0x10,&infoOwner))continue;
        }else{
            // SetLoungeName tests the empty string then calls SetTextID; the
            // nonempty branch clears the text ID, then converts the parameter and sets TB_LoungeName.
            const u8 start[]={0x14,0x00},branch[]={0x07,0x79,0,0,0},ctx[]={0x19,0x01};
            if(!ghostFocusBytes(s,0,start,2)||!ghostFocusBytes(s,0x1D,branch,5)||
               !ghostFocusBytes(s,0x2B,ctx,2)||!ghostFocusBytes(s,0xC0,ctx,2)||
               !rd(s+0x2D,&info)||!rd(s+0xC2,&tb))continue;
            if(!ghostFocusProperty(instance,info,&off,&infoOwner))continue;
        }
        if(!ghostFocusProperty(instance,tb,&off,&tbOwner)||infoOwner!=tbOwner||
           !rd((const u8*)tb+0x3C,&size)||size!=8)continue;
        *widget=instance;*owner=tbOwner;*lounge=i==3;return TRUE;
    }
    return FALSE;
}
static void loungeJoinComposeLocked(){
    for(int i=0;i<64;i++){
        const LoungeJoinRow&e=g_loungeJoinRows[i];
        if(e.widget!=g_loungeJoinFocusedWidget||e.owner!=g_loungeJoinFocusedOwner||!e.name[0])continue;
        WCHAR text[896]={0};unsigned int p=0;
        p=optionsAppendUInt(text,896,p,(unsigned int)(g_loungeJoinFocusedIndex+1));
        static const WCHAR dot[]={'.',' ',0},salon[]={'.',' ','S','a','l','o','n',':',' ',0};
        p=optionsAppendW(text,896,p,dot);p=optionsAppendW(text,896,p,e.name);
        if(e.lounge[0]){p=optionsAppendW(text,896,p,salon);optionsAppendW(text,896,p,e.lounge);}
        copyW(g_loungeJoinPending,896,text);g_loungeJoinPendingDue=GetTickCount64()+60;return;
    }
}
static void loungeJoinTextObserve(void*,const void*frame,void*stringInput){
    void*widget=0;const void*owner=0;BOOL lounge=FALSE;WCHAR value[512]={0};
    if(!loungeJoinTextSite(frame,&widget,&owner,&lounge)||!stringInput)return;
    if(!copyFStringAt((const u8*)stringInput,0,value,512)){
        // A legitimate empty FString must erase recycled-row labels, whereas
        // an unreadable/corrupt source must not create a fake empty entry.
        FStringRaw raw;WCHAR first=1;
        if(!rd((const u8*)stringInput,&raw)||raw.num<0||raw.num>1||
           (raw.num==1&&(!raw.data||!rd(raw.data,&first)||first)))return;
        value[0]=0;
    }
    AcquireSRWLockExclusive(&g_loungeJoinRowsLock);
    int slot=-1;
    for(int i=0;i<64;i++)if(g_loungeJoinRows[i].widget==widget){slot=i;break;}
    if(slot<0)for(int i=0;i<64;i++)if(!g_loungeJoinRows[i].widget){slot=i;break;}
    if(slot<0)slot=(int)(((u64)widget>>4)%64);
    LoungeJoinRow&e=g_loungeJoinRows[slot];
    if(e.widget!=widget||e.owner!=owner){e.name[0]=0;e.lounge[0]=0;}e.widget=widget;e.owner=owner;
    if(lounge)copyW(e.lounge,256,value);else{
        // OnListItemObjectSet calls SetPlayerName before SetLoungeName.
        // Its empty-lounge branch uses SetTextID, not this converter, so a
        // recycled row must never retain the previous player's lounge.
        e.lounge[0]=0;copyW(e.name,512,value);
    }
    if(widget==g_loungeJoinFocusedWidget){g_loungeJoinPending[0]=0;g_loungeJoinPendingDue=0;loungeJoinComposeLocked();}
    ReleaseSRWLockExclusive(&g_loungeJoinRowsLock);
    if(g_loungeJoinTextEvents++<24)logN("Lounge Join actual row text captured (lounge=1): ",lounge?1:0);
}
static BOOL loungeJoinRowFocusIndex(void*widget,const void*frame,void*animation,i32*index,const void**owner){
    const u8*code=0;if(!widget||!frame||!animation||!index||!owner||
        !rd((const u8*)frame+0x20,&code)||(u64)code<0x437)return FALSE;
    const u8*s=code-0x437;
    const u8 call[]={0x1C},instance[]={0x01},jump[]={0x06,0x98,3,0,0},args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
    if(!ghostFocusBytes(s,0x412,call,1)||!ghostFocusBytes(s,0x41B,instance,1)||
       !ghostFocusBytes(s,0x403,jump,5)||!ghostFocusBytes(s,0x4C0,instance,1)||
       !ghostFocusBytes(s,0x424,args,sizeof(args)))return FALSE;
    const void*ip=0;const void*ap=0;const void*io=0;const void*ao=0;i32 ioff=0,aoff=0,isize=0,asize=0;void*actual=0;
    if(!rd(s+0x4C1,&ip)||!rd(s+0x41C,&ap)||!ghostFocusProperty(widget,ip,&ioff,&io)||
       !ghostFocusProperty(widget,ap,&aoff,&ao)||io!=ao||!rd((const u8*)ip+0x3C,&isize)||isize!=4||
       !rd((const u8*)ap+0x3C,&asize)||asize!=8||!rd((const u8*)widget+aoff,&actual)||actual!=animation||
       !rd((const u8*)widget+ioff,index)||*index<0||*index>=4096)return FALSE;
    *owner=io;return TRUE;
}
static void loungeJoinRowFocusObserve(void*widget,const void*frame,void*animation){
    i32 index=-1;const void*owner=0;
    // OnUnhovered enters 0x403 and jumps back to 0x398: Anim_Normal
    // PlayAnimation ends 0x3DA, after stopping Anim_Hover. Clear only this
    // widget so unhover of the previous row cannot cancel the new selection.
    const u8*code=0;
    if(widget&&frame&&animation&&rd((const u8*)frame+0x20,&code)&&(u64)code>=0x3DA){
        const u8*s=code-0x3DA;const u8 jump[]={0x06,0x98,3,0,0},call[]={0x1C},inst[]={0x01};
        const void*ap=0;const void*ao=0;i32 off=0,size=0;void*actual=0;
        if(ghostFocusBytes(s,0x403,jump,5)&&ghostFocusBytes(s,0x3B5,call,1)&&ghostFocusBytes(s,0x3BE,inst,1)&&
           rd(s+0x3BF,&ap)&&ghostFocusProperty(widget,ap,&off,&ao)&&rd((const u8*)ap+0x3C,&size)&&size==8&&
           rd((const u8*)widget+off,&actual)&&actual==animation){
            AcquireSRWLockExclusive(&g_loungeJoinRowsLock);
            if(g_loungeJoinFocusedWidget==widget){g_loungeJoinFocusedWidget=0;g_loungeJoinFocusedOwner=0;
                g_loungeJoinFocusedIndex=-1;g_loungeJoinPendingDue=0;g_loungeJoinPending[0]=0;}
            ReleaseSRWLockExclusive(&g_loungeJoinRowsLock);return;
        }
    }
    if(!loungeJoinRowFocusIndex(widget,frame,animation,&index,&owner))return;
    AcquireSRWLockExclusive(&g_loungeJoinRowsLock);
    g_loungeJoinFocusedWidget=widget;g_loungeJoinFocusedOwner=owner;g_loungeJoinFocusedIndex=index;g_loungeJoinPending[0]=0;g_loungeJoinPendingDue=0;
    // Do not substitute a record belonging to a different generated class.
    for(int i=0;i<64;i++)if(g_loungeJoinRows[i].widget==widget&&g_loungeJoinRows[i].owner==owner){loungeJoinComposeLocked();break;}
    ReleaseSRWLockExclusive(&g_loungeJoinRowsLock);
    if(g_loungeJoinFocusEvents++<48)logN("Lounge Join actual focused row index: ",(DWORD)index);
}
static void loungeJoinRowsDrain(WCHAR*out,int cap){
    const u64 now=GetTickCount64();if(!out||cap<2||now<g_globalNativeStopFenceUntil)return;
    AcquireSRWLockExclusive(&g_loungeJoinRowsLock);
    if(g_loungeJoinPendingDue&&now>=g_loungeJoinPendingDue){
        if(now-g_loungeJoinPendingDue<1500&&g_loungeJoinPending[0])extendedAppend(out,cap,g_loungeJoinPending);
        g_loungeJoinPendingDue=0;g_loungeJoinPending[0]=0;
    }
    ReleaseSRWLockExclusive(&g_loungeJoinRowsLock);
}
