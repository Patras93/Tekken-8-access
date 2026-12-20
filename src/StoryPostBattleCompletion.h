// v1.8.42 STORY POST-BATTLE TRANSITION COMPLETION
// Exact fixed-CALL hooks grounded in Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Polaris does NOT expose a separate UPolarisUMGStoryResult/ChapterResult class.
// The verified end-of-battle Story path instead exposes these native events:
//   OnPostBattleStart       (two generated wrappers/callers)
//   OnPostBattleEnd         (two generated wrappers/callers)
//   OnPostBattleNextStart / OnPostBattleNextEnd
//   OnPostBattleNpcStart  / OnPostBattleNpcEnd
//
// v1.8.42 hooks only the eight exact direct CALLs below. Speech mirrors the
// verified event semantics; it does not invent chapter-clear/reward meaning.
// Duplicate generated Start/End variants are collapsed by a short event-id
// dedupe window. No Probe, signature scan or runtime UObject/FName scan is used.

static const u64 kStoryPostBattleEnd1CallRva=0x0602B1D4ULL;
static const u64 kStoryPostBattleEnd1Rva=0x02CCB430ULL;
static const u64 kStoryPostBattleEnd2CallRva=0x0602B264ULL;
static const u64 kStoryPostBattleEnd2Rva=0x02CCB470ULL;
static const u64 kStoryPostBattleNextEndCallRva=0x0602B304ULL;
static const u64 kStoryPostBattleNextEndRva=0x02CCB4B0ULL;
static const u64 kStoryPostBattleNextStartCallRva=0x0602B3A4ULL;
static const u64 kStoryPostBattleNextStartRva=0x02CCB4F0ULL;
static const u64 kStoryPostBattleNpcEndCallRva=0x0602B444ULL;
static const u64 kStoryPostBattleNpcEndRva=0x02CCB530ULL;
static const u64 kStoryPostBattleNpcStartCallRva=0x0602B4E4ULL;
static const u64 kStoryPostBattleNpcStartRva=0x02CCB570ULL;
static const u64 kStoryPostBattleStartArgsCallRva=0x0602B597ULL;
static const u64 kStoryPostBattleStartArgsRva=0x02CCB5B0ULL;
static const u64 kStoryPostBattleStartCallRva=0x0602B634ULL;
static const u64 kStoryPostBattleStartRva=0x02CCB600ULL;

static const u8 kStoryPostBattleEnd1Bytes[5]={0xE8,0x57,0x02,0xCA,0xFC};
static const u8 kStoryPostBattleEnd2Bytes[5]={0xE8,0x07,0x02,0xCA,0xFC};
static const u8 kStoryPostBattleNextEndBytes[5]={0xE8,0xA7,0x01,0xCA,0xFC};
static const u8 kStoryPostBattleNextStartBytes[5]={0xE8,0x47,0x01,0xCA,0xFC};
static const u8 kStoryPostBattleNpcEndBytes[5]={0xE8,0xE7,0x00,0xCA,0xFC};
static const u8 kStoryPostBattleNpcStartBytes[5]={0xE8,0x87,0x00,0xCA,0xFC};
static const u8 kStoryPostBattleStartArgsBytes[5]={0xE8,0x14,0x00,0xCA,0xFC};
static const u8 kStoryPostBattleStartBytes[5]={0xE8,0xC7,0xFF,0xC9,0xFC};

typedef void(*PFN_StoryPostBattleVoid)(void*);
typedef void(*PFN_StoryPostBattleStartArgs)(void*,i32,i32);

static PFN_StoryPostBattleVoid g_storyPostEnd1Orig=0;
static PFN_StoryPostBattleVoid g_storyPostEnd2Orig=0;
static PFN_StoryPostBattleVoid g_storyPostNextEndOrig=0;
static PFN_StoryPostBattleVoid g_storyPostNextStartOrig=0;
static PFN_StoryPostBattleVoid g_storyPostNpcEndOrig=0;
static PFN_StoryPostBattleVoid g_storyPostNpcStartOrig=0;
static PFN_StoryPostBattleStartArgs g_storyPostStartArgsOrig=0;
static PFN_StoryPostBattleVoid g_storyPostStartOrig=0;
static BOOL g_storyPostBattleInstalled=FALSE;

static ExtendedLock g_storyPostBattleLock={0};
static i32 g_storyPostBattleLastEvent=0;
static u64 g_storyPostBattleLastAt=0;

