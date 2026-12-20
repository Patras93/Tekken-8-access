// v1.8.58-preview PRACTICE COMBAT EVENT FEEDBACK
//
// Exact native Polaris Steam build 27234463 semantic events:
//   OnCleanHitInMessage    call 0x05DD36E5 -> 0x02CAB140
//   OnCounterHitInMessage  call 0x05DD3B55 -> 0x02CAB480
//   OnPunishInMessage      call 0x05DDC365 -> 0x02CAB580
//   OnTornadoInMessage     call 0x05DE2465 -> 0x02CAB700
//   OnWallHitIn            call 0x05DDB853 -> 0x02CAB780
//   OnSuccessIn            call 0x05DDB5B3 -> 0x02CAB640
//
// Full wrapper argument ABI is not retained in the preserved inventory.
// Therefore v1.8.58 deliberately does NOT cast these wrappers to guessed C++
// signatures. Each replacement CALL enters a tiny machine-code relay which:
//   1. sets one byte flag using only volatile R10,
//   2. uses volatile RAX to tail-jump to the original wrapper,
//   3. never touches RCX/RDX/R8/R9, XMM arguments or the caller's stack.
// The original CALL return address is therefore preserved exactly.
//
// Speech labels are grounded in the embedded Polish Practice localization:
//   TEXT_000_UI_PRACTICE_247 -> "Clean Hit"
//   TEXT_000_UI_PRACTICE_503 -> "SUCCESS!"
//   TEXT_000_UI_PRACTICE_662 -> "Kontratak (counter hit / CH)"
//   TEXT_000_UI_PRACTICE_663 -> "Kara" and "Ściana"
//   TEXT_000_UI_PRACTICE_724 -> "Tornado"
// Only the verified UI label itself is spoken; explanatory help text is not.

static const u64 kPCECleanTarget  =0x02CAB140ULL;
static const u64 kPCECounterTarget=0x02CAB480ULL;
static const u64 kPCEPunishTarget =0x02CAB580ULL;
static const u64 kPCETornadoTarget=0x02CAB700ULL;
static const u64 kPCEWallTarget   =0x02CAB780ULL;
static const u64 kPCESuccessTarget=0x02CAB640ULL;

static const u64 kPCECleanCall  =0x05DD36E5ULL;
static const u64 kPCECounterCall=0x05DD3B55ULL;
static const u64 kPCEPunishCall =0x05DDC365ULL;
static const u64 kPCETornadoCall=0x05DE2465ULL;
static const u64 kPCEWallCall   =0x05DDB853ULL;
static const u64 kPCESuccessCall=0x05DDB5B3ULL;

static const u8 kPCECleanBytes  [5]={0xE8,0x56,0x7A,0xED,0xFC};
static const u8 kPCECounterBytes[5]={0xE8,0x26,0x79,0xED,0xFC};
static const u8 kPCEPunishBytes [5]={0xE8,0x16,0xF2,0xEC,0xFC};
static const u8 kPCETornadoBytes[5]={0xE8,0x96,0x92,0xEC,0xFC};
static const u8 kPCEWallBytes   [5]={0xE8,0x28,0xFF,0xEC,0xFC};
static const u8 kPCESuccessBytes[5]={0xE8,0x88,0x00,0xED,0xFC};

static volatile u8 g_pceClean=0;
static volatile u8 g_pceCounter=0;
static volatile u8 g_pcePunish=0;
static volatile u8 g_pceTornado=0;
static volatile u8 g_pceWall=0;
static volatile u8 g_pceSuccess=0;
static WCHAR g_pceLast[128]={0};
static u64 g_pceLastAt=0;

// mov r10,flag ; mov byte ptr [r10],1 ; mov rax,original ; jmp rax
// R10/RAX are volatile in Windows x64. Original argument registers are untouched.
static void emitPracticeCombatFlagRelay(u8*p,volatile u8*flag,const void*original){
    unsigned int n=0;
    p[n++]=0x49;p[n++]=0xBA;u64 f=(u64)flag;
    for(int i=0;i<8;i++)p[n++]=(u8)((f>>(i*8))&0xFF);
    p[n++]=0x41;p[n++]=0xC6;p[n++]=0x02;p[n++]=0x01;
    p[n++]=0x48;p[n++]=0xB8;u64 o=(u64)original;
    for(int i=0;i<8;i++)p[n++]=(u8)((o>>(i*8))&0xFF);
    p[n++]=0xFF;p[n++]=0xE0;
}

