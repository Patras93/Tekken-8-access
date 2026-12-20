// v1.8.62-preview COMBO CHALLENGE COMPLETION + TAB LABELS
//
// Preserved Polaris Steam build 27234463 exact-event inventory proves two parallel native
// Combo Challenge blocks. Each block follows:
//   SetComboChallengeName -> ClearComboChallengeCommand -> 2x AddComboChallengeCommand
//   -> SetComboChallengeCurrentCommand
//
// Hooked exact-text sites only:
//   0x05FA627D / 0x05FA7154 -> SetComboChallengeName (abi=text)
//   0x05FA683A / 0x05FA6C74 / 0x05FA771A / 0x05FA7B54
//        -> AddComboChallengeCommand (abi=two_text)
//
// SetComboChallengeCurrentCommand and SetComboChallengeCheckBox remain
// deliberately unpatched because their full payload ABI is not retained.
// Content-only speech: no invented challenge/command/step prefixes.
// v1.8.62 also adds the six exact AddTabButton(FString) callers from the
// Combo Challenge menu block. Tab labels are grouped by rebuild burst and
// announced once after a short settle; no cursor/index semantics are inferred.

static const u64 kCCNameRva=0x02CABBC0ULL;
static const u64 kCCAddRva =0x02CAAE00ULL;
static const u64 kCCNameCalls[2]={0x05FA627DULL,0x05FA7154ULL};
static const u8 kCCNameBytes[2][5]={{0xE8,0x3E,0x59,0xD0,0xFC},{0xE8,0x67,0x4A,0xD0,0xFC}};
static const u64 kCCAddCalls[4]={0x05FA683AULL,0x05FA6C74ULL,0x05FA771AULL,0x05FA7B54ULL};
static const u8 kCCAddBytes[4][5]={{0xE8,0xC1,0x45,0xD0,0xFC},{0xE8,0x87,0x41,0xD0,0xFC},{0xE8,0xE1,0x36,0xD0,0xFC},{0xE8,0xA7,0x32,0xD0,0xFC}};
static const u64 kCCTabRva=0x02C6CA50ULL;
static const u64 kCCTabCalls[6]={0x05FA53FFULL,0x05FA5437ULL,0x05FA546FULL,0x05FA54A7ULL,0x05FA550AULL,0x05FA5542ULL};
static const u8 kCCTabBytes[6][5]={
    {0xE8,0x4C,0x76,0xCC,0xFC},{0xE8,0x14,0x76,0xCC,0xFC},{0xE8,0xDC,0x75,0xCC,0xFC},
    {0xE8,0xA4,0x75,0xCC,0xFC},{0xE8,0x41,0x75,0xCC,0xFC},{0xE8,0x09,0x75,0xCC,0xFC}};

typedef void(*PFN_CCName)(void*,const FStringRaw*);
typedef void(*PFN_CCAdd)(void*,const FStringRaw*,const FStringRaw*);
static PFN_CCName g_ccOrigName=0;
static PFN_CCAdd g_ccOrigAdd=0;
static PFN_CCName g_ccOrigTab=0;

#define CC_SLOTS 8
#define CC_TEXT 768
#define CC_PARTS 24
struct CCState{
    void*self;u8 used;u8 count;u16 pad;u32 stamp;u64 due;
    WCHAR name[CC_TEXT];WCHAR parts[CC_PARTS][CC_TEXT];
};
static CCState g_ccStates[CC_SLOTS]={0};
static u32 g_ccStamp=0;
static ExtendedLock g_ccLock={0};
static WCHAR g_ccLast[4096]={0};
static u64 g_ccLastAt=0;

#define CC_TAB_MAX 12
#define CC_TAB_TEXT 512
static void* g_ccTabOwner=0;
static WCHAR g_ccTabs[CC_TAB_MAX][CC_TAB_TEXT]={0};
static int g_ccTabCount=0;
static u64 g_ccTabLastAdd=0;
static u64 g_ccTabDue=0;
static WCHAR g_ccTabLastSpeech[4096]={0};
static u64 g_ccTabLastSpeechAt=0;

