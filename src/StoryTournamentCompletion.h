// v1.8.44 STORY TOURNAMENT COMPLETION
// Exact fixed-CALL hooks grounded in Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Verified class family:
//   UPolarisUMGStoryTournament
//   UPolarisUMGStoryTournamentSelect
//   UPolarisUMGStoryTournamentViewer
//
// Main StoryTournament already exposes exact two-FString SetChoosePlayerText via
// the preserved ExtendedText channel (wrapper 0x02CCC160, call 0x0601A85C), so
// v1.8.44 deliberately does not hook that path twice.
//
// StoryTournamentSelect has an exact native registration table with three
// functions: InvokeAnimInEndCallback, InvokeDecideCallback and
// InvokeSelectCallback.  The generated exec thunks call the typed native
// implementations at fixed CALL sites.  v1.8.44 taps Select and Decide only.
//
// The tournament-list renderer sends the exact user-facing item name through
// OnSetNameTextItem.  Immediately before that event, the game constructs FName
// from a still-textual UTF-16 localization id.  We tap that one constructor
// CALL, resolve only an exact TEXT_* key through the already embedded game
// localization table, then pair the resolved text with the event's native u8
// item index.  Select/Decide callbacks speak only when that same native index
// has an exact cached game string.  No raw id and no guessed label is spoken.
//
// StoryTournamentViewer was statically audited.  Polaris Steam build 27234463 exposes no
// separate reflection-native selection/text callback for the viewer that is
// safer than the shared tournament model/text paths already preserved, so this
// build intentionally adds no guessed Viewer hook.
//
// No Probe, signature scan, UObject/FName/FProperty/widget scan is used.

static const u64 kStoryTournamentNameCtorCallRva=0x06031646ULL;
static const u64 kStoryTournamentNameCtorRva=0x03019160ULL;
static const u64 kStoryTournamentNameEventCallRva=0x06031658ULL;
static const u64 kStoryTournamentNameEventRva=0x02CCB870ULL;
static const u64 kStoryTournamentSelectNativeCallRva=0x02C2A69EULL;
static const u64 kStoryTournamentSelectNativeRva=0x02E82AD0ULL;
static const u64 kStoryTournamentDecideNativeCallRva=0x02C2A88EULL;
static const u64 kStoryTournamentDecideNativeRva=0x02E82CC0ULL;

static const u8 kStoryTournamentNameCtorBytes[5]={0xE8,0x15,0x7B,0xFE,0xFC};
static const u8 kStoryTournamentNameEventBytes[5]={0xE8,0x13,0xA2,0xC9,0xFC};
static const u8 kStoryTournamentSelectNativeBytes[5]={0xE8,0x2D,0x84,0x25,0x00};
static const u8 kStoryTournamentDecideNativeBytes[5]={0xE8,0x2D,0x84,0x25,0x00};

typedef void*(*PFN_StoryTournamentFNameCtor)(void*,const WCHAR*,i32);
typedef void(*PFN_StoryTournamentNameEvent)(void*,u8,u64,u8);
typedef void(*PFN_StoryTournamentIndexCallback)(void*,i32);

static PFN_StoryTournamentFNameCtor g_storyTournamentFNameCtorOrig=0;
static PFN_StoryTournamentNameEvent g_storyTournamentNameEventOrig=0;
static PFN_StoryTournamentIndexCallback g_storyTournamentSelectOrig=0;
static PFN_StoryTournamentIndexCallback g_storyTournamentDecideOrig=0;
static BOOL g_storyTournamentInstalled=FALSE;

static ExtendedLock g_storyTournamentLock={0};
static WCHAR g_storyTournamentPending[512]={0};
static u64 g_storyTournamentPendingAt=0;
static WCHAR g_storyTournamentItems[256][512]={{0}};
static u8 g_storyTournamentItemValid[256]={0};
static i32 g_storyTournamentCurrent=-1;
static BOOL g_storyTournamentHaveCurrent=FALSE;
static i32 g_storyTournamentLastSpoken=-1;
static u64 g_storyTournamentLastSpokenAt=0;

