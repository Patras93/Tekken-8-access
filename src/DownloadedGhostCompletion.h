// DOWNLOADED GHOST LIST COMPLETION
// Exact fixed CALL hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// This is the real UPolarisGhostDownloadListSelect path.  It is separate from
// UPolarisUMGGhostVsGhostSelect::SetGhostList, which only belongs to the
// Ghost-vs-Ghost opponent selector.
//
// Safe text carried by the native calls:
// - AddElement(24-byte native record): row count only; no guessed text,
// - SetOnlineId(int,FString) is owned by OnlineCompletion; never patched twice,
// - SetShogoText(index,FString): exact selected title/rank text.

struct DownloadedGhostSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kDownloadedGhostB00[5]={0xE8,0x5C,0xF0,0xDB,0xFC};
static const u8 kDownloadedGhostB01[5]={0xE8,0x0D,0x22,0xDD,0xFC};
static const u8 kDownloadedGhostB03[5]={0xE8,0xCF,0xEA,0xDA,0xFC};
static const u8 kDownloadedGhostB04[5]={0xE8,0x94,0xEA,0xDA,0xFC};
static const DownloadedGhostSite kDownloadedGhostSites[]={
    {0x05EB66CFULL,0x02C75730ULL,kDownloadedGhostB00,0}, // AddElement
    {0x05EA374EULL,0x02C75960ULL,kDownloadedGhostB01,1}, // GetCursor
    {0x05EC869CULL,0x02C77170ULL,kDownloadedGhostB03,2}, // SetShogoText A
    {0x05EC86D7ULL,0x02C77170ULL,kDownloadedGhostB04,2}  // SetShogoText B
};

struct DownloadedGhostRecord{u64 fields[3];};
typedef i32(*PFN_DownloadedGhostAdd)(void*,const DownloadedGhostRecord*);
typedef i32(*PFN_DownloadedGhostCursor)(void*);
typedef void(*PFN_DownloadedGhostShogo)(void*,i32,const FStringRaw*);
static PFN_DownloadedGhostAdd g_downloadedGhostAddOrig=0;
static PFN_DownloadedGhostCursor g_downloadedGhostCursorOrig=0;
static PFN_DownloadedGhostShogo g_downloadedGhostShogoOrig=0;
static void*g_downloadedGhostOwner=0;
static DownloadedGhostRecord g_downloadedGhostFirstRecord;
static i32 g_downloadedGhostRowCount=0,g_downloadedGhostLastCursor=-1;
static ExtendedLock g_downloadedGhostSpeechLock={0};
struct DownloadedGhostPending{void*owner;i32 field;WCHAR text[512];u64 seen;BOOL pending;};
static DownloadedGhostPending g_downloadedGhostPending[3];
static u64 g_downloadedGhostSpeechDue=0;
static void downloadedGhostCapture(void*self,i32 field,const WCHAR*text){
    if(!self||!text||!text[0])return;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_downloadedGhostSpeechLock);
    int slot=field==-1?0:(field==0?1:2);
    DownloadedGhostPending&e=g_downloadedGhostPending[slot];
    if(e.owner!=self||e.field!=field||!extendedEqual(e.text,text)||now-e.seen>=1000ULL){
        e.owner=self;e.field=field;copyW(e.text,512,text);e.seen=now;e.pending=TRUE;
        if(!g_downloadedGhostSpeechDue)g_downloadedGhostSpeechDue=now+60ULL;
    }
    ReleaseSRWLockExclusive(&g_downloadedGhostSpeechLock);
}
// Called after the native Stop fence. Entry callbacks remain pending while
// StopSpeaking settles, instead of being consumed and then discarded.
static void downloadedGhostDrain(WCHAR*out,int cap){
    const u64 now=GetTickCount64();
    if(!out||cap<2||now<g_globalNativeStopFenceUntil)return;
    AcquireSRWLockExclusive(&g_downloadedGhostSpeechLock);
    if(g_downloadedGhostSpeechDue&&now>=g_downloadedGhostSpeechDue){
        for(int i=0;i<3;i++){
            DownloadedGhostPending&e=g_downloadedGhostPending[i];
            if(e.pending){
                if(now-e.seen<1500ULL&&!extendedEqual(out,e.text))extendedAppend(out,cap,e.text);
                e.pending=FALSE;
            }
        }
        g_downloadedGhostSpeechDue=0;
    }
    ReleaseSRWLockExclusive(&g_downloadedGhostSpeechLock);
}