static BOOL ccEq(const WCHAR*a,const WCHAR*b){return arcadeQuestTaskEq(a,b);}
static void ccRead(const FStringRaw*t,WCHAR*out,int cap){if(!out||cap<2)return;out[0]=0;if(t)copyFStringAt((const u8*)t,0,out,(unsigned int)cap);}
static CCState*ccStateLocked(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CC_SLOTS;i++)if(g_ccStates[i].used&&g_ccStates[i].self==self){g_ccStates[i].stamp=++g_ccStamp;return &g_ccStates[i];}
    if(!create)return 0;int slot=-1;for(int i=0;i<CC_SLOTS;i++)if(!g_ccStates[i].used){slot=i;break;}
    if(slot<0){u32 oldest=0xFFFFFFFFU;for(int i=0;i<CC_SLOTS;i++)if(g_ccStates[i].stamp<oldest){oldest=g_ccStates[i].stamp;slot=i;}}
    CCState*s=&g_ccStates[slot];*s=CCState{};s->self=self;s->used=1;s->stamp=++g_ccStamp;return s;
}
static void ccAppendPartLocked(CCState*s,const WCHAR*v){
    if(!s||!v||!v[0]||s->count>=CC_PARTS)return;
    if(s->name[0]&&ccEq(s->name,v))return;
    for(int i=0;i<s->count;i++)if(ccEq(s->parts[i],v))return;
    copyW(s->parts[s->count],CC_TEXT,v);s->count++;
}
static void ccNameTap(void*self,const FStringRaw*t){
    WCHAR raw[CC_TEXT];ccRead(t,raw,CC_TEXT);
    if(raw[0]){AcquireSRWLockExclusive(&g_ccLock);CCState*s=ccStateLocked(self,TRUE);if(s){copyW(s->name,CC_TEXT,raw);s->count=0;s->due=GetTickCount64()+100ULL;}ReleaseSRWLockExclusive(&g_ccLock);}
    PFN_CCName f=g_ccOrigName;if(f)f(self,t);
}
static void ccAddTap(void*self,const FStringRaw*a,const FStringRaw*b){
    WCHAR ra[CC_TEXT],rb[CC_TEXT];ccRead(a,ra,CC_TEXT);ccRead(b,rb,CC_TEXT);
    if(ra[0]||rb[0]){AcquireSRWLockExclusive(&g_ccLock);CCState*s=ccStateLocked(self,TRUE);if(s){ccAppendPartLocked(s,ra);ccAppendPartLocked(s,rb);s->due=GetTickCount64()+100ULL;}ReleaseSRWLockExclusive(&g_ccLock);}
    PFN_CCAdd f=g_ccOrigAdd;if(f)f(self,a,b);
}
static void ccTabTap(void*self,const FStringRaw*t){
    WCHAR raw[CC_TAB_TEXT];ccRead(t,raw,CC_TAB_TEXT);
    if(raw[0]){const u64 now=GetTickCount64();AcquireSRWLockExclusive(&g_ccLock);
        if(g_ccTabOwner!=self || !g_ccTabLastAdd || now-g_ccTabLastAdd>250ULL){g_ccTabOwner=self;g_ccTabCount=0;for(int i=0;i<CC_TAB_MAX;i++)g_ccTabs[i][0]=0;}
        BOOL dup=FALSE;for(int i=0;i<g_ccTabCount;i++)if(ccEq(g_ccTabs[i],raw)){dup=TRUE;break;}
        if(!dup&&g_ccTabCount<CC_TAB_MAX)copyW(g_ccTabs[g_ccTabCount++],CC_TAB_TEXT,raw);
        g_ccTabLastAdd=now;g_ccTabDue=now+120ULL;ReleaseSRWLockExclusive(&g_ccLock);}
    PFN_CCName f=g_ccOrigTab;if(f)f(self,t);
}
static void comboChallengeCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();

    WCHAR name[CC_TEXT];name[0]=0;WCHAR parts[CC_PARTS][CC_TEXT];for(int i=0;i<CC_PARTS;i++)parts[i][0]=0;int count=0;
    AcquireSRWLockExclusive(&g_ccLock);int pick=-1;u32 newest=0;
    for(int i=0;i<CC_SLOTS;i++)if(g_ccStates[i].used&&g_ccStates[i].due&&now>=g_ccStates[i].due&&g_ccStates[i].stamp>=newest){newest=g_ccStates[i].stamp;pick=i;}
    if(pick>=0){CCState*s=&g_ccStates[pick];copyW(name,CC_TEXT,s->name);count=s->count;if(count>CC_PARTS)count=CC_PARTS;for(int i=0;i<count;i++)copyW(parts[i],CC_TEXT,s->parts[i]);s->due=0;}
    ReleaseSRWLockExclusive(&g_ccLock);
    if(name[0]){
        WCHAR rn[1024];rn[0]=0;arcadeQuestTaskResolve(name,rn,1024);
        if(rn[0]){WCHAR speech[4096];speech[0]=0;unsigned int p=appendW(speech,4096,0,rn);
            for(int i=0;i<count;i++){WCHAR r[1024];r[0]=0;arcadeQuestTaskResolve(parts[i],r,1024);if(!r[0]||ccEq(r,rn))continue;BOOL dup=FALSE;for(int j=0;j<i;j++){WCHAR q[1024];q[0]=0;arcadeQuestTaskResolve(parts[j],q,1024);if(q[0]&&ccEq(q,r)){dup=TRUE;break;}}if(dup)continue;if(p)p=appendW(speech,4096,p,(const WCHAR*)L", ");p=appendW(speech,4096,p,r);}
            BOOL dup=FALSE;AcquireSRWLockExclusive(&g_ccLock);dup=ccEq(speech,g_ccLast)&&now-g_ccLastAt<1200ULL;if(!dup){copyW(g_ccLast,4096,speech);g_ccLastAt=now;copyW(out,(unsigned int)cap,speech);}ReleaseSRWLockExclusive(&g_ccLock);
            if(out[0])return;
        }
    }

    WCHAR tabs[CC_TAB_MAX][CC_TAB_TEXT];for(int i=0;i<CC_TAB_MAX;i++)tabs[i][0]=0;int tabCount=0;
    AcquireSRWLockExclusive(&g_ccLock);if(g_ccTabDue&&now>=g_ccTabDue){tabCount=g_ccTabCount;if(tabCount>CC_TAB_MAX)tabCount=CC_TAB_MAX;for(int i=0;i<tabCount;i++)copyW(tabs[i],CC_TAB_TEXT,g_ccTabs[i]);g_ccTabDue=0;}ReleaseSRWLockExclusive(&g_ccLock);
    if(tabCount<1)return;WCHAR tabSpeech[4096];tabSpeech[0]=0;unsigned int tp=0;
    for(int i=0;i<tabCount;i++){WCHAR r[1024];r[0]=0;arcadeQuestTaskResolve(tabs[i],r,1024);if(!r[0])continue;BOOL seen=FALSE;for(int j=0;j<i;j++){WCHAR q[1024];q[0]=0;arcadeQuestTaskResolve(tabs[j],q,1024);if(q[0]&&ccEq(q,r)){seen=TRUE;break;}}if(seen)continue;if(tp)tp=appendW(tabSpeech,4096,tp,(const WCHAR*)L", ");tp=appendW(tabSpeech,4096,tp,r);}
    if(!tabSpeech[0])return;BOOL dup=FALSE;AcquireSRWLockExclusive(&g_ccLock);dup=ccEq(tabSpeech,g_ccTabLastSpeech)&&now-g_ccTabLastSpeechAt<1500ULL;if(!dup){copyW(g_ccTabLastSpeech,4096,tabSpeech);g_ccTabLastSpeechAt=now;copyW(out,(unsigned int)cap,tabSpeech);}ReleaseSRWLockExclusive(&g_ccLock);
}
static BOOL installComboChallengeCompletion(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+kCCNameCalls[i],kCCNameBytes[i],g_moduleBase+kCCNameRva)){logHex("ERROR: Combo Challenge Name CALL mismatch at RVA ",kCCNameCalls[i]);return FALSE;}
    for(int i=0;i<4;i++)if(!verifyCall(g_moduleBase+kCCAddCalls[i],kCCAddBytes[i],g_moduleBase+kCCAddRva)){logHex("ERROR: Combo Challenge AddCommand CALL mismatch at RVA ",kCCAddCalls[i]);return FALSE;}
    for(int i=0;i<6;i++)if(!verifyCall(g_moduleBase+kCCTabCalls[i],kCCTabBytes[i],g_moduleBase+kCCTabRva)){logHex("ERROR: Combo Challenge AddTabButton CALL mismatch at RVA ",kCCTabCalls[i]);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kCCNameCalls[0]);if(!relay){append("ERROR: Combo Challenge relay allocation failed.\r\n");return FALSE;}u8*rName=relay,*rAdd=relay+0x20,*rTab=relay+0x40;
    emitAbsJump(rName,(const void*)&ccNameTap);emitAbsJump(rAdd,(const void*)&ccAddTap);emitAbsJump(rTab,(const void*)&ccTabTap);
    const u64 sites[12]={kCCNameCalls[0],kCCNameCalls[1],kCCAddCalls[0],kCCAddCalls[1],kCCAddCalls[2],kCCAddCalls[3],kCCTabCalls[0],kCCTabCalls[1],kCCTabCalls[2],kCCTabCalls[3],kCCTabCalls[4],kCCTabCalls[5]};
    const u8*relays[12]={rName,rName,rAdd,rAdd,rAdd,rAdd,rTab,rTab,rTab,rTab,rTab,rTab};
    for(int i=0;i<12;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relays[i])){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Combo Challenge relay outside rel32 range.\r\n");return FALSE;}
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_ccOrigName=(PFN_CCName)(g_moduleBase+kCCNameRva);g_ccOrigAdd=(PFN_CCAdd)(g_moduleBase+kCCAddRva);g_ccOrigTab=(PFN_CCName)(g_moduleBase+kCCTabRva);
    for(int i=0;i<12;i++)if(!patchCall(g_moduleBase+sites[i],(u8*)relays[i]))return FALSE;
    append("Combo Challenge exact name + full command-sequence + settled tab-label channel installed.\r\n");return TRUE;
}
