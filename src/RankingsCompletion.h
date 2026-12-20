// v1.8.74 RANKINGS / LEADERBOARDS COMPLETION
// Static-only exact-event hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// New safe coverage in this layer:
// - Leaderboard filter header/value text: SetFilterStringId(FString x4).
// - Ranking Character popup: exact SetupPanel FString labels and SelectPanel cursor, bound by ranking-only factory.
// - Leaderboard Filter Menu values: SetSubMenuValues(TArray<FString>) + ranking-specific UpdateCurrentSubCursor.
// - Ranking list navigation: SetRankingDataNum + ranking-specific UpdateCurrentCursor, spoken as exact 1-based x of y plus the visible player name.
// - Clear/init/list/self refresh events are hooked only to keep cached state coherent; they do not invent text.
//
// Already covered and deliberately NOT patched again:
// - OnCreateTabButton / OnSelectTabButton generic tabs.
// - SetAnnounceText exact FString channel.
// - Online/PlayerID/Player Information rank-related text already owned by earlier layers.
//
// Intentionally silent:
// - IDs and non-text fields in internal ranking records,
// - rank/character/platform textures and icons,
// - UpdateRankingListView numeric range and UpdateSelfRankingView redraw-only signals.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct RankingsSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kRankB00[5]={0xE8,0xAF,0x1B,0xD9,0xFC};
static const u8 kRankB01[5]={0xE8,0xC8,0x71,0xD9,0xFC};
static const u8 kRankB02[5]={0xE8,0x02,0x37,0xD9,0xFC};
static const u8 kRankB03[5]={0xE8,0x81,0x4A,0xDD,0xFF};
static const u8 kRankB07[5]={0xE8,0x5D,0x74,0xD9,0xFC};
static const u8 kRankB08[5]={0xE8,0x84,0x3E,0xD9,0xFC};
static const u8 kRankB09[5]={0xE8,0xDE,0x39,0xD9,0xFC};
static const u8 kRankB10[5]={0xE8,0xC1,0xEC,0xFB,0xFC};
static const u8 kRankB11[5]={0xE8,0x78,0xEC,0xFB,0xFC};


static const u8 kRankB20[5]={0xE8,0xB3,0x75,0xD9,0xFC};

