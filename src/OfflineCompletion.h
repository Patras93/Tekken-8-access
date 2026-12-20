// v1.8.28 OFFLINE / SINGLE PLAYER COMPLETION
// Static-only exact-event hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// New safe coverage in this layer:
// - Story Character Episode list: CreateEpisodeList(TArray<FString>) + SelectEpisode.
// - DifficultySelect: exact one-based SelectMenu position plus native SetMaxOfDifficultyLevel.
// - v1.8.37: the shared Story/Character Episode selector now resolves the game's own MAINSTORY localization keys for Easy/Medium/Hard and the one-time screen intro.
// - Ghost / Super Ghost selected-player info: exact FString from SetPlayerInfo, coalesced/deduped.
//
// Already covered and deliberately NOT patched again:
// - Offline mode rows: generic Main Menu OnCreateMenus/OnSelectMenus.
// - Story chapter title strings, FighterName, ChoosePlayerText: ExtendedText.
// - Character Select / Stage Select and generic dialogs/errors/information bar.
//
// Intentionally silent:
// - Story/TAM FText or text-id reference fields without a direct proven FString ABI.
// - Ghost list pointer records, rank/character/platform textures, side/index-only signals.
// - Arcade GameOver ID/scalar-only events where no direct display FString is exposed.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct OfflineSite{u64 site,target;const u8*bytes;i32 hook;};

static const u8 kOfflineB00[5]={0xE8,0xB1,0xD5,0xE6,0xFC};
static const u8 kOfflineB01[5]={0xE8,0xA3,0x88,0xE6,0xFC};
static const u8 kOfflineB02[5]={0xE8,0xA1,0xDF,0xDD,0xFC};
static const u8 kOfflineB03[5]={0xE8,0x3E,0x67,0xDE,0xFC};
static const u8 kOfflineB04[5]={0xE8,0x38,0xDB,0xDD,0xFC};
static const u8 kOfflineB05[5]={0xE8,0xDB,0xFC,0xE3,0xFC};
static const u8 kOfflineB06[5]={0xE8,0x8E,0x70,0xE2,0xFC};

static const OfflineSite kOfflineSites[]={
    {0x05E5898AULL,0x02CC5F40ULL,kOfflineB00,0}, // StoryCharaEpisode CreateEpisodeList(TArray<FString>)
    {0x05E5E1F8ULL,0x02CC6AA0ULL,kOfflineB01,1}, // StoryCharaEpisode SelectEpisode(index, selected)
    {0x05E903EAULL,0x02C6E390ULL,kOfflineB02,2}, // DifficultySelect SetMaxOfDifficultyLevel(one-based count)
    {0x05E877FDULL,0x02C6DF40ULL,kOfflineB03,3}, // DifficultySelect SelectMenu(one-based) - navigation
    {0x05E90403ULL,0x02C6DF40ULL,kOfflineB04,5}, // DifficultySelect SelectMenu(one-based) - initial setup / v1.8.37 exact Story text
    {0x05E9F930ULL,0x02CDF610ULL,kOfflineB05,4}, // Ghost SetPlayerInfo(index,FString,value)
    {0x05EB857DULL,0x02CDF610ULL,kOfflineB06,4}  // Ghost-vs-Ghost SetPlayerInfo(index,FString,value)
};

static WCHAR g_offlineEpisodes[128][512];
static i32 g_offlineEpisodeCount=0;
static i32 g_offlineLastEpisode=-1;
struct OfflineDiffCtx{void*self;i32 maxValue;i32 lastValue;u32 stamp;};
static OfflineDiffCtx g_offlineDiff[4];static u32 g_offlineDiffStamp=0;

