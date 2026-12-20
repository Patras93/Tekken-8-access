// v1.8.40 STORY MOVIEPLAYER / SUBTITLES COMPLETION
// Exact fixed-CALL hooks grounded in Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Static proof chain:
//   CRI Mana OnSubtitleChanged__DelegateSignature owns a single property named
//   Subtitle. Its generated property flags end in EPropertyGenFlags::Text
//   (0x1D), therefore the callback payload is an FText, not an FString.
//
//   UPolarisMoviePlayer::HandleManaComponentSubtitleChanged receives that
//   FText. The generated exec thunk makes the only direct native call:
//     CALL RVA 0x025D4685 -> native RVA 0x0260E510
//
//   The exact same Polaris build exposes KismetTextLibrary Conv_TextToString.
//   Its generated exec thunk proves the native conversion ABI:
//     native RVA 0x05027470
//     FString* Conv_TextToString(FString* out, const FText* in)
//
//   UPolarisUMGStoryMoviePlayer::OnSubtitleUpdate is a notification-only
//   generated event. The Story caller invokes it at:
//     CALL RVA 0x05D056BD -> wrapper RVA 0x02CCBD70
//
// v1.8.40 therefore does NOT guess FText internals and does NOT speak every
// movie subtitle globally. The UPolarisMoviePlayer callback only caches the
// exact game-converted subtitle. Speech happens only when the proven Story
// OnSubtitleUpdate CALL follows while that capture is fresh. This keeps the
// new channel scoped to Story MoviePlayer without scanning UObject/class data.
//
// No Probe, signature scan, UObject/FName/FProperty/widget scan or FText
// memory-layout guess is used.

static const u64 kStoryMovieSubtitleCaptureCallRva=0x025D4685ULL;
static const u64 kStoryMovieSubtitleCaptureNativeRva=0x0260E510ULL;
static const u8  kStoryMovieSubtitleCaptureCallBytes[5]={0xE8,0x86,0x9E,0x03,0x00};

static const u64 kStoryMovieSubtitleUpdateCallRva=0x05D056BDULL;
static const u64 kStoryMovieSubtitleUpdateWrapperRva=0x02CCBD70ULL;
static const u8  kStoryMovieSubtitleUpdateCallBytes[5]={0xE8,0xAE,0x66,0xFC,0xFC};

static const u64 kStoryMovieFTextToStringNativeRva=0x05027470ULL;

typedef void (*PFN_StoryMovieSubtitleChanged)(void*,const void*);
typedef void (*PFN_StoryMovieSubtitleUpdate)(void*);
typedef FStringRaw* (*PFN_StoryMovieFTextToString)(FStringRaw*,const void*);

static PFN_StoryMovieSubtitleChanged g_storyMovieSubtitleOrig=0;
static PFN_StoryMovieSubtitleUpdate g_storyMovieUpdateOrig=0;
static PFN_StoryMovieFTextToString g_storyMovieFTextToString=0;
static BOOL g_storyMovieSubtitleInstalled=FALSE;

static ExtendedLock g_storyMovieSubtitleLock={0};
static WCHAR g_storyMovieSubtitlePending[2048]={0};
static u64 g_storyMovieSubtitlePendingAt=0;
static WCHAR g_storyMovieSubtitleLastSpoken[2048]={0};
static u64 g_storyMovieSubtitleLastSpokenAt=0;

static BOOL storyMovieSubtitleEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}

static void storyMovieCaptureExactFText(const void*text,WCHAR*out,int cap){
    if(!out||cap<2){return;}out[0]=0;
    if(!text||!g_storyMovieFTextToString)return;
    FStringRaw converted={0,0,0};
    __try{
        g_storyMovieFTextToString(&converted,text);
        if(converted.data&&converted.num>0&&converted.num<=4096)
            copyFStringAt((const u8*)&converted,0,out,cap);
    }__except(1){out[0]=0;}
    if(converted.data&&g_unrealStringFree){
        __try{g_unrealStringFree(converted.data);}__except(1){}
    }
}

static void storyMovieSubtitleChangedTap(void*self,const void*subtitleText){
    // Convert while the exact FText callback argument is alive. Conversion is
    // performed by the game's own native Conv_TextToString, never by peeking
    // into FText internals.
    WCHAR captured[2048];captured[0]=0;
    storyMovieCaptureExactFText(subtitleText,captured,2048);

    // Arm the pending line before the original handler. If the game's own
    // handler synchronously causes the Story UMG update, that exact update can
    // already consume this text.
    AcquireSRWLockExclusive(&g_storyMovieSubtitleLock);
    // Empty subtitle is meaningful as a clear. Clear the pending line so a
    // later Story redraw can never replay stale dialogue.
    if(captured[0])copyW(g_storyMovieSubtitlePending,2048,captured);
    else g_storyMovieSubtitlePending[0]=0;
    g_storyMovieSubtitlePendingAt=GetTickCount64();
    ReleaseSRWLockExclusive(&g_storyMovieSubtitleLock);

    PFN_StoryMovieSubtitleChanged f=g_storyMovieSubtitleOrig;
    if(f)f(self,subtitleText);
}