static const u8 kRankB28[5]={0xE8,0x40,0x99,0xD9,0xFC};
static const u8 kRankB29[5]={0xE8,0x72,0x74,0xD9,0xFC};
static const u8 kRankB30[5]={0xE8,0xAA,0x0A,0xD9,0xFC};
static const u8 kRankB31[5]={0xE8,0x7D,0x98,0xD9,0xFC};
static const u8 kRankB32[5]={0xE8,0x82,0x56,0xD9,0xFC};
static const u8 kRankB33[5]={0xE8,0xB3,0x09,0xD9,0xFC};
static const u8 kRankB34[5]={0xE8,0xEA,0xC7,0x11,0x00};
static const u8 kRankB35[5]={0xE8,0x8E,0x47,0xDD,0xFC};
static const u8 kRankB36[5]={0xE8,0x69,0xFF,0xDC,0xFC};
static const u8 kRankB37[5]={0xE8,0x1B,0xC9,0xDC,0xFC};
static const u8 kRankB38[5]={0xE8,0xD2,0x6D,0xD9,0xFC};
static const u8 kRankNew4_0[5]={0xE8,0xC2,0xAB,0xD9,0xFC};
static const u8 kRankNew4_1[5]={0xE8,0x3D,0xAB,0xD9,0xFC};
static const u8 kRankNew4_2[5]={0xE8,0x10,0x84,0xD9,0xFC};
static const u8 kRankNew4_3[5]={0xE8,0xBF,0x07,0xD9,0xFC};
static const u8 kRankNew4_4[5]={0xE8,0xAF,0x06,0xD9,0xFC};
static const u8 kRankNew4_5[5]={0xE8,0x3A,0x05,0xD9,0xFC};
static const u8 kRankNew4_6[5]={0xE8,0xE4,0x04,0xD9,0xFC};
static const u8 kRankNew4_7[5]={0xE8,0xFE,0x02,0xD9,0xFC};
static const u8 kRankNew5_0[5]={0xE8,0x54,0xDF,0xD9,0xFC};
static const u8 kRankNew5_1[5]={0xE8,0xDB,0x87,0xD9,0xFC};
static const RankingsSite kRankSites[]={
    {0x05F0598CULL,0x02C97540ULL,kRankB00,0},
    {0x05F00623ULL,0x02C977F0ULL,kRankB01,1},
    {0x05F04579ULL,0x02C97C80ULL,kRankB02,2},
    {0x02EC2CEAULL,0x02C97770ULL,kRankB03,3},
    {0x05EFD039ULL,0x02C97C00ULL,kRankNew4_0,4},
    {0x05EFD0BEULL,0x02C97C00ULL,kRankNew4_1,4},
    {0x05EFF7EBULL,0x02C97C00ULL,kRankNew4_2,4},
    {0x05F0743CULL,0x02C97C00ULL,kRankNew4_3,4},
    {0x05F0754CULL,0x02C97C00ULL,kRankNew4_4,4},
    {0x05F076C1ULL,0x02C97C00ULL,kRankNew4_5,4},
    {0x05F07717ULL,0x02C97C00ULL,kRankNew4_6,4},
    {0x05F078FDULL,0x02C97C00ULL,kRankNew4_7,4},
    {0x05EF7927ULL,0x02C95880ULL,kRankNew5_0,5},
    {0x05EFD0A0ULL,0x02C95880ULL,kRankNew5_1,5},
    {0x05EFF82EULL,0x02C96C90ULL,kRankB07,6},
    {0x05F03FB7ULL,0x02C97E40ULL,kRankB08,7},
    {0x05F044EDULL,0x02C97ED0ULL,kRankB09,8},
    {0x05F03F2AULL,0x02EC2BF0ULL,kRankB10,9},
    {0x05F03F73ULL,0x02EC2BF0ULL,kRankB11,9},
    {0x05F006C8ULL,0x02C97C80ULL,kRankB20,2},
    {0x05EFE37BULL,0x02C97CC0ULL,kRankB28,10},
    {0x05F00849ULL,0x02C97CC0ULL,kRankB29,10},
    {0x05F07211ULL,0x02C97CC0ULL,kRankB30,10},
    {0x05EFE3BEULL,0x02C97C40ULL,kRankB31,11},
    {0x05F025B9ULL,0x02C97C40ULL,kRankB32,11},
    {0x05F07288ULL,0x02C97C40ULL,kRankB33,11},
    {0x05F07131ULL,0x06023920ULL,kRankB34,12},
    {0x05EA2DCDULL,0x02C77560ULL,kRankB35,13},
    {0x05EA6A82ULL,0x02C769F0ULL,kRankB36,14},
    {0x05EAA0D0ULL,0x02C769F0ULL,kRankB37,14},
    {0x05F00309ULL,0x02C970E0ULL,kRankB38,15},
};

static WCHAR g_rankFilterValues[64][512];
static i32 g_rankFilterCount=0;
static i32 g_rankFilterCursor=-1;
static u32 g_rankFilterSpeechGeneration=0;
static unsigned int g_rankFilterLogCount=0;
static i32 g_rankDataCount=0;
static i32 g_rankCursor=-1;
static u32 g_rankCursorSpeechGeneration=0;
static unsigned int g_rankCursorLogCount=0;
static unsigned int g_rankNameLogCount=0;
static void* g_rankOwner=0;
static WCHAR g_rankLastHeader[2048];
static WCHAR g_rankMenuRows[16][1024];
static i32 g_rankMenuCursor=-1;
static u32 g_rankMenuSpeechGeneration=0;
static const u8* g_rankCharacterInner=0;
static void* g_rankCharacterWidget=0;
struct RankVisibleRow{i32 position;WCHAR name[512];};
static const i32 RANK_CACHE_ROWS=512;
static RankVisibleRow g_rankVisibleRows[RANK_CACHE_ROWS];
static ExtendedLock g_rankFocusLock={0};
static i32 g_rankEvict=0;
static BOOL g_rankFocusPending=FALSE;
static BOOL g_rankListFocusActive=FALSE;
static u64 g_rankFocusDue=0,g_rankFocusWaitUntil=0;
static WCHAR g_rankFocusLast[768]={0};
static u32 g_rankFocusLastGeneration=0;
static i32 g_rankVisibleCount=0;

