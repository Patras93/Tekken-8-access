// Additional exact text channels. No discovery or game-object traversal.
// Included after existing patch/localization helpers.
static ExtendedLock g_extendedLock={0};
static void* g_extendedOriginals[64];
struct ExtendedTextEntry {
    void* self; int channel; BOOL pending; u64 seen, order;
    WCHAR text[1024];
};
static ExtendedTextEntry g_extendedEntries[64];
static u64 g_extendedOrder=0,g_extendedFirstPending=0;
static BOOL g_extendedOverflow=FALSE;

static BOOL extendedEqual(const WCHAR*a,const WCHAR*b){
    while(*a&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL extendedAppend(WCHAR*out,int cap,const WCHAR*text){
    if(!text||!*text)return TRUE;
    unsigned int n=wlen16(out),m=wlen16(text);
    if(n+m+(n?2:0)+1>(unsigned int)cap)return FALSE;
    if(n){out[n++]='.';out[n++]=' ';}
    copyW(out+n,cap-n,text);return TRUE;
}
static void extendedCapture(int channel,void*self,const FStringRaw*a,const FStringRaw*b){
    if(!self)return;
    WCHAR raw[512],text[1024],part[512];text[0]=0;
    const FStringRaw*args[2]={a,b};
    for(int i=0;i<2;i++){
        raw[0]=part[0]=0;
        if(args[i]&&copyFStringAt((const u8*)args[i],0,raw,512)&&optionsResolve(raw,part,512))
            if(!extendedEqual(text,part))extendedAppend(text,1024,part);
    }
    // v1.8.36: channel 20 is the sole Story Chapter Select SetChapterTitleText
    // site. Cache its exact localized title and let SelectPanel decide whether
    // it is the active row, preventing redraw/list dumps and duplicate speech.
    if(channel==20&&text[0]&&storyChapterCaptureTitle(self,text))return;
    // v1.8.38: channel 24 is the distinct Story Chapter Title overlay.
    // Its two exact localized FStrings are spoken once per real chapter-start
    // change; repeated overlay redraws are suppressed by the dedicated policy.
    if(channel==24&&text[0]&&storyChapterStartCapture(self,text))return;
    u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_extendedLock);
    int pick=-1,oldest=0;
    for(int i=0;i<64;i++){
        if(g_extendedEntries[i].self==self&&g_extendedEntries[i].channel==channel){pick=i;break;}
        if(g_extendedEntries[i].seen<g_extendedEntries[oldest].seen)oldest=i;
    }
    if(pick<0)pick=oldest;
    ExtendedTextEntry&e=g_extendedEntries[pick];
    BOOL same=e.self==self&&e.channel==channel&&extendedEqual(e.text,text);
    BOOL changed=!same||now-e.seen>1000;
    if(!same&&e.pending&&(e.self!=self||e.channel!=channel))g_extendedOverflow=TRUE;
    e.self=self;e.channel=channel;e.seen=now;
    if(changed){
        copyW(e.text,1024,text);e.pending=text[0]!=0;
        e.order=++g_extendedOrder;
        if(e.pending&&!g_extendedFirstPending)g_extendedFirstPending=now?now:1;
    }
    ReleaseSRWLockExclusive(&g_extendedLock);
}
// Coalesce a redraw; preserve only the latest value of each object/field.
// If legacy speech is ready, combine it with this redraw in one utterance.
static void extendedDrain(WCHAR*out,int cap,BOOL legacyReady){
    u64 now=GetTickCount64();BOOL overflow=FALSE;
    AcquireSRWLockExclusive(&g_extendedLock);
    if(g_extendedFirstPending&&(legacyReady||now-g_extendedFirstPending>=60)){
        for(int n=0;n<64;n++){
            int pick=-1;
            for(int i=0;i<64;i++)if(g_extendedEntries[i].pending&&
                (pick<0||g_extendedEntries[i].order<g_extendedEntries[pick].order))pick=i;
            if(pick<0)break;
            ExtendedTextEntry&e=g_extendedEntries[pick];
            if(!extendedEqual(out,e.text)&&!extendedAppend(out,cap,e.text))g_extendedOverflow=TRUE;
            e.pending=FALSE;
        }
        g_extendedFirstPending=0;
        overflow=g_extendedOverflow;g_extendedOverflow=FALSE;
    }
    ReleaseSRWLockExclusive(&g_extendedLock);
    if(overflow)append("WARNING: extended text burst exceeded bounded speech buffer.\r\n");
}

#include "ExtendedTextHooks.generated.h"

static BOOL installExtendedText(){
    const int count=sizeof(kExtendedSites)/sizeof(kExtendedSites[0]);
    const int channels=sizeof(kExtendedTaps)/sizeof(kExtendedTaps[0]);
    if(!g_moduleBase||channels>64)return FALSE;
    for(int i=0;i<count;i++){
        const ExtendedSite&s=kExtendedSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: extended text CALL mismatch at RVA ",s.site);return FALSE;
        }
        g_extendedOriginals[s.channel]=g_moduleBase+s.target;
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kExtendedSites[0].site);
    if(!relay)return FALSE;
    for(int i=0;i<channels;i++)emitAbsJump(relay+i*0x20,kExtendedTaps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kExtendedSites[i].site+5,relay+kExtendedSites[i].channel*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);return FALSE;
    }
    DWORD old=0;
    if(!FlushInstructionCache(GetCurrentProcess(),relay,channels*0x20)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);return FALSE;
    }
    for(int i=0;i<count;i++){
        const ExtendedSite&s=kExtendedSites[i];
        if(!patchCall(g_moduleBase+s.site,relay+s.channel*0x20)){
            BOOL restored=TRUE;
            for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kExtendedSites[j].site,g_moduleBase+kExtendedSites[j].target))restored=FALSE;
            // Keep relay memory alive: a game thread could still be executing it.
            append(restored?"ERROR: extended text install rolled back.\r\n":"ERROR: extended text rollback incomplete; restart game.\r\n");
            return FALSE;
        }
    }
    logN("Extended text channels installed: ",channels);
    logN("Extended text exact CALL sites installed: ",count);
    return TRUE;
}
