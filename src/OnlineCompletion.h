// v1.8.24 ONLINE COMPLETION
// Static-only hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
// No runtime UObject/FName/widget discovery and no guessed labels.

static const u64 kOnlineSessionListRva=0x02CBA5A0ULL;
static const u64 kOnlineSessionListCall=0x05F61B10ULL;
static const u8  kOnlineSessionListBytes[5]={0xE8,0x8B,0x8A,0xD5,0xFC};
static const u64 kOnlineTabRva=0x02CBA930ULL;
static const u64 kOnlineTabCall=0x05E3A29AULL;
static const u8  kOnlineTabBytes[5]={0xE8,0x91,0x06,0xE8,0xFC};
static const u64 kOnlineRemovePlayerRva=0x02CA7B80ULL;
static const u64 kOnlineRemovePlayerCall=0x05F6FFAEULL;
static const u8  kOnlineRemovePlayerBytes[5]={0xE8,0xCD,0x7B,0xD3,0xFC};
static const u64 kOnlineIdRva=0x02C76E90ULL;
static const u64 kOnlineIdCall=0x05EC93E6ULL;
static const u8  kOnlineIdBytes[5]={0xE8,0xA5,0xDA,0xDA,0xFC};

typedef void(*PFN_OnlineSessionList)(void*,const TArrayRaw*);
typedef void(*PFN_OnlineText)(void*,const FStringRaw*);
typedef void(*PFN_OnlineId)(void*,i32,const FStringRaw*);
static PFN_OnlineSessionList g_onlineSessionList=0;
static PFN_OnlineText g_onlineTab=0,g_onlineRemovePlayer=0;
static PFN_OnlineId g_onlineId=0;

static BOOL onlineSameText(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;int i=0;for(;a[i]&&b[i]&&i<511;i++)if(a[i]!=b[i])return FALSE;return a[i]==b[i];
}
static void onlineAppendUnique(WCHAR*out,int cap,const WCHAR*part,WCHAR seen[][512],int*seenCount){
    if(!part||!part[0]||!seenCount)return;
    for(int i=0;i<*seenCount;i++)if(onlineSameText(seen[i],part))return;
    if(*seenCount<16){copyW(seen[*seenCount],512,part);(*seenCount)++;}
    extendedAppend(out,cap,part);
}
static void sessionSearchBeginList(i32 count);
static void onlineSessionListTap(void*self,const TArrayRaw*rows){
 TArrayRaw a={0,0,0};i32 count=-1;
 if(rows&&rd(rows,&a)&&a.num>=0&&a.num<=4096&&a.max>=a.num&&(!a.num||a.data))count=a.num;
 // Keep only the proven array count. Actual rendered row fields are captured
 // separately, before setters consume strings, and spoken on real selection.
 sessionSearchBeginList(count);
 PFN_OnlineSessionList f=g_onlineSessionList;if(f)f(self,rows);
}
static void onlineTabTap(void*self,const FStringRaw*text){PFN_OnlineText f=g_onlineTab;if(f)f(self,text);optionsSpeakDirectText(text,"Online tab speech.\r\n");}
static void onlineRemovePlayerTap(void*self,const FStringRaw*text){PFN_OnlineText f=g_onlineRemovePlayer;if(f)f(self,text);optionsSpeakDirectText(text,"Online removed-player speech.\r\n");}
static void onlineIdTap(void*self,i32 index,const FStringRaw*text){
    WCHAR snapshot[512];snapshot[0]=0;
    BOOL copied=text&&copyFStringAt((const u8*)text,0,snapshot,512);
    PFN_OnlineId f=g_onlineId;if(f)f(self,index,text);
    // This shared call also supplies Downloaded Ghosts. Keep an owned copy
    // across the setter and queue after its native StopSpeaking event.
    if(copied){
        i32 count=(i32)wlen16(snapshot)+1;FStringRaw owned={snapshot,count,count};
        optionsSpeakDirectText(&owned,"Online ID speech.\r\n");
    }
}

static BOOL installOnlineCompletion(){
    struct Site{u64 site,target;const u8*bytes;const void*tap;};
    const Site s[]={
        {kOnlineSessionListCall,kOnlineSessionListRva,kOnlineSessionListBytes,(const void*)&onlineSessionListTap},
        {kOnlineTabCall,kOnlineTabRva,kOnlineTabBytes,(const void*)&onlineTabTap},
        {kOnlineRemovePlayerCall,kOnlineRemovePlayerRva,kOnlineRemovePlayerBytes,(const void*)&onlineRemovePlayerTap},
        {kOnlineIdCall,kOnlineIdRva,kOnlineIdBytes,(const void*)&onlineIdTap}
    };
    for(int i=0;i<4;i++)if(!verifyCall(g_moduleBase+s[i].site,s[i].bytes,g_moduleBase+s[i].target)){
        append("ERROR: Online completion exact CALL mismatch; no Online patch applied.\r\n");return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+s[0].site);if(!relay)return FALSE;
    for(int i=0;i<4;i++)emitAbsJump(relay+i*0x20,s[i].tap);
    FlushInstructionCache(GetCurrentProcess(),relay,0xA0);DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old))return FALSE;
    for(int i=0;i<4;i++)if(!rel32Fits(g_moduleBase+s[i].site+5,relay+i*0x20))return FALSE;
    g_onlineSessionList=(PFN_OnlineSessionList)(g_moduleBase+kOnlineSessionListRva);
    g_onlineTab=(PFN_OnlineText)(g_moduleBase+kOnlineTabRva);
    g_onlineRemovePlayer=(PFN_OnlineText)(g_moduleBase+kOnlineRemovePlayerRva);
    g_onlineId=(PFN_OnlineId)(g_moduleBase+kOnlineIdRva);
    for(int i=0;i<4;i++)if(!patchCall(g_moduleBase+s[i].site,relay+i*0x20))return FALSE;
    append("Online completion channel installed: session records + tab + online ID + removed player.\r\n");
    append("Online SetTitle/SetSessionName/SetChoosePlayerText remain handled by ExtendedText; matchmaking values remain handled by SelectValueDialog.\r\n");
    return TRUE;
}
