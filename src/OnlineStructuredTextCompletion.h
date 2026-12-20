// ONLINE STRUCTURED TEXT COMPLETION
// Exact direct CALL sites verified against Polaris-Win64-Shipping.exe Steam build 27234463.
// This layer owns only structured online text that is not already covered by
// ExtendedText, OnlineCompletion, LoungeCompletion, OfflineCompletion or RankingsCompletion.

struct OnlineStructuredSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kOnlineStructB00[5]={0xE8,0x5C,0x70,0xD3,0xFC}; // SetHostName
static const u8 kOnlineStructB01[5]={0xE8,0x51,0x6B,0xD3,0xFC}; // SetSessionRule
static const u8 kOnlineStructB02[5]={0xE8,0xF5,0x6B,0xD0,0xFC}; // SetPlayerName A
static const u8 kOnlineStructB03[5]={0xE8,0x4F,0x5C,0xD0,0xFC}; // SetPlayerName B1
static const u8 kOnlineStructB04[5]={0xE8,0x30,0x5C,0xD0,0xFC}; // SetPlayerName B2
static const u8 kOnlineStructB05[5]={0xE8,0x3A,0x0D,0xCB,0xFC}; // SetProfile 1
static const u8 kOnlineStructB06[5]={0xE8,0xA1,0x0C,0xCB,0xFC}; // SetProfile 2
static const u8 kOnlineStructB07[5]={0xE8,0x08,0x0C,0xCB,0xFC}; // SetProfile 3
static const u8 kOnlineStructB08[5]={0xE8,0x69,0x0B,0xCB,0xFC}; // SetProfile 4
static const u8 kOnlineStructB09[5]={0xE8,0x50,0x69,0xDA,0xFC}; // OnSetProfile
static const u8 kOnlineStructB10[5]={0xE8,0x63,0x60,0xDA,0xFC}; // SetOtherCharRankText

static const OnlineStructuredSite kOnlineStructuredSites[]={
    {0x05F7105FULL,0x02CA80C0ULL,kOnlineStructB00,0},
    {0x05F719FAULL,0x02CA8550ULL,kOnlineStructB01,1},
    {0x05FAE176ULL,0x02CB4D70ULL,kOnlineStructB02,2},
    {0x05FAF11CULL,0x02CB4D70ULL,kOnlineStructB03,2},
    {0x05FAF13BULL,0x02CB4D70ULL,kOnlineStructB04,2},
    {0x0601B541ULL,0x02CCC280ULL,kOnlineStructB05,3},
    {0x0601B5DAULL,0x02CCC280ULL,kOnlineStructB06,3},
    {0x0601B673ULL,0x02CCC280ULL,kOnlineStructB07,3},
    {0x0601B712ULL,0x02CCC280ULL,kOnlineStructB08,3},
    {0x05ECFB3BULL,0x02C76490ULL,kOnlineStructB09,4},
    {0x05EEC398ULL,0x02C92400ULL,kOnlineStructB10,5}
};

typedef void(*PFN_OnlineStructRecord)(void*,const void*);
typedef void(*PFN_OnlineStructPlayerName)(void*,u8,const FStringRaw*);
typedef void(*PFN_OnlineStructProfile)(void*,i32,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_OnlineStructOnProfile)(void*,i32,const FStringRaw*,i32,i32);
typedef void(*PFN_OnlineStructFText)(void*,const void*);
typedef FStringRaw*(*PFN_OnlineStructFTextToString)(FStringRaw*,const void*);

static PFN_OnlineStructRecord g_onlineStructHostOrig=0,g_onlineStructRuleOrig=0;
static PFN_OnlineStructPlayerName g_onlineStructPlayerNameOrig=0;
static PFN_OnlineStructProfile g_onlineStructProfileOrig=0;
static PFN_OnlineStructOnProfile g_onlineStructOnProfileOrig=0;
static PFN_OnlineStructFText g_onlineStructRankTextOrig=0;
static PFN_OnlineStructFTextToString g_onlineStructFTextToString=0;

static WCHAR g_onlineStructLast[4096]={0};
static u64 g_onlineStructLastAt=0;
static void* g_onlineStructPlayerOwner=0;
static WCHAR g_onlineStructPlayerNames[2][512]={{0},{0}};

