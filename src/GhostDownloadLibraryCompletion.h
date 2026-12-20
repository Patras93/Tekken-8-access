// Blueprint library route, verified on Polaris Steam build 27234463.
// Capture only calls the game makes. GetDownloadGhost enumerates rows and is
// NOT a focus event: never speak every getter result or select a guessed row.
// The game retains ownership of the output FString, including its destructor.
typedef bool(*PFN_GhostDownloadGet)(i32,FStringRaw*,i32*,i32*,i32*,i64*,bool*);
typedef i32(*PFN_GhostDownloadCount)();
typedef void(*PFN_GhostDownloadTarget)(i32,i32);
static PFN_GhostDownloadGet g_ghostDownloadGetOrig=0;
static PFN_GhostDownloadCount g_ghostDownloadCountOrig=0;
static PFN_GhostDownloadTarget g_ghostDownloadTargetOrig=0;
struct GhostDownloadCachedRow{WCHAR name[512];i32 rank,fighter,power;BOOL valid;};
static GhostDownloadCachedRow g_ghostDownloadRows[128];
static ExtendedLock g_ghostDownloadLibraryLock={0};
static i32 g_ghostDownloadMaximum=0;
static unsigned int g_ghostDownloadGetterLogs=0,g_ghostDownloadTargetLogs=0,g_ghostDownloadCountLogs=0;
static bool ghostDownloadGetTap(i32 index,FStringRaw*name,i32*rank,i32*fighter,i32*power,i64*date,bool*won){
    bool result=g_ghostDownloadGetOrig(index,name,rank,fighter,power,date,won);
    if(index>=0&&index<128){
        GhostDownloadCachedRow row={};
        row.valid=result&&name&&copyFStringAt((const u8*)name,0,row.name,512);
        if(result){if(rank)rd(rank,&row.rank);if(fighter)rd(fighter,&row.fighter);if(power)rd(power,&row.power);}
        AcquireSRWLockExclusive(&g_ghostDownloadLibraryLock);
        g_ghostDownloadRows[index]=row;
        ReleaseSRWLockExclusive(&g_ghostDownloadLibraryLock);
    }
    if(g_ghostDownloadGetterLogs++<12){logN("Ghost Download library GetDownloadGhost index: ",(DWORD)index);logN("Ghost Download library GetDownloadGhost success: ",result?1:0);}
    return result;
}
static i32 ghostDownloadCountTap(){
    i32 result=g_ghostDownloadCountOrig();
    if(g_ghostDownloadCountLogs++<4)logN("Ghost Download library maximum count queried: ",(DWORD)result);
    AcquireSRWLockExclusive(&g_ghostDownloadLibraryLock);
    if(result!=g_ghostDownloadMaximum){
        for(int i=0;i<128;i++)g_ghostDownloadRows[i].valid=FALSE;
        logN("Ghost Download library maximum count changed: ",(DWORD)result);
    }
    g_ghostDownloadMaximum=result;
    ReleaseSRWLockExclusive(&g_ghostDownloadLibraryLock);
    return result;
}
static void ghostDownloadTargetTap(i32 type,i32 index){
    g_ghostDownloadTargetOrig(type,index);
    // This setter stores launch state, not a proved navigation cursor.
    if(g_ghostDownloadTargetLogs++<12){logN("Ghost Download library target type: ",(DWORD)type);logN("Ghost Download library target index: ",(DWORD)index);}
}
static BOOL installGhostDownloadLibraryCompletion(){
    static const u64 sites[3]={0x02C4C09BULL,0x02C4C47CULL,0x02C518B5ULL};
    static const u64 targets[3]={0x02E8F720ULL,0x00B9FD00ULL,0x02EA65B0ULL};
    static const u8 bytes[3][5]={{0xE8,0x80,0x36,0x24,0x00},{0xE8,0x7F,0x38,0xF5,0xFD},{0xE8,0xF6,0x4C,0x25,0x00}};
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i])){logHex("Ghost Download library CALL mismatch: ",sites[i]);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+sites[0]);if(!relay)return FALSE;
    const void*taps[3]={(const void*)&ghostDownloadGetTap,(const void*)&ghostDownloadCountTap,(const void*)&ghostDownloadTargetTap};
    for(int i=0;i<3;i++){emitAbsJump(relay+i*0x20,taps[i]);if(!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x20)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}}
    DWORD old=0;
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_ghostDownloadGetOrig=(PFN_GhostDownloadGet)(g_moduleBase+targets[0]);
    g_ghostDownloadCountOrig=(PFN_GhostDownloadCount)(g_moduleBase+targets[1]);
    g_ghostDownloadTargetOrig=(PFN_GhostDownloadTarget)(g_moduleBase+targets[2]);
    for(int i=0;i<3;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;
        append(restored?"Ghost Download library install rolled back.\r\n":"Ghost Download library rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Ghost Download Blueprint library capture installed: 3 verified CALL sites; focus unproved, no enumeration speech.\r\n");
    return TRUE;
}
