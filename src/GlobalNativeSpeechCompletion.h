// v1.8.70-preview GLOBAL SPEECH ARBITRATION + NATIVE INTERRUPTION
//
// Preserved Polaris Steam build 27234463 native speech family:
//   Initialize            0x05D9CA9C -> 0x02C47EC0
//   StopSpeaking          0x05DDFA9D -> 0x02C55B40
//   Speak(self,FString*)  0x05DDFAC7 -> 0x02C55830
//
// v1.8.68 added Speak as a delayed exact-text fallback and v1.8.69 added
// exact StopSpeaking synchronization. v1.8.70 keeps both exact patches and
// adds queue arbitration only: screen-specific speech wins across adjacent
// worker cycles, and StopSpeaking opens a short fence that consumes stale
// queued text before speech is allowed to resume.
//
// StopSpeaking's payload ABI is deliberately NOT guessed. The replacement
// CALL enters a tiny machine-code relay which:
//   1. sets one byte flag using only volatile R10,
//   2. uses volatile RAX to tail-jump to the original wrapper,
//   3. never touches RCX/RDX/R8/R9, XMM argument registers or the stack.
// Thus the original wrapper still receives its original unknown payload.
//
// The worker consumes the flag before any text drain, cancels current NVDA
// speech, clears the legacy queue and discards a pending v1.8.68 Speak
// fallback. New focus/text events arriving afterwards remain free to speak.

static const u64 kGlobalNativeStopCall =0x05DDFA9DULL;
static const u64 kGlobalNativeStopRva  =0x02C55B40ULL;
static const u8 kGlobalNativeStopBytes[5]={0xE8,0x9E,0x60,0xE7,0xFC};

static const u64 kGlobalNativeSpeakCall=0x05DDFAC7ULL;
static const u64 kGlobalNativeSpeakRva =0x02C55830ULL;
static const u8 kGlobalNativeSpeakBytes[5]={0xE8,0x64,0x5D,0xE7,0xFC};

typedef void(*PFN_GlobalNativeSpeak)(void*,const FStringRaw*);
static PFN_GlobalNativeSpeak g_globalNativeSpeakOrig=0;
static u32 g_globalNativeStopHandledGeneration=0;
static ExtendedLock g_globalNativeSpeakLock={0};
static WCHAR g_globalNativeSpeakPending[1024]={0};
static WCHAR g_globalNativeSpeakLast[1024]={0};
static u64 g_globalNativeSpeakPendingAt=0;
static u64 g_globalNativeSpeakLastAt=0;
static u64 g_globalNativeSpecificSpeechAt=0;
static u64 g_globalNativeStopFenceUntil=0;
static u32 g_globalNativeSpeakSeq=0;
static u32 g_globalNativeSpeakConsumed=0;
static u32 g_globalNativeSpeakPendingStopGeneration=0;

static const u64 kGlobalNativeSpecificPriorityMs=180ULL;
static const u64 kGlobalNativeStopFenceMs=90ULL;

static BOOL globalNativeSpeakEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;
    while(*a&&*a==*b){++a;++b;}
    return *a==*b;
}

static void globalNativeNoteSpecificSpeech(const WCHAR*text){
    if(!text||!*text)return;
    AcquireSRWLockExclusive(&g_globalNativeSpeakLock);
    g_globalNativeSpecificSpeechAt=GetTickCount64();
    ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);
}

// StopSpeaking is a lifecycle boundary. During the short fence, drains still
// consume their pending data, but no stale phrase is allowed to restart NVDA.
// This is deliberately queue-only behavior; no additional Polaris patch is used.
static BOOL globalNativeStopFenceDrain(WCHAR*out,int cap,BOOL legacyReady){
    const u64 now=GetTickCount64();
    if(!g_globalNativeStopFenceUntil)return FALSE;
    if(now>=g_globalNativeStopFenceUntil){g_globalNativeStopFenceUntil=0;return FALSE;}
    const u32 stopGeneration=g_globalNativeStopHandledGeneration;
    // A normal queue item created after the Stop event belongs to the current
    // generation.  It is new focus speech and must pass through immediately.
    if(legacyReady&&g_pendingSpeechStopGeneration==stopGeneration){
        g_globalNativeStopFenceUntil=0;return FALSE;
    }
    if(out&&cap>0)out[0]=0;
    AcquireSRWLockExclusive(&g_globalNativeSpeakLock);
    // Apply the same ordering rule to the delayed native Speak fallback.
    if(g_globalNativeSpeakSeq!=g_globalNativeSpeakConsumed&&
       g_globalNativeSpeakPendingStopGeneration==stopGeneration){
        g_globalNativeStopFenceUntil=0;
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return FALSE;
    }
    if(g_globalNativeSpeakPendingStopGeneration!=stopGeneration){
        g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
        g_globalNativeSpeakPending[0]=0;
    }
    ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);
    return TRUE;
}

