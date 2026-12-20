// Combo Challenge exact indexed-step completion for Polaris Steam build 27234463.
//
// SetComboChallengeCommand has the retained ABI:
//   (self, int32 index, FString command, FString detail)
// SetComboChallengeCurrentCommand has the retained ABI:
//   (self, int32 index)
// Both receive the same native index.  The module therefore performs an exact
// lookup and does not infer whether the game's index is zero- or one-based.
// This module owns the three CurrentCommand sites; do not install the older
// ComboChallengeCursorCompletion module at the same time.

static const u64 kCCExactSetTarget=0x02CABA50ULL;
static const u64 kCCExactCurrentTarget=0x02CABB80ULL;
static const u64 kCCExactSetSites[4]={0x05F7DDACULL,0x05F7E1D5ULL,0x05F7E913ULL,0x05F7EAFDULL};
static const u8 kCCExactSetBytes[4][5]={
    {0xE8,0x9F,0xDC,0xD2,0xFC},{0xE8,0x76,0xD8,0xD2,0xFC},
    {0xE8,0x38,0xD1,0xD2,0xFC},{0xE8,0x4E,0xCF,0xD2,0xFC}
};
static const u64 kCCExactCurrentSites[3]={0x05F7D155ULL,0x05FA6D5FULL,0x05FA7C3FULL};
static const u8 kCCExactCurrentBytes[3][5]={
    {0xE8,0x26,0xEA,0xD2,0xFC},{0xE8,0x1C,0x4E,0xD0,0xFC},{0xE8,0x3C,0x3F,0xD0,0xFC}
};

typedef void(*PFN_CCExactSet)(void*,i32,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_CCExactCurrent)(void*,i32);
static PFN_CCExactSet g_ccExactSetOrig=0;
static PFN_CCExactCurrent g_ccExactCurrentOrig=0;

#define CC_EXACT_OWNERS 8
#define CC_EXACT_ROWS 64
#define CC_EXACT_TEXT 1024
struct CCExactRow{i32 index;u8 used;u8 pad[3];WCHAR text[CC_EXACT_TEXT];};
struct CCExactOwner{void*self;u8 used;u8 pad[3];u32 stamp;WCHAR last[CC_EXACT_TEXT*2];CCExactRow rows[CC_EXACT_ROWS];};
static CCExactOwner g_ccExactOwners[CC_EXACT_OWNERS]={0};
static u32 g_ccExactStamp=0;
static ExtendedLock g_ccExactLock={0};

static BOOL ccExactEq(const WCHAR*a,const WCHAR*b){return arcadeQuestTaskEq(a,b);}
static CCExactOwner*ccExactOwnerLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CC_EXACT_OWNERS;i++)if(g_ccExactOwners[i].used&&g_ccExactOwners[i].self==self){g_ccExactOwners[i].stamp=++g_ccExactStamp;return &g_ccExactOwners[i];}
    if(!create)return 0;int slot=-1;
    for(int i=0;i<CC_EXACT_OWNERS;i++)if(!g_ccExactOwners[i].used){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<CC_EXACT_OWNERS;i++)if(g_ccExactOwners[i].stamp<oldest){oldest=g_ccExactOwners[i].stamp;slot=i;}}
    CCExactOwner*o=&g_ccExactOwners[slot];*o=CCExactOwner{};o->self=self;o->used=1;o->stamp=++g_ccExactStamp;return o;
}
static CCExactRow*ccExactRowLocked(CCExactOwner*o,i32 index,BOOL create){
    if(!o)return 0;
    for(int i=0;i<CC_EXACT_ROWS;i++)if(o->rows[i].used&&o->rows[i].index==index)return &o->rows[i];
    if(!create)return 0;
    for(int i=0;i<CC_EXACT_ROWS;i++)if(!o->rows[i].used){o->rows[i].used=1;o->rows[i].index=index;o->rows[i].text[0]=0;return &o->rows[i];}
    return 0;
}
static void ccExactResolve(const FStringRaw*f,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;WCHAR raw[CC_EXACT_TEXT];raw[0]=0;
    if(f&&copyFStringAt((const u8*)f,0,raw,CC_EXACT_TEXT)){
        if(startsWAscii(raw,"TEXT_")){if(!resolveTextId(raw,out,cap))out[0]=0;}
        else copyW(out,(unsigned int)cap,raw);
    }
}
static void ccExactSetTap(void*self,i32 index,const FStringRaw*command,const FStringRaw*detail){
    WCHAR a[CC_EXACT_TEXT],b[CC_EXACT_TEXT],joined[CC_EXACT_TEXT*2];a[0]=b[0]=joined[0]=0;
    ccExactResolve(command,a,CC_EXACT_TEXT);ccExactResolve(detail,b,CC_EXACT_TEXT);
    unsigned int p=0;if(a[0])p=appendW(joined,CC_EXACT_TEXT*2,p,a);
    if(b[0]&&!ccExactEq(a,b)){if(p)p=appendW(joined,CC_EXACT_TEXT*2,p,(const WCHAR*)L", ");appendW(joined,CC_EXACT_TEXT*2,p,b);}
    if(joined[0]){AcquireSRWLockExclusive(&g_ccExactLock);CCExactOwner*o=ccExactOwnerLocked(self,TRUE);CCExactRow*r=ccExactRowLocked(o,index,TRUE);if(r)copyW(r->text,CC_EXACT_TEXT,joined);ReleaseSRWLockExclusive(&g_ccExactLock);}
    PFN_CCExactSet f=g_ccExactSetOrig;if(f)f(self,index,command,detail);
}
static void ccExactCurrentTap(void*self,i32 index){
    PFN_CCExactCurrent f=g_ccExactCurrentOrig;if(f)f(self,index);
    WCHAR speech[CC_EXACT_TEXT*2];speech[0]=0;
    AcquireSRWLockExclusive(&g_ccExactLock);CCExactOwner*o=ccExactOwnerLocked(self,FALSE);CCExactRow*r=ccExactRowLocked(o,index,FALSE);
    if(r&&r->text[0]&&(!o->last[0]||!ccExactEq(o->last,r->text))){copyW(speech,CC_EXACT_TEXT*2,r->text);copyW(o->last,CC_EXACT_TEXT*2,r->text);}ReleaseSRWLockExclusive(&g_ccExactLock);
    if(speech[0])queueSpeech(speech);
}