static BOOL rankEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static BOOL rankResolveF(const FStringRaw*f,WCHAR*out,int cap){WCHAR raw[512];if(!out||cap<2)return FALSE;raw[0]=out[0]=0;return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);}
static void rankReset(void*self){
    AcquireSRWLockExclusive(&g_rankFocusLock);
    g_rankOwner=self;g_rankFilterCount=0;g_rankFilterCursor=-1;g_rankFilterSpeechGeneration=0;g_rankDataCount=0;g_rankCursor=-1;g_rankLastHeader[0]=0;
    for(int i=0;i<16;i++)g_rankMenuRows[i][0]=0;g_rankMenuCursor=-1;g_rankMenuSpeechGeneration=0;
    for(int i=0;i<64;i++)g_rankFilterValues[i][0]=0;
    g_rankVisibleCount=0;g_rankEvict=0;g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankFocusLast[0]=0;
    for(int i=0;i<RANK_CACHE_ROWS;i++){g_rankVisibleRows[i].position=-1;g_rankVisibleRows[i].name[0]=0;}
    ReleaseSRWLockExclusive(&g_rankFocusLock);
}
static void rankEnsureOwner(void*self){if(g_rankOwner!=self)rankReset(self);}
static void rankBuildHeader4(const FStringRaw*a,const FStringRaw*b,const FStringRaw*c,const FStringRaw*d,WCHAR*out){
    out[0]=0;const FStringRaw*fs[4]={a,b,c,d};
    for(int i=0;i<4;i++){WCHAR t[512];t[0]=0;if(rankResolveF(fs[i],t,512)&&t[0])extendedAppend(out,2048,t);}
}
static void rankSpeakHeaderText(const WCHAR*out){
    if(!out[0]||rankEq(out,g_rankLastHeader))return;
    // The same widget can display a different filtered ranking. Absolute rank
    // alone does not identify a player across that change.
    if(g_rankLastHeader[0]){
        AcquireSRWLockExclusive(&g_rankFocusLock);
        g_rankVisibleCount=0;g_rankEvict=0;g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankCursor=-1;g_rankFocusLast[0]=0;
        ReleaseSRWLockExclusive(&g_rankFocusLock);
    }
    copyW(g_rankLastHeader,2048,out);queueSpeech(out);
}
// Ranking submissions are incremental pages, not snapshots. Keep copied names
// keyed by absolute rank, and publish only the most recent settled focus after
// the shared native Stop fence. The worker and game callbacks share this lock.
static void rankSpeakPosition(i32 zeroBased){
    AcquireSRWLockExclusive(&g_rankFocusLock);
    g_rankFocusPending=g_rankListFocusActive&&zeroBased>=0;
    g_rankFocusDue=GetTickCount64()+60;
    g_rankFocusWaitUntil=g_rankFocusDue+240;
    ReleaseSRWLockExclusive(&g_rankFocusLock);
}
static BOOL rankDrain(WCHAR*out,int cap){
    if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
    AcquireSRWLockExclusive(&g_rankFocusLock);
    if(g_rankListFocusActive&&g_rankFocusPending&&now>=g_rankFocusDue){
        const WCHAR*name=0;
        for(int i=0;i<g_rankVisibleCount;i++)if(g_rankVisibleRows[i].position==g_rankCursor+1){name=g_rankVisibleRows[i].name;break;}
        if((name&&name[0])||now>=g_rankFocusWaitUntil){
            if(g_rankCursor>=0&&now-g_rankFocusDue<1500){
                WCHAR text[768]={0};unsigned int p=0;
                p=optionsAppendUInt(text,768,p,(unsigned int)(g_rankCursor+1));
                if(g_rankDataCount>0){static const WCHAR of[]={' ','o','f',' ',0};p=optionsAppendW(text,768,p,of);p=optionsAppendUInt(text,768,p,(unsigned int)g_rankDataCount);}
                if(name&&name[0]){static const WCHAR sep[]={'.',' ',0};p=optionsAppendW(text,768,p,sep);optionsAppendW(text,768,p,name);}
                emitted=!rankEq(text,g_rankFocusLast)||g_rankFocusLastGeneration!=g_globalNativeStopGeneration;
                if(emitted){copyW(g_rankFocusLast,768,text);copyW(out,cap,text);g_rankFocusLastGeneration=g_globalNativeStopGeneration;}
                if(g_rankNameLogCount++<80)logSigned("Rankings selected row has player name: ",(name&&name[0])?1:0);
            }
            g_rankFocusPending=FALSE;
        }
    }
    ReleaseSRWLockExclusive(&g_rankFocusLock);
    return emitted;
}