static BOOL offlineEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static BOOL offlineResolveF(const FStringRaw*f,WCHAR*out,int cap){WCHAR raw[512];raw[0]=out[0]=0;return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);}
static OfflineDiffCtx* offlineDiffCtx(void*self,BOOL create){
    if(!self)return 0;for(int i=0;i<4;i++)if(g_offlineDiff[i].self==self){g_offlineDiff[i].stamp=++g_offlineDiffStamp;return &g_offlineDiff[i];}
    if(!create)return 0;int pick=0;for(int i=0;i<4;i++)if(!g_offlineDiff[i].self){pick=i;break;}else if(g_offlineDiff[i].stamp<g_offlineDiff[pick].stamp)pick=i;
    g_offlineDiff[pick].self=self;g_offlineDiff[pick].maxValue=0;g_offlineDiff[pick].lastValue=-1;g_offlineDiff[pick].stamp=++g_offlineDiffStamp;return &g_offlineDiff[pick];
}
static BOOL offlineResolveLocalizationKey(const char*key,WCHAR*out,int cap){
    if(!key||!*key||!out||cap<2)return FALSE;out[0]=0;
    const char*v=lookupTextPl(key);return v&&*v&&utf8ToW(v,out,cap)>0;
}
static BOOL offlineStoryDifficultyText(i32 value,i32 maxValue,WCHAR*label,int labelCap,WCHAR*desc,int descCap){
    if(label&&labelCap>0)label[0]=0;if(desc&&descCap>0)desc[0]=0;
    // Polaris proves this selector is one-based and exposes the native maximum.
    // The shipped localization table proves Story difficulty has exactly three
    // visible entries at MAINSTORY_002..004 and matching descriptions _005..007.
    // Only use the semantic labels when the live selector confirms max == 3.
    if(maxValue!=3||value<1||value>3)return FALSE;
    static const char*const labels[3]={
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_002",
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_003",
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_004"
    };
    static const char*const descs[3]={
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_005",
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_006",
        "TEXT_000_UI_DIFFICULTY_MAINSTORY_007"
    };
    BOOL ok=label&&offlineResolveLocalizationKey(labels[value-1],label,labelCap)&&label[0];
    if(desc&&descCap>1)offlineResolveLocalizationKey(descs[value-1],desc,descCap);
    return ok;
}
static void offlineSpeakDifficulty(i32 value,i32 maxValue){
    if(value<=0)return;WCHAR label[256],desc[768];label[0]=desc[0]=0;
    if(offlineStoryDifficultyText(value,maxValue,label,256,desc,768)){queueSpeech(label);return;}
    // Safe fallback retained for any future/non-Story layout whose native count
    // is not the verified three-entry Story selector.
    WCHAR out[96];unsigned int p=0;out[0]=0;
    static const WCHAR d[]={'D','i','f','f','i','c','u','l','t','y',' ',0};
    static const WCHAR of[]={' ','o','f',' ',0};
    p=optionsAppendW(out,96,p,d);p=optionsAppendUInt(out,96,p,(unsigned int)value);
    if(maxValue>0){p=optionsAppendW(out,96,p,of);p=optionsAppendUInt(out,96,p,(unsigned int)maxValue);}queueSpeech(out);
}
static void offlineSpeakDifficultyInitial(i32 value,i32 maxValue){
    WCHAR label[256],desc[768],title[256],out[1400];label[0]=desc[0]=title[0]=out[0]=0;
    if(!offlineStoryDifficultyText(value,maxValue,label,256,desc,768)){offlineSpeakDifficulty(value,maxValue);return;}
    offlineResolveLocalizationKey("TEXT_000_UI_DIFFICULTY_MAINSTORY_000",title,256);
    unsigned int p=0;
    if(title[0])p=optionsAppendW(out,1400,p,title);
    if(label[0]){if(p){static const WCHAR dot[]={'.',' ',0};p=optionsAppendW(out,1400,p,dot);}p=optionsAppendW(out,1400,p,label);}
    if(desc[0]){if(p){static const WCHAR dot[]={'.',' ',0};p=optionsAppendW(out,1400,p,dot);}p=optionsAppendW(out,1400,p,desc);}
    if(out[0])queueSpeech(out);
}

