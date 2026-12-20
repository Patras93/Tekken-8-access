// v1.8.49-preview ARCADE QUEST TAM THIRD-PANEL OWNERSHIP SPLIT
//
// The preserved Polaris Steam build 27234463 Practice static map contains a small Button3
// caller subset in the same 0x05E6/0x05E7 native region already split for
// Arcade Quest Button1 (Task/TaskList) and Button2 (detail). Earlier builds
// patched these sites through the generic Practice layer solely because the
// generated UMG event-body targets are shared.
//
// v1.8.49 transfers ONLY the exact Button3 sites below into a dedicated
// Arcade Quest/TAM third-panel reader:
//   0x05EB8CB6 -> AddButton3Data    0x02CAABE0
//   0x05EB8B92 -> ClearButton3Data  0x02CAAFA0
//   0x05EB8D37 -> ClearButton3Data  0x02CAAFA0
//   0x05EAF316 -> SetCursorButton3  0x02CAC1C0
//
// No new patch-site RVA is introduced: all four addresses were already part
// of the preserved exact-call inventory and are removed from Practice before
// this module owns them. Runtime verifyCall still checks bytes + rel32 target.
//
// IMPORTANT semantic policy:
// - The UI class catalog proves TAMMission/TAMBuddyMemo/TAMTelop exist, but the
//   preserved source package does not contain enough direct caller-to-class
//   evidence to label this Button3 panel as one of those names safely.
// - Therefore speech uses only exact FString row text + native cursor index.
// - No invented "Mission", "Buddy", icon, state or completion semantics.
// - No single-row auto-read; only an actual native cursor selects speech.
// - TEXT_* is resolved through the embedded game localization table.

static const u64 kAQPanel3AddCallRva=0x05EB8CB6ULL;
static const u64 kAQPanel3ClearCallRvas[2]={0x05EB8B92ULL,0x05EB8D37ULL};
static const u64 kAQPanel3CursorCallRva=0x05EAF316ULL;
static const u64 kAQPanel3AddRva=0x02CAABE0ULL;
static const u64 kAQPanel3ClearRva=0x02CAAFA0ULL;
static const u64 kAQPanel3CursorRva=0x02CAC1C0ULL;
static const u8 kAQPanel3AddBytes[5]={0xE8,0x25,0x1F,0xDF,0xFC};
static const u8 kAQPanel3ClearBytes[2][5]={{0xE8,0x09,0x24,0xDF,0xFC},{0xE8,0x64,0x22,0xDF,0xFC}};
static const u8 kAQPanel3CursorBytes[5]={0xE8,0xA5,0xCE,0xDF,0xFC};

static PFN_PracticeAdd3 g_aqPanel3OrigAdd=0;
static PFN_PracticeClear g_aqPanel3OrigClear=0;
static PFN_PracticeCursor g_aqPanel3OrigCursor=0;

#define AQ_PANEL3_CONTEXTS 8
#define AQ_PANEL3_ROWS 64
#define AQ_PANEL3_TEXT 512
struct AQPanel3Context{
    void*self;
    u32 stamp;
    i32 count;
    i32 cursor;
    WCHAR rows[AQ_PANEL3_ROWS][AQ_PANEL3_TEXT];
    WCHAR last[1024];
    i32 lastIndex;
};
static AQPanel3Context g_aqPanel3[AQ_PANEL3_CONTEXTS]={0};
static u32 g_aqPanel3Stamp=0;
static ExtendedLock g_aqPanel3Lock={0};