typedef void(*PFN_RankFilter4)(void*,const FStringRaw*,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_RankArray)(void*,const TArrayRaw*);
typedef void(*PFN_RankInt)(void*,i32);
typedef void(*PFN_RankVoid)(void*);
typedef void(*PFN_RankTwoInt)(void*,i32,i32);
typedef void(*PFN_RankSubmitRows)(void*,i32,const TArrayRaw*,i32);
static PFN_RankFilter4 g_rankFilter4Orig=0;
static PFN_RankArray g_rankSubValuesOrig=0;
static PFN_RankInt g_rankSubCursorOrig=0,g_rankDataNumOrig=0,g_rankCursorOrig=0;
static PFN_RankVoid g_rankClearOrig=0,g_rankInitOrig=0,g_rankSelfOrig=0;
static PFN_RankTwoInt g_rankListOrig=0;
static PFN_RankSubmitRows g_rankSubmitRowsOrig=0;

static void rankSubmitRowsTap(void*self,i32 firstPosition,const TArrayRaw*items,i32 total){
    rankEnsureOwner(self);BOOL selectedChanged=FALSE;
    TArrayRaw a;
    if(firstPosition>0&&firstPosition<=0x7fffffff-128&&items&&rd(items,&a)&&a.num>=0&&a.num<=128&&a.max>=a.num&&(!a.num||a.data)){
        for(int i=0;i<a.num;i++){
            WCHAR name[512]={0};
            // Generated metadata proves Name FText +30; CosmosId +18 is
            // never a nickname fallback. Copy before native consumes rows.
            onlineStructCaptureFText((const u8*)a.data+(u64)i*0x88ULL+0x30ULL,name,512,FALSE);
            i32 position=firstPosition+i;
            AcquireSRWLockExclusive(&g_rankFocusLock);
            i32 slot=-1;for(int j=0;j<g_rankVisibleCount;j++)if(g_rankVisibleRows[j].position==position){slot=j;break;}
            if(slot<0){if(g_rankVisibleCount<RANK_CACHE_ROWS)slot=g_rankVisibleCount++;else{slot=g_rankEvict;if(g_rankVisibleRows[slot].position==g_rankCursor+1)slot=(slot+1)%RANK_CACHE_ROWS;g_rankEvict=(slot+1)%RANK_CACHE_ROWS;}}
            RankVisibleRow&r=g_rankVisibleRows[slot];
            if(position==g_rankCursor+1&&(r.position!=position||!rankEq(r.name,name)))selectedChanged=TRUE;
            r.position=position;copyW(r.name,512,name);
            ReleaseSRWLockExclusive(&g_rankFocusLock);
        }
    }
    AcquireSRWLockExclusive(&g_rankFocusLock);
    if(total>=0){g_rankDataCount=total;for(int i=0;i<g_rankVisibleCount;i++)if(g_rankVisibleRows[i].position>total){g_rankVisibleRows[i].position=-1;g_rankVisibleRows[i].name[0]=0;}}
    ReleaseSRWLockExclusive(&g_rankFocusLock);
    if(g_rankSubmitRowsOrig)g_rankSubmitRowsOrig(self,firstPosition,items,total);
    // A late unrelated page must neither erase nor interrupt the focused nick.
    if(selectedChanged&&g_rankCursor>=0)rankSpeakPosition(g_rankCursor);
}