static i32 downloadedGhostAddTap(void*self,const DownloadedGhostRecord*record){
    DownloadedGhostRecord captured;BOOL valid=record&&rd(record,&captured);
    i32 result=g_downloadedGhostAddOrig?g_downloadedGhostAddOrig(self,record):0;
    if(g_downloadedGhostOwner!=self){g_downloadedGhostOwner=self;g_downloadedGhostRowCount=0;g_downloadedGhostLastCursor=-1;}
    // This callback carries opaque scalar metadata, not an FString.
    // Reappearance of the identical first native record marks a rebuild.
    if(valid&&g_downloadedGhostRowCount>0&&captured.fields[0]==g_downloadedGhostFirstRecord.fields[0]&&captured.fields[1]==g_downloadedGhostFirstRecord.fields[1]&&captured.fields[2]==g_downloadedGhostFirstRecord.fields[2]){g_downloadedGhostRowCount=0;g_downloadedGhostLastCursor=-1;}
    if(valid&&g_downloadedGhostRowCount==0)g_downloadedGhostFirstRecord=captured;
    if(valid&&g_downloadedGhostRowCount<128)g_downloadedGhostRowCount++;
    if(g_downloadedGhostRowCount<=3)logN("Downloaded Ghost AddElement record count: ",(DWORD)g_downloadedGhostRowCount);
    return result;
}
static i32 downloadedGhostCursorTap(void*self){
    i32 index=g_downloadedGhostCursorOrig?g_downloadedGhostCursorOrig(self):-1;
    if(self==g_downloadedGhostOwner&&index>=0&&index<128){
        WCHAR out[128];out[0]=0;unsigned int p=0;
        static const WCHAR prefix[]={ 'P','o','b','r','a','n','e',' ','d','u','c','h','y',':',' ',0};
        p=optionsAppendW(out,128,p,prefix);p=optionsAppendUInt(out,128,p,(unsigned int)(index+1));
        if(index!=g_downloadedGhostLastCursor)logN("Downloaded Ghost cursor captured: ",(DWORD)index);
        g_downloadedGhostLastCursor=index;downloadedGhostCapture(self,-1,out);
    }
    return index;
}

static void downloadedGhostShogoTap(void*self,i32 index,const FStringRaw*text){
    // Blueprint/native setters can consume or replace the caller's FString.
    // Own the text before forwarding, then enqueue in the resulting Stop
    // generation so the setter cannot erase this field's new utterance.
    WCHAR snapshot[512];snapshot[0]=0;
    BOOL copied=text&&copyFStringAt((const u8*)text,0,snapshot,512);
    if(g_downloadedGhostShogoOrig)g_downloadedGhostShogoOrig(self,index,text);
    if(copied){
        WCHAR resolved[512];resolved[0]=0;
        if(optionsResolve(snapshot,resolved,512))downloadedGhostCapture(self,index,resolved);
    }
}

static BOOL installDownloadedGhostCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kDownloadedGhostSites)/sizeof(kDownloadedGhostSites[0]));
    if(count!=4)return FALSE;
    for(int i=0;i<count;i++){
        const DownloadedGhostSite&s=kDownloadedGhostSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Downloaded Ghost exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kDownloadedGhostSites[0].site);
    if(!relay){append("ERROR: Downloaded Ghost relay allocation failed.\r\n");return FALSE;}
    const void*taps[3]={(const void*)&downloadedGhostAddTap,(const void*)&downloadedGhostCursorTap,(const void*)&downloadedGhostShogoTap};
    for(int i=0;i<3;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kDownloadedGhostSites[i].site+5,relay+kDownloadedGhostSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Downloaded Ghost relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,3*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Downloaded Ghost relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Downloaded Ghost relay protection failed.\r\n");return FALSE;
    }
    g_downloadedGhostAddOrig=(PFN_DownloadedGhostAdd)(g_moduleBase+0x02C75730ULL);
    g_downloadedGhostCursorOrig=(PFN_DownloadedGhostCursor)(g_moduleBase+0x02C75960ULL);
    g_downloadedGhostShogoOrig=(PFN_DownloadedGhostShogo)(g_moduleBase+0x02C77170ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kDownloadedGhostSites[i].site,relay+kDownloadedGhostSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kDownloadedGhostSites[j].site,g_moduleBase+kDownloadedGhostSites[j].target))restored=FALSE;
        append(restored?"ERROR: Downloaded Ghost completion install rolled back.\r\n":"ERROR: Downloaded Ghost rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Downloaded Ghost list completion installed: 4 unique exact CALL sites; OnlineCompletion owns Online ID.\r\n");
    append("Downloaded Ghost: native position and exact title text enabled; record payload is not text.\r\n");
    return TRUE;
}

