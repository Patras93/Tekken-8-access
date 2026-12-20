// v1.8.66-preview COMMAND LIST HEADING COMPLETION
//
// Preserved Polaris Steam build 27234463 exact-event evidence proves a second
// AddHeadingData(self,FString*) wrapper inside the UPolarisUMGCommandList
// method family.  It is distinct from the Character Customization
// AddHeadingData owned by CustomizationCompletion.h.
//
// Exact Command List family context around the direct caller:
//   0x05F3D32B  ClearData
//   0x05F86BC2  AddHeadingData        <-- this module
//   0x05F3DEC4  AddButtonData
//   0x05F3E3EE  AddButtonData
//   0x05F3E49C  SetButtonCheck
//   0x05F3E4B4  SetButtonExistRecommend
//   0x05F3E6A7  SetCurrentTab
//   0x05F3E729  SetFighterTexture
//   0x05F3E7AB  SetFighterNameTexture
//   0x05F88088  SetSideText
//
// Speech policy:
// - exact game-provided heading FString only;
// - multiple headings created in one rebuild are coalesced into one packet;
// - no invented "heading", category, index or cursor prefixes;
// - unresolved TEXT_* ids remain silent through the existing resolver;
// - no runtime UObject/FName/FProperty/widget scanning and no signature scan.

static const u64 kCLHeadingCall=0x05F86BC2ULL;
static const u64 kCLHeadingRva =0x02C6C9A0ULL;
static const u8 kCLHeadingBytes[5]={0xE8,0xD9,0x5D,0xCE,0xFC};

typedef void(*PFN_CLHeadingText)(void*,const FStringRaw*);
static PFN_CLHeadingText g_clHeadingOrig=0;

#define CLH_MAX 24
#define CLH_TEXT 768
static ExtendedLock g_clHeadingLock={0};
static void* g_clHeadingOwner=0;
static WCHAR g_clHeadingPending[CLH_MAX][CLH_TEXT]={0};
static int g_clHeadingPendingCount=0;
static u64 g_clHeadingDue=0;
static WCHAR g_clHeadingLast[4096]={0};
static u64 g_clHeadingLastAt=0;

static BOOL clHeadingEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*a==*b){++a;++b;}return *a==*b;}
static void clHeadingResetLocked(void*self){
    g_clHeadingOwner=self;g_clHeadingPendingCount=0;g_clHeadingDue=0;
    for(int i=0;i<CLH_MAX;i++)g_clHeadingPending[i][0]=0;
}
static void clHeadingAddLocked(const WCHAR*raw){
    if(!raw||!raw[0])return;
    for(int i=0;i<g_clHeadingPendingCount;i++)if(clHeadingEq(g_clHeadingPending[i],raw))return;
    if(g_clHeadingPendingCount>=CLH_MAX)return;
    copyW(g_clHeadingPending[g_clHeadingPendingCount++],CLH_TEXT,raw);
}
static void clHeadingTap(void*self,const FStringRaw*text){
    WCHAR raw[CLH_TEXT];raw[0]=0;
    if(text)copyFStringAt((const u8*)text,0,raw,CLH_TEXT);
    if(g_clHeadingOrig)g_clHeadingOrig(self,text);
    if(!raw[0])return;
    AcquireSRWLockExclusive(&g_clHeadingLock);
    if(g_clHeadingOwner!=self)clHeadingResetLocked(self);
    clHeadingAddLocked(raw);
    // Short settle window keeps a whole native rebuild together.  The existing
    // current-move gate can still supersede this packet through process order.
    g_clHeadingDue=GetTickCount64()+30ULL;
    ReleaseSRWLockExclusive(&g_clHeadingLock);
}

static void commandListHeadingDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    const u64 now=GetTickCount64();
    WCHAR rows[CLH_MAX][CLH_TEXT];int count=0;
    AcquireSRWLockExclusive(&g_clHeadingLock);
    if(g_clHeadingDue&&now>=g_clHeadingDue){
        count=g_clHeadingPendingCount;if(count>CLH_MAX)count=CLH_MAX;
        for(int i=0;i<count;i++)copyW(rows[i],CLH_TEXT,g_clHeadingPending[i]);
        g_clHeadingPendingCount=0;g_clHeadingDue=0;
        for(int i=0;i<CLH_MAX;i++)g_clHeadingPending[i][0]=0;
    }
    ReleaseSRWLockExclusive(&g_clHeadingLock);
    if(!count)return;
    WCHAR speech[4096];speech[0]=0;unsigned int p=0;
    for(int i=0;i<count;i++){
        WCHAR resolved[1024];resolved[0]=0;
        if(!optionsResolve(rows[i],resolved,1024)||!resolved[0])continue;
        BOOL dup=FALSE;
        for(int j=0;j<i;j++){
            WCHAR prev[1024];prev[0]=0;
            if(optionsResolve(rows[j],prev,1024)&&prev[0]&&clHeadingEq(prev,resolved)){dup=TRUE;break;}
        }
        if(dup)continue;
        if(p)p=appendW(speech,4096,p,(const WCHAR*)L", ");
        p=appendW(speech,4096,p,resolved);
    }
    if(!speech[0])return;
    BOOL duplicate=FALSE;
    AcquireSRWLockExclusive(&g_clHeadingLock);
    duplicate=clHeadingEq(speech,g_clHeadingLast)&&now-g_clHeadingLastAt<900ULL;
    if(!duplicate){copyW(g_clHeadingLast,4096,speech);g_clHeadingLastAt=now;copyW(out,(unsigned int)cap,speech);}
    ReleaseSRWLockExclusive(&g_clHeadingLock);
}

static BOOL installCommandListHeadingCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kCLHeadingCall,kCLHeadingBytes,g_moduleBase+kCLHeadingRva)){
        append("ERROR: Command List AddHeadingData exact CALL mismatch.\r\n");return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kCLHeadingCall);
    if(!relay){append("ERROR: Command List heading relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&clHeadingTap);
    if(!rel32Fits(g_moduleBase+kCLHeadingCall+5,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Command List heading relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Command List heading relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Command List heading relay protection failed.\r\n");return FALSE;
    }
    g_clHeadingOrig=(PFN_CLHeadingText)(g_moduleBase+kCLHeadingRva);
    if(!patchCall(g_moduleBase+kCLHeadingCall,relay)){
        append("ERROR: Command List AddHeadingData patch failed.\r\n");return FALSE;
    }
    append("Command List heading completion installed: exact AddHeadingData FString.\r\n");
    append("Command List headings are content-only and coalesced per native rebuild.\r\n");
    return TRUE;
}