static void rankFilter4Tap(void*self,const FStringRaw*a,const FStringRaw*b,const FStringRaw*c,const FStringRaw*d){
    rankEnsureOwner(self);WCHAR out[2048];rankBuildHeader4(a,b,c,d,out);if(g_rankFilter4Orig)g_rankFilter4Orig(self,a,b,c,d);rankSpeakHeaderText(out);
}
static void rankSubValuesTap(void*self,const TArrayRaw*items){
    static unsigned int valuesLogs=0;const BOOL trace=valuesLogs<24;if(trace){++valuesLogs;logHex("Rankings chooser values owner: ",(u64)self);}
    rankEnsureOwner(self);g_rankFilterCount=0;for(int i=0;i<64;i++)g_rankFilterValues[i][0]=0;
    TArrayRaw a;if(items&&rd(items,&a)&&a.num>=0&&a.num<=64&&a.max>=a.num&&(!a.num||a.data)){
        g_rankFilterCount=a.num;for(int i=0;i<a.num;i++){WCHAR raw[512],txt[512];raw[0]=txt[0]=0;if(copyFStringAt((const u8*)a.data,(u64)i*0x10ULL,raw,512)&&optionsResolve(raw,txt,512))copyW(g_rankFilterValues[i],512,txt);}
    }
    if(trace){logSigned("Rankings chooser captured values: ",g_rankFilterCount);i32 textCount=0;for(int i=0;i<g_rankFilterCount;i++)if(g_rankFilterValues[i][0])++textCount;logSigned("Rankings chooser nonempty values: ",textCount);}
    if(g_rankSubValuesOrig)g_rankSubValuesOrig(self,items);
    if(g_rankFilterCursor>=0&&g_rankFilterCursor<g_rankFilterCount&&g_rankFilterValues[g_rankFilterCursor][0]){
        g_rankFilterSpeechGeneration=g_globalNativeStopGeneration;queueSpeech(g_rankFilterValues[g_rankFilterCursor]);
    }
}
static void rankSubCursorTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_rankFocusLock);g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankFocusLast[0]=0;ReleaseSRWLockExclusive(&g_rankFocusLock);
    rankEnsureOwner(self);if(g_rankSubCursorOrig)g_rankSubCursorOrig(self,index);if(index==g_rankFilterCursor&&g_rankFilterSpeechGeneration==g_globalNativeStopGeneration)return;g_rankFilterCursor=index;g_rankFilterSpeechGeneration=g_globalNativeStopGeneration;
    if(g_rankFilterLogCount<80){++g_rankFilterLogCount;logSigned("Rankings filter cursor index: ",index);}
    if(index>=0&&index<g_rankFilterCount&&index<64&&g_rankFilterValues[index][0])queueSpeech(g_rankFilterValues[index]);
}
typedef void(*PFN_RankMenuButton)(void*,i32,const FStringRaw*,const FStringRaw*,BOOL);
static PFN_RankMenuButton g_rankMenuButtonOrig=0;
static PFN_RankInt g_rankMenuCursorOrig=0;
static void rankMenuButtonTap(void*self,i32 index,const FStringRaw*label,const FStringRaw*value,BOOL enabled){
    rankEnsureOwner(self);WCHAR out[1024],a[512],b[512];out[0]=a[0]=b[0]=0;
    rankResolveF(label,a,512);rankResolveF(value,b,512);if(a[0])extendedAppend(out,1024,a);if(b[0])extendedAppend(out,1024,b);
    if(index>=0&&index<16)copyW(g_rankMenuRows[index],1024,out);
    if(g_rankMenuButtonOrig)g_rankMenuButtonOrig(self,index,label,value,enabled);
    if(index==g_rankMenuCursor&&out[0]){g_rankMenuSpeechGeneration=g_globalNativeStopGeneration;queueSpeech(out);}
}
static void rankMenuCursorTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_rankFocusLock);g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankFocusLast[0]=0;ReleaseSRWLockExclusive(&g_rankFocusLock);
    g_rankCharacterInner=0;g_rankCharacterWidget=0;
    rankEnsureOwner(self);if(g_rankMenuCursorOrig)g_rankMenuCursorOrig(self,index);
    if(index==g_rankMenuCursor&&g_rankMenuSpeechGeneration==g_globalNativeStopGeneration)return;
    g_rankMenuCursor=index;g_rankMenuSpeechGeneration=g_globalNativeStopGeneration;
    if(g_rankFilterLogCount<80){++g_rankFilterLogCount;logSigned("Rankings filter category index: ",index);}
    if(index>=0&&index<16&&g_rankMenuRows[index][0])queueSpeech(g_rankMenuRows[index]);
}
static void rankDataNumTap(void*self,i32 count){
    rankEnsureOwner(self);if(g_rankDataNumOrig)g_rankDataNumOrig(self,count);
    AcquireSRWLockExclusive(&g_rankFocusLock);
    g_rankDataCount=count<0?0:count;
    if(g_rankCursor>=g_rankDataCount){g_rankCursor=-1;g_rankFocusPending=FALSE;}
    for(int i=0;i<g_rankVisibleCount;i++)if(g_rankVisibleRows[i].position>g_rankDataCount){g_rankVisibleRows[i].position=-1;g_rankVisibleRows[i].name[0]=0;}
    ReleaseSRWLockExclusive(&g_rankFocusLock);
}
static void rankCursorTap(void*self,i32 index){
    rankEnsureOwner(self);if(g_rankCursorOrig)g_rankCursorOrig(self,index);
    AcquireSRWLockExclusive(&g_rankFocusLock);
    BOOL duplicate=g_rankListFocusActive&&index==g_rankCursor&&g_rankCursorSpeechGeneration==g_globalNativeStopGeneration;
    g_rankListFocusActive=index>=0;
    if(!duplicate){
        g_rankCursor=index;g_rankCursorSpeechGeneration=g_globalNativeStopGeneration;
        g_rankFocusPending=index>=0;g_rankFocusDue=GetTickCount64()+60;g_rankFocusWaitUntil=g_rankFocusDue+240;
    }
    ReleaseSRWLockExclusive(&g_rankFocusLock);
    if(!duplicate&&g_rankCursorLogCount++<80)logSigned("Rankings changed cursor index: ",index);
}
static void rankClearTap(void*self){rankReset(self);if(g_rankClearOrig)g_rankClearOrig(self);}
static void rankInitTap(void*self){rankEnsureOwner(self);if(g_rankInitOrig)g_rankInitOrig(self);}
static void rankListTap(void*self,i32 first,i32 count){rankEnsureOwner(self);if(g_rankListOrig)g_rankListOrig(self,first,count);}
static void rankSelfTap(void*self){rankEnsureOwner(self);if(g_rankSelfOrig)g_rankSelfOrig(self);}

