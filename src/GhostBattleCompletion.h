// v1.8.35 GHOST BATTLE COMPLETION
// Exact fixed CALL hooks grounded in the preserved Polaris Steam build 27234463 static map.
//
// This layer deliberately does NOT hook SetPlayerInfo again. v1.8.28 already
// owns both proven Ghost / Ghost-vs-Ghost SetPlayerInfo direct FString calls.
// v1.8.35 adds only non-colliding Ghost-list context plus exact semantic result
// events from the same native Ghost battle flow.
//
// Safe coverage:
// - SetGhostList(self, TArray<object*>): announces only the proven list count.
//   Pointer/object entries are never dereferenced or named.
// - PlayWin / PlayLose / PlayDraw / PlayGameOver: exact no-argument Polaris
//   events. Spoken labels are direct renderings of those verified event names.
//
// Intentionally silent:
// - OnSetGhostPanel scalar payloads, SetCurrentSelectionSide, SetIsYou,
//   character/rank/platform textures and pointer records without direct text.
// - No Probe, signature scan or runtime UObject/FName/FProperty/widget scan.

struct GhostBattleSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kGhostBattleB00[5]={0xE8,0xC5,0xFD,0xE3,0xFC}; // SetGhostList
static const u8 kGhostBattleB01[5]={0xE8,0xE0,0xA0,0xDB,0xFC}; // PlayWin
static const u8 kGhostBattleB02[5]={0xE8,0xC9,0x9E,0xDB,0xFC}; // PlayLose
static const u8 kGhostBattleB03[5]={0xE8,0xEB,0x9C,0xDB,0xFC}; // PlayDraw
static const u8 kGhostBattleB04[5]={0xE8,0x47,0x9D,0xDB,0xFC}; // PlayGameOver
static const GhostBattleSite kGhostBattleSites[]={
    {0x05E9F636ULL,0x02CDF400ULL,kGhostBattleB00,0},
    {0x05EB708BULL,0x02C71170ULL,kGhostBattleB01,1},
    {0x05EB70A2ULL,0x02C70F70ULL,kGhostBattleB02,2},
    {0x05EB70C0ULL,0x02C70DB0ULL,kGhostBattleB03,3},
    {0x05EB7124ULL,0x02C70E70ULL,kGhostBattleB04,4}
};

typedef void(*PFN_GhostList)(void*,i32,const TArrayRaw*);
typedef void(*PFN_GhostResult)(void*);
static PFN_GhostList g_ghostListOrig=0;
static PFN_GhostResult g_ghostWinOrig=0,g_ghostLoseOrig=0,g_ghostDrawOrig=0,g_ghostGameOverOrig=0;

struct GhostListCache{void*owner;i32 count;u64 seen;};
static GhostListCache g_ghostListCache[4];
static i32 g_ghostListReplace=0;
static ExtendedLock g_ghostScreenLock={0};
static WCHAR g_ghostScreenPending[1200]={0};
static WCHAR g_ghostScreenLast[1200]={0};
static u64 g_ghostScreenDue=0;
static u64 g_ghostScreenLastAt=0;
static GhostListCache* ghostListCache(void*owner){
    if(!owner)return 0;
    for(int i=0;i<4;i++)if(g_ghostListCache[i].owner==owner)return &g_ghostListCache[i];
    for(int i=0;i<4;i++)if(!g_ghostListCache[i].owner){GhostListCache*c=&g_ghostListCache[i];c->owner=owner;c->count=-1;c->seen=0;return c;}
    GhostListCache*c=&g_ghostListCache[g_ghostListReplace++&3];c->owner=owner;c->count=-1;c->seen=0;return c;
}
static BOOL ghostResolveKey(const char*key,WCHAR*out,int cap){
    if(!key||!out||cap<2)return FALSE;out[0]=0;
    const char*value=lookupTextPl(key);
    return value&&*value&&utf8ToW(value,out,cap)>0&&out[0];
}
static void ghostPrepareScreen(i32 count){
    WCHAR title[256],description[768],number[32],out[1200];
    title[0]=description[0]=number[0]=out[0]=0;
    ghostResolveKey("TEXT_000_UI_GHOST_002",title,256);
    ghostResolveKey("TEXT_000_UI_GHOST_006",description,768);
    optionsAppendUInt(number,32,0,(unsigned int)count);
    unsigned int p=0;
    if(title[0])p=optionsAppendW(out,1200,p,title);
    if(description[0]){if(p){static const WCHAR dot[]={'.',' ',0};p=optionsAppendW(out,1200,p,dot);}p=optionsAppendW(out,1200,p,description);}
    if(number[0]){if(p){static const WCHAR dot[]={'.',' ',0};p=optionsAppendW(out,1200,p,dot);}optionsAppendW(out,1200,p,number);}
    if(!out[0])return;
    AcquireSRWLockExclusive(&g_ghostScreenLock);
    copyW(g_ghostScreenPending,1200,out);
    g_ghostScreenDue=GetTickCount64()+140ULL;
    ReleaseSRWLockExclusive(&g_ghostScreenLock);
}
static void ghostBattleDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    WCHAR ready[1200];ready[0]=0;const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_ghostScreenLock);
    if(g_ghostScreenDue&&now>=g_ghostScreenDue){
        g_ghostScreenDue=0;
        if(!offlineEq(g_ghostScreenPending,g_ghostScreenLast)||now-g_ghostScreenLastAt>=1000ULL){
            copyW(ready,1200,g_ghostScreenPending);copyW(g_ghostScreenLast,1200,g_ghostScreenPending);g_ghostScreenLastAt=now;
        }
        g_ghostScreenPending[0]=0;
    }
    ReleaseSRWLockExclusive(&g_ghostScreenLock);
    if(ready[0])copyW(out,(unsigned int)cap,ready);
}
static void ghostListTap(void*self,i32 selector,const TArrayRaw*items){
    i32 count=-1;TArrayRaw a;
    if(items&&rd(items,&a)&&a.num>=0&&a.num<=4096&&a.max>=a.num&&(!a.num||a.data))count=a.num;
    append("DIAG GhostVsGhost.SetGhostList fired.\r\n");
    logSigned("DIAG GhostVsGhost.SetGhostList count=",count);
    PFN_GhostList f=g_ghostListOrig;if(f)f(self,selector,items);
    if(count<0)return;
    u64 now=GetTickCount64();GhostListCache*c=ghostListCache(self);
    if(c&&c->count==count&&now-c->seen<1000)return;
    if(c){c->count=count;c->seen=now;}ghostPrepareScreen(count);
}