static void practiceCombatEventDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;
    const u8 h=g_pceClean,c=g_pceCounter,p=g_pcePunish,t=g_pceTornado,w=g_pceWall,s=g_pceSuccess;
    if(!h&&!c&&!p&&!t&&!w&&!s)return;
    if(h)g_pceClean=0;if(c)g_pceCounter=0;if(p)g_pcePunish=0;if(t)g_pceTornado=0;if(w)g_pceWall=0;if(s)g_pceSuccess=0;
    WCHAR speech[128];speech[0]=0;unsigned int pos=0;
    if(h){pos=appendW(speech,128,pos,(const WCHAR*)L"Clean Hit");}
    if(c){if(pos)pos=appendW(speech,128,pos,(const WCHAR*)L", ");pos=appendW(speech,128,pos,(const WCHAR*)L"Kontratak");}
    if(p){if(pos)pos=appendW(speech,128,pos,(const WCHAR*)L", ");pos=appendW(speech,128,pos,(const WCHAR*)L"Kara");}
    if(t){if(pos)pos=appendW(speech,128,pos,(const WCHAR*)L", ");pos=appendW(speech,128,pos,(const WCHAR*)L"Tornado");}
    if(w){if(pos)pos=appendW(speech,128,pos,(const WCHAR*)L", ");pos=appendW(speech,128,pos,(const WCHAR*)L"Ściana");}
    if(s){if(pos)pos=appendW(speech,128,pos,(const WCHAR*)L", ");pos=appendW(speech,128,pos,(const WCHAR*)L"SUCCESS!");}
    if(!speech[0])return;
    const u64 now=GetTickCount64();
    if(arcadeQuestTaskEq(speech,g_pceLast)&&now-g_pceLastAt<180ULL)return;
    copyW(g_pceLast,128,speech);g_pceLastAt=now;copyW(out,(unsigned int)cap,speech);
}

static BOOL installPracticeCombatEventCompletion(){
    if(!g_moduleBase)return FALSE;
    const u64 calls[6]={kPCECleanCall,kPCECounterCall,kPCEPunishCall,kPCETornadoCall,kPCEWallCall,kPCESuccessCall};
    const u64 targets[6]={kPCECleanTarget,kPCECounterTarget,kPCEPunishTarget,kPCETornadoTarget,kPCEWallTarget,kPCESuccessTarget};
    const u8*bytes[6]={kPCECleanBytes,kPCECounterBytes,kPCEPunishBytes,kPCETornadoBytes,kPCEWallBytes,kPCESuccessBytes};
    volatile u8*flags[6]={&g_pceClean,&g_pceCounter,&g_pcePunish,&g_pceTornado,&g_pceWall,&g_pceSuccess};
    for(int i=0;i<6;i++)if(!verifyCall(g_moduleBase+calls[i],bytes[i],g_moduleBase+targets[i])){
        logHex("ERROR: Practice Combat Event CALL mismatch at RVA ",calls[i]);return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+calls[0]);
    if(!relay){append("ERROR: Practice Combat Event relay allocation failed.\r\n");return FALSE;}
    for(int i=0;i<6;i++)emitPracticeCombatFlagRelay(relay+i*0x40,flags[i],g_moduleBase+targets[i]);
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x200)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    for(int i=0;i<6;i++)if(!rel32Fits(g_moduleBase+calls[i]+5,relay+i*0x40)){
        append("ERROR: Practice Combat Event relay outside rel32 range.\r\n");return FALSE;
    }
    for(int i=0;i<6;i++)if(!patchCall(g_moduleBase+calls[i],relay+i*0x40))return FALSE;
    append("Practice Combat Event feedback installed: Clean Hit/Counter/Punish/Tornado/Wall/Success.\r\n");
    return TRUE;
}
