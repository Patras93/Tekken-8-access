// v1.8.25 REPLAY / MY REPLAYS & TIPS COMPLETION
// Static-only hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
// Existing Tips/ReplayInfo text handled by ExtendedText is intentionally not patched here.
// No runtime discovery, no guessed result semantics, no guessed labels.

struct ReplaySite{u64 site,target;const u8*bytes;i32 hook;};

static const u8 kReplayB00[5]={0xE8,0xB5,0xAF,0xCD,0xFC};
static const u8 kReplayB01[5]={0xE8,0xA1,0xA7,0xCD,0xFC};
static const u8 kReplayB02[5]={0xE8,0x6D,0x99,0xCD,0xFC};
static const u8 kReplayB03[5]={0xE8,0xB8,0x37,0xCD,0xFC};
static const u8 kReplayB04[5]={0xE8,0x39,0x2F,0xCD,0xFC};
static const u8 kReplayB05[5]={0xE8,0x4C,0x2A,0xCD,0xFC};
static const u8 kReplayB06[5]={0xE8,0xEB,0xC6,0xCF,0xFC};
static const u8 kReplayB07[5]={0xE8,0xD6,0x2E,0xCD,0xFC};
static const u8 kReplayB08[5]={0xE8,0xBE,0x66,0xCD,0xFC};
static const u8 kReplayB09[5]={0xE8,0x81,0x66,0xCD,0xFC};
static const u8 kReplayB10[5]={0xE8,0x44,0x66,0xCD,0xFC};
static const u8 kReplayB11[5]={0xE8,0x07,0x66,0xCD,0xFC};
static const u8 kReplayB12[5]={0xE8,0xE4,0x0E,0xCD,0xFC};
static const u8 kReplayB13[5]={0xE8,0x29,0xBF,0xCF,0xFC};
static const u8 kReplayB14[5]={0xE8,0xE1,0x5F,0xD0,0xFC};
static const u8 kReplayB15[5]={0xE8,0x09,0x54,0xD0,0xFC};
static const u8 kReplayB16[5]={0xE8,0xF9,0x4F,0xD0,0xFC};
static const u8 kReplayB17[5]={0xE8,0x36,0x13,0xD0,0xFC};
static const u8 kReplayB18[5]={0xE8,0xAA,0x9B,0xCF,0xFC};
static const u8 kReplayB19[5]={0xE8,0x30,0x64,0xCF,0xFC};
static const u8 kReplayB20[5]={0xE8,0xC4,0x08,0xCD,0xFC};
static const u8 kReplayB21[5]={0xE8,0xF5,0x6B,0xCD,0xFC};
static const u8 kReplayB22[5]={0xE8,0x0D,0x71,0xCD,0xFC};
static const u8 kReplayB23[5]={0xE8,0x90,0x97,0xCD,0xFC};
static const u8 kReplayB24[5]={0xE8,0x9C,0x8F,0xCD,0xFC};
static const u8 kReplayB25[5]={0xE8,0xA2,0x28,0xCD,0xFC};
static const u8 kReplayB26[5]={0xE8,0xD2,0xCA,0xCE,0xFC};
static const u8 kReplayB27[5]={0xE8,0xC0,0xCA,0xCE,0xFC};