static void globalNativeSpeakTap(void*self,const FStringRaw*text){
    append("DIAG NativeSpeak fired.\r\n");
    // Capture before calling the original.  If Stop occurs while the original
    // runs, this payload correctly remains associated with the older epoch.
    const u32 stopGeneration=g_globalNativeStopGeneration;
    WCHAR raw[768];raw[0]=0;
    if(text)copyFStringAt((const u8*)text,0,raw,768);
    if(g_globalNativeSpeakOrig)g_globalNativeSpeakOrig(self,text);
    if(!raw[0])return;

    WCHAR speech[1024];speech[0]=0;
    if(!optionsResolve(raw,speech,1024)||!speech[0])return;

    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_globalNativeSpeakLock);
    if(g_globalNativeSpeakSeq!=g_globalNativeSpeakConsumed&&
       g_globalNativeSpeakPendingStopGeneration==stopGeneration&&
       globalNativeSpeakEq(g_globalNativeSpeakPending,speech)){
        // Keep the first timestamp so redraw spam cannot postpone fallback forever.
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }
    copyW(g_globalNativeSpeakPending,1024,speech);
    g_globalNativeSpeakPendingAt=now;
    g_globalNativeSpeakPendingStopGeneration=stopGeneration;
    ++g_globalNativeSpeakSeq;
    ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);
}

// mov r10,generation ; lock inc dword ptr [r10] ; mov rax,original ; jmp rax
// R10/RAX are volatile in Windows x64. Original argument registers are untouched.
static void emitGlobalNativeStopRelay(u8*p,volatile u32*generation,const void*original){
    unsigned int n=0;
    p[n++]=0x49;p[n++]=0xBA;u64 f=(u64)generation;
    for(int i=0;i<8;i++)p[n++]=(u8)((f>>(i*8))&0xFF);
    p[n++]=0xF0;p[n++]=0x41;p[n++]=0xFF;p[n++]=0x02;
    p[n++]=0x48;p[n++]=0xB8;u64 o=(u64)original;
    for(int i=0;i<8;i++)p[n++]=(u8)((o>>(i*8))&0xFF);
    p[n++]=0xFF;p[n++]=0xE0;
}

static BOOL globalNativeStopDrain(){
    const u32 stopGeneration=g_globalNativeStopGeneration;
    if(stopGeneration==g_globalNativeStopHandledGeneration)return FALSE;
    g_globalNativeStopHandledGeneration=stopGeneration;
    g_globalNativeStopFenceUntil=GetTickCount64()+kGlobalNativeStopFenceMs;

    // Discard any legacy queued line which predates the game's stop request.
    AcquireSRWLockExclusive(&g_speechLock);
    if(g_speechSeq!=g_speechConsumed&&g_pendingSpeechStopGeneration!=stopGeneration){
        g_speechConsumed=g_speechSeq;g_pendingSpeechIsHint=FALSE;
    }
    ReleaseSRWLockExclusive(&g_speechLock);

    // A delayed global native Speak from v1.8.68 must not reappear after StopSpeaking.
    AcquireSRWLockExclusive(&g_globalNativeSpeakLock);
    if(g_globalNativeSpeakPendingStopGeneration!=stopGeneration){
        g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
        g_globalNativeSpeakPending[0]=0;
    }
    g_globalNativeSpecificSpeechAt=0;
    ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);

    cancelReaderOutput();
    append("Global native StopSpeaking synchronized with accessibility speech cancellation.\r\n");
    return TRUE;
}