static BOOL storyPostBattleFresh(i32 eventId){
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyPostBattleLock);
    const BOOL fresh=!(g_storyPostBattleLastEvent==eventId && now-g_storyPostBattleLastAt<350ULL);
    if(fresh){g_storyPostBattleLastEvent=eventId;g_storyPostBattleLastAt=now;}
    ReleaseSRWLockExclusive(&g_storyPostBattleLock);return fresh;
}
static void storyPostBattleSpeak(i32 eventId){
    if(!storyPostBattleFresh(eventId))return;
    // Wording intentionally mirrors the exact native event names. It does not
    // claim chapter clear, reward state, win/loss, or automatic progression.
    static const WCHAR s1[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','s','t','a','r','t',0};
    static const WCHAR s2[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','e','n','d',0};
    static const WCHAR s3[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','n','e','x','t',' ','s','t','a','r','t',0};
    static const WCHAR s4[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','n','e','x','t',' ','e','n','d',0};
    static const WCHAR s5[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','N','P','C',' ','s','t','a','r','t',0};
    static const WCHAR s6[]={'P','o','s','t',' ','b','a','t','t','l','e',' ','N','P','C',' ','e','n','d',0};
    const WCHAR*s=eventId==1?s1:eventId==2?s2:eventId==3?s3:eventId==4?s4:eventId==5?s5:s6;
    queueSpeech(s);
}

static void storyPostEnd1Tap(void*self){PFN_StoryPostBattleVoid f=g_storyPostEnd1Orig;if(f)f(self);storyPostBattleSpeak(2);}
static void storyPostEnd2Tap(void*self){PFN_StoryPostBattleVoid f=g_storyPostEnd2Orig;if(f)f(self);storyPostBattleSpeak(2);}
static void storyPostNextEndTap(void*self){PFN_StoryPostBattleVoid f=g_storyPostNextEndOrig;if(f)f(self);storyPostBattleSpeak(4);}
static void storyPostNextStartTap(void*self){PFN_StoryPostBattleVoid f=g_storyPostNextStartOrig;if(f)f(self);storyPostBattleSpeak(3);}
static void storyPostNpcEndTap(void*self){PFN_StoryPostBattleVoid f=g_storyPostNpcEndOrig;if(f)f(self);storyPostBattleSpeak(6);}
static void storyPostNpcStartTap(void*self){PFN_StoryPostBattleVoid f=g_storyPostNpcStartOrig;if(f)f(self);storyPostBattleSpeak(5);}
static void storyPostStartArgsTap(void*self,i32 a,i32 b){PFN_StoryPostBattleStartArgs f=g_storyPostStartArgsOrig;if(f)f(self,a,b);storyPostBattleSpeak(1);}
static void storyPostStartTap(void*self){PFN_StoryPostBattleVoid f=g_storyPostStartOrig;if(f)f(self);storyPostBattleSpeak(1);}

static BOOL installStoryPostBattleCompletion(){
    if(!g_moduleBase)return FALSE;
    const u64 sites[8]={kStoryPostBattleEnd1CallRva,kStoryPostBattleEnd2CallRva,kStoryPostBattleNextEndCallRva,kStoryPostBattleNextStartCallRva,
                        kStoryPostBattleNpcEndCallRva,kStoryPostBattleNpcStartCallRva,kStoryPostBattleStartArgsCallRva,kStoryPostBattleStartCallRva};
    const u64 targets[8]={kStoryPostBattleEnd1Rva,kStoryPostBattleEnd2Rva,kStoryPostBattleNextEndRva,kStoryPostBattleNextStartRva,
                          kStoryPostBattleNpcEndRva,kStoryPostBattleNpcStartRva,kStoryPostBattleStartArgsRva,kStoryPostBattleStartRva};
    const u8*bytes[8]={kStoryPostBattleEnd1Bytes,kStoryPostBattleEnd2Bytes,kStoryPostBattleNextEndBytes,kStoryPostBattleNextStartBytes,
                       kStoryPostBattleNpcEndBytes,kStoryPostBattleNpcStartBytes,kStoryPostBattleStartArgsBytes,kStoryPostBattleStartBytes};
    for(int i=0;i<8;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i])){
        append("ERROR: Story post-battle exact CALL verification failed.\r\n");return FALSE;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStoryPostBattleEnd1CallRva);
    if(!relay){append("ERROR: Story post-battle relay allocation failed.\r\n");return FALSE;}
    const void*taps[8]={(const void*)&storyPostEnd1Tap,(const void*)&storyPostEnd2Tap,(const void*)&storyPostNextEndTap,(const void*)&storyPostNextStartTap,
                        (const void*)&storyPostNpcEndTap,(const void*)&storyPostNpcStartTap,(const void*)&storyPostStartArgsTap,(const void*)&storyPostStartTap};
    for(int i=0;i<8;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<8;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story post-battle relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x100)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story post-battle relay flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story post-battle relay protection failed.\r\n");return FALSE;
    }
    g_storyPostEnd1Orig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleEnd1Rva);
    g_storyPostEnd2Orig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleEnd2Rva);
    g_storyPostNextEndOrig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleNextEndRva);
    g_storyPostNextStartOrig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleNextStartRva);
    g_storyPostNpcEndOrig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleNpcEndRva);
    g_storyPostNpcStartOrig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleNpcStartRva);
    g_storyPostStartArgsOrig=(PFN_StoryPostBattleStartArgs)(g_moduleBase+kStoryPostBattleStartArgsRva);
    g_storyPostStartOrig=(PFN_StoryPostBattleVoid)(g_moduleBase+kStoryPostBattleStartRva);
    for(int i=0;i<8;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Story post-battle install rolled back.\r\n":"ERROR: Story post-battle rollback incomplete; restart game.\r\n");return FALSE;
    }
    g_storyPostBattleInstalled=TRUE;
    append("Story post-battle: exact Start/End, Next and NPC transition events enabled.\r\n");
    append("Story post-battle: no separate StoryResult/ChapterResult class is claimed.\r\n");
    return TRUE;
}
