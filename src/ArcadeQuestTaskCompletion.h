// v1.8.46 ARCADE QUEST / TAM TASK + TASK LIST COMPLETION
//
// Polaris Steam build 27234463 uses the shared UPolarisUMGPracticeMenu Button1 event bodies
// inside the Arcade Quest/TAM native caller region.  Earlier builds grouped the
// 0x05E6... callsites with Practice merely because they share the generated
// wrapper targets.  v1.8.46 corrects ownership without introducing any new
// patch-site RVA:
//
//   0x05EB5DE9 -> AddButton1Data    0x02CAA9E0  (FString + flag)
//   0x05EB5C69 -> ClearButton1Data  0x02CAAF20
//   0x05EB4730 -> SetCursorButton1  0x02CAC140  (int32 index)
//
// The exact CALL bytes/targets are preserved from the audited Polaris Steam build 27234463
// Practice static map.  installArcadeQuestTaskCompletion verifies all three at
// runtime before patching.  Practice no longer patches these three sites, so
// there is no double hook.
//
// Accessibility policy:
// - Add caches the exact game-provided FString; it does not speak list rebuilds.
// - Cursor speaks only the native selected row.
// - A one-row compact TAMTask tracker is announced after a short settle window;
//   a second row cancels that fallback, so a normal TAMTaskList is not dumped.
// - TEXT_* ids are spoken only when the embedded game localization resolves
//   them.  Plain strings supplied by the game are preserved verbatim.
// - No FNamePool/UObject/FProperty/widget scan and no guessed mission labels.

static const u64 kArcadeQuestTaskAddCallRva=0x05EB5DE9ULL;
static const u64 kArcadeQuestTaskClearCallRva=0x05EB5C69ULL;
static const u64 kArcadeQuestTaskCursorCallRva=0x05EB4730ULL;
static const u64 kArcadeQuestTaskAddRva=0x02CAA9E0ULL;
static const u64 kArcadeQuestTaskClearRva=0x02CAAF20ULL;
static const u64 kArcadeQuestTaskCursorRva=0x02CAC140ULL;
static const u8 kArcadeQuestTaskAddBytes[5]={0xE8,0xF2,0x4B,0xDF,0xFC};
static const u8 kArcadeQuestTaskClearBytes[5]={0xE8,0xB2,0x52,0xDF,0xFC};
static const u8 kArcadeQuestTaskCursorBytes[5]={0xE8,0x0B,0x7A,0xDF,0xFC};

typedef void (*PFN_ArcadeQuestTaskAdd)(void*,const FStringRaw*,u8);
typedef void (*PFN_ArcadeQuestTaskClear)(void*);
typedef void (*PFN_ArcadeQuestTaskCursor)(void*,i32);
static PFN_ArcadeQuestTaskAdd g_arcadeQuestTaskOrigAdd=0;
static PFN_ArcadeQuestTaskClear g_arcadeQuestTaskOrigClear=0;
static PFN_ArcadeQuestTaskCursor g_arcadeQuestTaskOrigCursor=0;

#define AQ_TASK_CONTEXTS 8
#define AQ_TASK_ROWS 64
#define AQ_TASK_TEXT 512
struct ArcadeQuestTaskContext{
    void*self;
    u32 stamp;
    i32 count;
    i32 cursor;
    u64 singleDue;
    WCHAR rows[AQ_TASK_ROWS][AQ_TASK_TEXT];
};
static ArcadeQuestTaskContext g_arcadeQuestTask[AQ_TASK_CONTEXTS]={0};
static u32 g_arcadeQuestTaskStamp=0;
static ExtendedLock g_arcadeQuestTaskLock={0};
static WCHAR g_arcadeQuestTaskLast[1024]={0};
static u64 g_arcadeQuestTaskLastAt=0;

