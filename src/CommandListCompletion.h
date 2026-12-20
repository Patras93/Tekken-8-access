// v1.8.54-preview COMMAND LIST / MOVE LIST CURRENT-MOVE COMPLETION
//
// Preserved Polaris Steam build 27234463 UI event inventory proves a non-TAM command-list
// family distinct from the Arcade Quest 0x05FD... command-list block.
//
// Bulk/list-population exact-text sites (cache only, NEVER speak directly):
//   0x05E6C632/0x05E6C947/0x05E6CCE2/0x05E6CDF9 -> SetCommandListButtonNameText
//   0x05E6D591 -> SetCommandListButtonCommandText
//   0x05E6D164/0x05E6D1C9 -> SetCommandListButtonDamageText
//   0x05E6D8CD/0x05E6DA51 -> SetCommandListButtonNoteText
// All four wrapper families have preserved text_byte ABI = (self,FString*,u8).
//
// Current-detail speech gate:
//   0x05E7E4BE/0x05E7E84C/0x05E7E947 -> SetCommandListButtonNameText
// These three sites are in the same contiguous native block immediately before
// OnCommandListButtonNoteIn/Out/ResetElapsedTime. They therefore gate only
// exact command-list detail/name content rather than the bulk row rebuild.
//
// Safety policy:
// - the u8 payload is treated as an opaque correlation tag, never named;
// - a detail name may enrich itself with cached command/damage/note only after
//   exact raw-name equality with a cached row; no index/slot semantics guessed;
// - unresolved TEXT_* values remain silent through the standard resolver;
// - content only: no invented Name/Command/Damage/Note prefixes.

static const u64 kCLNameRva=0x02CABEF0ULL;
static const u64 kCLCommandRva=0x02CABCC0ULL;
static const u64 kCLDamageRva=0x02CABD80ULL;
static const u64 kCLNoteRva=0x02CAC000ULL;

static const u64 kCLNameListCalls[4]={0x05E6C632ULL,0x05E6C947ULL,0x05E6CCE2ULL,0x05E6CDF9ULL};
static const u8 kCLNameListBytes[4][5]={
 {0xE8,0xB9,0xF8,0xE3,0xFC},{0xE8,0xA4,0xF5,0xE3,0xFC},{0xE8,0x09,0xF2,0xE3,0xFC},{0xE8,0xF2,0xF0,0xE3,0xFC}};
static const u64 kCLCommandCall=0x05E6D591ULL;
static const u8 kCLCommandBytes[5]={0xE8,0x2A,0xE7,0xE3,0xFC};
static const u64 kCLDamageCalls[2]={0x05E6D164ULL,0x05E6D1C9ULL};
static const u8 kCLDamageBytes[2][5]={{0xE8,0x17,0xEC,0xE3,0xFC},{0xE8,0xB2,0xEB,0xE3,0xFC}};
static const u64 kCLNoteCalls[2]={0x05E6D8CDULL,0x05E6DA51ULL};
static const u8 kCLNoteBytes[2][5]={{0xE8,0x2E,0xE7,0xE3,0xFC},{0xE8,0xAA,0xE5,0xE3,0xFC}};
static const u64 kCLGateCalls[3]={0x05E7E4BEULL,0x05E7E84CULL,0x05E7E947ULL};
static const u8 kCLGateBytes[3][5]={{0xE8,0x2D,0xDA,0xE2,0xFC},{0xE8,0x9F,0xD6,0xE2,0xFC},{0xE8,0xA4,0xD5,0xE2,0xFC}};

typedef void(*PFN_CLText)(void*,const FStringRaw*,u8);
static PFN_CLText g_clOrigName=0,g_clOrigCommand=0,g_clOrigDamage=0,g_clOrigNote=0;

#define CL_ROWS 96
#define CL_TEXT 768
struct CLRow{
    void*self;
    u8 tag;
    u8 used;
    u16 pad;
    u32 stamp;
    WCHAR name[CL_TEXT];
    WCHAR command[CL_TEXT];
    WCHAR damage[CL_TEXT];
    WCHAR note[CL_TEXT];
};
static CLRow g_clRows[CL_ROWS]={0};
static u32 g_clStamp=0;
static ExtendedLock g_clLock={0};
static WCHAR g_clPendingName[CL_TEXT]={0};
static u64 g_clDue=0;
static WCHAR g_clLast[3072]={0};
static u64 g_clLastAt=0;