typedef void(*PFN_OfflineEpisodeList)(void*,const TArrayRaw*);
typedef void(*PFN_OfflineSelectEpisode)(void*,i32,u8);
typedef void(*PFN_OfflineInt)(void*,i32);
typedef void(*PFN_OfflineGhostPlayerInfo)(void*,i32,const FStringRaw*,i32);
static PFN_OfflineEpisodeList g_offlineEpisodeListOrig=0;
static PFN_OfflineSelectEpisode g_offlineSelectEpisodeOrig=0;
static PFN_OfflineInt g_offlineDiffMaxOrig=0,g_offlineDiffSelectOrig=0;
static PFN_OfflineGhostPlayerInfo g_offlineGhostInfoOrig=0;
static ExtendedLock g_offlineGhostSpeechLock={0};
static WCHAR g_offlineGhostPending[1024]={0};
static WCHAR g_offlineGhostLast[1024]={0};
static u64 g_offlineGhostDue=0;
static u64 g_offlineGhostLastAt=0;

static void offlineEpisodeListTap(void*self,const TArrayRaw*items){
    g_offlineEpisodeCount=0;g_offlineLastEpisode=-1;for(int i=0;i<128;i++)g_offlineEpisodes[i][0]=0;
    TArrayRaw a;if(items&&rd(items,&a)&&a.num>=0&&a.num<=128&&a.max>=a.num&&(!a.num||a.data)){
        g_offlineEpisodeCount=a.num;
        for(int i=0;i<a.num;i++){WCHAR raw[512],text[512];raw[0]=text[0]=0;if(copyFStringAt((const u8*)a.data,(u64)i*0x10ULL,raw,512)&&optionsResolve(raw,text,512))copyW(g_offlineEpisodes[i],512,text);}
    }
    if(g_offlineEpisodeListOrig)g_offlineEpisodeListOrig(self,items);
}
static void offlineSelectEpisodeTap(void*self,i32 index,u8 selected){
    if(g_offlineSelectEpisodeOrig)g_offlineSelectEpisodeOrig(self,index,selected);
    // Polaris native caller forwards its active-selection flag in R8 and stores index as current immediately after this CALL.
    if(!selected||index<0||index>=g_offlineEpisodeCount||index>=128||!g_offlineEpisodes[index][0])return;
    if(g_offlineLastEpisode==index)return;g_offlineLastEpisode=index;queueSpeech(g_offlineEpisodes[index]);
}
static void offlineDiffMaxTap(void*self,i32 maxValue){
    if(g_offlineDiffMaxOrig)g_offlineDiffMaxOrig(self,maxValue);OfflineDiffCtx*c=offlineDiffCtx(self,TRUE);if(c)c->maxValue=maxValue;
}
static void offlineDiffSelectTap(void*self,i32 value){
    if(g_offlineDiffSelectOrig)g_offlineDiffSelectOrig(self,value);OfflineDiffCtx*c=offlineDiffCtx(self,TRUE);if(!c)return;if(c->lastValue==value)return;c->lastValue=value;offlineSpeakDifficulty(value,c->maxValue);
}
static void offlineDiffInitialTap(void*self,i32 value){
    if(g_offlineDiffSelectOrig)g_offlineDiffSelectOrig(self,value);OfflineDiffCtx*c=offlineDiffCtx(self,TRUE);if(!c)return;
    // This is the distinct native initial-setup site, so re-entry should re-arm
    // the screen context even if the selected value is unchanged.
    c->lastValue=value;offlineSpeakDifficultyInitial(value,c->maxValue);
}
static void offlineGhostInfoTap(void*self,i32 index,const FStringRaw*text,i32 value){
    append("DIAG Ghost/GhostVsGhost.SetPlayerInfo fired.\r\n");
    logSigned("DIAG Ghost SetPlayerInfo index=",index);
    logSigned("DIAG Ghost SetPlayerInfo value=",value);
    if(g_offlineGhostInfoOrig)g_offlineGhostInfoOrig(self,index,text,value);
    // Exact game FString only. Channels are per visible player slot so a two-player redraw is coalesced instead of losing one name.
    int ch=320+((index>=0&&index<16)?index:16);extendedCapture(ch,self,text,0);
    // The Downloaded Ghost screen issues StopSpeaking while it enters. Keep a
    // settled copy of the selected exact FString for emission after that fence.
    WCHAR resolved[1024];resolved[0]=0;
    if(offlineResolveF(text,resolved,1024)&&resolved[0]){
        AcquireSRWLockExclusive(&g_offlineGhostSpeechLock);
        copyW(g_offlineGhostPending,1024,resolved);g_offlineGhostDue=GetTickCount64()+140ULL;
        ReleaseSRWLockExclusive(&g_offlineGhostSpeechLock);
    }
}
static void offlineGhostInfoDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    WCHAR ready[1024];ready[0]=0;const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_offlineGhostSpeechLock);
    if(g_offlineGhostDue&&now>=g_offlineGhostDue){
        g_offlineGhostDue=0;
        if(!offlineEq(g_offlineGhostPending,g_offlineGhostLast)||now-g_offlineGhostLastAt>=750ULL){
            copyW(ready,1024,g_offlineGhostPending);copyW(g_offlineGhostLast,1024,g_offlineGhostPending);g_offlineGhostLastAt=now;
        }
        g_offlineGhostPending[0]=0;
    }
    ReleaseSRWLockExclusive(&g_offlineGhostSpeechLock);
    if(ready[0])copyW(out,(unsigned int)cap,ready);
}