typedef void*(*PFN_RankCharacterFactory)();
typedef void(*PFN_RankCharacterPanel)(void*,i32,void*,const FStringRaw*,u8);
typedef void(*PFN_RankCharacterCursor)(void*,i32,u8);
static PFN_RankCharacterFactory g_rankCharacterFactoryOrig=0;
static PFN_RankCharacterPanel g_rankCharacterPanelOrig=0;
static PFN_RankCharacterCursor g_rankCharacterCursorOrig=0;
static PFN_RankInt g_rankOpenSubMenuOrig=0;
static WCHAR g_rankCharacterLabels[64][512];
static i32 g_rankCharacterCursor=-1;
static u32 g_rankCharacterSpeechGeneration=0;
static void* rankCharacterFactoryTap(){
    AcquireSRWLockExclusive(&g_rankFocusLock);g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankFocusLast[0]=0;ReleaseSRWLockExclusive(&g_rankFocusLock);
    void*result=g_rankCharacterFactoryOrig?g_rankCharacterFactoryOrig():0;
    g_rankCharacterInner=0;g_rankCharacterWidget=0;g_rankCharacterCursor=-1;g_rankCharacterSpeechGeneration=0;
    for(int i=0;i<64;i++)g_rankCharacterLabels[i][0]=0;
    if(result)rd((const u8*)result+0x38,&g_rankCharacterInner);
    if(g_rankFilterLogCount<80){++g_rankFilterLogCount;append("Rankings character popup created.\r\n");}
    return result;
}
static void rankCharacterSpeak(){
    i32 i=g_rankCharacterCursor;
    if(i>=0&&i<64&&g_rankCharacterLabels[i][0]){g_rankCharacterSpeechGeneration=g_globalNativeStopGeneration;queueSpeech(g_rankCharacterLabels[i]);}
}
static void rankCharacterPanelTap(void*self,i32 index,void*texture,const FStringRaw*label,u8 enabled,const u8*owner){
    BOOL ours=owner&&owner==g_rankCharacterInner;
    if(ours){g_rankCharacterWidget=self;if(index>=0&&index<64)rankResolveF(label,g_rankCharacterLabels[index],512);
        if(g_rankFilterLogCount<80){++g_rankFilterLogCount;logSigned("Rankings character popup captured label index: ",index);}}
    if(g_rankCharacterPanelOrig)g_rankCharacterPanelOrig(self,index,texture,label,enabled);
    if(ours&&index==g_rankCharacterCursor)rankCharacterSpeak();
}
static void rankCharacterCursorTap(void*self,i32 index,u8 flag,const u8*owner){
    if(g_rankCharacterCursorOrig)g_rankCharacterCursorOrig(self,index,flag);
    if(!owner||owner!=g_rankCharacterInner)return;
    if(!g_rankCharacterWidget)g_rankCharacterWidget=self;
    if(self!=g_rankCharacterWidget)return;
    if(index==g_rankCharacterCursor&&g_rankCharacterSpeechGeneration==g_globalNativeStopGeneration)return;
    g_rankCharacterCursor=index;
    if(g_rankFilterLogCount<80){++g_rankFilterLogCount;logSigned("Rankings character popup cursor: ",index);}
    rankCharacterSpeak();
}
static void rankOpenSubMenuTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_rankFocusLock);g_rankFocusPending=FALSE;g_rankListFocusActive=FALSE;g_rankFocusLast[0]=0;ReleaseSRWLockExclusive(&g_rankFocusLock);
    rankEnsureOwner(self);g_rankFilterCount=0;g_rankFilterCursor=-1;
    if(g_rankFilterLogCount<80){++g_rankFilterLogCount;logSigned("Rankings opened filter chooser: ",index);}
    if(g_rankOpenSubMenuOrig)g_rankOpenSubMenuOrig(self,index);
}