static void storyMovieSubtitleUpdateTap(void*self){
    PFN_StoryMovieSubtitleUpdate f=g_storyMovieUpdateOrig;
    if(f)f(self);

    WCHAR speak[2048];speak[0]=0;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyMovieSubtitleLock);
    // The Story UMG event has no text payload. Consume only a fresh subtitle
    // captured from the native UPolarisMoviePlayer callback immediately before
    // this notification. One-shot consumption prevents redraw replays.
    if(g_storyMovieSubtitlePending[0]&&now-g_storyMovieSubtitlePendingAt<=2000ULL){
        if(!storyMovieSubtitleEq(g_storyMovieSubtitlePending,g_storyMovieSubtitleLastSpoken)||
           now-g_storyMovieSubtitleLastSpokenAt>1500ULL){
            copyW(speak,2048,g_storyMovieSubtitlePending);
            copyW(g_storyMovieSubtitleLastSpoken,2048,g_storyMovieSubtitlePending);
            g_storyMovieSubtitleLastSpokenAt=now;
        }
    }
    g_storyMovieSubtitlePending[0]=0;
    g_storyMovieSubtitlePendingAt=0;
    ReleaseSRWLockExclusive(&g_storyMovieSubtitleLock);
    if(speak[0])queueSpeech(speak);
}

static BOOL installStoryMoviePlayerSubtitleCompletion(){
    if(!g_moduleBase)return FALSE;
    if(!verifyCall(g_moduleBase+kStoryMovieSubtitleCaptureCallRva,
                   kStoryMovieSubtitleCaptureCallBytes,
                   g_moduleBase+kStoryMovieSubtitleCaptureNativeRva)){
        append("ERROR: Story MoviePlayer subtitle FText callback CALL mismatch.\r\n");return FALSE;
    }
    if(!verifyCall(g_moduleBase+kStoryMovieSubtitleUpdateCallRva,
                   kStoryMovieSubtitleUpdateCallBytes,
                   g_moduleBase+kStoryMovieSubtitleUpdateWrapperRva)){
        append("ERROR: Story MoviePlayer OnSubtitleUpdate CALL mismatch.\r\n");return FALSE;
    }

    g_storyMovieSubtitleOrig=(PFN_StoryMovieSubtitleChanged)(g_moduleBase+kStoryMovieSubtitleCaptureNativeRva);
    g_storyMovieUpdateOrig=(PFN_StoryMovieSubtitleUpdate)(g_moduleBase+kStoryMovieSubtitleUpdateWrapperRva);
    g_storyMovieFTextToString=(PFN_StoryMovieFTextToString)(g_moduleBase+kStoryMovieFTextToStringNativeRva);
    g_unrealStringFree=(PFN_UnrealStringFree)(g_moduleBase+kUnrealStringFreeRva);

    u8*relay=allocRelayPageNear(g_moduleBase+kStoryMovieSubtitleCaptureCallRva);
    if(!relay){append("ERROR: Story MoviePlayer subtitle relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&storyMovieSubtitleChangedTap);
    emitAbsJump(relay+0x20,(const void*)&storyMovieSubtitleUpdateTap);
    if(!rel32Fits(g_moduleBase+kStoryMovieSubtitleCaptureCallRva+5,relay+0x00)||
       !rel32Fits(g_moduleBase+kStoryMovieSubtitleUpdateCallRva+5,relay+0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story MoviePlayer subtitle relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x40)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story MoviePlayer subtitle relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story MoviePlayer subtitle relay protection failed.\r\n");return FALSE;
    }

    if(!patchCall(g_moduleBase+kStoryMovieSubtitleCaptureCallRva,relay+0x00)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story MoviePlayer subtitle capture patch failed.\r\n");return FALSE;
    }
    if(!patchCall(g_moduleBase+kStoryMovieSubtitleUpdateCallRva,relay+0x20)){
        BOOL restored=patchCall(g_moduleBase+kStoryMovieSubtitleCaptureCallRva,
                                g_moduleBase+kStoryMovieSubtitleCaptureNativeRva);
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Story MoviePlayer update patch failed; capture rolled back.\r\n":
                        "ERROR: Story MoviePlayer rollback incomplete; restart game.\r\n");
        return FALSE;
    }

    g_storyMovieSubtitleInstalled=TRUE;
    append("Story MoviePlayer: exact CRI FText subtitles gated by Story OnSubtitleUpdate enabled.\r\n");
    append("Story MoviePlayer: native Conv_TextToString used; no FText layout guess or global movie speech.\r\n");
    return TRUE;
}
