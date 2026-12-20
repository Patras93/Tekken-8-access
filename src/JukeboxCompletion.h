// JUKEBOX EXACT TEXT COMPLETION - Polaris Steam build 27234463
//
// SetupBGMList receives a 0x20-byte row array.  The native wrapper copies the
// FString at row +0x08 and five trailing state bytes; only the FString is used.
// SetupBGMSeriesTab receives a 0x28-byte row array with its FString at +0x08.
// SelectBGM(index, active) and SelectSeriesTab(index) provide the exact cursor.

struct JukeboxSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kJukeB00[5]={0xE8,0xAC,0x72,0xDA,0xFC};
static const u8 kJukeB01[5]={0xE8,0x38,0x72,0xDA,0xFC};
static const u8 kJukeB02[5]={0xE8,0x8E,0xD1,0xDA,0xFC};
static const u8 kJukeB03[5]={0xE8,0xFB,0x71,0xDA,0xFC};
static const JukeboxSite kJukeSites[]={
 {0x05EEAE7FULL,0x02C92130ULL,kJukeB00,0}, // SelectBGM(index, active)
 {0x05EEB2F3ULL,0x02C92530ULL,kJukeB01,1}, // SetupBGMList(context, rows)
 {0x05EE559DULL,0x02C92730ULL,kJukeB02,2}, // SetupBGMSeriesTab(rows)
 {0x05EEB0B0ULL,0x02C922B0ULL,kJukeB03,3}  // SelectSeriesTab(index)
};

typedef void(*PFN_JukeSelect)(void*,i32,u8);
typedef void(*PFN_JukeSetup)(void*,const void*,const TArrayRaw*);
typedef void(*PFN_JukeTabs)(void*,const TArrayRaw*);
typedef void(*PFN_JukeIndex)(void*,i32);
static PFN_JukeSelect g_jukeSelectOrig=0;static PFN_JukeSetup g_jukeSetupOrig=0;
static PFN_JukeTabs g_jukeTabsOrig=0;static PFN_JukeIndex g_jukeTabSelectOrig=0;
static WCHAR g_jukeTracks[512][512];static i32 g_jukeTrackCount=0;
static WCHAR g_jukeTabs[128][512];static i32 g_jukeTabCount=0;
static i32 g_jukeLastTrack=-1,g_jukeLastTab=-1;

static void jukeClear(WCHAR rows[][512],i32 cap){for(i32 i=0;i<cap;i++)rows[i][0]=0;}
static BOOL jukeCopyRowText(const u8*row,u64 offset,WCHAR*out){
    WCHAR raw[512];raw[0]=out[0]=0;
    return row&&copyFStringAt(row,offset,raw,512)&&optionsResolve(raw,out,512)&&out[0];
}
static void jukeLoadRows(const TArrayRaw*rows,u64 stride,WCHAR dst[][512],i32 cap,i32*count){
    *count=0;jukeClear(dst,cap);TArrayRaw a;
    if(!rows||!rd(rows,&a)||a.num<0||a.num>cap||a.max<a.num||(a.num&&!a.data))return;
    *count=a.num;for(i32 i=0;i<a.num;i++)jukeCopyRowText((const u8*)a.data+(u64)i*stride,8,dst[i]);
}
static void jukeSelectTap(void*self,i32 index,u8 active){
    if(g_jukeSelectOrig)g_jukeSelectOrig(self,index,active);
    if(!active||index<0||index>=g_jukeTrackCount||!g_jukeTracks[index][0]||g_jukeLastTrack==index)return;
    g_jukeLastTrack=index;queueSpeech(g_jukeTracks[index]);
}
static void jukeSetupTap(void*self,const void*context,const TArrayRaw*rows){
    // Copy before the native wrapper, which owns/copies the supplied arrays.
    jukeLoadRows(rows,0x20,g_jukeTracks,512,&g_jukeTrackCount);g_jukeLastTrack=-1;
    if(g_jukeSetupOrig)g_jukeSetupOrig(self,context,rows);
}
static void jukeTabsTap(void*self,const TArrayRaw*rows){
    jukeLoadRows(rows,0x28,g_jukeTabs,128,&g_jukeTabCount);g_jukeLastTab=-1;
    if(g_jukeTabsOrig)g_jukeTabsOrig(self,rows);
}
static void jukeTabSelectTap(void*self,i32 index){
    if(g_jukeTabSelectOrig)g_jukeTabSelectOrig(self,index);
    if(index<0||index>=g_jukeTabCount||!g_jukeTabs[index][0]||g_jukeLastTab==index)return;
    g_jukeLastTab=index;queueSpeech(g_jukeTabs[index]);
}
static BOOL installJukeboxCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kJukeSites)/sizeof(kJukeSites[0]));
    for(int i=0;i<count;i++)if(!verifyCall(g_moduleBase+kJukeSites[i].site,kJukeSites[i].bytes,g_moduleBase+kJukeSites[i].target)){
        logHex("ERROR: Jukebox exact CALL mismatch at RVA ",kJukeSites[i].site);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kJukeSites[0].site);if(!relay)return FALSE;
    const void*taps[4]={(const void*)&jukeSelectTap,(const void*)&jukeSetupTap,(const void*)&jukeTabsTap,(const void*)&jukeTabSelectTap};
    for(int i=0;i<4;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kJukeSites[i].site+5,relay+kJukeSites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x80)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_jukeSelectOrig=(PFN_JukeSelect)(g_moduleBase+0x02C92130ULL);g_jukeSetupOrig=(PFN_JukeSetup)(g_moduleBase+0x02C92530ULL);
    g_jukeTabsOrig=(PFN_JukeTabs)(g_moduleBase+0x02C92730ULL);g_jukeTabSelectOrig=(PFN_JukeIndex)(g_moduleBase+0x02C922B0ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kJukeSites[i].site,relay+kJukeSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kJukeSites[j].site,g_moduleBase+kJukeSites[j].target))restored=FALSE;
        append(restored?"ERROR: Jukebox install rolled back.\r\n":"ERROR: Jukebox rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Jukebox exact text installed: series tabs and selected BGM names.\r\n");return TRUE;
}
