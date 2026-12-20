// v1.8.63-preview ARCADE QUEST / TAM COMMAND-LIST FULL EXACT TEXT
//
// Preserved Polaris Steam build 27234463 inventory proves the v1.8.51 TAM command block:
//   0x06031D1F -> OnCommandListButtonTAM          0x02CAB400 (proof only)
//   0x06031D94 -> SetCommandListButtonDamageText  0x02CABD80 (FString + u8)
//   0x06031DE4 -> SetCommandListButtonNoteText    0x02CAC000 (FString + u8)
//
// v1.8.52 extended exact content conservatively with two adjacent Name/Command
// pairs from the same preserved 0x05FD command-list region:
//   0x06032995 -> SetCommandListButtonNameText     0x02CABEF0 (FString + u8)
//   0x060329D6 -> SetCommandListButtonCommandText  0x02CABCC0 (FString + u8)
//   0x06032A08 -> SetCommandListButtonNameText     0x02CABEF0 (FString + u8)
//   0x06032A43 -> SetCommandListButtonCommandText  0x02CABCC0 (FString + u8)
//
// The supplementary Name/Command taps NEVER schedule speech by themselves.
// They only cache game-provided text by self pointer.  Speech remains gated by
// the exact TAM Damage/Note sites from v1.8.51, so bulk list redraws do not
// become new announcements.  SetCommandListButtonDifficulty stays unhooked:
// its payload ABI is not preserved in UI_EVENT_CANDIDATES.
//
// Speech policy: content only. No invented Name/Command/Damage/Note/Mission/
// Buddy/Telop/Tournament prefixes.

static const u64 kAQCmdTamProofCallRva=0x06031D1FULL;
static const u64 kAQCmdTamProofRva=0x02CAB400ULL;
static const u64 kAQCmdDamageCallRva=0x06031D94ULL;
static const u64 kAQCmdDamageRva=0x02CABD80ULL;
static const u8  kAQCmdDamageBytes[5]={0xE8,0xE7,0x9F,0xC7,0xFC};
static const u64 kAQCmdNoteCallRva=0x06031DE4ULL;
static const u64 kAQCmdNoteRva=0x02CAC000ULL;
static const u8  kAQCmdNoteBytes[5]={0xE8,0x17,0xA2,0xC7,0xFC};

static const u64 kAQCmdName1CallRva=0x06032995ULL;
static const u64 kAQCmdNameRva=0x02CABEF0ULL;
static const u8  kAQCmdName1Bytes[5]={0xE8,0x56,0x95,0xC7,0xFC};
static const u64 kAQCmdCommand1CallRva=0x060329D6ULL;
static const u64 kAQCmdCommandRva=0x02CABCC0ULL;
static const u8  kAQCmdCommand1Bytes[5]={0xE8,0xE5,0x92,0xC7,0xFC};
static const u64 kAQCmdName2CallRva=0x06032A08ULL;
static const u8  kAQCmdName2Bytes[5]={0xE8,0xE3,0x94,0xC7,0xFC};
static const u64 kAQCmdCommand2CallRva=0x06032A43ULL;
static const u8  kAQCmdCommand2Bytes[5]={0xE8,0x78,0x92,0xC7,0xFC};

// v1.8.63 closes two remaining preserved CommandText callers in the same
// 0x05FDA... command-list region.  They remain cache-only: no speech is
// scheduled unless the same self later receives the proven TAM Damage/Note gate.
static const u64 kAQCmdCommand3CallRva=0x06032C9CULL;
static const u8  kAQCmdCommand3Bytes[5]={0xE8,0x1F,0x90,0xC7,0xFC};
static const u64 kAQCmdCommand4CallRva=0x06032D10ULL;
static const u8  kAQCmdCommand4Bytes[5]={0xE8,0xAB,0x8F,0xC7,0xFC};

typedef void(*PFN_AQCmdText)(void*,const FStringRaw*,u8);
static PFN_AQCmdText g_aqCmdOrigDamage=0;
static PFN_AQCmdText g_aqCmdOrigNote=0;
static PFN_AQCmdText g_aqCmdOrigName=0;
static PFN_AQCmdText g_aqCmdOrigCommand=0;

#define AQ_CMD_CONTEXTS 8
#define AQ_CMD_TEXT 768
struct AQCmdContext{
    void*self;
    u32 stamp;
    u64 due;
    WCHAR name[AQ_CMD_TEXT];
    WCHAR command[AQ_CMD_TEXT];
    WCHAR damage[AQ_CMD_TEXT];
    WCHAR note[AQ_CMD_TEXT];
};
static AQCmdContext g_aqCmd[AQ_CMD_CONTEXTS]={0};
static u32 g_aqCmdStamp=0;
static ExtendedLock g_aqCmdLock={0};
static WCHAR g_aqCmdLast[3072]={0};
static u64 g_aqCmdLastAt=0;

