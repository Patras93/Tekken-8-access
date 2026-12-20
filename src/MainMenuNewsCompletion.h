// v1.8.67-preview MAIN MENU NEWS LAUNCH COMPLETION
//
// Preserved Polaris Steam build 27234463 exact-event inventory proves the generated
// OnLaunchNews(self,FString*) wrapper and one exact direct caller:
//   0x05F19923 -> 0x02C96AE0
//   bytes E8 A8 1C DD FC
//
// Ownership context in the same generated Main Menu event family includes:
//   OnInitMenus              0x05EB5CDA -> 0x02C886B0
//   OnInitPlayerInformation 0x05F1519C -> 0x02C96810
//   OnInitTabButton          0x05EB5E35 -> 0x02C888F0
//   OnInitShortcutButton     0x05EB5E70 -> 0x02C888A0
//   OnInitPlayGoMode         0x05EB68CF -> 0x02C88760
//   OnCreateTabButton        0x05F15363 -> 0x02C964C0
//   OnLaunchNews             0x05F19923 -> 0x02C96AE0  <-- this module
//
// Speech policy:
// - exact game-provided FString only;
// - TEXT_* values are resolved by the existing embedded localization table;
// - no invented "news", "panel", index, state or button prefixes;
// - no runtime UObject/FName/FProperty/widget scanning and no signature scan.

static const u64 kMainMenuNewsCall=0x05F19923ULL;
static const u64 kMainMenuNewsRva =0x02C96AE0ULL;
static const u8 kMainMenuNewsBytes[5]={0xE8,0xB8,0xD1,0xD7,0xFC};

typedef void(*PFN_MainMenuNewsText)(void*,const FStringRaw*);
static PFN_MainMenuNewsText g_mainMenuNewsOrig=0;
static ExtendedLock g_mainMenuNewsLock={0};
static WCHAR g_mainMenuNewsLast[1024]={0};
static u64 g_mainMenuNewsLastAt=0;

static BOOL mainMenuNewsEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;
    while(*a&&*a==*b){++a;++b;}
    return *a==*b;
}

static void mainMenuNewsTap(void*self,const FStringRaw*text){
    WCHAR raw[768];raw[0]=0;
    if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_mainMenuNewsOrig)g_mainMenuNewsOrig(self,text);
    if(!raw[0])return;

    WCHAR speech[1024];speech[0]=0;
    if(!optionsResolve(raw,speech,1024)||!speech[0])return;

    const u64 now=GetTickCount64();
    BOOL duplicate=FALSE;
    AcquireSRWLockExclusive(&g_mainMenuNewsLock);
    duplicate=mainMenuNewsEq(speech,g_mainMenuNewsLast)&&now-g_mainMenuNewsLastAt<600ULL;
    if(!duplicate){copyW(g_mainMenuNewsLast,1024,speech);g_mainMenuNewsLastAt=now;}
    ReleaseSRWLockExclusive(&g_mainMenuNewsLock);
    if(!duplicate){queueSpeech(speech);append("Main Menu OnLaunchNews exact-text speech.\r\n");}
}

static BOOL installMainMenuNewsCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kMainMenuNewsCall,kMainMenuNewsBytes,g_moduleBase+kMainMenuNewsRva)){
        append("ERROR: Main Menu OnLaunchNews exact CALL mismatch.\r\n");return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kMainMenuNewsCall);
    if(!relay){append("ERROR: Main Menu News relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&mainMenuNewsTap);
    if(!rel32Fits(g_moduleBase+kMainMenuNewsCall+5,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Main Menu News relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Main Menu News relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Main Menu News relay protection failed.\r\n");return FALSE;
    }
    g_mainMenuNewsOrig=(PFN_MainMenuNewsText)(g_moduleBase+kMainMenuNewsRva);
    if(!patchCall(g_moduleBase+kMainMenuNewsCall,relay)){
        append("ERROR: Main Menu OnLaunchNews patch failed.\r\n");return FALSE;
    }
    append("Main Menu News completion installed: exact OnLaunchNews FString.\r\n");
    return TRUE;
}
