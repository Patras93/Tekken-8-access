// BATTLE ROUND EVENT COMPLETION
// Exact fixed-CALL hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Semantically certain native events added here:
// - PlayRound(self, int32): round announcement. The integer is deliberately
//   not spoken because static analysis does not prove that it is a round number.
// - PlayKO(self, bool): knockout. The bool is deliberately not assigned a side.
// - PlayDoubleKO(self): double knockout.
// - PlayTimeUp(self): time up.
// - OnAnimInHeat(self, int32, int32): Heat HUD enters.
// - OnAnimInRage(self, int32, int32): Rage HUD enters.
//
// PlayWin/PlayLose/PlayDraw/PlayGameOver at the adjacent sites are already
// owned by GhostBattleCompletion.h and must not be patched twice.
// Health, timer, Heat and Rage scalar routes remain untouched here: their
// payload meaning or high-frequency speech policy needs live validation.

struct BattleRoundEventSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kBattleRoundB00[5]={0xE8,0x29,0xA2,0xDB,0xFC};
static const u8 kBattleRoundB01[5]={0xE8,0x3A,0x9F,0xDB,0xFC};
static const u8 kBattleRoundB02[5]={0xE8,0x17,0x9D,0xDB,0xFC};
static const u8 kBattleRoundB03[5]={0xE8,0xF1,0xA0,0xDB,0xFC};
static const u8 kBattleRoundB04[5]={0xE8,0x09,0x85,0xE8,0xFC};
static const u8 kBattleRoundB05[5]={0xE8,0xAA,0x84,0xE8,0xFC};
static const BattleRoundEventSite kBattleRoundSites[]={
    {0x05EB6EC2ULL,0x02C710F0ULL,kBattleRoundB00,0}, // PlayRound(int32)
    {0x05EB6FB1ULL,0x02C70EF0ULL,kBattleRoundB01,1}, // PlayKO(bool)
    {0x05EB7014ULL,0x02C70D30ULL,kBattleRoundB02,2}, // PlayDoubleKO()
    {0x05EB703AULL,0x02C71130ULL,kBattleRoundB03,3}, // PlayTimeUp()
    {0x05DE0192ULL,0x02C686A0ULL,kBattleRoundB04,4}, // OnAnimInHeat(int32,int32)
    {0x05DE0241ULL,0x02C686F0ULL,kBattleRoundB05,5}, // OnAnimInRage(int32,int32)
};

typedef void(*PFN_BattleRoundInt)(void*,i32);
typedef void(*PFN_BattleRoundBool)(void*,u8);
typedef void(*PFN_BattleRoundVoid)(void*);
typedef void(*PFN_BattleRoundTwoInt)(void*,i32,i32);
static PFN_BattleRoundInt g_battleRoundOrig=0;
static PFN_BattleRoundBool g_battleKoOrig=0;
static PFN_BattleRoundVoid g_battleDoubleKoOrig=0,g_battleTimeUpOrig=0;
static PFN_BattleRoundTwoInt g_battleHeatOrig=0,g_battleRageOrig=0;

