// v1.8.50-preview ARCADE QUEST / TAM TIMED-TASK TIMER COMPLETION
//
// The preserved Polaris Steam build 27234463 exact event inventory shows a compact timer
// cluster inside the same 0x05E6 Arcade Quest/TAM native region already split
// from generic Practice in v1.8.45-v1.8.49:
//   0x05EB5F4B -> ClearButton4Data    0x02CAAFE0
//   0x05EB5FBE -> SetTimerNum         0x02CAC400
//   0x05EB6001 -> SetVisibilityTimer  0x02CAC8F0
//
// ClearButton4Data was already in the shared Practice inventory; v1.8.50
// transfers that exact caller out of Practice. The two timer CALLs are added
// from UI_EVENT_CANDIDATES' preserved exact caller/target map. Every site is
// verified by exact five bytes + rel32 target before patching.
//
// IMPORTANT semantic policy:
// - This is intentionally called the TAM timed-task/timer channel, NOT TAMTelop.
//   The preserved source proves TAMTelop exists but does not retain a direct
//   caller->class proof for OnSubtitleUpdate/OnSetTelopTextId in Arcade Quest.
// - SetTimerNum is consumed only as a small non-negative numeric value. Values
//   outside 0..3600 remain silent, so an ABI mismatch cannot turn a pointer-like
//   payload into speech.
// - SetVisibilityTimer only gates speech. We do not invent units or labels.
// - On show, the current number is announced once. During a visible countdown,
//   speech is throttled to 60/30/20/10 and every value 5..0; other redraws stay
//   silent. The exact numeric content is spoken without prefixes.
// - No UObject/FName/FProperty/widget/signature/runtime scan is introduced.

static const u64 kAQTimerClearCallRva=0x05EB5F4BULL;
static const u64 kAQTimerClearRva=0x02CAAFE0ULL;
static const u8  kAQTimerClearBytes[5]={0xE8,0x90,0x50,0xDF,0xFC};
static const u64 kAQTimerNumCallRva=0x05EB5FBEULL;
static const u64 kAQTimerNumRva=0x02CAC400ULL;
static const u8  kAQTimerNumBytes[5]={0xE8,0x3D,0x64,0xDF,0xFC};
static const u64 kAQTimerVisCallRva=0x05EB6001ULL;
static const u64 kAQTimerVisRva=0x02CAC8F0ULL;
static const u8  kAQTimerVisBytes[5]={0xE8,0xEA,0x68,0xDF,0xFC};

typedef void (*PFN_AQTimerClear)(void*);
typedef void (*PFN_AQTimerNum)(void*,i32);
typedef void (*PFN_AQTimerVis)(void*,u8);
static PFN_AQTimerClear g_aqTimerOrigClear=0;
static PFN_AQTimerNum g_aqTimerOrigNum=0;
static PFN_AQTimerVis g_aqTimerOrigVis=0;

#define AQ_TIMER_CONTEXTS 8
struct AQTimerContext{
    void*self;
    u32 stamp;
    i32 value;
    i32 lastSpoken;
    BOOL hasValue;
    BOOL visible;
};
static AQTimerContext g_aqTimer[AQ_TIMER_CONTEXTS]={0};
static u32 g_aqTimerStamp=0;
static ExtendedLock g_aqTimerLock={0};

