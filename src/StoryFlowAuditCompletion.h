// v1.8.43 STORY FLOW AUDIT + PRE-BATTLE / COMBAT HUD GAP CLOSURE
// Exact fixed-CALL hooks grounded in Polaris-Win64-Shipping.exe Steam build 27234463.
//
// The full Story flow audit after v1.8.42 found two real gaps before moving to
// the separate Story Tournament family:
//   1) the native Pre-Battle transition boundary was not yet announced;
//   2) Story-specific combat HUD signals for Rage and Suppression were silent.
//
// Exact Polaris event proof used here:
//   OnPreBattleEnd       wrapper 0x02CCB640, call 0x0602CE34
//   OnPreBattleEnd       wrapper 0x02CCB680, call 0x0602CEC4
//   OnPreBattleStart     wrapper 0x02CCB6C0, call 0x0602CF77 (int32,int32)
//   OnPreBattleStart     wrapper 0x02CCB710, call 0x0602D014
//   OnRage               wrapper 0x02CC66B0, call 0x0601CBC8
//   OnRageOff            wrapper 0x02CC6730, call 0x0601CBE4
//   OnRageArts           wrapper 0x02CC66F0, call 0x0601CC00
//   SetSuppressionGauge  wrapper 0x02CCC410, calls 0x060173AA / 0x0601C4FB
//
// SetSuppressionGauge receives one float. The live caller computes current/max
// before the call, while the reset caller passes exactly 0.0f. v1.8.43 keeps
// the original float untouched and only announces when the 25-percent bucket
// changes; the spoken percentage is the actual clamped live value, not the
// bucket boundary.
//
// Deliberately NOT hooked by this audit:
//   UpdateHealth and OnDamageLow/OnDamageMiddle: their parameter semantics are
//   not fully named by the static metadata, so v1.8.43 does not guess them.
//   Story Tournament / TournamentSelect / TournamentViewer remain a separate
//   screen family for a later focused build.
//
// No Probe, signature scan, UObject/FName/FProperty/widget scan is used.

static const u64 kStoryPreEnd1CallRva=0x0602CE34ULL;
static const u64 kStoryPreEnd1Rva=0x02CCB640ULL;
static const u64 kStoryPreEnd2CallRva=0x0602CEC4ULL;
static const u64 kStoryPreEnd2Rva=0x02CCB680ULL;
static const u64 kStoryPreStartArgsCallRva=0x0602CF77ULL;
static const u64 kStoryPreStartArgsRva=0x02CCB6C0ULL;
static const u64 kStoryPreStartCallRva=0x0602D014ULL;
static const u64 kStoryPreStartRva=0x02CCB710ULL;
static const u64 kStoryRageCallRva=0x0601CBC8ULL;
static const u64 kStoryRageRva=0x02CC66B0ULL;
static const u64 kStoryRageOffCallRva=0x0601CBE4ULL;
static const u64 kStoryRageOffRva=0x02CC6730ULL;
static const u64 kStoryRageArtsCallRva=0x0601CC00ULL;
static const u64 kStoryRageArtsRva=0x02CC66F0ULL;
static const u64 kStorySuppressionResetCallRva=0x060173AAULL;
static const u64 kStorySuppressionLiveCallRva=0x0601C4FBULL;
static const u64 kStorySuppressionRva=0x02CCC410ULL;

static const u8 kStoryPreEnd1Bytes[5]={0xE8,0x07,0xE8,0xC9,0xFC};
static const u8 kStoryPreEnd2Bytes[5]={0xE8,0xB7,0xE7,0xC9,0xFC};
static const u8 kStoryPreStartArgsBytes[5]={0xE8,0x44,0xE7,0xC9,0xFC};
static const u8 kStoryPreStartBytes[5]={0xE8,0xF7,0xE6,0xC9,0xFC};
static const u8 kStoryRageBytes[5]={0xE8,0xE3,0x9A,0xCA,0xFC};
static const u8 kStoryRageOffBytes[5]={0xE8,0x47,0x9B,0xCA,0xFC};
static const u8 kStoryRageArtsBytes[5]={0xE8,0xEB,0x9A,0xCA,0xFC};
static const u8 kStorySuppressionResetBytes[5]={0xE8,0x61,0x50,0xCB,0xFC};
static const u8 kStorySuppressionLiveBytes[5]={0xE8,0x10,0xFF,0xCA,0xFC};

typedef void(*PFN_StoryFlowVoid)(void*);
typedef void(*PFN_StoryPreStartArgs)(void*,i32,i32);
typedef void(*PFN_StorySuppression)(void*,float);

