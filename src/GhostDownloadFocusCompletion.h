#pragma once
// Polaris Steam build 27234463; assets WBP_UI_Ghost_DLlist ExecuteUbergraph export 45.
// OnButtonSelect enters at 0x60E. Its Anim_Hover PlayAnimation returns to
// bytecode 0xA56. DownloadGhostIndex is the resolved property at 0xD0 in
// the SAME script (Finished uses it at 0xCF). No runtime object scanning.
// Layout proof: work/GHOST_FOCUS_VM_LAYOUT_PROOF.txt, ghost_vm_decode.py.
static unsigned int g_ghostDownloadFocusAttempts=0,g_ghostDownloadFocusMatches=0;
static BOOL profileGhostFocusedText(void*widget,i32 index,WCHAR*out,int cap);
static BOOL profileGhostDiscoverFocusProperties(void*widget,const void*frame);

static BOOL ghostFocusBytes(const u8*script,unsigned int offset,const u8*expected,unsigned int count){
    for(unsigned int i=0;i<count;i++){u8 value=0;if(!rd(script+offset+i,&value)||value!=expected[i])return FALSE;}
    return TRUE;
}
static BOOL ghostFocusProperty(void*widget,const void*property,i32*offset,const void**ownerOut){
    if(!widget||!property||!offset)return FALSE;
    const u8*owner=0;const u8*widgetClass=0;const u8*const*types=0;
    i32 ownerIndex=-1,classIndex=-1,arrayDim=0,elementSize=0;
    if(!rd((const u8*)property+0x10,&owner)||!owner||
       !rd((const u8*)widget+0x10,&widgetClass)||!widgetClass||
       !rd(owner+0x38,&ownerIndex)||ownerIndex<0||ownerIndex>4096||
       !rd(widgetClass+0x38,&classIndex)||classIndex<ownerIndex||classIndex>4096||
       !rd(widgetClass+0x30,&types)||!types)return FALSE;
    const u8*entry=0;
    if(!rd(types+ownerIndex,&entry)||entry!=owner+0x30)return FALSE;
    // These offsets are established by the native property evaluators. Size
    // checks prevent an array/oversized value from becoming a scalar cursor.
    if(!rd((const u8*)property+0x38,&arrayDim)||arrayDim!=1||
       !rd((const u8*)property+0x3C,&elementSize)||elementSize<=0||elementSize>16||
       !rd((const u8*)property+0x4C,offset)||*offset<0x28||*offset>0x100000)return FALSE;
    if(ownerOut)*ownerOut=owner;
    return TRUE;
}
static BOOL ghostDownloadFocusIndex(void*widget,void*animation,const void*frame,i32*index){
    if(!widget||!animation||!frame||!index)return FALSE;
    const u8*code=0;
    if(!rd((const u8*)frame+0x20,&code)||(u64)code<0xA56ULL)return FALSE;
    const u8*script=(const u8*)((u64)code-0xA56ULL);
    static const u8 launch[]={0x1D,2,0,0,0,0x01};
    static const u8 entryJump[]={0x06,0xBA,0x0E,0,0,0x0F};
    static const u8 hoverArgs[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16,0x14};
    static const u8 opLaunch[]={0x68},opEnd[]={0x16},opCall[]={0x1C},opInstance[]={0x01};
    if(!ghostFocusBytes(script,0xC1,opLaunch,1)||!ghostFocusBytes(script,0xCA,launch,sizeof(launch))||
       !ghostFocusBytes(script,0xD8,opEnd,1)||!ghostFocusBytes(script,0x609,entryJump,sizeof(entryJump))||
       !ghostFocusBytes(script,0xA31,opCall,1)||!ghostFocusBytes(script,0xA3A,opInstance,1)||
       !ghostFocusBytes(script,0xA43,hoverArgs,sizeof(hoverArgs)))return FALSE;
    const void*indexProperty=0;const void*animationProperty=0;
    if(!rd(script+0xD0,&indexProperty)||!rd(script+0xA3B,&animationProperty))return FALSE;
    i32 indexOffset=0,animationOffset=0,indexSize=0,animationSize=0;const void*indexOwner=0;const void*animationOwner=0;
    if(!ghostFocusProperty(widget,indexProperty,&indexOffset,&indexOwner)||
       !ghostFocusProperty(widget,animationProperty,&animationOffset,&animationOwner)||indexOwner!=animationOwner||
       !rd((const u8*)indexProperty+0x3C,&indexSize)||indexSize!=4||
       !rd((const u8*)animationProperty+0x3C,&animationSize)||animationSize!=8)return FALSE;
    void*actualAnimation=0;
    if(!rd((const u8*)widget+animationOffset,&actualAnimation)||actualAnimation!=animation||
       !rd((const u8*)widget+indexOffset,index)||*index<0||*index>=128)return FALSE;
    return TRUE;
}
static void loungeJoinRowFocusObserve(void*widget,const void*frame,void*animation);
static void loungeJoinTabFocusObserve(void*widget,const void*frame,void*animation);
static void lobbyRegionFocusObserve(void*widget,const void*frame,void*animation);
static void lobbySalonFocusObserve(void*widget,const void*frame,void*animation);
static void sessionSearchFocusObserve(void*widget,const void*frame,void*animation);
static void roomChatFocusObserve(void*widget,const void*frame,void*animation);
static void communitySearchFocusObserve(void*widget,const void*frame,void*animation);
static void lobbyPauseTabsFocusObserve(void*widget,const void*frame,void*animation);
static void customizationFocusObserve(void*,const void*,void*);
static void lobbyHelpFocusObserve(void*,const void*,void*);
static void lobbyPauseRowsFocusObserve(void*widget,const void*frame,void*animation);
static void pauseMenuFocusObserve(void*widget,const void*frame,void*animation);
static void nextOpponentFocusObserve(void*widget,const void*frame,void*animation);
static void ghostDownloadFocusObserve(void*widget,const void*frame,void*animation){
    roomChatFocusObserve(widget,frame,animation);
    communitySearchFocusObserve(widget,frame,animation);
    lobbyPauseTabsFocusObserve(widget,frame,animation);
    lobbyPauseRowsFocusObserve(widget,frame,animation);
    lobbyHelpFocusObserve(widget,frame,animation);
    customizationFocusObserve(widget,frame,animation);
    pauseMenuFocusObserve(widget,frame,animation);
    nextOpponentFocusObserve(widget,frame,animation);
    loungeJoinRowFocusObserve(widget,frame,animation);
    loungeJoinTabFocusObserve(widget,frame,animation);
    lobbyRegionFocusObserve(widget,frame,animation);
    lobbySalonFocusObserve(widget,frame,animation);
    sessionSearchFocusObserve(widget,frame,animation);
    i32 index=-1;BOOL match=ghostDownloadFocusIndex(widget,animation,frame,&index);
    if(g_ghostDownloadFocusAttempts++<8)logN("Ghost Download focus fingerprint match: ",match?1:0);
    if(!match)return;
    profileGhostDiscoverFocusProperties(widget,frame);
    WCHAR actual[896]={0};
    if(profileGhostFocusedText(widget,index,actual,896)){
        downloadedGhostCapture(widget,-1,actual);return;
    }
    // Global downloaded-library row indexes also occur in other players'
    // profile lists. Never substitute a stale local row for this widget.
    if(g_ghostDownloadFocusMatches++<32)logN("Ghost Download actual widget fields unavailable index: ",(DWORD)index);
    return;
}

