// v1.8.31 BATTLE RESULT / POST-FIGHT COMPLETION
// Static-only exact-event hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// New safe coverage in this layer:
// - UPolarisUMGBattleResultRank::OnSetExperience(int32 from, int32 to, bool): exact numeric EXP transition.
// - UPolarisUMGBattleResultRank::OnSetIsChangeRank(bool): announces only the proven positive rank-change state.
// - UPolarisUMGBattleResultRank::OnShowBattleResult(bool): exact result-screen lifecycle announcement/reset.
// - UPolarisUMGResultNew::OnSetRewardBattlePassLv(int32,int32): exact pair of Battle Pass level values, no guessed old/new labels.
// - UPolarisUMGResultNew::OnSetTimeLeft(int32,FString,int32): exact game-provided FString only.
// - UPolarisUMGResultNew::OnShowRematchStatus(bool): lifecycle/reset only; no invented rematch meaning.
//
// Already covered and deliberately NOT patched again:
// - ResultNew::OnSetFighterName (existing ReplayCompletion exact FString route).
// - ResultNew::OnAddSelectMenuItems / OnSetSelectMenuCursor (existing ReplayCompletion action cache/cursor;
//   this is the Rematch / Return post-fight menu path as well as replay-related use).
// - generic SetAnnounceText / dialog/error exact-text channels.
//
// Intentionally silent:
// - OnAddRankGauge object/texture records,
// - OnSetPromotionTexture / OnSetRankIconTexture,
// - OnSetFromPosition / OnSetToPosition animation coordinates,
// - OnSetReward / OnSetRewardBattlePass / OnSetRewardForRankMatch self-only builder callbacks,
// - SetRematchStatus(bool,bool), Add/ClearRematchHistory and visual friend/chat status events,
// because Polaris does not expose unique text or sufficiently named scalar semantics at those direct ABIs.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct BattleResultSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kResultB00[5]={0xE8,0x88,0x0B,0xE5,0xFC};
static const u8 kResultB01[5]={0xE8,0x34,0x0C,0xE5,0xFC};
static const u8 kResultB02[5]={0xE8,0xFF,0x9F,0xE4,0xFC};
static const u8 kResultB03[5]={0xE8,0x1A,0xC6,0xCF,0xFC};
static const u8 kResultB04[5]={0xE8,0xFB,0x60,0xCF,0xFC};
static const u8 kResultB05[5]={0xE8,0x54,0xCA,0xCF,0xFC};

static const BattleResultSite kResultSites[]={
    {0x05E0A643ULL,0x02C5B1D0ULL,kResultB00,0}, // OnSetExperience(int32,int32,bool)
    {0x05E0A6F7ULL,0x02C5B330ULL,kResultB01,1}, // OnSetIsChangeRank(bool)
    {0x05E114BCULL,0x02C5B4C0ULL,kResultB02,2}, // OnShowBattleResult(bool)
    {0x05FB7B21ULL,0x02CB4140ULL,kResultB03,3}, // OnSetRewardBattlePassLv(int32,int32)
    {0x05FBE1A0ULL,0x02CB42A0ULL,kResultB04,4}, // OnSetTimeLeft(int32,FString,int32)
    {0x05FB7907ULL,0x02CB4360ULL,kResultB05,5}, // OnShowRematchStatus(bool)
};

static void* g_resultRankOwner=0;
static void* g_resultNewOwner=0;
static i32 g_resultLastExpFrom=0,g_resultLastExpTo=0;
static BOOL g_resultHaveExp=FALSE;
static i32 g_resultLastBpA=0,g_resultLastBpB=0;
static BOOL g_resultHaveBp=FALSE;
static WCHAR g_resultLastTime[512];
static BOOL g_resultVisible=FALSE;
static BOOL g_resultRematchVisible=FALSE;

static unsigned int resultAppendInt(WCHAR*out,int cap,unsigned int p,i32 v){
    if(!out||cap<2||p>=(unsigned int)(cap-1))return p;
    if(v<0){out[p++]='-';out[p]=0;u32 uv=0u-(u32)v;return optionsAppendUInt(out,cap,p,uv);}
    return optionsAppendUInt(out,cap,p,(u32)v);
}
static BOOL resultEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static void resultResetRank(void*self){g_resultRankOwner=self;g_resultHaveExp=FALSE;g_resultVisible=FALSE;}
static void resultResetNew(void*self){g_resultNewOwner=self;g_resultHaveBp=FALSE;g_resultLastTime[0]=0;g_resultRematchVisible=FALSE;}
static void resultEnsureRank(void*self){if(g_resultRankOwner!=self)resultResetRank(self);}
static void resultEnsureNew(void*self){if(g_resultNewOwner!=self)resultResetNew(self);}

static void resultSpeakExperience(i32 from,i32 to){
    static const WCHAR label[]={'E','x','p','e','r','i','e','n','c','e',' ',0};
    static const WCHAR sep[]={' ','t','o',' ',0};
    WCHAR out[128];unsigned int p=0;out[0]=0;
    p=optionsAppendW(out,128,p,label);p=resultAppendInt(out,128,p,from);p=optionsAppendW(out,128,p,sep);p=resultAppendInt(out,128,p,to);
    if(out[0])queueSpeech(out);
}
static void resultSpeakBattlePass(i32 a,i32 b){
    static const WCHAR label[]={'B','a','t','t','l','e',' ','P','a','s','s',' ','l','e','v','e','l',' ',0};
    static const WCHAR sep[]={' ',',',' ',0};
    WCHAR out[128];unsigned int p=0;out[0]=0;
    p=optionsAppendW(out,128,p,label);p=resultAppendInt(out,128,p,a);p=optionsAppendW(out,128,p,sep);p=resultAppendInt(out,128,p,b);
    if(out[0])queueSpeech(out);
}
static BOOL resultResolveF(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];if(!out||cap<2)return FALSE;raw[0]=out[0]=0;
    return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);
}