static BOOL arcadeQuestTaskEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;
    while(*a&&*b&&*a==*b){++a;++b;}
    return *a==*b;
}
static ArcadeQuestTaskContext* arcadeQuestTaskContextLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<AQ_TASK_CONTEXTS;i++)if(g_arcadeQuestTask[i].self==self){
        g_arcadeQuestTask[i].stamp=++g_arcadeQuestTaskStamp;return &g_arcadeQuestTask[i];
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<AQ_TASK_CONTEXTS;i++)if(!g_arcadeQuestTask[i].self){slot=i;break;}
    if(slot<0){u32 best=0xFFFFFFFFU;for(int i=0;i<AQ_TASK_CONTEXTS;i++)if(g_arcadeQuestTask[i].stamp<best){best=g_arcadeQuestTask[i].stamp;slot=i;}}
    ArcadeQuestTaskContext*c=&g_arcadeQuestTask[slot];
    c->self=self;c->stamp=++g_arcadeQuestTaskStamp;c->count=0;c->cursor=-1;c->singleDue=0;
    for(int r=0;r<AQ_TASK_ROWS;r++)c->rows[r][0]=0;
    return c;
}
static BOOL arcadeQuestTaskResolve(const WCHAR*raw,WCHAR*out,int cap){
    if(!out||cap<2)return FALSE;out[0]=0;
    if(!raw||!*raw)return FALSE;
    if(startsWAscii(raw,"TEXT_"))return resolveTextId(raw,out,cap)&&out[0];
    copyW(out,(unsigned int)cap,raw);return out[0]!=0;
}
static BOOL arcadeQuestTaskDedupAndCopy(const WCHAR*speech,WCHAR*out,int cap){
    if(!speech||!*speech||!out||cap<2)return FALSE;
    const u64 now=GetTickCount64();BOOL dup=FALSE;
    AcquireSRWLockExclusive(&g_arcadeQuestTaskLock);
    dup=arcadeQuestTaskEq(speech,g_arcadeQuestTaskLast)&&now-g_arcadeQuestTaskLastAt<750ULL;
    if(!dup){copyW(g_arcadeQuestTaskLast,1024,speech);g_arcadeQuestTaskLastAt=now;copyW(out,(unsigned int)cap,speech);}
    ReleaseSRWLockExclusive(&g_arcadeQuestTaskLock);
    return !dup;
}
static void arcadeQuestTaskQueueRow(void*self,i32 index){
    WCHAR raw[AQ_TASK_TEXT];raw[0]=0;
    AcquireSRWLockExclusive(&g_arcadeQuestTaskLock);
    ArcadeQuestTaskContext*c=arcadeQuestTaskContextLocked(self,TRUE);
    if(c){c->cursor=index;c->singleDue=0;if(index>=0&&index<c->count&&index<AQ_TASK_ROWS)copyW(raw,AQ_TASK_TEXT,c->rows[index]);}
    ReleaseSRWLockExclusive(&g_arcadeQuestTaskLock);
    WCHAR text[1024];text[0]=0;if(!arcadeQuestTaskResolve(raw,text,1024))return;
    WCHAR ready[1024];ready[0]=0;if(arcadeQuestTaskDedupAndCopy(text,ready,1024))queueSpeech(ready);
}
static void arcadeQuestTaskAddTap(void*self,const FStringRaw*t,u8 flag){
    BOOL selected=FALSE;i32 added=-1;
    WCHAR raw[AQ_TASK_TEXT];raw[0]=0;if(t)copyFStringAt((const u8*)t,0,raw,AQ_TASK_TEXT);
    AcquireSRWLockExclusive(&g_arcadeQuestTaskLock);
    ArcadeQuestTaskContext*c=arcadeQuestTaskContextLocked(self,TRUE);
    if(c&&c->count<AQ_TASK_ROWS){added=c->count;copyW(c->rows[c->count],AQ_TASK_TEXT,raw);c->count++;selected=(c->cursor==added);c->singleDue=(c->count==1&&c->cursor<0)?GetTickCount64()+250ULL:0;}
    ReleaseSRWLockExclusive(&g_arcadeQuestTaskLock);
    if(selected)arcadeQuestTaskQueueRow(self,added);
    PFN_ArcadeQuestTaskAdd f=g_arcadeQuestTaskOrigAdd;if(f)f(self,t,flag);
}
static void arcadeQuestTaskClearTap(void*self){
    AcquireSRWLockExclusive(&g_arcadeQuestTaskLock);
    ArcadeQuestTaskContext*c=arcadeQuestTaskContextLocked(self,TRUE);
    if(c){c->count=0;c->cursor=-1;c->singleDue=0;for(int r=0;r<AQ_TASK_ROWS;r++)c->rows[r][0]=0;}
    ReleaseSRWLockExclusive(&g_arcadeQuestTaskLock);
    PFN_ArcadeQuestTaskClear f=g_arcadeQuestTaskOrigClear;if(f)f(self);
}
static void arcadeQuestTaskCursorTap(void*self,i32 index){
    arcadeQuestTaskQueueRow(self,index);
    PFN_ArcadeQuestTaskCursor f=g_arcadeQuestTaskOrigCursor;if(f)f(self,index);
}
// Called by the existing 15-ms speech worker.  It only fills an otherwise empty
// output buffer, so a compact-task fallback cannot displace higher-priority UI.
static void arcadeQuestTaskDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    const u64 now=GetTickCount64();WCHAR raw[AQ_TASK_TEXT];raw[0]=0;
    AcquireSRWLockExclusive(&g_arcadeQuestTaskLock);
    for(int i=0;i<AQ_TASK_CONTEXTS;i++){
        ArcadeQuestTaskContext*c=&g_arcadeQuestTask[i];
        if(c->self&&c->count==1&&c->singleDue&&now>=c->singleDue){copyW(raw,AQ_TASK_TEXT,c->rows[0]);c->singleDue=0;break;}
    }
    ReleaseSRWLockExclusive(&g_arcadeQuestTaskLock);
    WCHAR text[1024];text[0]=0;if(!arcadeQuestTaskResolve(raw,text,1024))return;
    arcadeQuestTaskDedupAndCopy(text,out,cap);
}
static BOOL installArcadeQuestTaskCompletion(){
    if(!g_moduleBase)return FALSE;
    u8*tAdd=g_moduleBase+kArcadeQuestTaskAddRva;
    u8*tClear=g_moduleBase+kArcadeQuestTaskClearRva;
    u8*tCursor=g_moduleBase+kArcadeQuestTaskCursorRva;
    if(!verifyCall(g_moduleBase+kArcadeQuestTaskAddCallRva,kArcadeQuestTaskAddBytes,tAdd)){logHex("ERROR: Arcade Quest TAMTask AddButton1Data CALL mismatch at RVA ",kArcadeQuestTaskAddCallRva);return FALSE;}
    if(!verifyCall(g_moduleBase+kArcadeQuestTaskClearCallRva,kArcadeQuestTaskClearBytes,tClear)){logHex("ERROR: Arcade Quest TAMTask ClearButton1Data CALL mismatch at RVA ",kArcadeQuestTaskClearCallRva);return FALSE;}
    if(!verifyCall(g_moduleBase+kArcadeQuestTaskCursorCallRva,kArcadeQuestTaskCursorBytes,tCursor)){logHex("ERROR: Arcade Quest TAMTask SetCursorButton1 CALL mismatch at RVA ",kArcadeQuestTaskCursorCallRva);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kArcadeQuestTaskCursorCallRva);
    if(!relay){append("ERROR: Arcade Quest TAMTask relay allocation failed.\r\n");return FALSE;}
    u8*rAdd=relay+0x00,*rClear=relay+0x20,*rCursor=relay+0x40;
    emitAbsJump(rAdd,(const void*)&arcadeQuestTaskAddTap);emitAbsJump(rClear,(const void*)&arcadeQuestTaskClearTap);emitAbsJump(rCursor,(const void*)&arcadeQuestTaskCursorTap);
    if(!rel32Fits(g_moduleBase+kArcadeQuestTaskAddCallRva+5,rAdd)||!rel32Fits(g_moduleBase+kArcadeQuestTaskClearCallRva+5,rClear)||!rel32Fits(g_moduleBase+kArcadeQuestTaskCursorCallRva+5,rCursor)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTask relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTask relay flush failed.\r\n");return FALSE;}
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest TAMTask relay protection failed.\r\n");return FALSE;}
    g_arcadeQuestTaskOrigAdd=(PFN_ArcadeQuestTaskAdd)tAdd;g_arcadeQuestTaskOrigClear=(PFN_ArcadeQuestTaskClear)tClear;g_arcadeQuestTaskOrigCursor=(PFN_ArcadeQuestTaskCursor)tCursor;
    if(!patchCall(g_moduleBase+kArcadeQuestTaskAddCallRva,rAdd))return FALSE;
    if(!patchCall(g_moduleBase+kArcadeQuestTaskClearCallRva,rClear))return FALSE;
    if(!patchCall(g_moduleBase+kArcadeQuestTaskCursorCallRva,rCursor))return FALSE;
    append("Arcade Quest TAMTask/TAMTaskList exact Button1 row + native cursor channel installed.\r\n");
    append("Arcade Quest TaskList rebuilds stay silent; only native selection or settled single-row tracker is spoken.\r\n");
    return TRUE;
}