static const ReplaySite kReplaySites[]={
    {0x05FD48F6ULL,0x02CAF8B0ULL,kReplayB00,0},
    {0x05FD535AULL,0x02CAFB00ULL,kReplayB01,1},
    {0x05FD63EEULL,0x02CAFD60ULL,kReplayB02,2},
    {0x05FE1703ULL,0x02CB4EC0ULL,kReplayB03,3},
    {0x05FE2242ULL,0x02CB5180ULL,kReplayB04,4},
    {0x05FE299FULL,0x02CB53F0ULL,kReplayB05,5},
    {0x05FB7880ULL,0x02CB3F70ULL,kReplayB06,6},
    {0x05FE2D35ULL,0x02CB5C10ULL,kReplayB07,7},
    {0x05FDEF7DULL,0x02CB5640ULL,kReplayB08,8},
    {0x05FDEFBAULL,0x02CB5640ULL,kReplayB09,8},
    {0x05FDEFF7ULL,0x02CB5640ULL,kReplayB10,8},
    {0x05FDF034ULL,0x02CB5640ULL,kReplayB11,8},
    {0x05FE3927ULL,0x02CB4810ULL,kReplayB12,9},
    {0x05FB7DD2ULL,0x02CB3D00ULL,kReplayB13,10},
    {0x05FAE23AULL,0x02CB4220ULL,kReplayB14,11},
    {0x05FAEE12ULL,0x02CB4220ULL,kReplayB15,11},
    {0x05FAF222ULL,0x02CB4220ULL,kReplayB16,11},
    {0x05FB2EE5ULL,0x02CB4220ULL,kReplayB17,11},
    {0x05FBA671ULL,0x02CB4220ULL,kReplayB18,11},
    {0x05FBDDEBULL,0x02CB4220ULL,kReplayB19,11},
    {0x05FE4197ULL,0x02CB4A60ULL,kReplayB20,12},
    {0x05FDC6C6ULL,0x02CB32C0ULL,kReplayB21,13},
    {0x05FDC49EULL,0x02CB35B0ULL,kReplayB22,14},
    {0x05FDB0FBULL,0x02CB4890ULL,kReplayB23,15},
    {0x05FDCAEFULL,0x02CB5A90ULL,kReplayB24,16},
    {0x05FE31E9ULL,0x02CB5A90ULL,kReplayB25,16},
    {0x05FC3F49ULL,0x02CB0A20ULL,kReplayB26,17},
    {0x05FC400BULL,0x02CB0AD0ULL,kReplayB27,18}
};

static BOOL replayEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static BOOL replayResolved(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];raw[0]=out[0]=0;
    return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);
}
static void replayAppendUnique(WCHAR*out,int cap,const WCHAR*text){
    if(!text||!text[0])return;
    // Avoid exact adjacent duplicates without assigning semantics.
    WCHAR scan[512];copyW(scan,512,text);
    if(replayEq(out,scan))return;
    extendedAppend(out,cap,text);
}
static void replayAppendF(WCHAR*out,int cap,const FStringRaw*f){
    WCHAR t[512];t[0]=0;if(replayResolved(f,t,512))replayAppendUnique(out,cap,t);
}

// Replay list rows: game-provided text only.
static WCHAR g_replayRows[128][1024];static i32 g_replayRowCount=0,g_replayRowCursor=-1;
static WCHAR g_replayTabs[16][512];
static WCHAR g_replayActions[32][512];static i32 g_replayActionCount=0;
static WCHAR g_replayDetail[96][512];static i32 g_replayDetailCount=0;static void* g_replayDetailOwner=0;
static WCHAR g_replayLastFilters[4096];

static void replayDetailClear(){g_replayDetailCount=0;for(int i=0;i<96;i++)g_replayDetail[i][0]=0;}
static void replayDetailAddF(const FStringRaw*f){
    WCHAR t[512];t[0]=0;if(!replayResolved(f,t,512))return;
    for(int i=0;i<g_replayDetailCount;i++)if(replayEq(g_replayDetail[i],t))return;
    if(g_replayDetailCount<96)copyW(g_replayDetail[g_replayDetailCount++],512,t);
}
static void replayDetailSpeak(){
    WCHAR out[8192];out[0]=0;
    for(int i=0;i<g_replayDetailCount;i++)if(!extendedAppend(out,8192,g_replayDetail[i]))break;
    if(out[0])queueSpeech(out);
}
static void replayMakeRow(const FStringRaw*a,const FStringRaw*b,WCHAR*out,int cap){
    out[0]=0;replayAppendF(out,cap,a);replayAppendF(out,cap,b);
}
static void replaySpeakCached(const WCHAR*t){if(t&&t[0])queueSpeech(t);}

// Function ABIs recovered from the generated UMG wrappers.
typedef void(*PFN_ReplayCtrlCommon)(void*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_ReplayCtrlPlayerInfo)(void*,i32,void*,void*,void*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_ReplayCtrlPlayerName)(void*,i32,const FStringRaw*);
typedef void(*PFN_ReplayInfoCommon)(void*,i32,i32,u8,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,void*);
typedef void(*PFN_ReplayInfoPlayerInfo)(void*,i32,i32,void*,void*,void*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_ReplayInfoPlayerName)(void*,i32,i32,const FStringRaw*);
typedef void(*PFN_ReplayText)(void*,const FStringRaw*);
typedef void(*PFN_ReplayVoid)(void*);
typedef void(*PFN_ReplayTab)(void*,i32,const FStringRaw*,u8);
typedef void(*PFN_ReplayIndex)(void*,i32);
typedef void(*PFN_ReplayArray)(void*,const TArrayRaw*);
typedef void(*PFN_ReplayArrayBool)(void*,const TArrayRaw*,u8);
typedef void(*PFN_ReplayListAdd)(void*,const FStringRaw*,const FStringRaw*,u8,u8);
typedef void(*PFN_ReplayListUpdate)(void*,i32,const FStringRaw*,const FStringRaw*,u8,u8,u8);