static void globalNativeSpeakDrain(WCHAR*out,int cap){
    if(!out||cap<2)return;
    const u64 now=GetTickCount64();
    WCHAR speak[1024];speak[0]=0;

    AcquireSRWLockExclusive(&g_globalNativeSpeakLock);
    if(g_globalNativeSpeakSeq==g_globalNativeSpeakConsumed){
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }

    // A proven screen-specific route already produced speech this cycle.
    // Drop the generic fallback instead of creating a duplicate announcement.
    if(out[0]){
        g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
        g_globalNativeSpeakPending[0]=0;
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }

    // v1.8.70: exact screen channels also retain priority across adjacent
    // worker cycles. This closes the case where the rich screen-specific line
    // is spoken first and the game's generic Speak arrives a few milliseconds
    // later with a shorter duplicate from the same UI redraw.
    if(g_globalNativeSpecificSpeechAt){
        const u64 a=g_globalNativeSpeakPendingAt,b=g_globalNativeSpecificSpeechAt;
        const u64 delta=a>b?a-b:b-a;
        if(delta<=kGlobalNativeSpecificPriorityMs){
            g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
            g_globalNativeSpeakPending[0]=0;
            ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
        }
    }

    const u64 age=now-g_globalNativeSpeakPendingAt;
    if(age<60ULL){
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }
    if(age>1500ULL){
        g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }

    g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
    if(globalNativeSpeakEq(g_globalNativeSpeakPending,g_globalNativeSpeakLast)&&
       now-g_globalNativeSpeakLastAt<750ULL){
        ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);return;
    }
    copyW(speak,1024,g_globalNativeSpeakPending);
    copyW(g_globalNativeSpeakLast,1024,g_globalNativeSpeakPending);
    g_globalNativeSpeakLastAt=now;
    ReleaseSRWLockExclusive(&g_globalNativeSpeakLock);

    if(speak[0]){
        copyW(out,(unsigned int)cap,speak);
        append("Global native Speak fallback emitted exact game text.\r\n");
    }
}

static BOOL installGlobalNativeSpeechCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kGlobalNativeSpeakCall,kGlobalNativeSpeakBytes,g_moduleBase+kGlobalNativeSpeakRva)){
        append("ERROR: Global native Speak exact CALL mismatch.\r\n");return FALSE;
    }
    const BOOL stopVerified=verifyCall(g_moduleBase+kGlobalNativeStopCall,kGlobalNativeStopBytes,g_moduleBase+kGlobalNativeStopRva);
    if(!stopVerified)append("WARNING: Global native StopSpeaking exact CALL mismatch; v1.8.68 Speak fallback will remain available without stop synchronization.\r\n");

    u8*relay=allocRelayPageNear(g_moduleBase+kGlobalNativeStopCall);
    if(!relay){append("ERROR: Global native speech relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&globalNativeSpeakTap);
    emitGlobalNativeStopRelay(relay+0x40,&g_globalNativeStopGeneration,g_moduleBase+kGlobalNativeStopRva);
    if(!rel32Fits(g_moduleBase+kGlobalNativeSpeakCall+5,relay)||
       (stopVerified&&!rel32Fits(g_moduleBase+kGlobalNativeStopCall+5,relay+0x40))){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Global native speech relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x80)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Global native speech relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;
    if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Global native speech relay protection failed.\r\n");return FALSE;
    }
    g_globalNativeSpeakOrig=(PFN_GlobalNativeSpeak)(g_moduleBase+kGlobalNativeSpeakRva);
    if(!patchCall(g_moduleBase+kGlobalNativeSpeakCall,relay)){
        append("ERROR: Global native Speak patch failed.\r\n");return FALSE;
    }
    if(stopVerified){
        if(!patchCall(g_moduleBase+kGlobalNativeStopCall,relay+0x40)){
            append("WARNING: Global native StopSpeaking patch failed; Speak fallback remains active.\r\n");
        }else append("Global native StopSpeaking synchronization installed with ABI-neutral tail relay.\r\n");
    }
    append("Global native Speak fallback installed: exact FString, v1.8.72 ordered Stop/Speak generations enabled.\r\n");
    return TRUE;
}
