// v1.8.75-preview GLOBAL ACTION TEXT COMPLETION
//
// Polaris Steam build 27234463 constructs an FString immediately before each verified
// generated event below.  The taps preserve the original call and forward
// only that exact game-provided text to the normal speech queue.

struct GlobalActionTextSite{u64 site,target;const u8*bytes;};
static const u8 kActionB0[5]={0xE8,0x5D,0x3D,0xD5,0xFC};
static const u8 kActionB1[5]={0xE8,0xEB,0x32,0xD5,0xFC};
static const u8 kActionB2[5]={0xE8,0x5D,0x32,0xD5,0xFC};
static const u8 kActionB3[5]={0xE8,0x7D,0x42,0xD3,0xFC};
static const u8 kActionB4[5]={0xE8,0x0D,0x24,0xD3,0xFC};
static const GlobalActionTextSite kActionSites[]={
    {0x05F52E0EULL,0x02CA6B70ULL,kActionB0}, // CancelSkip
    {0x05F53A30ULL,0x02CA6D20ULL,kActionB1}, // Confirm path 1
    {0x05F53ABEULL,0x02CA6D20ULL,kActionB2}, // Confirm path 2
    {0x05F7474EULL,0x02CA89D0ULL,kActionB3}, // Skip
    {0x05F768BEULL,0x02CA8CD0ULL,kActionB4}  // WaitConfirm
};

typedef void(*PFN_GlobalActionText)(void*,const FStringRaw*);
static PFN_GlobalActionText g_actionCancelSkipOrig=0;
static PFN_GlobalActionText g_actionConfirmOrig=0;
static PFN_GlobalActionText g_actionSkipOrig=0;
static PFN_GlobalActionText g_actionWaitConfirmOrig=0;
static ExtendedLock g_actionTextLock={0};
static WCHAR g_actionTextLast[1024]={0};
static u64 g_actionTextLastAt=0;

static BOOL actionTextEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*a==*b){++a;++b;}return *a==*b;
}
static void actionTextSpeak(const WCHAR*raw){
    WCHAR speech[1024];speech[0]=0;
    if(!raw||!*raw)return;
    if(startsWAscii(raw,"TEXT_")){if(!resolveTextId(raw,speech,1024)||!speech[0])return;}
    else copyW(speech,1024,raw);
    const u64 now=GetTickCount64();BOOL duplicate=FALSE;
    AcquireSRWLockExclusive(&g_actionTextLock);
    duplicate=actionTextEq(speech,g_actionTextLast)&&now-g_actionTextLastAt<600ULL;
    if(!duplicate){copyW(g_actionTextLast,1024,speech);g_actionTextLastAt=now;}
    ReleaseSRWLockExclusive(&g_actionTextLock);
    if(!duplicate)queueSpeech(speech);
}
static void actionCancelSkipTap(void*self,const FStringRaw*text){
    WCHAR raw[768];raw[0]=0;if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_actionCancelSkipOrig)g_actionCancelSkipOrig(self,text);
    actionTextSpeak(raw);
}
static void actionConfirmTap(void*self,const FStringRaw*text){
    WCHAR raw[768];raw[0]=0;if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_actionConfirmOrig)g_actionConfirmOrig(self,text);
    actionTextSpeak(raw);
}
static void actionSkipTap(void*self,const FStringRaw*text){
    WCHAR raw[768];raw[0]=0;if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_actionSkipOrig)g_actionSkipOrig(self,text);
    actionTextSpeak(raw);
}
static void actionWaitConfirmTap(void*self,const FStringRaw*text){
    WCHAR raw[768];raw[0]=0;if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_actionWaitConfirmOrig)g_actionWaitConfirmOrig(self,text);
    actionTextSpeak(raw);
}

static BOOL installGlobalActionTextCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kActionSites)/sizeof(kActionSites[0]));
    for(int i=0;i<count;i++)if(!verifyCall(g_moduleBase+kActionSites[i].site,kActionSites[i].bytes,g_moduleBase+kActionSites[i].target)){
        logHex("ERROR: Global action text exact CALL mismatch at RVA ",kActionSites[i].site);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kActionSites[0].site);if(!relay){append("ERROR: Global action text relay allocation failed.\r\n");return FALSE;}
    const void*taps[4]={(const void*)&actionCancelSkipTap,(const void*)&actionConfirmTap,(const void*)&actionSkipTap,(const void*)&actionWaitConfirmTap};
    for(int i=0;i<4;i++)emitAbsJump(relay+i*0x20,taps[i]);
    const int slots[5]={0,1,1,2,3};
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kActionSites[i].site+5,relay+slots[i]*0x20)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x80)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_actionCancelSkipOrig=(PFN_GlobalActionText)(g_moduleBase+0x02CA6B70ULL);
    g_actionConfirmOrig=(PFN_GlobalActionText)(g_moduleBase+0x02CA6D20ULL);
    g_actionSkipOrig=(PFN_GlobalActionText)(g_moduleBase+0x02CA89D0ULL);
    g_actionWaitConfirmOrig=(PFN_GlobalActionText)(g_moduleBase+0x02CA8CD0ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kActionSites[i].site,relay+slots[i]*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kActionSites[j].site,g_moduleBase+kActionSites[j].target))restored=FALSE;
        append(restored?"ERROR: Global action text install rolled back.\r\n":"ERROR: Global action text rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Global action text installed: CancelSkip, Confirm, Skip and WaitConfirm exact FString routes.\r\n");return TRUE;
}