static BOOL onlineStructEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL onlineStructResolve(const WCHAR*raw,WCHAR*out,int cap){
    if(!raw||!*raw||!out||cap<2)return FALSE;out[0]=0;
    if(startsWAscii(raw,"TEXT_"))return resolveTextId(raw,out,cap)&&out[0];
    copyW(out,(unsigned int)cap,raw);return out[0]!=0;
}
static void onlineStructQueue(const WCHAR*text){
    if(!text||!text[0])return;const u64 now=GetTickCount64();
    if(onlineStructEq(text,g_onlineStructLast)&&now-g_onlineStructLastAt<750ULL)return;
    copyW(g_onlineStructLast,4096,text);g_onlineStructLastAt=now;queueSpeech(text);
}
static void onlineStructAppendUnique(WCHAR*out,int cap,const WCHAR*part,WCHAR seen[][512],int*count){
    if(!out||!part||!part[0]||!count)return;
    for(int i=0;i<*count;i++)if(onlineStructEq(seen[i],part))return;
    if(*count<16){copyW(seen[*count],512,part);(*count)++;}extendedAppend(out,cap,part);
}
static void onlineStructCaptureFStrings(const u8*record,const u32*offsets,int offsetCount,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;if(!record||!offsets||offsetCount<=0)return;
    WCHAR seen[16][512];int seenCount=0;
    for(int i=0;i<offsetCount;i++){
        WCHAR raw[512],resolved[512];raw[0]=resolved[0]=0;
        if(copyFStringAt(record,offsets[i],raw,512)&&onlineStructResolve(raw,resolved,512))
            onlineStructAppendUnique(out,cap,resolved,seen,&seenCount);
    }
}
static void onlineStructCaptureArgs(const FStringRaw*const*args,int count,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;WCHAR seen[16][512];int seenCount=0;
    for(int i=0;i<count;i++){
        WCHAR raw[512],resolved[512];raw[0]=resolved[0]=0;
        if(args[i]&&copyFStringAt((const u8*)args[i],0,raw,512)&&onlineStructResolve(raw,resolved,512))
            onlineStructAppendUnique(out,cap,resolved,seen,&seenCount);
    }
}
static void onlineStructCaptureFText(const void*text,WCHAR*out,int cap,BOOL resolveId=TRUE){
    if(!out||cap<2)return;out[0]=0;if(!text||!g_onlineStructFTextToString)return;
    FStringRaw converted={0,0,0};
    __try{
        g_onlineStructFTextToString(&converted,text);
        WCHAR raw[1024];raw[0]=0;
        if(copyFStringAt((const u8*)&converted,0,raw,1024)){
            if(resolveId)onlineStructResolve(raw,out,cap);
            else copyW(out,cap,raw);
        }
    }__except(1){out[0]=0;}
    if(converted.data&&g_unrealStringFree){__try{g_unrealStringFree(converted.data);}__except(1){}}
}