static PFN_ReplayCtrlCommon g_replayCtrlCommon=0;
static PFN_ReplayCtrlPlayerInfo g_replayCtrlPlayerInfo=0;
static PFN_ReplayCtrlPlayerName g_replayCtrlPlayerName=0;
static PFN_ReplayInfoCommon g_replayInfoCommon=0;
static PFN_ReplayInfoPlayerInfo g_replayInfoPlayerInfo=0;
static PFN_ReplayInfoPlayerName g_replayInfoPlayerName=0;
static PFN_ReplayText g_replayFighterName=0,g_replayDialogCustomize=0,g_replayDialogStage=0;
static PFN_ReplayVoid g_replayUpdateResults=0,g_replayListClear=0;
static PFN_ReplayTab g_replaySetTab=0;
static PFN_ReplayIndex g_replaySelectTab=0,g_replayActionCursor=0,g_replayListCursor=0;
static PFN_ReplayArray g_replayAddActions=0;
static PFN_ReplayArrayBool g_replayFilters=0;
static PFN_ReplayListAdd g_replayListAdd=0;
static PFN_ReplayListUpdate g_replayListUpdate=0;

// Playback screen. ExtendedText coalesces the game's exact FString burst.
static void replayCtrlCommonTap(void*self,const FStringRaw*a,const FStringRaw*b,const FStringRaw*c,const FStringRaw*d,const FStringRaw*e,const FStringRaw*f){
    g_replayCtrlCommon(self,a,b,c,d,e,f);
    extendedCapture(200,self,a,b);extendedCapture(201,self,c,d);extendedCapture(202,self,e,f);
}
static void replayCtrlPlayerInfoTap(void*self,i32 n,void*a,void*b,void*c,const FStringRaw*d,const FStringRaw*e,const FStringRaw*f,const FStringRaw*g,const FStringRaw*h){
    g_replayCtrlPlayerInfo(self,n,a,b,c,d,e,f,g,h);
    extendedCapture(203+n*3,self,d,e);extendedCapture(204+n*3,self,f,g);extendedCapture(205+n*3,self,h,0);
}
static void replayCtrlPlayerNameTap(void*self,i32 n,const FStringRaw*text){g_replayCtrlPlayerName(self,n,text);extendedCapture(220+n,self,text,0);}

// Replay Info detail page: collect exact strings, speak once on native final redraw.
static void replayInfoCommonTap(void*self,i32 a,i32 b,u8 c,const FStringRaw*d,const FStringRaw*e,const FStringRaw*f,const FStringRaw*g,const FStringRaw*h,void*i){
    g_replayDetailOwner=self;replayDetailClear();g_replayInfoCommon(self,a,b,c,d,e,f,g,h,i);
    replayDetailAddF(d);replayDetailAddF(e);replayDetailAddF(f);replayDetailAddF(g);replayDetailAddF(h);
}
static void replayInfoPlayerInfoTap(void*self,i32 a,i32 b,void*c,void*d,void*e,const FStringRaw*f,const FStringRaw*g,const FStringRaw*h,const FStringRaw*i,const FStringRaw*j){
    g_replayInfoPlayerInfo(self,a,b,c,d,e,f,g,h,i,j);
    if(g_replayDetailOwner&&g_replayDetailOwner!=self)return;if(!g_replayDetailOwner)g_replayDetailOwner=self;
    replayDetailAddF(f);replayDetailAddF(g);replayDetailAddF(h);replayDetailAddF(i);replayDetailAddF(j);
}
static void replayInfoPlayerNameTap(void*self,i32 a,i32 b,const FStringRaw*text){g_replayInfoPlayerName(self,a,b,text);if(g_replayDetailOwner&&g_replayDetailOwner!=self)return;if(!g_replayDetailOwner)g_replayDetailOwner=self;replayDetailAddF(text);}
static void replayFighterNameTap(void*self,const FStringRaw*text){g_replayFighterName(self,text);if(g_replayDetailOwner&&g_replayDetailOwner!=self)return;if(!g_replayDetailOwner)g_replayDetailOwner=self;replayDetailAddF(text);}
static void replayUpdateResultsTap(void*self){g_replayUpdateResults(self);if(!g_replayDetailOwner||g_replayDetailOwner==self)replayDetailSpeak();}

