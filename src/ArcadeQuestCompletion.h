// v1.8.45 ARCADE QUEST / TAM TALK COMPLETION
//
// Exact fixed-CALL ownership split grounded in the preserved Polaris Steam build 27234463
// static proof from v1.8.39.  UPolarisUMGTAMTalk uses the same generated
// OnSetTextId wrapper as StoryIWMessageWindow, but its native caller lives in
// the TAM / Arcade Quest flow:
//
//   0x05EB53E7 -> FName constructor 0x03019160
//   0x05EB53F2 -> OnSetTextId wrapper 0x02CCB9E0
//
// v1.8.39 already patched 0x05EB53E7, but grouped it with Story Message.
// v1.8.45 moves physical ownership of that already-verified site into this
// dedicated Arcade Quest module.  This is therefore 0 net-new patch-site RVAs.
//
// At the constructor CALL, RDX still points to the UTF-16 localization id.
// The original constructor is always called first.  Only a real TEXT_* id
// successfully resolved through the embedded game localization table is
// spoken.  Raw ids remain silent.  No FNamePool/UObject/FProperty scan is used.

static const u64 kArcadeQuestTalkCtorCallRva=0x05EB53E7ULL;
static const u64 kArcadeQuestTalkCtorRva=0x03019160ULL;
static const u64 kArcadeQuestTalkEventCallRva=0x05EB53F2ULL;
static const u64 kArcadeQuestTalkEventRva=0x02CCB9E0ULL;
static const u8 kArcadeQuestTalkCtorBytes[5]={0xE8,0x74,0x3D,0x16,0xFD};

typedef void*(*PFN_ArcadeQuestFNameCtor)(void*,const WCHAR*,i32);
static PFN_ArcadeQuestFNameCtor g_arcadeQuestFNameCtorOrig=0;
static BOOL g_arcadeQuestInstalled=FALSE;
static ExtendedLock g_arcadeQuestTalkLock={0};
static WCHAR g_arcadeQuestTalkLast[2048]={0};
static u64 g_arcadeQuestTalkLastAt=0;

static BOOL arcadeQuestEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;
    while(*a&&*b&&*a==*b){++a;++b;}
    return *a==*b;
}
static void arcadeQuestSpeakTalkKey(const WCHAR*key){
    if(!key||!*key||!startsWAscii(key,"TEXT_"))return;
    WCHAR text[2048];text[0]=0;
    if(!resolveTextId(key,text,2048)||!text[0])return;
    const u64 now=GetTickCount64();
    BOOL duplicate=FALSE;
    AcquireSRWLockExclusive(&g_arcadeQuestTalkLock);
    duplicate=arcadeQuestEq(text,g_arcadeQuestTalkLast)&&now-g_arcadeQuestTalkLastAt<500ULL;
    if(!duplicate){copyW(g_arcadeQuestTalkLast,2048,text);g_arcadeQuestTalkLastAt=now;}
    ReleaseSRWLockExclusive(&g_arcadeQuestTalkLock);
    if(!duplicate)queueSpeech(text);
}
static void* arcadeQuestTalkFNameTap(void*outName,const WCHAR*key,i32 findMode){
    WCHAR savedKey[512];savedKey[0]=0;if(key)copyW(savedKey,512,key);
    PFN_ArcadeQuestFNameCtor f=g_arcadeQuestFNameCtorOrig;
    void*r=f?f(outName,key,findMode):outName;
    arcadeQuestSpeakTalkKey(savedKey);
    return r;
}

static BOOL installArcadeQuestCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kArcadeQuestTalkCtorCallRva,kArcadeQuestTalkCtorBytes,g_moduleBase+kArcadeQuestTalkCtorRva)){
        logHex("ERROR: Arcade Quest TAMTalk exact FName CALL mismatch at RVA ",kArcadeQuestTalkCtorCallRva);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kArcadeQuestTalkCtorCallRva);
    if(!relay){append("ERROR: Arcade Quest TAMTalk relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&arcadeQuestTalkFNameTap);
    if(!rel32Fits(g_moduleBase+kArcadeQuestTalkCtorCallRva+5,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTalk relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTalk relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTalk relay protection failed.\r\n");return FALSE;
    }
    g_arcadeQuestFNameCtorOrig=(PFN_ArcadeQuestFNameCtor)(g_moduleBase+kArcadeQuestTalkCtorRva);
    if(!patchCall(g_moduleBase+kArcadeQuestTalkCtorCallRva,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTalk patch failed.\r\n");return FALSE;
    }
    g_arcadeQuestInstalled=TRUE;
    append("Arcade Quest / TAMTalk: exact localized dialogue text enabled.\r\n");
    append("Arcade Quest entry still reuses completed Main Menu + Fight Lounge channels; no duplicate Lounge hooks.\r\n");
    return TRUE;
}