static BOOL installOfflineCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kOfflineSites)/sizeof(kOfflineSites[0]));if(count!=7)return FALSE;
    for(int i=0;i<count;i++){const OfflineSite&s=kOfflineSites[i];if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){logHex("ERROR: Offline exact CALL mismatch at RVA ",s.site);return FALSE;}}
    u8*relay=allocRelayPageNear(g_moduleBase+kOfflineSites[0].site);if(!relay){append("ERROR: Offline relay allocation failed.\r\n");return FALSE;}
    const void*taps[6]={(const void*)&offlineEpisodeListTap,(const void*)&offlineSelectEpisodeTap,(const void*)&offlineDiffMaxTap,(const void*)&offlineDiffSelectTap,(const void*)&offlineGhostInfoTap,(const void*)&offlineDiffInitialTap};
    for(int i=0;i<6;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kOfflineSites[i].site+5,relay+kOfflineSites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Offline relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,6*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Offline relay instruction-cache flush failed.\r\n");return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Offline relay protection failed.\r\n");return FALSE;}
    g_offlineEpisodeListOrig=(PFN_OfflineEpisodeList)(g_moduleBase+0x02CC5F40ULL);g_offlineSelectEpisodeOrig=(PFN_OfflineSelectEpisode)(g_moduleBase+0x02CC6AA0ULL);g_offlineDiffMaxOrig=(PFN_OfflineInt)(g_moduleBase+0x02C6E390ULL);g_offlineDiffSelectOrig=(PFN_OfflineInt)(g_moduleBase+0x02C6DF40ULL);g_offlineGhostInfoOrig=(PFN_OfflineGhostPlayerInfo)(g_moduleBase+0x02CDF610ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kOfflineSites[i].site,relay+kOfflineSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kOfflineSites[j].site,g_moduleBase+kOfflineSites[j].target))restored=FALSE;
        append(restored?"ERROR: Offline completion install rolled back.\r\n":"ERROR: Offline completion rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Offline / Single Player completion installed: 7 exact direct CALL sites.\r\n");
    append("Offline: Character Episodes, DifficultySelect and Ghost player-info text added; generic Offline rows and existing Story text preserved.\r\n");
    append("v1.8.37: verified three-entry Story Difficulty now uses exact localized game labels; initial setup also announces the exact Story difficulty title/description.\r\n");
    append("Offline FText/text-id-reference, pointer-record and visual-only fields remain intentionally silent where direct semantics are not proven.\r\n");
    return TRUE;
}