// Tabs use exact SetTab strings, then speak the selected index only through that cache.
static void replaySetTabTap(void*self,i32 index,const FStringRaw*text,u8 enabled){
    g_replaySetTab(self,index,text,enabled);
    if(index>=0&&index<16){g_replayTabs[index][0]=0;WCHAR raw[512];raw[0]=0;if(replayResolved(text,raw,512))copyW(g_replayTabs[index],512,raw);}
}
static void replaySelectTabTap(void*self,i32 index){g_replaySelectTab(self,index);if(index>=0&&index<16)replaySpeakCached(g_replayTabs[index]);}

// Action menu: native array is TArray<FString> with 0x10 stride.
static void replayAddActionsTap(void*self,const TArrayRaw*items){
    g_replayAddActions(self,items);g_replayActionCount=0;for(int i=0;i<32;i++)g_replayActions[i][0]=0;
    TArrayRaw a;if(!items||!rd(items,&a)||a.num<0||a.num>32||a.max<a.num||(a.num&&!a.data))return;
    for(int i=0;i<a.num;i++){WCHAR raw[512],t[512];raw[0]=t[0]=0;if(copyFStringAt((const u8*)a.data,(u64)i*0x10ULL,raw,512)&&optionsResolve(raw,t,512)){copyW(g_replayActions[i],512,t);if(i+1>g_replayActionCount)g_replayActionCount=i+1;}}
}
static void replayActionCursorTap(void*self,i32 index){g_replayActionCursor(self,index);if(index>=0&&index<g_replayActionCount)replaySpeakCached(g_replayActions[index]);}

// Filter records are statically 0x50 with five FString fields. Speak only game text, no labels.
static void replayFiltersTap(void*self,const TArrayRaw*filters,u8 flag){
    g_replayFilters(self,filters,flag);TArrayRaw a;if(!filters||!rd(filters,&a)||a.num<0||a.num>64||a.max<a.num||(a.num&&!a.data))return;
    WCHAR out[4096];out[0]=0;static const u32 offs[5]={0,0x10,0x20,0x30,0x40};
    for(int i=0;i<a.num;i++)for(int j=0;j<5;j++){WCHAR raw[512],t[512];raw[0]=t[0]=0;const u8*rec=(const u8*)a.data+(u64)i*0x50ULL;if(copyFStringAt(rec,offs[j],raw,512)&&optionsResolve(raw,t,512))replayAppendUnique(out,4096,t);}
    if(out[0]&&!replayEq(out,g_replayLastFilters)){copyW(g_replayLastFilters,4096,out);queueHintSpeech(out);}
}

// Replay list: exact two-string rows and exact selected index.
static void replayListAddTap(void*self,const FStringRaw*a,const FStringRaw*b,u8 c,u8 d){
    g_replayListAdd(self,a,b,c,d);if(g_replayRowCount>=0&&g_replayRowCount<128){replayMakeRow(a,b,g_replayRows[g_replayRowCount],1024);g_replayRowCount++;}
}
static void replayListClearTap(void*self){g_replayListClear(self);g_replayRowCount=0;g_replayRowCursor=-1;for(int i=0;i<128;i++)g_replayRows[i][0]=0;}
static void replayListCursorTap(void*self,i32 index){g_replayListCursor(self,index);g_replayRowCursor=index;if(index>=0&&index<g_replayRowCount)replaySpeakCached(g_replayRows[index]);}
static void replayListUpdateTap(void*self,i32 index,const FStringRaw*a,const FStringRaw*b,u8 c,u8 d,u8 e){
    WCHAR before[1024];before[0]=0;if(index>=0&&index<128)copyW(before,1024,g_replayRows[index]);
    g_replayListUpdate(self,index,a,b,c,d,e);
    if(index>=0&&index<128){replayMakeRow(a,b,g_replayRows[index],1024);if(index>=g_replayRowCount)g_replayRowCount=index+1;if(index==g_replayRowCursor&&g_replayRows[index][0]&&!replayEq(before,g_replayRows[index]))queueSpeech(g_replayRows[index]);}
}

static void replayDialogCustomizeTap(void*self,const FStringRaw*text){g_replayDialogCustomize(self,text);extendedCapture(240,self,text,0);}
static void replayDialogStageTap(void*self,const FStringRaw*text){g_replayDialogStage(self,text);extendedCapture(241,self,text,0);}