static PFN_StoryFlowVoid g_storyPreEnd1Orig=0;
static PFN_StoryFlowVoid g_storyPreEnd2Orig=0;
static PFN_StoryPreStartArgs g_storyPreStartArgsOrig=0;
static PFN_StoryFlowVoid g_storyPreStartOrig=0;
static PFN_StoryFlowVoid g_storyRageOrig=0;
static PFN_StoryFlowVoid g_storyRageOffOrig=0;
static PFN_StoryFlowVoid g_storyRageArtsOrig=0;
static PFN_StorySuppression g_storySuppressionOrig=0;
static BOOL g_storyFlowAuditInstalled=FALSE;

static ExtendedLock g_storyFlowAuditLock={0};
static i32 g_storyPreLastEvent=0;
static u64 g_storyPreLastAt=0;
static i32 g_storyRageLastEvent=0;
static u64 g_storyRageLastAt=0;
static i32 g_storySuppressionBucket=-1;
static i32 g_storySuppressionLastPct=-1;
static u64 g_storySuppressionLastAt=0;

static BOOL storyFlowFresh(i32*lastEvent,u64*lastAt,i32 eventId,u64 window){
    const u64 now=GetTickCount64();
    BOOL fresh=FALSE;
    AcquireSRWLockExclusive(&g_storyFlowAuditLock);
    fresh=!(*lastEvent==eventId && now-*lastAt<window);
    if(fresh){*lastEvent=eventId;*lastAt=now;}
    ReleaseSRWLockExclusive(&g_storyFlowAuditLock);
    return fresh;
}
static void storyFlowResetSuppression(){
    AcquireSRWLockExclusive(&g_storyFlowAuditLock);
    g_storySuppressionBucket=-1;g_storySuppressionLastPct=-1;g_storySuppressionLastAt=0;
    ReleaseSRWLockExclusive(&g_storyFlowAuditLock);
}
static void storyPreSpeak(i32 eventId){
    if(!storyFlowFresh(&g_storyPreLastEvent,&g_storyPreLastAt,eventId,350ULL))return;
    static const WCHAR s1[]={'P','r','e',' ','b','a','t','t','l','e',' ','s','t','a','r','t',0};
    static const WCHAR s2[]={'P','r','e',' ','b','a','t','t','l','e',' ','e','n','d',0};
    if(eventId==1)storyFlowResetSuppression();
    queueSpeech(eventId==1?s1:s2);
}
static void storyRageSpeak(i32 eventId){
    if(!storyFlowFresh(&g_storyRageLastEvent,&g_storyRageLastAt,eventId,250ULL))return;
    static const WCHAR s1[]={'R','a','g','e',0};
    static const WCHAR s2[]={'R','a','g','e',' ','o','f','f',0};
    static const WCHAR s3[]={'R','a','g','e',' ','A','r','t','s',0};
    queueSpeech(eventId==1?s1:eventId==2?s2:s3);
}
static unsigned int storyAppendUnsigned(WCHAR*out,unsigned int cap,unsigned int p,unsigned int v){
    WCHAR rev[16];unsigned int n=0;
    do{rev[n++]=(WCHAR)('0'+(v%10U));v/=10U;}while(v&&n<16U);
    while(n&&p+1<cap)out[p++]=rev[--n];out[p]=0;return p;
}
static void storySuppressionSpeak(float value){
    // Static proof shows reset=0.0f and live=current/max. Keep conservative
    // bounds so an unexpected ABI/value can never become fabricated speech.
    if(!(value>=0.0f&&value<=1.05f))return;
    i32 pct=(i32)(value*100.0f+0.5f);if(pct<0)pct=0;if(pct>100)pct=100;
    i32 bucket=pct/25;if(bucket>4)bucket=4;
    const u64 now=GetTickCount64();BOOL speak=FALSE;
    AcquireSRWLockExclusive(&g_storyFlowAuditLock);
    if(bucket!=g_storySuppressionBucket){
        g_storySuppressionBucket=bucket;g_storySuppressionLastPct=pct;g_storySuppressionLastAt=now;speak=TRUE;
    }else if((pct==0||pct==100)&&pct!=g_storySuppressionLastPct&&now-g_storySuppressionLastAt>=250ULL){
        g_storySuppressionLastPct=pct;g_storySuppressionLastAt=now;speak=TRUE;
    }
    ReleaseSRWLockExclusive(&g_storyFlowAuditLock);if(!speak)return;
    WCHAR text[64];unsigned int p=0;
    static const WCHAR prefix[]={'S','u','p','p','r','e','s','s','i','o','n',' ',0};
    static const WCHAR suffix[]={' ','p','e','r','c','e','n','t',0};
    p=optionsAppendW(text,64,p,prefix);p=storyAppendUnsigned(text,64,p,(unsigned int)pct);optionsAppendW(text,64,p,suffix);
    queueSpeech(text);
}