// CALL enters with RSP%16 == 8. Allocate 0xC8 to align the observer call;
// reserve shadow space, save every volatile GPR and XMM0..5, restore the
// original RSP (including the native stack arguments), then tail-jump.
static unsigned int ghostFocusEmitRelay(u8*out,const void*observer,const void*original){
    unsigned int p=0;
    const u8 sub[]={0x48,0x81,0xEC,0xC8,0,0,0};for(unsigned int i=0;i<sizeof(sub);i++)out[p++]=sub[i];
    const u8 regs[7]={0,1,2,0,1,2,3};
    for(int i=0;i<7;i++){out[p++]=(i<3?0x48:0x4C);out[p++]=0x89;out[p++]=(u8)(0x44+(regs[i]<<3));out[p++]=0x24;out[p++]=(u8)(0x20+i*8);}
    for(int i=0;i<6;i++){out[p++]=0x0F;out[p++]=0x11;out[p++]=(u8)(0x84+(i<<3));out[p++]=0x24;u32 off=0x60+i*16;for(int j=0;j<4;j++)out[p++]=(u8)(off>>(j*8));}
    // Original RDX is the animation; observer args are widget, frame, animation.
    out[p++]=0x49;out[p++]=0x89;out[p++]=0xD0; // mov r8,rdx
    out[p++]=0x48;out[p++]=0x89;out[p++]=0xDA; // mov rdx,rbx
    out[p++]=0x48;out[p++]=0xB8;u64 address=(u64)observer;for(int i=0;i<8;i++)out[p++]=(u8)(address>>(i*8));out[p++]=0xFF;out[p++]=0xD0;
    for(int i=0;i<6;i++){out[p++]=0x0F;out[p++]=0x10;out[p++]=(u8)(0x84+(i<<3));out[p++]=0x24;u32 off=0x60+i*16;for(int j=0;j<4;j++)out[p++]=(u8)(off>>(j*8));}
    for(int i=0;i<7;i++){out[p++]=(i<3?0x48:0x4C);out[p++]=0x8B;out[p++]=(u8)(0x44+(regs[i]<<3));out[p++]=0x24;out[p++]=(u8)(0x20+i*8);}
    const u8 add[]={0x48,0x81,0xC4,0xC8,0,0,0};for(unsigned int i=0;i<sizeof(add);i++)out[p++]=add[i];
    // RIP-indirect jump preserves restored RAX; emitAbsJump uses RAX.
    out[p++]=0xFF;out[p++]=0x25;for(int i=0;i<4;i++)out[p++]=0;
    address=(u64)original;for(int i=0;i<8;i++)out[p++]=(u8)(address>>(i*8));return p;
}
static BOOL installGhostDownloadFocusCompletion(){
    const u64 site=0x0489567CULL,target=0x048853A0ULL;static const u8 bytes[5]={0xE8,0x1F,0xFD,0xFE,0xFF};
    if(!g_moduleBase||!verifyCall(g_moduleBase+site,bytes,g_moduleBase+target))return FALSE;
    u8*relay=allocRelayPageNear(g_moduleBase+site);if(!relay)return FALSE;
    unsigned int size=ghostFocusEmitRelay(relay,(const void*)&ghostDownloadFocusObserve,g_moduleBase+target);DWORD old=0;
    if(size>0x1000||!rel32Fits(g_moduleBase+site+5,relay)||!FlushInstructionCache(GetCurrentProcess(),relay,size)||
       !VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    if(!patchCall(g_moduleBase+site,relay)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    append("Ghost Download focus installed: exact DLlist OnButtonSelect bytecode, validated DownloadGhostIndex, deferred cached name.\r\n");
    return TRUE;
}