static AQPanel3Context* aqPanel3ContextLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<AQ_PANEL3_CONTEXTS;i++)if(g_aqPanel3[i].self==self){
        g_aqPanel3[i].stamp=++g_aqPanel3Stamp;return &g_aqPanel3[i];
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<AQ_PANEL3_CONTEXTS;i++)if(!g_aqPanel3[i].self){slot=i;break;}
    if(slot<0){
        u32 best=0xFFFFFFFFU;
        for(int i=0;i<AQ_PANEL3_CONTEXTS;i++)if(g_aqPanel3[i].stamp<best){best=g_aqPanel3[i].stamp;slot=i;}
    }
    AQPanel3Context*c=&g_aqPanel3[slot];
    c->self=self;c->stamp=++g_aqPanel3Stamp;c->count=0;c->cursor=-1;c->last[0]=0;c->lastIndex=-1;
    for(int r=0;r<AQ_PANEL3_ROWS;r++)c->rows[r][0]=0;
    return c;
}
static void aqPanel3SpeakLocked(AQPanel3Context*c){
    if(!c||c->cursor<0||c->cursor>=c->count||c->cursor>=AQ_PANEL3_ROWS)return;
    WCHAR text[1024];text[0]=0;
    if(!arcadeQuestTaskResolve(c->rows[c->cursor],text,1024)||!text[0])return;
    if(c->lastIndex==c->cursor&&arcadeQuestTaskEq(c->last,text))return;
    copyW(c->last,1024,text);c->lastIndex=c->cursor;queueSpeech(text);
}
static void aqPanel3AddTap(void*self,const FStringRaw*t,i32 a,u8 b,u8 c){
    WCHAR raw[AQ_PANEL3_TEXT];raw[0]=0;if(t)practiceCopyFString(t,raw,AQ_PANEL3_TEXT);
    AcquireSRWLockExclusive(&g_aqPanel3Lock);
    AQPanel3Context*ctx=aqPanel3ContextLocked(self,TRUE);
    if(ctx&&ctx->count<AQ_PANEL3_ROWS){
        int i=ctx->count++;copyW(ctx->rows[i],AQ_PANEL3_TEXT,raw);
        if(ctx->cursor==i)aqPanel3SpeakLocked(ctx);
    }
    ReleaseSRWLockExclusive(&g_aqPanel3Lock);
    if(g_aqPanel3OrigAdd)g_aqPanel3OrigAdd(self,t,a,b,c);
}
static void aqPanel3ClearTap(void*self){
    AcquireSRWLockExclusive(&g_aqPanel3Lock);
    AQPanel3Context*ctx=aqPanel3ContextLocked(self,TRUE);
    if(ctx){ctx->count=0;ctx->cursor=-1;ctx->last[0]=0;ctx->lastIndex=-1;for(int r=0;r<AQ_PANEL3_ROWS;r++)ctx->rows[r][0]=0;}
    ReleaseSRWLockExclusive(&g_aqPanel3Lock);
    if(g_aqPanel3OrigClear)g_aqPanel3OrigClear(self);
}
static void aqPanel3CursorTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_aqPanel3Lock);
    AQPanel3Context*ctx=aqPanel3ContextLocked(self,TRUE);
    if(ctx){if(ctx->cursor!=index){ctx->last[0]=0;ctx->lastIndex=-1;}ctx->cursor=index;aqPanel3SpeakLocked(ctx);}
    ReleaseSRWLockExclusive(&g_aqPanel3Lock);
    if(g_aqPanel3OrigCursor)g_aqPanel3OrigCursor(self,index);
}
static BOOL installArcadeQuestPanel3Completion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kAQPanel3AddCallRva,kAQPanel3AddBytes,g_moduleBase+kAQPanel3AddRva)){
        logHex("ERROR: Arcade Quest TAM panel3 AddButton3Data CALL mismatch at RVA ",kAQPanel3AddCallRva);return FALSE;
    }
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+kAQPanel3ClearCallRvas[i],kAQPanel3ClearBytes[i],g_moduleBase+kAQPanel3ClearRva)){
        logHex("ERROR: Arcade Quest TAM panel3 ClearButton3Data CALL mismatch at RVA ",kAQPanel3ClearCallRvas[i]);return FALSE;
    }
    if(!verifyCall(g_moduleBase+kAQPanel3CursorCallRva,kAQPanel3CursorBytes,g_moduleBase+kAQPanel3CursorRva)){
        logHex("ERROR: Arcade Quest TAM panel3 SetCursorButton3 CALL mismatch at RVA ",kAQPanel3CursorCallRva);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kAQPanel3CursorCallRva);
    if(!relay){append("ERROR: Arcade Quest TAM panel3 relay allocation failed.\r\n");return FALSE;}
    u8*rAdd=relay+0x00,*rClear=relay+0x20,*rCursor=relay+0x40;
    emitAbsJump(rAdd,(const void*)&aqPanel3AddTap);emitAbsJump(rClear,(const void*)&aqPanel3ClearTap);emitAbsJump(rCursor,(const void*)&aqPanel3CursorTap);
    if(!rel32Fits(g_moduleBase+kAQPanel3AddCallRva+5,rAdd)||
       !rel32Fits(g_moduleBase+kAQPanel3ClearCallRvas[0]+5,rClear)||
       !rel32Fits(g_moduleBase+kAQPanel3ClearCallRvas[1]+5,rClear)||
       !rel32Fits(g_moduleBase+kAQPanel3CursorCallRva+5,rCursor)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM panel3 relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM panel3 relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAM panel3 relay protection failed.\r\n");return FALSE;
    }
    g_aqPanel3OrigAdd=(PFN_PracticeAdd3)(g_moduleBase+kAQPanel3AddRva);
    g_aqPanel3OrigClear=(PFN_PracticeClear)(g_moduleBase+kAQPanel3ClearRva);
    g_aqPanel3OrigCursor=(PFN_PracticeCursor)(g_moduleBase+kAQPanel3CursorRva);
    if(!patchCall(g_moduleBase+kAQPanel3AddCallRva,rAdd))return FALSE;
    for(int i=0;i<2;i++)if(!patchCall(g_moduleBase+kAQPanel3ClearCallRvas[i],rClear))return FALSE;
    if(!patchCall(g_moduleBase+kAQPanel3CursorCallRva,rCursor))return FALSE;
    append("Arcade Quest TAM third-panel exact Button3 row + native cursor channel installed.\r\n");
    append("Arcade Quest TAM third-panel: class label intentionally unguessed; exact game text only.\r\n");
    return TRUE;
}