static BOOL storyTournamentEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static void storyTournamentCachePending(const WCHAR*key){
    WCHAR resolved[512];resolved[0]=0;
    if(key&&*key&&startsWAscii(key,"TEXT_"))resolveTextId(key,resolved,512);
    AcquireSRWLockExclusive(&g_storyTournamentLock);
    g_storyTournamentPending[0]=0;g_storyTournamentPendingAt=0;
    if(resolved[0]){
        copyW(g_storyTournamentPending,512,resolved);
        g_storyTournamentPendingAt=GetTickCount64();
    }
    ReleaseSRWLockExclusive(&g_storyTournamentLock);
}
static void* storyTournamentNameCtorTap(void*outName,const WCHAR*key,i32 findMode){
    WCHAR savedKey[512];savedKey[0]=0;if(key)copyW(savedKey,512,key);
    PFN_StoryTournamentFNameCtor f=g_storyTournamentFNameCtorOrig;
    void*r=f?f(outName,key,findMode):outName;
    storyTournamentCachePending(savedKey);
    return r;
}
static void storyTournamentSpeakIndex(i32 index,BOOL decide){
    if(index<0||index>255)return;
    WCHAR text[512];text[0]=0;BOOL valid=FALSE;u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyTournamentLock);
    g_storyTournamentCurrent=index;g_storyTournamentHaveCurrent=TRUE;
    if(g_storyTournamentItemValid[index]&&g_storyTournamentItems[index][0]){
        copyW(text,512,g_storyTournamentItems[index]);valid=TRUE;
    }
    BOOL duplicate=FALSE;
    if(valid&&g_storyTournamentLastSpoken==index){
        const u64 window=decide?220ULL:120ULL;
        duplicate=(now-g_storyTournamentLastSpokenAt<window);
    }
    if(valid&&!duplicate){g_storyTournamentLastSpoken=index;g_storyTournamentLastSpokenAt=now;}
    ReleaseSRWLockExclusive(&g_storyTournamentLock);
    if(valid&&!duplicate)queueSpeech(text);
}
static void storyTournamentNameEventTap(void*self,u8 index,u64 name,u8 flag){
    WCHAR speak[512];speak[0]=0;BOOL shouldSpeak=FALSE;u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyTournamentLock);
    if(g_storyTournamentPending[0]&&g_storyTournamentPendingAt&&now-g_storyTournamentPendingAt<150ULL){
        copyW(g_storyTournamentItems[index],512,g_storyTournamentPending);
        g_storyTournamentItemValid[index]=1;
        if(g_storyTournamentHaveCurrent&&g_storyTournamentCurrent==(i32)index){
            if(g_storyTournamentLastSpoken!=(i32)index||now-g_storyTournamentLastSpokenAt>=120ULL){
                copyW(speak,512,g_storyTournamentItems[index]);
                g_storyTournamentLastSpoken=(i32)index;g_storyTournamentLastSpokenAt=now;shouldSpeak=TRUE;
            }
        }
    }
    g_storyTournamentPending[0]=0;g_storyTournamentPendingAt=0;
    ReleaseSRWLockExclusive(&g_storyTournamentLock);
    PFN_StoryTournamentNameEvent f=g_storyTournamentNameEventOrig;if(f)f(self,index,name,flag);
    if(shouldSpeak&&speak[0])queueSpeech(speak);
}
// These exec CALLs belong to UPolarisUMGDialog. Share their existing patch
// with exact dialog labels; never reuse unrelated tournament row indices.
static BOOL profileActionSelectObserve(void*self,i32 index);
static void storyTournamentSelectTap(void*self,i32 index){
    PFN_StoryTournamentIndexCallback f=g_storyTournamentSelectOrig;if(f)f(self,index);
    profileActionSelectObserve(self,index);
}
static void storyTournamentDecideTap(void*self,i32 index){
    PFN_StoryTournamentIndexCallback f=g_storyTournamentDecideOrig;if(f)f(self,index);
    profileActionSelectObserve(self,index);
}

static BOOL installStoryTournamentCompletion(){
    if(!g_moduleBase)return FALSE;
    const u64 sites[4]={
        kStoryTournamentNameCtorCallRva,kStoryTournamentNameEventCallRva,
        kStoryTournamentSelectNativeCallRva,kStoryTournamentDecideNativeCallRva
    };
    const u64 targets[4]={
        kStoryTournamentNameCtorRva,kStoryTournamentNameEventRva,
        kStoryTournamentSelectNativeRva,kStoryTournamentDecideNativeRva
    };
    const u8*bytes[4]={
        kStoryTournamentNameCtorBytes,kStoryTournamentNameEventBytes,
        kStoryTournamentSelectNativeBytes,kStoryTournamentDecideNativeBytes
    };
    for(int i=0;i<4;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i])){
        logHex("ERROR: Story Tournament exact CALL mismatch at RVA ",sites[i]);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStoryTournamentNameCtorCallRva);
    if(!relay){append("ERROR: Story Tournament relay allocation failed.\r\n");return FALSE;}
    const void*taps[4]={
        (const void*)&storyTournamentNameCtorTap,(const void*)&storyTournamentNameEventTap,
        (const void*)&storyTournamentSelectTap,(const void*)&storyTournamentDecideTap
    };
    for(int i=0;i<4;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<4;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Tournament relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x80)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Tournament relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Tournament relay protection failed.\r\n");return FALSE;
    }
    g_storyTournamentFNameCtorOrig=(PFN_StoryTournamentFNameCtor)(g_moduleBase+kStoryTournamentNameCtorRva);
    g_storyTournamentNameEventOrig=(PFN_StoryTournamentNameEvent)(g_moduleBase+kStoryTournamentNameEventRva);
    g_storyTournamentSelectOrig=(PFN_StoryTournamentIndexCallback)(g_moduleBase+kStoryTournamentSelectNativeRva);
    g_storyTournamentDecideOrig=(PFN_StoryTournamentIndexCallback)(g_moduleBase+kStoryTournamentDecideNativeRva);
    for(int i=0;i<4;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Story Tournament install rolled back.\r\n":"ERROR: Story Tournament rollback incomplete; restart game.\r\n");return FALSE;
    }
    g_storyTournamentInstalled=TRUE;
    append("Story Tournament Select: exact localized item-name cache + native Select/Decide callbacks enabled.\r\n");
    append("Story Tournament main SetChoosePlayerText remains on the preserved ExtendedText exact-string route.\r\n");
    append("Story Tournament Viewer: no independent safe reflected text callback found; no guessed Viewer hook installed.\r\n");
    return TRUE;
}