typedef void(*PFN_ResultExperience)(void*,i32,i32,u8);
typedef void(*PFN_ResultBool)(void*,u8);
typedef void(*PFN_ResultTwoInt)(void*,i32,i32);
typedef void(*PFN_ResultTimeLeft)(void*,i32,const FStringRaw*,i32);
static PFN_ResultExperience g_resultExpOrig=0;
static PFN_ResultBool g_resultRankChangedOrig=0,g_resultShowOrig=0,g_resultShowRematchOrig=0;
static PFN_ResultTwoInt g_resultBpLvOrig=0;
static PFN_ResultTimeLeft g_resultTimeOrig=0;

static void resultExperienceTap(void*self,i32 from,i32 to,u8 flag){
    resultEnsureRank(self);if(g_resultExpOrig)g_resultExpOrig(self,from,to,flag);
    if(g_resultHaveExp&&from==g_resultLastExpFrom&&to==g_resultLastExpTo)return;
    g_resultLastExpFrom=from;g_resultLastExpTo=to;g_resultHaveExp=TRUE;resultSpeakExperience(from,to);
}
static void resultRankChangedTap(void*self,u8 changed){
    resultEnsureRank(self);if(g_resultRankChangedOrig)g_resultRankChangedOrig(self,changed);
    if(changed){static const WCHAR t[]={'R','a','n','k',' ','c','h','a','n','g','e','d',0};queueSpeech(t);}
}
static void resultShowTap(void*self,u8 show){
    resultEnsureRank(self);if(g_resultShowOrig)g_resultShowOrig(self,show);
    BOOL now=show?TRUE:FALSE;if(now&&!g_resultVisible){static const WCHAR t[]={'B','a','t','t','l','e',' ','r','e','s','u','l','t',0};queueSpeech(t);}g_resultVisible=now;
    if(!now)g_resultHaveExp=FALSE;
}
static void resultBattlePassTap(void*self,i32 a,i32 b){
    resultEnsureNew(self);if(g_resultBpLvOrig)g_resultBpLvOrig(self,a,b);
    if(g_resultHaveBp&&a==g_resultLastBpA&&b==g_resultLastBpB)return;
    g_resultLastBpA=a;g_resultLastBpB=b;g_resultHaveBp=TRUE;resultSpeakBattlePass(a,b);
}
static void resultTimeTap(void*self,i32 a,const FStringRaw*text,i32 b){
    resultEnsureNew(self);if(g_resultTimeOrig)g_resultTimeOrig(self,a,text,b);
    WCHAR t[512];t[0]=0;if(!resultResolveF(text,t,512)||!t[0]||resultEq(t,g_resultLastTime))return;
    copyW(g_resultLastTime,512,t);queueSpeech(t);
}
static void resultShowRematchTap(void*self,u8 show){
    resultEnsureNew(self);if(g_resultShowRematchOrig)g_resultShowRematchOrig(self,show);
    BOOL now=show?TRUE:FALSE;if(now&&!g_resultRematchVisible)g_resultLastTime[0]=0;g_resultRematchVisible=now;if(!now)g_resultLastTime[0]=0;
}

static BOOL installBattleResultCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kResultSites)/sizeof(kResultSites[0]));if(count!=6)return FALSE;
    for(int i=0;i<count;i++){const BattleResultSite&s=kResultSites[i];if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){logHex("ERROR: Battle Result exact CALL mismatch at RVA ",s.site);return FALSE;}}
    u8*relay=allocRelayPageNear(g_moduleBase+kResultSites[0].site);if(!relay){append("ERROR: Battle Result relay allocation failed.\r\n");return FALSE;}
    const void*taps[6]={(const void*)&resultExperienceTap,(const void*)&resultRankChangedTap,(const void*)&resultShowTap,(const void*)&resultBattlePassTap,(const void*)&resultTimeTap,(const void*)&resultShowRematchTap};
    for(int i=0;i<6;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kResultSites[i].site+5,relay+kResultSites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle Result relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,6*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle Result relay instruction-cache flush failed.\r\n");return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle Result relay protection failed.\r\n");return FALSE;}
    g_resultExpOrig=(PFN_ResultExperience)(g_moduleBase+0x02C5B1D0ULL);g_resultRankChangedOrig=(PFN_ResultBool)(g_moduleBase+0x02C5B330ULL);g_resultShowOrig=(PFN_ResultBool)(g_moduleBase+0x02C5B4C0ULL);g_resultBpLvOrig=(PFN_ResultTwoInt)(g_moduleBase+0x02CB4140ULL);g_resultTimeOrig=(PFN_ResultTimeLeft)(g_moduleBase+0x02CB42A0ULL);g_resultShowRematchOrig=(PFN_ResultBool)(g_moduleBase+0x02CB4360ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kResultSites[i].site,relay+kResultSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kResultSites[j].site,g_moduleBase+kResultSites[j].target))restored=FALSE;
        append(restored?"ERROR: Battle Result completion install rolled back.\r\n":"ERROR: Battle Result completion rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Battle Result / Post-Fight completion installed: 6 exact direct CALL sites.\r\n");
    append("Battle Result: exact EXP transition, proven rank-change state, Battle Pass level values and exact time-left FString added.\r\n");
    append("Battle Result: existing fighter-name and Rematch/Return action routes remain owned by ReplayCompletion; visual/opaque reward and rank assets stay silent.\r\n");
    return TRUE;
}
