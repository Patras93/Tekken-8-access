// v1.8.39 STORY MESSAGE / NOTICE WINDOW COMPLETION
// v1.8.45 ownership correction: the former 0x05EB53E7 alternate path is
// Arcade Quest / UPolarisUMGTAMTalk and is now owned by ArcadeQuestCompletion.h.
// Exact fixed-CALL hooks grounded in Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Static class/event grouping proves:
//   UPolarisUMGStoryIWMessageWindow owns
//     IsMessageFinished / OnSetSkitId / OnSetTextId / OnShowAllMessage.
//   UPolarisUMGStoryIWNoticeWindow owns
//     OnClear / OnCompleteIn / OnCompleteOut / OnIn / OnOut /
//     OnSetNumText / OnSetTaskText / OnSetVisibilityIcon / OnVisibility.
//
// The MessageWindow OnSetTextId and NoticeWindow OnSetTaskText generated
// events receive FName values, not FString payloads.  Patching those event
// wrappers would therefore lose the user-facing localization key.  Instead,
// v1.8.39 patches only the exact FName-constructor CALL immediately before
// each proven Story event.  At those CALLs RDX is still the game-provided
// UTF-16 text id and R8D is the native EFindName mode.  The original FName
// constructor is called first and its return value is preserved exactly;
// then the already-embedded localization table resolves the id and queues
// only the resulting game text.  Unresolved ids stay silent.
//
// No Probe, signature discovery or runtime UObject/FName/FProperty/widget
// scan is used.  FNamePool is never inspected.

struct StoryMsgNoticeSite{u64 site;const u8*bytes;i32 hook;};
static const u8 kStoryMN_B00[5]={0xE8,0x57,0x87,0xFE,0xFC}; // Message -> OnSetTextId path A
static const u8 kStoryMN_B01[5]={0xE8,0x20,0x84,0xFE,0xFC}; // Message -> OnSetTextId path B
static const u8 kStoryMN_B02[5]={0xE8,0x46,0x80,0xFE,0xFC}; // Message -> OnSetTextId path C
static const u8 kStoryMN_B04[5]={0xE8,0x13,0x8E,0xFE,0xFC}; // Notice -> OnSetTaskText path A
static const u8 kStoryMN_B05[5]={0xE8,0x1B,0x8B,0xFE,0xFC}; // Notice -> OnSetTaskText path B
static const StoryMsgNoticeSite kStoryMNSites[]={
    {0x06030A04ULL,kStoryMN_B00,0},
    {0x06030D3BULL,kStoryMN_B01,0},
    {0x06031115ULL,kStoryMN_B02,0},
    {0x06030348ULL,kStoryMN_B04,1},
    {0x06030640ULL,kStoryMN_B05,1}
};
static const u64 kStoryFNameCtorRva=0x03019160ULL;

typedef void*(*PFN_StoryFNameCtor)(void*,const WCHAR*,i32);
static PFN_StoryFNameCtor g_storyFNameCtorOrig=0;
static BOOL g_storyMessageNoticeInstalled=FALSE;

struct StoryMNState{WCHAR last[2048];u64 at;};
static StoryMNState g_storyMessageState={{0},0};
static StoryMNState g_storyNoticeState={{0},0};

static BOOL storyMNEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static void storyMNResolvedSpeech(const WCHAR*key,StoryMNState*state){
    if(!key||!*key||!state||!startsWAscii(key,"TEXT_"))return;
    WCHAR text[2048];text[0]=0;
    // Exact game localization only.  Do not speak raw ids when the embedded
    // table does not contain the exact TEXT_* key.
    if(!resolveTextId(key,text,2048)||!text[0])return;
    u64 now=GetTickCount64();
    if(storyMNEq(text,state->last)&&now-state->at<750)return;
    copyW(state->last,2048,text);state->at=now;queueSpeech(text);
}
static void* storyMessageFNameTap(void*outName,const WCHAR*key,i32 findMode){
    WCHAR savedKey[512];savedKey[0]=0;if(key)copyW(savedKey,512,key);
    PFN_StoryFNameCtor f=g_storyFNameCtorOrig;
    void*r=f?f(outName,key,findMode):outName;
    storyMNResolvedSpeech(savedKey,&g_storyMessageState);
    return r;
}
static void* storyNoticeFNameTap(void*outName,const WCHAR*key,i32 findMode){
    WCHAR savedKey[512];savedKey[0]=0;if(key)copyW(savedKey,512,key);
    PFN_StoryFNameCtor f=g_storyFNameCtorOrig;
    void*r=f?f(outName,key,findMode):outName;
    taskNoticeRemember(r,savedKey);
    storyMNResolvedSpeech(savedKey,&g_storyNoticeState);
    return r;
}

static BOOL installStoryMessageNoticeCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kStoryMNSites)/sizeof(kStoryMNSites[0]));if(count!=5)return FALSE;
    for(int i=0;i<count;i++){
        const StoryMsgNoticeSite&s=kStoryMNSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+kStoryFNameCtorRva)){
            logHex("ERROR: Story Message/Notice exact FName CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStoryMNSites[0].site);
    if(!relay){append("ERROR: Story Message/Notice relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&storyMessageFNameTap);
    emitAbsJump(relay+0x20,(const void*)&storyNoticeFNameTap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kStoryMNSites[i].site+5,relay+kStoryMNSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Message/Notice relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x40)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Message/Notice relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Message/Notice relay protection failed.\r\n");return FALSE;
    }
    g_storyFNameCtorOrig=(PFN_StoryFNameCtor)(g_moduleBase+kStoryFNameCtorRva);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kStoryMNSites[i].site,relay+kStoryMNSites[i].hook*0x20)){
        BOOL restored=TRUE;
        for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kStoryMNSites[j].site,g_moduleBase+kStoryFNameCtorRva))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Story Message/Notice install rolled back.\r\n":"ERROR: Story Message/Notice rollback incomplete; restart game.\r\n");
        return FALSE;
    }
    g_storyMessageNoticeInstalled=TRUE;
    append("Story Message Window: exact localized OnSetTextId content enabled (Story-only sites).\r\n");
    append("Story Notice Window: exact localized OnSetTaskText content enabled.\r\n");
    append("Story Message/Notice uses fixed pre-event FName CALLs only; no FNamePool scan.\r\n");
    return TRUE;
}
