// v1.8.56-preview COMMAND LIST HELP / TIPS EXACT-TEXT COMPLETION
//
// v1.8.56 first audited Combo Challenge progress events:
//   SetComboChallengeCurrentCommand / SetComboChallengeCheckBox.
// Their full payload ABI is not retained in the preserved Polaris Steam build 27234463
// inventory, so they remain deliberately unpatched.
//
// The next safe Practice/Pause family is the native Tips exact-text block:
//   SetTipsText        target 0x02CAC500, abi=text_byte
//     callers 0x05F9BF8F / 0x05F9C039 / 0x05F9C19E
//   SetTipsCommandText target 0x02CAC440, abi=text_byte
//     callers 0x05F9C075 / 0x05F9C473
//
// Safety policy:
// - the u8 payload is opaque; no index/slot semantics are invented;
// - exact FString content is collected per widget self during one redraw burst;
// - speech waits for a short settle and deduplicates repeated redraws;
// - unresolved TEXT_* remains silent through the standard resolver;
// - content only: no invented Help/Tips/Command prefixes.

static const u64 kCLHTipsTextRva=0x02CAC500ULL;
static const u64 kCLHCommandTextRva=0x02CAC440ULL;
static const u64 kCLHTipsTextCalls[3]={0x05F9BF8FULL,0x05F9C039ULL,0x05F9C19EULL};
static const u8 kCLHTipsTextBytes[3][5]={
 {0xE8,0x6C,0x05,0xD1,0xFC},{0xE8,0xC2,0x04,0xD1,0xFC},{0xE8,0x5D,0x03,0xD1,0xFC}};
static const u64 kCLHCommandTextCalls[2]={0x05F9C075ULL,0x05F9C473ULL};
static const u8 kCLHCommandTextBytes[2][5]={
 {0xE8,0xC6,0x03,0xD1,0xFC},{0xE8,0xC8,0xFF,0xD0,0xFC}};

typedef void(*PFN_CLHTipText)(void*,const FStringRaw*,u8);
static PFN_CLHTipText g_clhOrigTips=0,g_clhOrigCommand=0;

#define CLH_SLOTS 8
#define CLH_PARTS 16
#define CLH_TEXT 768
struct CLHState{
    void*self;u8 used;u8 count;u16 pad;u32 stamp;u64 due;u64 lastTouch;
    WCHAR parts[CLH_PARTS][CLH_TEXT];
};
static CLHState g_clhStates[CLH_SLOTS]={0};
static u32 g_clhStamp=0;
static ExtendedLock g_clhLock={0};
static WCHAR g_clhLast[4096]={0};
static u64 g_clhLastAt=0;