static void storyPreEnd1Tap(void*self){PFN_StoryFlowVoid f=g_storyPreEnd1Orig;if(f)f(self);storyPreSpeak(2);}
static void storyPreEnd2Tap(void*self){PFN_StoryFlowVoid f=g_storyPreEnd2Orig;if(f)f(self);storyPreSpeak(2);}
static void storyPreStartArgsTap(void*self,i32 a,i32 b){PFN_StoryPreStartArgs f=g_storyPreStartArgsOrig;if(f)f(self,a,b);storyPreSpeak(1);}
static void storyPreStartTap(void*self){PFN_StoryFlowVoid f=g_storyPreStartOrig;if(f)f(self);storyPreSpeak(1);}
static void storyRageTap(void*self){PFN_StoryFlowVoid f=g_storyRageOrig;if(f)f(self);storyRageSpeak(1);}
static void storyRageOffTap(void*self){PFN_StoryFlowVoid f=g_storyRageOffOrig;if(f)f(self);storyRageSpeak(2);}
static void storyRageArtsTap(void*self){PFN_StoryFlowVoid f=g_storyRageArtsOrig;if(f)f(self);storyRageSpeak(3);}
static void storySuppressionTap(void*self,float value){PFN_StorySuppression f=g_storySuppressionOrig;if(f)f(self,value);storySuppressionSpeak(value);}

static BOOL installStoryFlowAuditCompletion(){
    if(!g_moduleBase)return FALSE;
    const u64 sites[9]={
        kStoryPreEnd1CallRva,kStoryPreEnd2CallRva,kStoryPreStartArgsCallRva,kStoryPreStartCallRva,
        kStoryRageCallRva,kStoryRageOffCallRva,kStoryRageArtsCallRva,kStorySuppressionResetCallRva,kStorySuppressionLiveCallRva
    };
    const u64 targets[9]={
        kStoryPreEnd1Rva,kStoryPreEnd2Rva,kStoryPreStartArgsRva,kStoryPreStartRva,
        kStoryRageRva,kStoryRageOffRva,kStoryRageArtsRva,kStorySuppressionRva,kStorySuppressionRva
    };
    const u8*bytes[9]={
        kStoryPreEnd1Bytes,kStoryPreEnd2Bytes,kStoryPreStartArgsBytes,kStoryPreStartBytes,
        kStoryRageBytes,kStoryRageOffBytes,kStoryRageArtsBytes,kStorySuppressionResetBytes,kStorySuppressionLiveBytes
    };
    for(int i=0;i<9;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i])){
        logHex("ERROR: Story flow audit exact CALL mismatch at RVA ",sites[i]);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStorySuppressionResetCallRva);
    if(!relay){append("ERROR: Story flow audit relay allocation failed.\r\n");return FALSE;}
    const void*taps[8]={
        (const void*)&storyPreEnd1Tap,(const void*)&storyPreEnd2Tap,(const void*)&storyPreStartArgsTap,(const void*)&storyPreStartTap,
        (const void*)&storyRageTap,(const void*)&storyRageOffTap,(const void*)&storyRageArtsTap,(const void*)&storySuppressionTap
    };
    for(int i=0;i<8;i++)emitAbsJump(relay+i*0x20,taps[i]);
    const int hook[9]={0,1,2,3,4,5,6,7,7};
    for(int i=0;i<9;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relay+hook[i]*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story flow audit relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x100)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story flow audit relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story flow audit relay protection failed.\r\n");return FALSE;
    }
    g_storyPreEnd1Orig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryPreEnd1Rva);
    g_storyPreEnd2Orig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryPreEnd2Rva);
    g_storyPreStartArgsOrig=(PFN_StoryPreStartArgs)(g_moduleBase+kStoryPreStartArgsRva);
    g_storyPreStartOrig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryPreStartRva);
    g_storyRageOrig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryRageRva);
    g_storyRageOffOrig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryRageOffRva);
    g_storyRageArtsOrig=(PFN_StoryFlowVoid)(g_moduleBase+kStoryRageArtsRva);
    g_storySuppressionOrig=(PFN_StorySuppression)(g_moduleBase+kStorySuppressionRva);
    for(int i=0;i<9;i++)if(!patchCall(g_moduleBase+sites[i],relay+hook[i]*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Story flow audit install rolled back.\r\n":"ERROR: Story flow audit rollback incomplete; restart game.\r\n");return FALSE;
    }
    g_storyFlowAuditInstalled=TRUE;
    append("Story flow audit: exact Pre-Battle Start/End transition gap closed.\r\n");
    append("Story combat HUD: exact Rage/RageOff/RageArts and Suppression gauge enabled.\r\n");
    append("Story flow audit: ambiguous health/damage fields remain intentionally silent; Tournament remains separate.\r\n");
    return TRUE;
}