static void onlineStructHostTap(void*self,const void*record){
    static const u32 offsets[]={0x00,0x10,0x20};WCHAR speech[2048];
    // The original wrapper releases all three FString fields in the input record.
    onlineStructCaptureFStrings((const u8*)record,offsets,3,speech,2048);
    if(g_onlineStructHostOrig)g_onlineStructHostOrig(self,record);onlineStructQueue(speech);
}
static void onlineStructRuleTap(void*self,const void*record){
    static const u32 offsets[]={0x00,0x18,0x28,0x38,0x48,0x58,0x68,0x78,0x88,0x98};WCHAR speech[4096];
    // SetSessionRule destroys the complete input record, so capture comes first.
    onlineStructCaptureFStrings((const u8*)record,offsets,10,speech,4096);
    if(g_onlineStructRuleOrig)g_onlineStructRuleOrig(self,record);onlineStructQueue(speech);
}
static void onlineStructPlayerNameTap(void*self,u8 side,const FStringRaw*name){
    WCHAR speech[512];const FStringRaw*args[]={name};onlineStructCaptureArgs(args,1,speech,512);
    if(g_onlineStructPlayerNameOrig)g_onlineStructPlayerNameOrig(self,side,name);
    const int slot=side?1:0;if(g_onlineStructPlayerOwner!=self){g_onlineStructPlayerOwner=self;g_onlineStructPlayerNames[0][0]=g_onlineStructPlayerNames[1][0]=0;}
    if(speech[0]&&!onlineStructEq(speech,g_onlineStructPlayerNames[slot])){copyW(g_onlineStructPlayerNames[slot],512,speech);onlineStructQueue(speech);}
}
static void onlineStructProfileTap(void*self,i32 index,const FStringRaw*a,const FStringRaw*b,const FStringRaw*c){
    WCHAR speech[2048];const FStringRaw*args[]={a,b,c};onlineStructCaptureArgs(args,3,speech,2048);
    if(g_onlineStructProfileOrig)g_onlineStructProfileOrig(self,index,a,b,c);onlineStructQueue(speech);
}
static void onlineStructOnProfileTap(void*self,i32 index,const FStringRaw*text,i32 a,i32 b){
    WCHAR speech[1024];const FStringRaw*args[]={text};onlineStructCaptureArgs(args,1,speech,1024);
    if(g_onlineStructOnProfileOrig)g_onlineStructOnProfileOrig(self,index,text,a,b);onlineStructQueue(speech);
}
static void onlineStructRankTextTap(void*self,const void*text){
    WCHAR speech[1024];onlineStructCaptureFText(text,speech,1024);
    if(g_onlineStructRankTextOrig)g_onlineStructRankTextOrig(self,text);onlineStructQueue(speech);
}

static BOOL installOnlineStructuredTextCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kOnlineStructuredSites)/sizeof(kOnlineStructuredSites[0]));if(count!=11)return FALSE;
    for(int i=0;i<count;i++){const OnlineStructuredSite&s=kOnlineStructuredSites[i];if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){logHex("ERROR: Online structured text exact CALL mismatch at RVA ",s.site);return FALSE;}}
    u8*relay=allocRelayPageNear(g_moduleBase+kOnlineStructuredSites[0].site);if(!relay){append("ERROR: Online structured text relay allocation failed.\r\n");return FALSE;}
    const void*taps[6]={(const void*)&onlineStructHostTap,(const void*)&onlineStructRuleTap,(const void*)&onlineStructPlayerNameTap,(const void*)&onlineStructProfileTap,(const void*)&onlineStructOnProfileTap,(const void*)&onlineStructRankTextTap};
    for(int i=0;i<6;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kOnlineStructuredSites[i].site+5,relay+kOnlineStructuredSites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Online structured text relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,6*0x20)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Online structured text relay instruction-cache flush failed.\r\n");return FALSE;}DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Online structured text relay protection failed.\r\n");return FALSE;}
    g_onlineStructHostOrig=(PFN_OnlineStructRecord)(g_moduleBase+0x02CA80C0ULL);g_onlineStructRuleOrig=(PFN_OnlineStructRecord)(g_moduleBase+0x02CA8550ULL);g_onlineStructPlayerNameOrig=(PFN_OnlineStructPlayerName)(g_moduleBase+0x02CB4D70ULL);g_onlineStructProfileOrig=(PFN_OnlineStructProfile)(g_moduleBase+0x02CCC280ULL);g_onlineStructOnProfileOrig=(PFN_OnlineStructOnProfile)(g_moduleBase+0x02C76490ULL);g_onlineStructRankTextOrig=(PFN_OnlineStructFText)(g_moduleBase+0x02C92400ULL);g_onlineStructFTextToString=(PFN_OnlineStructFTextToString)(g_moduleBase+0x05027470ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kOnlineStructuredSites[i].site,relay+kOnlineStructuredSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kOnlineStructuredSites[j].site,g_moduleBase+kOnlineStructuredSites[j].target))restored=FALSE;
        append(restored?"ERROR: Online structured text install rolled back.\r\n":"ERROR: Online structured text rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Online structured text completion installed: 11 exact direct CALL sites.\r\n");
    append("Online structured text: host/session rules, player names, profiles and other-character rank text enabled.\r\n");return TRUE;
}
