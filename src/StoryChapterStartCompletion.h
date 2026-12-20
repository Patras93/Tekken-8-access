// v1.8.38 STORY CHAPTER START COMPLETION
// Reuses the already-installed ExtendedText channel 24. No new game CALL is
// patched by this module.
//
// Polaris Steam build 27234463 exact native evidence:
// - 0x06016D33 -> 0x02CC6DD0 SetChapterTitleText(two FString)
//   main-story branch; immediately prior code formats
//   TEXT_000_UI_STORYMENU_MAIN_CHAPTER_%03d and
//   TEXT_000_UI_STORYMENU_CHAPTER_TITLE_%03d.
// - 0x06016DA4 -> 0x02CC6DD0 SetChapterTitleText(two FString)
//   DLC branch; immediately prior code formats
//   TEXT_008_UI_DLC_STORY_CHAPTER_NO_%03d and
//   TEXT_008_UI_DLC_STORY_CHAPTER_TITLE_%03d.
// - /Game/UI/Widget/Story_ChapterTitle/WBP_Story_ChapterTitle is present in
//   the exact executable next to the chapter-title localization families.
//
// ExtendedText resolves both FStrings through the game's localization table
// before calling storyChapterStartCapture(). This module only changes speech
// policy: the complete chapter heading/title is spoken once per real change,
// while repeated overlay redraws are suppressed. The original game function
// is still called by extendedTap24.

static ExtendedLock g_storyChapterStartLock={0};
struct StoryChapterStartState{
    void* owner;
    u64 lastSeen;
    u64 lastSpoken;
    BOOL pending;
    WCHAR last[1024];
    WCHAR pendingText[1024];
};
static StoryChapterStartState g_storyChapterStartStates[4];
static i32 g_storyChapterStartReplace=0;

static BOOL storyChapterStartEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static StoryChapterStartState* storyChapterStartGet(void*owner){
    if(!owner)return 0;
    for(int i=0;i<4;i++)if(g_storyChapterStartStates[i].owner==owner)return &g_storyChapterStartStates[i];
    for(int i=0;i<4;i++)if(!g_storyChapterStartStates[i].owner){
        StoryChapterStartState*s=&g_storyChapterStartStates[i];s->owner=owner;s->lastSeen=0;s->lastSpoken=0;s->pending=FALSE;s->last[0]=0;s->pendingText[0]=0;return s;
    }
    StoryChapterStartState*s=&g_storyChapterStartStates[g_storyChapterStartReplace++&3];
    s->owner=owner;s->lastSeen=0;s->lastSpoken=0;s->pending=FALSE;s->last[0]=0;s->pendingText[0]=0;return s;
}

// TRUE means channel 24 has been consumed by the dedicated Chapter Start
// policy and must not also enter the generic ExtendedText redraw queue.
static BOOL storyChapterStartCapture(void*self,const WCHAR*text){
    if(!self||!text||!*text)return FALSE;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyChapterStartLock);
    StoryChapterStartState*s=storyChapterStartGet(self);
    if(!s){ReleaseSRWLockExclusive(&g_storyChapterStartLock);return FALSE;}
    s->lastSeen=now;
    const BOOL same=storyChapterStartEq(s->last,text);
    // The title overlay can redraw repeatedly while it is on screen. Keep a
    // long enough same-text guard to prevent NVDA loops, but allow a later
    // same-chapter replay/re-entry to announce again.
    if(!same||now-s->lastSpoken>=8000){
        copyW(s->last,1024,text);copyW(s->pendingText,1024,text);s->pending=TRUE;
    }
    ReleaseSRWLockExclusive(&g_storyChapterStartLock);
    return TRUE;
}

static BOOL storyChapterStartAppend(WCHAR*out,int cap,const WCHAR*text){
    if(!out||cap<2||!text||!*text)return FALSE;
    unsigned int n=wlen16(out),m=wlen16(text);
    if(n+m+(n?2:0)+1>(unsigned int)cap)return FALSE;
    if(n){out[n++]='.';out[n++]=' ';}
    copyW(out+n,cap-(int)n,text);return TRUE;
}

// Drained by the existing accessibility worker after the game's original
// SetChapterTitleText has returned, so speech follows the native UI update.
static void storyChapterStartDrain(WCHAR*out,int cap){
    WCHAR pending[1024];pending[0]=0;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_storyChapterStartLock);
    StoryChapterStartState*pick=0;
    for(int i=0;i<4;i++)if(g_storyChapterStartStates[i].pending){
        if(!pick||g_storyChapterStartStates[i].lastSeen<pick->lastSeen)pick=&g_storyChapterStartStates[i];
    }
    if(pick){
        copyW(pending,1024,pick->pendingText);pick->pending=FALSE;pick->pendingText[0]=0;pick->lastSpoken=now;
    }
    ReleaseSRWLockExclusive(&g_storyChapterStartLock);
    if(pending[0])storyChapterStartAppend(out,cap,pending);
}
