// v1.8.65 BATTLE HUD VERSION INFO COMPLETION
// Static exact-event hook from the preserved Polaris Steam build 27234463 inventory.
//
// Proven native context:
//   ShowRTT / ShowCommunicationStatus / SetVersionVisibility /
//   SetVersionInfo / SetOnlineId in the same battle HUD caller cluster.
//
// New safe coverage:
// - SetVersionInfo(self,FString*) at direct CALL 0x05ECB289 -> 0x02C77420.
// - Exact game-provided text only; no invented "version" prefix or field semantics.
// - Redraw duplicates for the same widget/text are suppressed.
//
// Existing Options::SetVersionInfo at 0x05F251F2 -> 0x02C9C8E0 remains owned by
// the earlier Options channel and is deliberately not patched here.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct BattleHudSite{u64 site,target;const u8*bytes;};
static const u8 kBattleHudVersionB00[5]={0xE8,0x92,0xC1,0xDA,0xFC};
static const BattleHudSite kBattleHudVersionSite={0x05ECB289ULL,0x02C77420ULL,kBattleHudVersionB00};

static void* g_battleHudVersionOwner=0;
static WCHAR g_battleHudLastVersion[512];

typedef void(*PFN_BattleHudText)(void*,const FStringRaw*);
static PFN_BattleHudText g_battleHudVersionOrig=0;

static BOOL battleHudResolveText(const FStringRaw*text,WCHAR*out,int cap){
    WCHAR raw[512];if(!out||cap<2)return FALSE;raw[0]=out[0]=0;
    return text&&copyFStringAt((const u8*)text,0,raw,512)&&optionsResolve(raw,out,cap);
}
static BOOL battleHudTextEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static void battleHudVersionTap(void*self,const FStringRaw*text){
    if(g_battleHudVersionOrig)g_battleHudVersionOrig(self,text);
    if(g_battleHudVersionOwner!=self){g_battleHudVersionOwner=self;g_battleHudLastVersion[0]=0;}
    WCHAR t[512];t[0]=0;
    if(!battleHudResolveText(text,t,512)||!t[0]||battleHudTextEq(t,g_battleHudLastVersion))return;
    copyW(g_battleHudLastVersion,512,t);queueSpeech(t);
}

static BOOL installBattleHudCompletion(){
    if(!g_moduleBase)return FALSE;
    const BattleHudSite&s=kBattleHudVersionSite;
    if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
        logHex("ERROR: Battle HUD SetVersionInfo exact CALL mismatch at RVA ",s.site);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+s.site);
    if(!relay){append("ERROR: Battle HUD relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&battleHudVersionTap);
    if(!rel32Fits(g_moduleBase+s.site+5,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle HUD relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle HUD relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Battle HUD relay protection failed.\r\n");return FALSE;
    }
    g_battleHudVersionOrig=(PFN_BattleHudText)(g_moduleBase+s.target);
    if(!patchCall(g_moduleBase+s.site,relay)){
        append("ERROR: Battle HUD SetVersionInfo patch failed.\r\n");return FALSE;
    }
    append("Battle HUD version-info completion installed: 1 exact direct CALL site.\r\n");
    append("Battle HUD: exact SetVersionInfo FString is spoken content-only; redraw duplicates are suppressed.\r\n");
    return TRUE;
}