static AQCmdContext* aqCmdContextLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<AQ_CMD_CONTEXTS;i++)if(g_aqCmd[i].self==self){
        g_aqCmd[i].stamp=++g_aqCmdStamp;return &g_aqCmd[i];
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<AQ_CMD_CONTEXTS;i++)if(!g_aqCmd[i].self){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<AQ_CMD_CONTEXTS;i++)if(g_aqCmd[i].stamp<oldest){oldest=g_aqCmd[i].stamp;slot=i;}}
    AQCmdContext*c=&g_aqCmd[slot];
    c->self=self;c->stamp=++g_aqCmdStamp;c->due=0;
    c->name[0]=0;c->command[0]=0;c->damage[0]=0;c->note[0]=0;
    return c;
}
static void aqCmdReadExact(const FStringRaw*t,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;
    if(t)copyFStringAt((const u8*)t,0,out,(unsigned int)cap);
}
static void aqCmdCaptureGateText(void*self,const FStringRaw*t,BOOL note){
    WCHAR raw[AQ_CMD_TEXT];aqCmdReadExact(t,raw,AQ_CMD_TEXT);if(!raw[0])return;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_aqCmdLock);
    AQCmdContext*c=aqCmdContextLocked(self,TRUE);
    if(c){
        if(note)copyW(c->note,AQ_CMD_TEXT,raw);else copyW(c->damage,AQ_CMD_TEXT,raw);
        c->due=now+75ULL;
    }
    ReleaseSRWLockExclusive(&g_aqCmdLock);
}
static void aqCmdCaptureSupplement(void*self,const FStringRaw*t,BOOL command){
    WCHAR raw[AQ_CMD_TEXT];aqCmdReadExact(t,raw,AQ_CMD_TEXT);if(!raw[0])return;
    AcquireSRWLockExclusive(&g_aqCmdLock);
    AQCmdContext*c=aqCmdContextLocked(self,TRUE);
    if(c){if(command)copyW(c->command,AQ_CMD_TEXT,raw);else copyW(c->name,AQ_CMD_TEXT,raw);}
    ReleaseSRWLockExclusive(&g_aqCmdLock);
}
static void aqCmdDamageTap(void*self,const FStringRaw*t,u8 flag){
    aqCmdCaptureGateText(self,t,FALSE);
    PFN_AQCmdText f=g_aqCmdOrigDamage;if(f)f(self,t,flag);
}
static void aqCmdNoteTap(void*self,const FStringRaw*t,u8 flag){
    aqCmdCaptureGateText(self,t,TRUE);
    PFN_AQCmdText f=g_aqCmdOrigNote;if(f)f(self,t,flag);
}
static void aqCmdNameTap(void*self,const FStringRaw*t,u8 flag){
    aqCmdCaptureSupplement(self,t,FALSE);
    PFN_AQCmdText f=g_aqCmdOrigName;if(f)f(self,t,flag);
}
static void aqCmdCommandTap(void*self,const FStringRaw*t,u8 flag){
    aqCmdCaptureSupplement(self,t,TRUE);
    PFN_AQCmdText f=g_aqCmdOrigCommand;if(f)f(self,t,flag);
}
static unsigned int aqCmdAppendDistinct(WCHAR*out,unsigned int cap,unsigned int p,const WCHAR*v,const WCHAR*a,const WCHAR*b,const WCHAR*c){
    if(!v||!v[0])return p;
    if((a&&a[0]&&arcadeQuestTaskEq(v,a))||(b&&b[0]&&arcadeQuestTaskEq(v,b))||(c&&c[0]&&arcadeQuestTaskEq(v,c)))return p;
    if(p)p=appendW(out,cap,p,(const WCHAR*)L", ");
    return appendW(out,cap,p,v);
}
static void arcadeQuestCommandListDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    const u64 now=GetTickCount64();
    WCHAR n0[AQ_CMD_TEXT],c0[AQ_CMD_TEXT],d0[AQ_CMD_TEXT],t0[AQ_CMD_TEXT];n0[0]=c0[0]=d0[0]=t0[0]=0;
    AcquireSRWLockExclusive(&g_aqCmdLock);
    for(int i=0;i<AQ_CMD_CONTEXTS;i++){
        AQCmdContext*c=&g_aqCmd[i];
        if(c->self&&c->due&&now>=c->due){
            copyW(n0,AQ_CMD_TEXT,c->name);copyW(c0,AQ_CMD_TEXT,c->command);
            copyW(d0,AQ_CMD_TEXT,c->damage);copyW(t0,AQ_CMD_TEXT,c->note);
            c->due=0;c->name[0]=0;c->command[0]=0;c->damage[0]=0;c->note[0]=0;break;
        }
    }
    ReleaseSRWLockExclusive(&g_aqCmdLock);
    WCHAR nr[1024],cr[1024],dr[1024],tr[1024];nr[0]=cr[0]=dr[0]=tr[0]=0;
    arcadeQuestTaskResolve(n0,nr,1024);arcadeQuestTaskResolve(c0,cr,1024);
    arcadeQuestTaskResolve(d0,dr,1024);arcadeQuestTaskResolve(t0,tr,1024);
    if(!nr[0]&&!cr[0]&&!dr[0]&&!tr[0])return;
    WCHAR speech[3072];speech[0]=0;unsigned int p=0;
    if(nr[0])p=appendW(speech,3072,p,nr);
    p=aqCmdAppendDistinct(speech,3072,p,cr,nr,0,0);
    p=aqCmdAppendDistinct(speech,3072,p,dr,nr,cr,0);
    p=aqCmdAppendDistinct(speech,3072,p,tr,nr,cr,dr);
    if(!speech[0])return;
    BOOL dup=FALSE;
    AcquireSRWLockExclusive(&g_aqCmdLock);
    dup=arcadeQuestTaskEq(speech,g_aqCmdLast)&&now-g_aqCmdLastAt<900ULL;
    if(!dup){copyW(g_aqCmdLast,3072,speech);g_aqCmdLastAt=now;copyW(out,(unsigned int)cap,speech);}
    ReleaseSRWLockExclusive(&g_aqCmdLock);
}
static BOOL installArcadeQuestCommandListCompletion(){
    if(!g_moduleBase)return FALSE;
    const u64 sites[8]={kAQCmdDamageCallRva,kAQCmdNoteCallRva,kAQCmdName1CallRva,kAQCmdCommand1CallRva,kAQCmdName2CallRva,kAQCmdCommand2CallRva,kAQCmdCommand3CallRva,kAQCmdCommand4CallRva};
    const u64 targets[8]={kAQCmdDamageRva,kAQCmdNoteRva,kAQCmdNameRva,kAQCmdCommandRva,kAQCmdNameRva,kAQCmdCommandRva,kAQCmdCommandRva,kAQCmdCommandRva};
    const u8*bytes[8]={kAQCmdDamageBytes,kAQCmdNoteBytes,kAQCmdName1Bytes,kAQCmdCommand1Bytes,kAQCmdName2Bytes,kAQCmdCommand2Bytes,kAQCmdCommand3Bytes,kAQCmdCommand4Bytes};
    for(int i=0;i<8;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i])){
        logHex("ERROR: Arcade Quest command-list exact CALL mismatch at RVA ",sites[i]);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kAQCmdDamageCallRva);if(!relay){append("ERROR: Arcade Quest command-list relay allocation failed.\r\n");return FALSE;}
    u8*rDamage=relay,*rNote=relay+0x20,*rName=relay+0x40,*rCommand=relay+0x60;
    emitAbsJump(rDamage,(const void*)&aqCmdDamageTap);emitAbsJump(rNote,(const void*)&aqCmdNoteTap);
    emitAbsJump(rName,(const void*)&aqCmdNameTap);emitAbsJump(rCommand,(const void*)&aqCmdCommandTap);
    const u8*relays[8]={rDamage,rNote,rName,rCommand,rName,rCommand,rCommand,rCommand};
    for(int i=0;i<8;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relays[i])){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Arcade Quest command-list relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x80)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_aqCmdOrigDamage=(PFN_AQCmdText)(g_moduleBase+kAQCmdDamageRva);
    g_aqCmdOrigNote=(PFN_AQCmdText)(g_moduleBase+kAQCmdNoteRva);
    g_aqCmdOrigName=(PFN_AQCmdText)(g_moduleBase+kAQCmdNameRva);
    g_aqCmdOrigCommand=(PFN_AQCmdText)(g_moduleBase+kAQCmdCommandRva);
    for(int i=0;i<8;i++)if(!patchCall(g_moduleBase+sites[i],(u8*)relays[i]))return FALSE;
    append("Arcade Quest command-list full exact-text cache installed; four CommandText paths and Name remain speech-gated by TAM Damage/Note events.\r\n");
    append("Arcade Quest command-list Difficulty remains intentionally unhooked because its ABI is not preserved.\r\n");
    return TRUE;
}