static BOOL clhEq(const WCHAR*a,const WCHAR*b){return arcadeQuestTaskEq(a,b);}
static void clhRead(const FStringRaw*t,WCHAR*out,int cap){if(!out||cap<2)return;out[0]=0;if(t)copyFStringAt((const u8*)t,0,out,(unsigned int)cap);}
static CLHState*clhStateLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CLH_SLOTS;i++)if(g_clhStates[i].used&&g_clhStates[i].self==self){g_clhStates[i].stamp=++g_clhStamp;return &g_clhStates[i];}
    if(!create)return 0;int slot=-1;for(int i=0;i<CLH_SLOTS;i++)if(!g_clhStates[i].used){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<CLH_SLOTS;i++)if(g_clhStates[i].stamp<oldest){oldest=g_clhStates[i].stamp;slot=i;}}
    CLHState*s=&g_clhStates[slot];*s=CLHState{};s->self=self;s->used=1;s->stamp=++g_clhStamp;return s;
}
static void clhAddLocked(CLHState*s,const WCHAR*v,u64 now){
    if(!s||!v||!v[0])return;
    if(!s->lastTouch||now-s->lastTouch>250ULL){s->count=0;for(int i=0;i<CLH_PARTS;i++)s->parts[i][0]=0;}
    s->lastTouch=now;
    for(int i=0;i<s->count;i++)if(clhEq(s->parts[i],v)){s->due=now+90ULL;return;}
    if(s->count<CLH_PARTS){copyW(s->parts[s->count],CLH_TEXT,v);s->count++;}
    s->due=now+90ULL;
}
static void clhTipsTap(void*self,const FStringRaw*t,u8 opaque){
    WCHAR raw[CLH_TEXT];clhRead(t,raw,CLH_TEXT);const u64 now=GetTickCount64();
    if(raw[0]){AcquireSRWLockExclusive(&g_clhLock);CLHState*s=clhStateLocked(self,TRUE);clhAddLocked(s,raw,now);ReleaseSRWLockExclusive(&g_clhLock);}
    PFN_CLHTipText f=g_clhOrigTips;if(f)f(self,t,opaque);
}
static void clhCommandTap(void*self,const FStringRaw*t,u8 opaque){
    WCHAR raw[CLH_TEXT];clhRead(t,raw,CLH_TEXT);const u64 now=GetTickCount64();
    if(raw[0]){AcquireSRWLockExclusive(&g_clhLock);CLHState*s=clhStateLocked(self,TRUE);clhAddLocked(s,raw,now);ReleaseSRWLockExclusive(&g_clhLock);}
    PFN_CLHTipText f=g_clhOrigCommand;if(f)f(self,t,opaque);
}
static void commandListHelpCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();WCHAR raw[CLH_PARTS][CLH_TEXT];for(int i=0;i<CLH_PARTS;i++)raw[i][0]=0;int count=0;
    AcquireSRWLockExclusive(&g_clhLock);int pick=-1;u32 newest=0;
    for(int i=0;i<CLH_SLOTS;i++)if(g_clhStates[i].used&&g_clhStates[i].due&&now>=g_clhStates[i].due&&g_clhStates[i].stamp>=newest){newest=g_clhStates[i].stamp;pick=i;}
    if(pick>=0){CLHState*s=&g_clhStates[pick];count=s->count;if(count>CLH_PARTS)count=CLH_PARTS;for(int i=0;i<count;i++)copyW(raw[i],CLH_TEXT,s->parts[i]);s->due=0;}
    ReleaseSRWLockExclusive(&g_clhLock);if(count<=0)return;
    WCHAR speech[4096];speech[0]=0;unsigned int p=0;WCHAR resolved[CLH_PARTS][1024];for(int i=0;i<CLH_PARTS;i++)resolved[i][0]=0;
    for(int i=0;i<count;i++){
        arcadeQuestTaskResolve(raw[i],resolved[i],1024);if(!resolved[i][0])continue;BOOL dup=FALSE;
        for(int j=0;j<i;j++)if(resolved[j][0]&&clhEq(resolved[j],resolved[i])){dup=TRUE;break;}if(dup)continue;
        if(p)p=appendW(speech,4096,p,(const WCHAR*)L", ");p=appendW(speech,4096,p,resolved[i]);
    }
    if(!speech[0])return;BOOL dup=FALSE;AcquireSRWLockExclusive(&g_clhLock);dup=clhEq(speech,g_clhLast)&&now-g_clhLastAt<1200ULL;if(!dup){copyW(g_clhLast,4096,speech);g_clhLastAt=now;copyW(out,(unsigned int)cap,speech);}ReleaseSRWLockExclusive(&g_clhLock);
}
static BOOL installCommandListHelpCompletion(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+kCLHTipsTextCalls[i],kCLHTipsTextBytes[i],g_moduleBase+kCLHTipsTextRva)){logHex("ERROR: Command List Help TipsText CALL mismatch at RVA ",kCLHTipsTextCalls[i]);return FALSE;}
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+kCLHCommandTextCalls[i],kCLHCommandTextBytes[i],g_moduleBase+kCLHCommandTextRva)){logHex("ERROR: Command List Help CommandText CALL mismatch at RVA ",kCLHCommandTextCalls[i]);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kCLHTipsTextCalls[0]);if(!relay){append("ERROR: Command List Help relay allocation failed.\r\n");return FALSE;}u8*rTips=relay,*rCmd=relay+0x20;
    emitAbsJump(rTips,(const void*)&clhTipsTap);emitAbsJump(rCmd,(const void*)&clhCommandTap);
    const u64 sites[5]={kCLHTipsTextCalls[0],kCLHTipsTextCalls[1],kCLHTipsTextCalls[2],kCLHCommandTextCalls[0],kCLHCommandTextCalls[1]};
    const u8*relays[5]={rTips,rTips,rTips,rCmd,rCmd};
    for(int i=0;i<5;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relays[i])){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Command List Help relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x40)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_clhOrigTips=(PFN_CLHTipText)(g_moduleBase+kCLHTipsTextRva);g_clhOrigCommand=(PFN_CLHTipText)(g_moduleBase+kCLHCommandTextRva);
    for(int i=0;i<5;i++)if(!patchCall(g_moduleBase+sites[i],(u8*)relays[i]))return FALSE;
    append("Command List Help / Tips exact-text channel installed.\r\n");return TRUE;
}
