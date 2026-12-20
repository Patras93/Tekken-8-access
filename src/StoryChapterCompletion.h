// v1.8.36 STORY CHAPTER SELECT COMPLETION
// Exact fixed-CALL hooks grounded in Polaris Steam build 27234463.
//
// Proven native flow:
// - caller 0x05FC0630 formats TEXT_000_UI_STORYMENU_MAIN_CHAPTER_%03d and
//   TEXT_000_UI_STORYMENU_CHAPTER_TITLE_%03d, then calls the already-owned
//   SetChapterTitleText exact FString channel at 0x0601CDC8 and immediately
//   follows it with SelectPanel(index, selected) at 0x0601CDFF.
// - DecidePanel receives the current native panel index at 0x0600F0A0.
// - SetClearIconVisibility receives panel index + bool at 0x06010D15.
//
// v1.8.36 does NOT patch SetChapterTitleText a second time. Instead,
// ExtendedText channel 20 hands its already-resolved exact title to
// storyChapterCaptureTitle(); SelectPanel binds it to the exact native index
// and speaks only the selected panel. This prevents redraw/list dumps while
// preserving the game's own localized chapter text.
//
// The verified Clear-icon bool is cached and appended as "Clear" only when
// the native icon is visible. No locked/unlocked meaning is invented.
// No Probe, signature scan or runtime UObject/FName/FProperty/widget scan.

struct StoryChapterSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kStoryChapterB00[5]={0xE8,0xDC,0x63,0xCA,0xFC}; // SelectPanel
static const u8 kStoryChapterB01[5]={0xE8,0xDB,0x34,0xCB,0xFC}; // DecidePanel
static const u8 kStoryChapterB02[5]={0xE8,0x06,0x27,0xCB,0xFC}; // SetClearIconVisibility
static const StoryChapterSite kStoryChapterSites[]={
    {0x0601CDFFULL,0x02CC31E0ULL,kStoryChapterB00,0},
    {0x0600F0A0ULL,0x02CC2580ULL,kStoryChapterB01,1},
    {0x06010D15ULL,0x02CC3420ULL,kStoryChapterB02,2}
};

typedef void(*PFN_StorySelectPanel)(void*,i32,u8);
typedef void(*PFN_StoryDecidePanel)(void*,i32);
typedef void(*PFN_StoryClearIcon)(void*,i32,u8);
static PFN_StorySelectPanel g_storySelectOrig=0;
static PFN_StoryDecidePanel g_storyDecideOrig=0;
static PFN_StoryClearIcon g_storyClearOrig=0;
static BOOL g_storyChapterInstalled=FALSE;

struct StoryChapterCache{
    void* owner;
    i32 selected;
    BOOL pending;
    u64 pendingAt;
    WCHAR pendingTitle[1024];
    BOOL titleValid[32];
    WCHAR title[32][1024];
    BOOL clearKnown[32];
    BOOL clearVisible[32];
    WCHAR lastSpeech[1152];
    u64 lastSpeechAt;
};
static StoryChapterCache g_storyChapterCache[4];
static i32 g_storyChapterReplace=0;

static BOOL storyChapterEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static void storyChapterReset(StoryChapterCache*c,void*owner){
    if(!c)return;c->owner=owner;c->selected=-1;c->pending=FALSE;c->pendingAt=0;
    c->pendingTitle[0]=0;c->lastSpeech[0]=0;c->lastSpeechAt=0;
    for(int i=0;i<32;i++){c->titleValid[i]=FALSE;c->title[i][0]=0;c->clearKnown[i]=FALSE;c->clearVisible[i]=FALSE;}
}
static StoryChapterCache* storyChapterGet(void*owner,BOOL create){
    if(!owner)return 0;
    for(int i=0;i<4;i++)if(g_storyChapterCache[i].owner==owner)return &g_storyChapterCache[i];
    if(!create)return 0;
    for(int i=0;i<4;i++)if(!g_storyChapterCache[i].owner){storyChapterReset(&g_storyChapterCache[i],owner);return &g_storyChapterCache[i];}
    StoryChapterCache*c=&g_storyChapterCache[g_storyChapterReplace++&3];storyChapterReset(c,owner);return c;
}