static BOOL installComboChallengeExactStepCompletion(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<4;i++)if(!verifyCall(g_moduleBase+kCCExactSetSites[i],kCCExactSetBytes[i],g_moduleBase+kCCExactSetTarget)){logHex("ERROR: Combo Challenge indexed text CALL mismatch at RVA ",kCCExactSetSites[i]);return FALSE;}
    for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+kCCExactCurrentSites[i],kCCExactCurrentBytes[i],g_moduleBase+kCCExactCurrentTarget)){logHex("ERROR: Combo Challenge exact current CALL mismatch at RVA ",kCCExactCurrentSites[i]);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kCCExactSetSites[0]);if(!relay){append("ERROR: Combo Challenge exact-step relay allocation failed.\r\n");return FALSE;}
    u8*rSet=relay;u8*rCurrent=relay+0x20;emitAbsJump(rSet,(const void*)&ccExactSetTap);emitAbsJump(rCurrent,(const void*)&ccExactCurrentTap);
    const u64 sites[7]={kCCExactSetSites[0],kCCExactSetSites[1],kCCExactSetSites[2],kCCExactSetSites[3],kCCExactCurrentSites[0],kCCExactCurrentSites[1],kCCExactCurrentSites[2]};
    const u64 targets[7]={kCCExactSetTarget,kCCExactSetTarget,kCCExactSetTarget,kCCExactSetTarget,kCCExactCurrentTarget,kCCExactCurrentTarget,kCCExactCurrentTarget};
    u8*relays[7]={rSet,rSet,rSet,rSet,rCurrent,rCurrent,rCurrent};
    for(int i=0;i<7;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relays[i])){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge exact-step relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x40)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge exact-step relay flush failed.\r\n");return FALSE;}
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge exact-step relay protection failed.\r\n");return FALSE;}
    g_ccExactSetOrig=(PFN_CCExactSet)(g_moduleBase+kCCExactSetTarget);g_ccExactCurrentOrig=(PFN_CCExactCurrent)(g_moduleBase+kCCExactCurrentTarget);
    for(int i=0;i<7;i++)if(!patchCall(g_moduleBase+sites[i],relays[i])){BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;append(restored?"ERROR: Combo Challenge exact-step install rolled back.\r\n":"ERROR: Combo Challenge exact-step rollback incomplete; restart game.\r\n");return FALSE;}
    append("Combo Challenge exact indexed current-step text installed: 7 guarded CALL sites.\r\n");return TRUE;
}