static BOOL installRankingsCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kRankSites)/sizeof(kRankSites[0]));if(count!=31)return FALSE;
    for(int i=0;i<count;i++){const RankingsSite&s=kRankSites[i];if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){logHex("ERROR: Rankings exact CALL mismatch at RVA ",s.site);return FALSE;}}
    u8*relay=allocRelayPageNear(g_moduleBase+kRankSites[0].site);if(!relay){append("ERROR: Rankings relay allocation failed.\r\n");return FALSE;}
    const void*taps[16]={(const void*)&rankFilter4Tap,(const void*)&rankSubValuesTap,(const void*)&rankSubCursorTap,(const void*)&rankDataNumTap,(const void*)&rankCursorTap,(const void*)&rankClearTap,(const void*)&rankInitTap,(const void*)&rankListTap,(const void*)&rankSelfTap,(const void*)&rankSubmitRowsTap,(const void*)&rankMenuButtonTap,(const void*)&rankMenuCursorTap,(const void*)&rankCharacterFactoryTap,(const void*)&rankCharacterPanelTap,(const void*)&rankCharacterCursorTap,(const void*)&rankOpenSubMenuTap};
    for(int i=0;i<16;i++){
        u8*p=relay+i*0x40;
        if(i==13){
            // Preserve caller stack bool; add native R15 owner as sixth argument.
            static const u8 begin[]={0x48,0x83,0xEC,0x38,0x4C,0x8B,0x54,0x24,0x60,0x4C,0x89,0x54,0x24,0x20,0x4C,0x89,0x7C,0x24,0x28,0x48,0xB8};
            for(unsigned int j=0;j<sizeof(begin);j++)p[j]=begin[j];*(u64*)(p+21)=(u64)taps[i];
            static const u8 end[]={0xFF,0xD0,0x48,0x83,0xC4,0x38,0xC3};
            for(unsigned int j=0;j<sizeof(end);j++)p[29+j]=end[j];
        }else{
            if(i==14){p[0]=0x4C;p[1]=0x8B;p[2]=0xCB;p+=3;} // R9 = RBX native grid owner
            emitAbsJump(p,taps[i]);
        }
    }
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kRankSites[i].site+5,relay+kRankSites[i].hook*0x40)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Rankings relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,16*0x40)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Rankings relay instruction-cache flush failed.\r\n");return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Rankings relay protection failed.\r\n");return FALSE;}
    g_rankFilter4Orig=(PFN_RankFilter4)(g_moduleBase+0x02C97540ULL);g_rankSubValuesOrig=(PFN_RankArray)(g_moduleBase+0x02C977F0ULL);g_rankSubCursorOrig=(PFN_RankInt)(g_moduleBase+0x02C97C80ULL);g_rankDataNumOrig=(PFN_RankInt)(g_moduleBase+0x02C97770ULL);g_rankCursorOrig=(PFN_RankInt)(g_moduleBase+0x02C97C00ULL);g_rankClearOrig=(PFN_RankVoid)(g_moduleBase+0x02C95880ULL);g_rankInitOrig=(PFN_RankVoid)(g_moduleBase+0x02C96C90ULL);g_rankListOrig=(PFN_RankTwoInt)(g_moduleBase+0x02C97E40ULL);g_rankSelfOrig=(PFN_RankVoid)(g_moduleBase+0x02C97ED0ULL);
    g_rankMenuButtonOrig=(PFN_RankMenuButton)(g_moduleBase+0x02C97CC0ULL);g_rankMenuCursorOrig=(PFN_RankInt)(g_moduleBase+0x02C97C40ULL);
    g_rankCharacterFactoryOrig=(PFN_RankCharacterFactory)(g_moduleBase+0x06023920ULL);g_rankCharacterPanelOrig=(PFN_RankCharacterPanel)(g_moduleBase+0x02C77560ULL);g_rankCharacterCursorOrig=(PFN_RankCharacterCursor)(g_moduleBase+0x02C769F0ULL);g_rankOpenSubMenuOrig=(PFN_RankInt)(g_moduleBase+0x02C970E0ULL);
    g_rankSubmitRowsOrig=(PFN_RankSubmitRows)(g_moduleBase+0x02EC2BF0ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kRankSites[i].site,relay+kRankSites[i].hook*0x40)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kRankSites[j].site,g_moduleBase+kRankSites[j].target))restored=FALSE;
        append(restored?"ERROR: Rankings completion install rolled back.\r\n":"ERROR: Rankings completion rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Rankings / Leaderboards completion installed: 31 exact direct CALL sites.\r\n");
    append("Rankings: filter text, visible player names, data count and x-of-y cursor navigation enabled.\r\n");
    append("Ranking visual-only rank/character/platform fields remain intentionally silent.\r\n");
    return TRUE;
}