// Called only by ExtendedText channel 20, whose sole direct CALL in this
// build is Story Chapter Select SetChapterTitleText at 0x0601CDC8.
// TRUE means the generic ExtendedText queue should not speak this redraw;
// SelectPanel will speak it only if the panel is actually selected.
static BOOL storyChapterCaptureTitle(void*self,const WCHAR*text){
    if(!g_storyChapterInstalled||!self||!text||!*text)return FALSE;
    StoryChapterCache*c=storyChapterGet(self,TRUE);if(!c)return FALSE;
    copyW(c->pendingTitle,1024,text);c->pending=TRUE;c->pendingAt=GetTickCount64();return TRUE;
}
static void storyChapterMakeSpeech(StoryChapterCache*c,i32 index,WCHAR*out,int cap){
    if(!out||cap<2){return;}out[0]=0;
    if(!c||index<0||index>=32||!c->titleValid[index]||!c->title[index][0])return;
    copyW(out,cap,c->title[index]);
    if(c->clearKnown[index]&&c->clearVisible[index]){
        static const WCHAR clearText[]={'C','l','e','a','r',0};
        unsigned int n=wlen16(out);if(n+8<(unsigned int)cap){out[n++]='.';out[n++]=' ';copyW(out+n,cap-(int)n,clearText);}
    }
}
static void storyChapterSpeak(StoryChapterCache*c,i32 index,BOOL force){
    WCHAR out[1152];storyChapterMakeSpeech(c,index,out,1152);if(!out[0])return;
    u64 now=GetTickCount64();
    if(!force&&storyChapterEq(out,c->lastSpeech)&&now-c->lastSpeechAt<250)return;
    copyW(c->lastSpeech,1152,out);c->lastSpeechAt=now;queueSpeech(out);
}
static void storyChapterSelectTap(void*self,i32 index,u8 selected){
    PFN_StorySelectPanel f=g_storySelectOrig;if(f)f(self,index,selected);
    StoryChapterCache*c=storyChapterGet(self,TRUE);if(!c)return;
    u64 now=GetTickCount64();
    if(c->pending){
        if(index>=0&&index<32&&now-c->pendingAt<=250&&c->pendingTitle[0]){
            copyW(c->title[index],1024,c->pendingTitle);c->titleValid[index]=TRUE;
        }
        c->pending=FALSE;c->pendingTitle[0]=0;
    }
    if(!selected)return;
    c->selected=index;storyChapterSpeak(c,index,FALSE);
}
static void storyChapterDecideTap(void*self,i32 index){
    PFN_StoryDecidePanel f=g_storyDecideOrig;if(f)f(self,index);
    StoryChapterCache*c=storyChapterGet(self,FALSE);if(!c)return;
    if(index>=0&&index<32){c->selected=index;storyChapterSpeak(c,index,TRUE);}
}
static void storyChapterClearTap(void*self,i32 index,u8 visible){
    PFN_StoryClearIcon f=g_storyClearOrig;if(f)f(self,index,visible);
    if(index<0||index>=32)return;StoryChapterCache*c=storyChapterGet(self,TRUE);if(!c)return;
    c->clearKnown[index]=TRUE;c->clearVisible[index]=visible?TRUE:FALSE;
}

static BOOL installStoryChapterCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kStoryChapterSites)/sizeof(kStoryChapterSites[0]));if(count!=3)return FALSE;
    for(int i=0;i<count;i++){
        const StoryChapterSite&s=kStoryChapterSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Story Chapter Select exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStoryChapterSites[0].site);
    if(!relay){append("ERROR: Story Chapter Select relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&storyChapterSelectTap);
    emitAbsJump(relay+0x20,(const void*)&storyChapterDecideTap);
    emitAbsJump(relay+0x40,(const void*)&storyChapterClearTap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kStoryChapterSites[i].site+5,relay+kStoryChapterSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Chapter Select relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Chapter Select relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Story Chapter Select relay protection failed.\r\n");return FALSE;
    }
    g_storySelectOrig=(PFN_StorySelectPanel)(g_moduleBase+0x02CC31E0ULL);
    g_storyDecideOrig=(PFN_StoryDecidePanel)(g_moduleBase+0x02CC2580ULL);
    g_storyClearOrig=(PFN_StoryClearIcon)(g_moduleBase+0x02CC3420ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kStoryChapterSites[i].site,relay+kStoryChapterSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kStoryChapterSites[j].site,g_moduleBase+kStoryChapterSites[j].target))restored=FALSE;
        append(restored?"ERROR: Story Chapter Select install rolled back.\r\n":"ERROR: Story Chapter Select rollback incomplete; restart game.\r\n");return FALSE;
    }
    g_storyChapterInstalled=TRUE;
    append("Story Chapter Select completion installed: selected title, decide confirmation and Clear-icon state.\r\n");
    append("Story SetChapterTitleText remains owned by ExtendedText; no duplicate patch.\r\n");
    return TRUE;
}