static AQTimerContext* aqTimerContextLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<AQ_TIMER_CONTEXTS;i++)if(g_aqTimer[i].self==self){
        g_aqTimer[i].stamp=++g_aqTimerStamp;return &g_aqTimer[i];
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<AQ_TIMER_CONTEXTS;i++)if(!g_aqTimer[i].self){slot=i;break;}
    if(slot<0){u32 best=0xFFFFFFFFU;for(int i=0;i<AQ_TIMER_CONTEXTS;i++)if(g_aqTimer[i].stamp<best){best=g_aqTimer[i].stamp;slot=i;}}
    AQTimerContext*c=&g_aqTimer[slot];
    c->self=self;c->stamp=++g_aqTimerStamp;c->value=0;c->lastSpoken=-2147483647;c->hasValue=FALSE;c->visible=FALSE;
    return c;
}
static BOOL aqTimerUsefulValue(i32 value){return value>=0&&value<=3600;}
static BOOL aqTimerThreshold(i32 value){
    if(value<=5)return TRUE;
    return value==10||value==20||value==30||value==60;
}
static void aqTimerQueueValue(i32 value){
    if(!aqTimerUsefulValue(value))return;
    WCHAR text[32];text[0]=0;practiceIntText(value,text,32);
    if(text[0])queueSpeech(text);
}
static void aqTimerClearTap(void*self){
    AcquireSRWLockExclusive(&g_aqTimerLock);
    AQTimerContext*c=aqTimerContextLocked(self,TRUE);
    if(c){c->value=0;c->lastSpoken=-2147483647;c->hasValue=FALSE;c->visible=FALSE;}
    ReleaseSRWLockExclusive(&g_aqTimerLock);
    if(g_aqTimerOrigClear)g_aqTimerOrigClear(self);
}
static void aqTimerNumTap(void*self,i32 value){
    BOOL speak=FALSE;
    AcquireSRWLockExclusive(&g_aqTimerLock);
    AQTimerContext*c=aqTimerContextLocked(self,TRUE);
    if(c&&aqTimerUsefulValue(value)){
        const BOOL first=!c->hasValue;
        c->value=value;c->hasValue=TRUE;
        if(c->visible&&value!=c->lastSpoken&&(first||aqTimerThreshold(value))){c->lastSpoken=value;speak=TRUE;}
    }
    ReleaseSRWLockExclusive(&g_aqTimerLock);
    if(speak)aqTimerQueueValue(value);
    if(g_aqTimerOrigNum)g_aqTimerOrigNum(self,value);
}
static void aqTimerVisTap(void*self,u8 visibleRaw){
    const BOOL visible=visibleRaw?TRUE:FALSE;BOOL speak=FALSE;i32 value=0;
    AcquireSRWLockExclusive(&g_aqTimerLock);
    AQTimerContext*c=aqTimerContextLocked(self,TRUE);
    if(c){
        const BOOL was=c->visible;c->visible=visible;
        if(visible&&!was&&c->hasValue&&aqTimerUsefulValue(c->value)&&c->value!=c->lastSpoken){value=c->value;c->lastSpoken=value;speak=TRUE;}
        if(!visible)c->lastSpoken=-2147483647;
    }
    ReleaseSRWLockExclusive(&g_aqTimerLock);
    if(speak)aqTimerQueueValue(value);
    if(g_aqTimerOrigVis)g_aqTimerOrigVis(self,visibleRaw);
}
static BOOL installArcadeQuestTimerCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kAQTimerClearCallRva,kAQTimerClearBytes,g_moduleBase+kAQTimerClearRva)){
        logHex("ERROR: Arcade Quest TAM timer ClearButton4Data CALL mismatch at RVA ",kAQTimerClearCallRva);return FALSE;
    }
    if(!verifyCall(g_moduleBase+kAQTimerNumCallRva,kAQTimerNumBytes,g_moduleBase+kAQTimerNumRva)){
        logHex("ERROR: Arcade Quest TAM timer SetTimerNum CALL mismatch at RVA ",kAQTimerNumCallRva);return FALSE;
    }
    if(!verifyCall(g_moduleBase+kAQTimerVisCallRva,kAQTimerVisBytes,g_moduleBase+kAQTimerVisRva)){
        logHex("ERROR: Arcade Quest TAM timer SetVisibilityTimer CALL mismatch at RVA ",kAQTimerVisCallRva);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kAQTimerNumCallRva);
    if(!relay){append("ERROR: Arcade Quest TAM timer relay allocation failed.\r\n");return FALSE;}
    u8*rClear=relay+0x00,*rNum=relay+0x20,*rVis=relay+0x40;
    emitAbsJump(rClear,(const void*)&aqTimerClearTap);emitAbsJump(rNum,(const void*)&aqTimerNumTap);emitAbsJump(rVis,(const void*)&aqTimerVisTap);
    if(!rel32Fits(g_moduleBase+kAQTimerClearCallRva+5,rClear)||
       !rel32Fits(g_moduleBase+kAQTimerNumCallRva+5,rNum)||
       !rel32Fits(g_moduleBase+kAQTimerVisCallRva+5,rVis)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM timer relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM timer relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM timer relay protection failed.\r\n");return FALSE;
    }
    g_aqTimerOrigClear=(PFN_AQTimerClear)(g_moduleBase+kAQTimerClearRva);
    g_aqTimerOrigNum=(PFN_AQTimerNum)(g_moduleBase+kAQTimerNumRva);
    g_aqTimerOrigVis=(PFN_AQTimerVis)(g_moduleBase+kAQTimerVisRva);
    if(!patchCall(g_moduleBase+kAQTimerClearCallRva,rClear))return FALSE;
    if(!patchCall(g_moduleBase+kAQTimerNumCallRva,rNum))return FALSE;
    if(!patchCall(g_moduleBase+kAQTimerVisCallRva,rVis))return FALSE;
    append("Arcade Quest TAM timed-task timer channel installed: exact numeric timer + native visibility gate.\r\n");
    append("Arcade Quest TAM timer: TAMTelop label intentionally NOT claimed; no caller-to-class proof retained.\r\n");
    return TRUE;
}