static BOOL installReplayCompletion(){
    const int count=(int)(sizeof(kReplaySites)/sizeof(kReplaySites[0]));
    const void*taps[19]={
        (const void*)&replayCtrlCommonTap,(const void*)&replayCtrlPlayerInfoTap,(const void*)&replayCtrlPlayerNameTap,
        (const void*)&replayInfoCommonTap,(const void*)&replayInfoPlayerInfoTap,(const void*)&replayInfoPlayerNameTap,
        (const void*)&replayFighterNameTap,(const void*)&replayUpdateResultsTap,(const void*)&replaySetTabTap,
        (const void*)&replaySelectTabTap,(const void*)&replayAddActionsTap,(const void*)&replayActionCursorTap,
        (const void*)&replayFiltersTap,(const void*)&replayListAddTap,(const void*)&replayListClearTap,
        (const void*)&replayListCursorTap,(const void*)&replayListUpdateTap,(const void*)&replayDialogCustomizeTap,
        (const void*)&replayDialogStageTap
    };
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<count;i++)if(!verifyCall(g_moduleBase+kReplaySites[i].site,kReplaySites[i].bytes,g_moduleBase+kReplaySites[i].target)){
        logHex("ERROR: Replay exact CALL mismatch at RVA ",kReplaySites[i].site);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kReplaySites[0].site);if(!relay)return FALSE;
    for(int i=0;i<19;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kReplaySites[i].site+5,relay+kReplaySites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    DWORD old=0;if(!FlushInstructionCache(GetCurrentProcess(),relay,19*0x20)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}

    g_replayCtrlCommon=(PFN_ReplayCtrlCommon)(g_moduleBase+0x02CAF8B0ULL);
    g_replayCtrlPlayerInfo=(PFN_ReplayCtrlPlayerInfo)(g_moduleBase+0x02CAFB00ULL);
    g_replayCtrlPlayerName=(PFN_ReplayCtrlPlayerName)(g_moduleBase+0x02CAFD60ULL);
    g_replayInfoCommon=(PFN_ReplayInfoCommon)(g_moduleBase+0x02CB4EC0ULL);
    g_replayInfoPlayerInfo=(PFN_ReplayInfoPlayerInfo)(g_moduleBase+0x02CB5180ULL);
    g_replayInfoPlayerName=(PFN_ReplayInfoPlayerName)(g_moduleBase+0x02CB53F0ULL);
    g_replayFighterName=(PFN_ReplayText)(g_moduleBase+0x02CB3F70ULL);
    g_replayUpdateResults=(PFN_ReplayVoid)(g_moduleBase+0x02CB5C10ULL);
    g_replaySetTab=(PFN_ReplayTab)(g_moduleBase+0x02CB5640ULL);
    g_replaySelectTab=(PFN_ReplayIndex)(g_moduleBase+0x02CB4810ULL);
    g_replayAddActions=(PFN_ReplayArray)(g_moduleBase+0x02CB3D00ULL);
    g_replayActionCursor=(PFN_ReplayIndex)(g_moduleBase+0x02CB4220ULL);
    g_replayFilters=(PFN_ReplayArrayBool)(g_moduleBase+0x02CB4A60ULL);
    g_replayListAdd=(PFN_ReplayListAdd)(g_moduleBase+0x02CB32C0ULL);
    g_replayListClear=(PFN_ReplayVoid)(g_moduleBase+0x02CB35B0ULL);
    g_replayListCursor=(PFN_ReplayIndex)(g_moduleBase+0x02CB4890ULL);
    g_replayListUpdate=(PFN_ReplayListUpdate)(g_moduleBase+0x02CB5A90ULL);
    g_replayDialogCustomize=(PFN_ReplayText)(g_moduleBase+0x02CB0A20ULL);
    g_replayDialogStage=(PFN_ReplayText)(g_moduleBase+0x02CB0AD0ULL);

    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kReplaySites[i].site,relay+kReplaySites[i].hook*0x20)){
        append("ERROR: Replay completion install failed; restart game before retrying.\r\n");return FALSE;
    }
    append("Replay completion installed: list + tabs + action menu + exact replay/player/fighter text + playback info + dialog text.\r\n");
    append("Replay Tips/empty/sort/title text remains handled by ExtendedText; scalar-only result/icon fields intentionally remain unlabeled.\r\n");
    return TRUE;
}