struct BattleRoundDedupe{void*owner;i32 eventId;u64 at;};
static BattleRoundDedupe g_battleRoundDedupe={0,0,0};
static BOOL battleRoundFresh(void*owner,i32 eventId,u64 window){
    const u64 now=GetTickCount64();
    if(g_battleRoundDedupe.owner==owner&&g_battleRoundDedupe.eventId==eventId&&
       now-g_battleRoundDedupe.at<window)return FALSE;
    g_battleRoundDedupe.owner=owner;g_battleRoundDedupe.eventId=eventId;g_battleRoundDedupe.at=now;
    return TRUE;
}
static void battleRoundSpeak(void*self,i32 eventId){
    if(!battleRoundFresh(self,eventId,350ULL))return;
    static const WCHAR roundText[]={'R','o','u','n','d',0};
    static const WCHAR koText[]={'K','n','o','c','k','o','u','t',0};
    static const WCHAR doubleKoText[]={'D','o','u','b','l','e',' ','k','n','o','c','k','o','u','t',0};
    static const WCHAR timeUpText[]={'T','i','m','e',' ','u','p',0};
    static const WCHAR heatText[]={'H','e','a','t',0};
    static const WCHAR rageText[]={'R','a','g','e',0};
    queueSpeech(eventId==1?roundText:eventId==2?koText:eventId==3?doubleKoText:
        eventId==4?timeUpText:eventId==5?heatText:rageText);
}
static void battleRoundTap(void*self,i32 value){
    PFN_BattleRoundInt f=g_battleRoundOrig;if(f)f(self,value);battleRoundSpeak(self,1);
}
static void battleKoTap(void*self,u8 value){
    PFN_BattleRoundBool f=g_battleKoOrig;if(f)f(self,value);battleRoundSpeak(self,2);
}
static void battleDoubleKoTap(void*self){
    PFN_BattleRoundVoid f=g_battleDoubleKoOrig;if(f)f(self);battleRoundSpeak(self,3);
}
static void battleTimeUpTap(void*self){
    PFN_BattleRoundVoid f=g_battleTimeUpOrig;if(f)f(self);battleRoundSpeak(self,4);
}
static void battleHeatTap(void*self,i32 side,i32 state){
    PFN_BattleRoundTwoInt f=g_battleHeatOrig;if(f)f(self,side,state);battleRoundSpeak(self,5);
}
static void battleRageTap(void*self,i32 side,i32 state){
    PFN_BattleRoundTwoInt f=g_battleRageOrig;if(f)f(self,side,state);battleRoundSpeak(self,6);
}

static BOOL installBattleRoundEventCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kBattleRoundSites)/sizeof(kBattleRoundSites[0]));if(count!=6)return FALSE;
    for(int i=0;i<count;i++){
        const BattleRoundEventSite&s=kBattleRoundSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Battle round event exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kBattleRoundSites[0].site);
    if(!relay){append("ERROR: Battle round event relay allocation failed.\r\n");return FALSE;}
    const void*taps[6]={(const void*)&battleRoundTap,(const void*)&battleKoTap,
        (const void*)&battleDoubleKoTap,(const void*)&battleTimeUpTap,
        (const void*)&battleHeatTap,(const void*)&battleRageTap};
    for(int i=0;i<6;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kBattleRoundSites[i].site+5,relay+kBattleRoundSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle round event relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,6*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle round event relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle round event relay protection failed.\r\n");return FALSE;
    }
    g_battleRoundOrig=(PFN_BattleRoundInt)(g_moduleBase+0x02C710F0ULL);
    g_battleKoOrig=(PFN_BattleRoundBool)(g_moduleBase+0x02C70EF0ULL);
    g_battleDoubleKoOrig=(PFN_BattleRoundVoid)(g_moduleBase+0x02C70D30ULL);
    g_battleTimeUpOrig=(PFN_BattleRoundVoid)(g_moduleBase+0x02C71130ULL);
    g_battleHeatOrig=(PFN_BattleRoundTwoInt)(g_moduleBase+0x02C686A0ULL);
    g_battleRageOrig=(PFN_BattleRoundTwoInt)(g_moduleBase+0x02C686F0ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kBattleRoundSites[i].site,relay+kBattleRoundSites[i].hook*0x20)){
        BOOL restored=TRUE;
        for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kBattleRoundSites[j].site,g_moduleBase+kBattleRoundSites[j].target))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Battle round event install rolled back.\r\n":"ERROR: Battle round event rollback incomplete; restart game.\r\n");
        return FALSE;
    }
    append("Battle round events installed: Round, KO, Double KO, Time Up, Heat and Rage.\r\n");
    append("Battle round events: unknown scalar side/round payloads remain deliberately unlabeled.\r\n");
    return TRUE;
}