static BOOL clEq(const WCHAR*a,const WCHAR*b){return arcadeQuestTaskEq(a,b);}
static void clRead(const FStringRaw*t,WCHAR*out,int cap){if(!out||cap<2)return;out[0]=0;if(t)copyFStringAt((const u8*)t,0,out,(unsigned int)cap);}
static CLRow*clRowLocked(void*self,u8 tag,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CL_ROWS;i++)if(g_clRows[i].used&&g_clRows[i].self==self&&g_clRows[i].tag==tag){g_clRows[i].stamp=++g_clStamp;return &g_clRows[i];}
    if(!create)return 0;
    int slot=-1;for(int i=0;i<CL_ROWS;i++)if(!g_clRows[i].used){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<CL_ROWS;i++)if(g_clRows[i].stamp<oldest){oldest=g_clRows[i].stamp;slot=i;}}
    CLRow*r=&g_clRows[slot];*r=CLRow{};r->self=self;r->tag=tag;r->used=1;r->stamp=++g_clStamp;return r;
}
static void clCache(void*self,const FStringRaw*t,u8 tag,int field){
    WCHAR raw[CL_TEXT];clRead(t,raw,CL_TEXT);if(!raw[0])return;
    AcquireSRWLockExclusive(&g_clLock);CLRow*r=clRowLocked(self,tag,TRUE);
    if(r){WCHAR*dst=field==0?r->name:(field==1?r->command:(field==2?r->damage:r->note));copyW(dst,CL_TEXT,raw);}ReleaseSRWLockExclusive(&g_clLock);
}
static void clGate(const FStringRaw*t){
    WCHAR raw[CL_TEXT];clRead(t,raw,CL_TEXT);if(!raw[0])return;
    AcquireSRWLockExclusive(&g_clLock);copyW(g_clPendingName,CL_TEXT,raw);g_clDue=GetTickCount64()+75ULL;ReleaseSRWLockExclusive(&g_clLock);
}
static void clNameCacheTap(void*self,const FStringRaw*t,u8 tag){clCache(self,t,tag,0);PFN_CLText f=g_clOrigName;if(f)f(self,t,tag);}
static void clCommandCacheTap(void*self,const FStringRaw*t,u8 tag){clCache(self,t,tag,1);PFN_CLText f=g_clOrigCommand;if(f)f(self,t,tag);}
static void clDamageCacheTap(void*self,const FStringRaw*t,u8 tag){clCache(self,t,tag,2);PFN_CLText f=g_clOrigDamage;if(f)f(self,t,tag);}
static void clNoteCacheTap(void*self,const FStringRaw*t,u8 tag){clCache(self,t,tag,3);PFN_CLText f=g_clOrigNote;if(f)f(self,t,tag);}
static void clNameGateTap(void*self,const FStringRaw*t,u8 tag){clGate(t);PFN_CLText f=g_clOrigName;if(f)f(self,t,tag);}