struct GhostResultCache{void*owner;i32 eventId;u64 seen;};
static GhostResultCache g_ghostResultCache={0,0,0};
static BOOL ghostResultFresh(void*owner,i32 eventId){
    u64 now=GetTickCount64();
    if(g_ghostResultCache.owner==owner&&g_ghostResultCache.eventId==eventId&&now-g_ghostResultCache.seen<250)return FALSE;
    g_ghostResultCache.owner=owner;g_ghostResultCache.eventId=eventId;g_ghostResultCache.seen=now;return TRUE;
}
static void ghostResultSpeak(void*self,i32 eventId){
    if(!ghostResultFresh(self,eventId))return;
    static const WCHAR win[]={'W','i','n',0};
    static const WCHAR lose[]={'L','o','s','e',0};
    static const WCHAR draw[]={'D','r','a','w',0};
    static const WCHAR gameOver[]={'G','a','m','e',' ','o','v','e','r',0};
    queueSpeech(eventId==1?win:eventId==2?lose:eventId==3?draw:gameOver);
}
static void ghostWinTap(void*self){PFN_GhostResult f=g_ghostWinOrig;if(f)f(self);ghostResultSpeak(self,1);}
static void ghostLoseTap(void*self){PFN_GhostResult f=g_ghostLoseOrig;if(f)f(self);ghostResultSpeak(self,2);}
static void ghostDrawTap(void*self){PFN_GhostResult f=g_ghostDrawOrig;if(f)f(self);ghostResultSpeak(self,3);}
static void ghostGameOverTap(void*self){PFN_GhostResult f=g_ghostGameOverOrig;if(f)f(self);ghostResultSpeak(self,4);}

static BOOL installGhostBattleCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kGhostBattleSites)/sizeof(kGhostBattleSites[0]));if(count!=5)return FALSE;
    for(int i=0;i<count;i++){
        const GhostBattleSite&s=kGhostBattleSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Ghost Battle exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kGhostBattleSites[0].site);
    if(!relay){append("ERROR: Ghost Battle relay allocation failed.\r\n");return FALSE;}
    const void*taps[5]={(const void*)&ghostListTap,(const void*)&ghostWinTap,(const void*)&ghostLoseTap,(const void*)&ghostDrawTap,(const void*)&ghostGameOverTap};
    for(int i=0;i<5;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kGhostBattleSites[i].site+5,relay+kGhostBattleSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Ghost Battle relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0xA0)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Ghost Battle relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Ghost Battle relay protection failed.\r\n");return FALSE;
    }
    g_ghostListOrig=(PFN_GhostList)(g_moduleBase+0x02CDF400ULL);
    g_ghostWinOrig=(PFN_GhostResult)(g_moduleBase+0x02C71170ULL);
    g_ghostLoseOrig=(PFN_GhostResult)(g_moduleBase+0x02C70F70ULL);
    g_ghostDrawOrig=(PFN_GhostResult)(g_moduleBase+0x02C70DB0ULL);
    g_ghostGameOverOrig=(PFN_GhostResult)(g_moduleBase+0x02C70E70ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kGhostBattleSites[i].site,relay+kGhostBattleSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kGhostBattleSites[j].site,g_moduleBase+kGhostBattleSites[j].target))restored=FALSE;
        append(restored?"ERROR: Ghost Battle install rolled back.\r\n":"ERROR: Ghost Battle rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Ghost Battle completion installed: delayed Ghost/Ghost-vs-Ghost list context plus Win/Lose/Draw/GameOver exact events.\r\n");
    append("Ghost player FString remains owned by the existing v1.8.28 Offline hook; no double patch.\r\n");
    return TRUE;
}

