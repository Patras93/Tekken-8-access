// Combo Challenge current-command completion.
//
// The generated wrapper proves the ABI as (self, int32 currentCommand).
// Command text is taken only from ComboChallengeCompletion.h's exact-text
// cache.  The native integer's base is deliberately not assumed: a value is
// accepted only when exactly one of the zero-based and one-based mappings is
// inside the cached command range.

static const u64 kCCCursorRva=0x02CABB80ULL;
static const u64 kCCCursorCalls[3]={0x05F7D155ULL,0x05FA6D5FULL,0x05FA7C3FULL};
static const u8 kCCCursorBytes[3][5]={
    {0xE8,0x26,0xEA,0xD2,0xFC},
    {0xE8,0x1C,0x4E,0xD0,0xFC},
    {0xE8,0x3C,0x3F,0xD0,0xFC}
};

typedef void(*PFN_CCCursor)(void*,i32);
static PFN_CCCursor g_ccCursorOrig=0;

#define CC_CURSOR_SLOTS 8
struct CCCursorState{
    void*self;u8 used;u8 pending;u16 pad;i32 rawIndex;u32 stamp;
    WCHAR last[2048];
};
static CCCursorState g_ccCursorStates[CC_CURSOR_SLOTS]={0};
static u32 g_ccCursorStamp=0;

static CCCursorState*ccCursorStateLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CC_CURSOR_SLOTS;i++)if(g_ccCursorStates[i].used&&g_ccCursorStates[i].self==self){
        g_ccCursorStates[i].stamp=++g_ccCursorStamp;return &g_ccCursorStates[i];
    }
    if(!create)return 0;int slot=-1;
    for(int i=0;i<CC_CURSOR_SLOTS;i++)if(!g_ccCursorStates[i].used){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<CC_CURSOR_SLOTS;i++)if(g_ccCursorStates[i].stamp<oldest){oldest=g_ccCursorStates[i].stamp;slot=i;}}
    CCCursorState*s=&g_ccCursorStates[slot];*s=CCCursorState{};s->self=self;s->used=1;s->stamp=++g_ccCursorStamp;return s;
}

static BOOL ccCursorBuildLocked(void*self,i32 rawIndex,WCHAR*out,int cap){
    if(!out||cap<2)return FALSE;out[0]=0;
    CCState*s=ccStateLocked(self,FALSE);if(!s||s->count<2||(s->count&1))return FALSE;
    const i32 commandCount=(i32)s->count/2;
    const BOOL zeroBased=rawIndex>=0&&rawIndex<commandCount;
    const BOOL oneBased=rawIndex>=1&&rawIndex<=commandCount;
    if(zeroBased==oneBased)return FALSE;
    const i32 commandIndex=zeroBased?rawIndex:rawIndex-1;
    const i32 first=commandIndex*2;
    WCHAR a[1024],b[1024];a[0]=b[0]=0;
    arcadeQuestTaskResolve(s->parts[first],a,1024);
    arcadeQuestTaskResolve(s->parts[first+1],b,1024);
    unsigned int p=0;if(a[0])p=appendW(out,(unsigned int)cap,p,a);
    if(b[0]&&!ccEq(a,b)){if(p)p=appendW(out,(unsigned int)cap,p,(const WCHAR*)L", ");p=appendW(out,(unsigned int)cap,p,b);}
    return out[0]!=0;
}

static void ccCursorTap(void*self,i32 currentCommand){
    PFN_CCCursor f=g_ccCursorOrig;if(f)f(self,currentCommand);
    AcquireSRWLockExclusive(&g_ccLock);
    CCCursorState*s=ccCursorStateLocked(self,TRUE);if(s){s->rawIndex=currentCommand;s->pending=1;}
    ReleaseSRWLockExclusive(&g_ccLock);
}

static void comboChallengeCursorCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    WCHAR speech[2048];speech[0]=0;
    AcquireSRWLockExclusive(&g_ccLock);
    int pick=-1;u32 newest=0;WCHAR candidate[2048];candidate[0]=0;
    for(int i=0;i<CC_CURSOR_SLOTS;i++)if(g_ccCursorStates[i].used&&g_ccCursorStates[i].pending){
        WCHAR current[2048];current[0]=0;
        if(ccCursorBuildLocked(g_ccCursorStates[i].self,g_ccCursorStates[i].rawIndex,current,2048)&&g_ccCursorStates[i].stamp>=newest){
            newest=g_ccCursorStates[i].stamp;pick=i;copyW(candidate,2048,current);
        }
    }
    if(pick>=0){
        CCCursorState*s=&g_ccCursorStates[pick];s->pending=0;copyW(speech,2048,candidate);
        if(ccEq(speech,s->last))speech[0]=0;else copyW(s->last,2048,speech);
    }
    // When command data is not present yet, or the base is ambiguous, keep
    // that owner's state pending.  A later drain after AddCommand data retries it.
    if(speech[0])copyW(out,(unsigned int)cap,speech);
    ReleaseSRWLockExclusive(&g_ccLock);
}

static BOOL installComboChallengeCursorCompletion(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+kCCCursorCalls[i],kCCCursorBytes[i],g_moduleBase+kCCCursorRva)){
        logHex("ERROR: Combo Challenge CurrentCommand CALL mismatch at RVA ",kCCCursorCalls[i]);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kCCCursorCalls[0]);
    if(!relay){append("ERROR: Combo Challenge CurrentCommand relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&ccCursorTap);
    for(int i=0;i<3;i++)if(!rel32Fits(g_moduleBase+kCCCursorCalls[i]+5,relay)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge CurrentCommand relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge CurrentCommand relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge CurrentCommand relay protection failed.\r\n");return FALSE;
    }
    g_ccCursorOrig=(PFN_CCCursor)(g_moduleBase+kCCCursorRva);
    for(int i=0;i<3;i++)if(!patchCall(g_moduleBase+kCCCursorCalls[i],relay)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kCCCursorCalls[j],g_moduleBase+kCCCursorRva))restored=FALSE;
        append(restored?"ERROR: Combo Challenge CurrentCommand install rolled back.\r\n":"ERROR: Combo Challenge CurrentCommand rollback incomplete; restart game.\r\n");
        return FALSE;
    }
    append("Combo Challenge CurrentCommand installed: 3 exact integer cursor CALL sites.\r\n");
    return TRUE;
}