static unsigned int clAppendDistinct(WCHAR*out,unsigned int cap,unsigned int p,const WCHAR*v,const WCHAR*a,const WCHAR*b,const WCHAR*c){
    if(!v||!v[0])return p;if((a&&a[0]&&clEq(v,a))||(b&&b[0]&&clEq(v,b))||(c&&c[0]&&clEq(v,c)))return p;
    if(p)p=appendW(out,cap,p,(const WCHAR*)L", ");return appendW(out,cap,p,v);
}
static void commandListCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();
    WCHAR gate[CL_TEXT];gate[0]=0;WCHAR rn[CL_TEXT],rc[CL_TEXT],rd[CL_TEXT],rt[CL_TEXT];rn[0]=rc[0]=rd[0]=rt[0]=0;
    AcquireSRWLockExclusive(&g_clLock);
    if(g_clDue&&now>=g_clDue){copyW(gate,CL_TEXT,g_clPendingName);g_clDue=0;g_clPendingName[0]=0;
        if(gate[0]){for(int i=0;i<CL_ROWS;i++)if(g_clRows[i].used&&g_clRows[i].name[0]&&clEq(g_clRows[i].name,gate)){
            copyW(rn,CL_TEXT,g_clRows[i].name);copyW(rc,CL_TEXT,g_clRows[i].command);copyW(rd,CL_TEXT,g_clRows[i].damage);copyW(rt,CL_TEXT,g_clRows[i].note);break;}}
    }
    ReleaseSRWLockExclusive(&g_clLock);if(!gate[0])return;
    WCHAR gr[1024],nr[1024],cr[1024],dr[1024],tr[1024];gr[0]=nr[0]=cr[0]=dr[0]=tr[0]=0;
    arcadeQuestTaskResolve(gate,gr,1024);arcadeQuestTaskResolve(rn,nr,1024);arcadeQuestTaskResolve(rc,cr,1024);arcadeQuestTaskResolve(rd,dr,1024);arcadeQuestTaskResolve(rt,tr,1024);
    if(!gr[0])return;WCHAR speech[3072];speech[0]=0;unsigned int p=appendW(speech,3072,0,gr);
    // Enrichment is accepted only when the cached raw row name exactly matched the detail raw name above.
    p=clAppendDistinct(speech,3072,p,cr,gr,0,0);p=clAppendDistinct(speech,3072,p,dr,gr,cr,0);p=clAppendDistinct(speech,3072,p,tr,gr,cr,dr);
    BOOL dup=FALSE;AcquireSRWLockExclusive(&g_clLock);dup=clEq(speech,g_clLast)&&now-g_clLastAt<900ULL;if(!dup){copyW(g_clLast,3072,speech);g_clLastAt=now;copyW(out,(unsigned int)cap,speech);}ReleaseSRWLockExclusive(&g_clLock);
}
static BOOL installCommandListCompletion(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<4;i++)if(!verifyCall(g_moduleBase+kCLNameListCalls[i],kCLNameListBytes[i],g_moduleBase+kCLNameRva)){logHex("ERROR: Command List Name cache CALL mismatch at RVA ",kCLNameListCalls[i]);return FALSE;}
    if(!verifyCall(g_moduleBase+kCLCommandCall,kCLCommandBytes,g_moduleBase+kCLCommandRva)){append("ERROR: Command List Command cache CALL mismatch.\r\n");return FALSE;}
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+kCLDamageCalls[i],kCLDamageBytes[i],g_moduleBase+kCLDamageRva)){logHex("ERROR: Command List Damage cache CALL mismatch at RVA ",kCLDamageCalls[i]);return FALSE;}
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+kCLNoteCalls[i],kCLNoteBytes[i],g_moduleBase+kCLNoteRva)){logHex("ERROR: Command List Note cache CALL mismatch at RVA ",kCLNoteCalls[i]);return FALSE;}
    for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+kCLGateCalls[i],kCLGateBytes[i],g_moduleBase+kCLNameRva)){logHex("ERROR: Command List detail gate CALL mismatch at RVA ",kCLGateCalls[i]);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kCLNameListCalls[0]);if(!relay){append("ERROR: Command List relay allocation failed.\r\n");return FALSE;}
    u8*rNameCache=relay,*rCommand=relay+0x20,*rDamage=relay+0x40,*rNote=relay+0x60,*rGate=relay+0x80;
    emitAbsJump(rNameCache,(const void*)&clNameCacheTap);emitAbsJump(rCommand,(const void*)&clCommandCacheTap);emitAbsJump(rDamage,(const void*)&clDamageCacheTap);emitAbsJump(rNote,(const void*)&clNoteCacheTap);emitAbsJump(rGate,(const void*)&clNameGateTap);
    const u64 allSites[12]={kCLNameListCalls[0],kCLNameListCalls[1],kCLNameListCalls[2],kCLNameListCalls[3],kCLCommandCall,kCLDamageCalls[0],kCLDamageCalls[1],kCLNoteCalls[0],kCLNoteCalls[1],kCLGateCalls[0],kCLGateCalls[1],kCLGateCalls[2]};
    const u8*allRelays[12]={rNameCache,rNameCache,rNameCache,rNameCache,rCommand,rDamage,rDamage,rNote,rNote,rGate,rGate,rGate};
    for(int i=0;i<12;i++)if(!rel32Fits(g_moduleBase+allSites[i]+5,allRelays[i])){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Command List relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0xA0)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_clOrigName=(PFN_CLText)(g_moduleBase+kCLNameRva);g_clOrigCommand=(PFN_CLText)(g_moduleBase+kCLCommandRva);g_clOrigDamage=(PFN_CLText)(g_moduleBase+kCLDamageRva);g_clOrigNote=(PFN_CLText)(g_moduleBase+kCLNoteRva);
    for(int i=0;i<12;i++)if(!patchCall(g_moduleBase+allSites[i],(u8*)allRelays[i]))return FALSE;
    append("Command List / Move List current-detail exact-text channel installed.\r\n");
    append("Command List bulk row text is cache-only; speech is gated by the native command-list note/detail NameText block.\r\n");return TRUE;
}
