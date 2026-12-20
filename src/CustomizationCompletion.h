// v1.8.61 CHARACTER CUSTOMIZATION TEXT COMPLETION
// Static-only exact-event hooks grounded in the preserved Polaris Steam build 27234463 event table.
//
// New safe coverage in this layer:
// - Character Customization equipment/help: OnAddHelp(self,FString,FString)
//   exposes the exact pair of game-provided help strings.
// - Character Customization model-viewer heading: AddHeadingData(self,FString)
//   exposes the exact heading string supplied by the game.
// - Character Customization Menu2 label builder: AddMenu2BtnLabel(self,FString,u8)
//   exposes the exact game-provided Menu2 labels. v1.8.61 groups one rebuild burst
//   and speaks the exact labels once after a short settle; the opaque u8 is not
//   interpreted as an index/cursor because that mapping is not statically proven.
//
// Existing coverage deliberately NOT patched again:
// - OnShowCaution and SetItemComment are already owned by ExtendedText.
// - SetTitle (0x05E53A07) is owned by the existing Button Mapping path.
// - SetSideText (0x05E727F6) is owned by the existing Controller Setting path.
//
// Intentionally silent:
// - item texture/rarity/icon structures, color-picker values, menu animation events,
// - opaque slot/profile records and scalar-only cursor/state events whose user-facing
//   semantics are not uniquely proven by a direct FString ABI.
// No Probe, runtime UObject/FName/FProperty/widget scanning or signature discovery.

struct CustomizationTextSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kCusTextB00[5]={0xE8,0xC1,0x5C,0xE3,0xFC};
static const u8 kCusTextB01[5]={0xE8,0x1D,0x75,0xDF,0xFC};
static const u8 kCusTextB02[5]={0xE8,0xCE,0x89,0xE0,0xFC};
static const CustomizationTextSite kCusTextSites[]={
    {0x05E29CCAULL,0x02C5F990ULL,kCusTextB00,0}, // OnAddHelp(FString,FString)
    {0x05E70E7EULL,0x02C683A0ULL,kCusTextB01,1}, // AddHeadingData(FString)
    {0x05E560FDULL,0x02C5EAD0ULL,kCusTextB02,2}, // AddMenu2BtnLabel(FString,u8 opaque)
};

typedef void(*PFN_CusTwoText)(void*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_CusText)(void*,const FStringRaw*);
typedef void(*PFN_CusTextByte)(void*,const FStringRaw*,u8);
static PFN_CusTwoText g_cusAddHelpOrig=0;
static PFN_CusText g_cusHeadingOrig=0;
static PFN_CusTextByte g_cusMenu2Orig=0;
static void* g_cusHelpOwner=0;
static void* g_cusHeadingOwner=0;
static u32 g_cusHelpGeneration=0,g_cusHeadingGeneration=0;
static WCHAR g_cusLastHelp[1024];
static WCHAR g_cusLastHeading[512];

#define CUS_MENU2_LABELS 24
#define CUS_MENU2_TEXT 512
static ExtendedLock g_cusMenu2Lock={0};
static void* g_cusMenu2Owner=0;
static WCHAR g_cusMenu2Labels[CUS_MENU2_LABELS][CUS_MENU2_TEXT];
static int g_cusMenu2Count=0;
static u64 g_cusMenu2LastAdd=0;
static u64 g_cusMenu2Due=0;
static WCHAR g_cusMenu2LastSpeech[4096];
static u64 g_cusMenu2LastSpeechAt=0;

static BOOL cusTextEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL cusResolve(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];if(!out||cap<2)return FALSE;out[0]=raw[0]=0;
    return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap)&&out[0];
}
static void cusAppendPart(WCHAR*out,int cap,const WCHAR*part){
    if(!out||cap<2||!part||!*part)return;unsigned int p=wlen16(out);
    if(p&&p<(unsigned int)(cap-2)){out[p++]='.';out[p++]=' ';out[p]=0;}
    optionsAppendW(out,cap,p,part);
}
static void cusAddHelpTap(void*self,const FStringRaw*a,const FStringRaw*b){
    WCHAR x[512],y[512],out[1024];x[0]=y[0]=out[0]=0;
    BOOL hx=cusResolve(a,x,512),hy=cusResolve(b,y,512);
    if(g_cusAddHelpOrig)g_cusAddHelpOrig(self,a,b);
    if(hx)cusAppendPart(out,1024,x);if(hy&&!cusTextEq(x,y))cusAppendPart(out,1024,y);
    if(!out[0])return;
    if(g_cusHelpGeneration==g_globalNativeStopGeneration&&g_cusHelpOwner==self&&cusTextEq(out,g_cusLastHelp))return;
    g_cusHelpGeneration=g_globalNativeStopGeneration;g_cusHelpOwner=self;copyW(g_cusLastHelp,1024,out);queueSpeech(out);
}
static void cusHeadingTap(void*self,const FStringRaw*text){
    WCHAR out[512];out[0]=0;BOOL have=cusResolve(text,out,512);
    if(g_cusHeadingOrig)g_cusHeadingOrig(self,text);
    if(!have)return;
    if(g_cusHeadingGeneration==g_globalNativeStopGeneration&&g_cusHeadingOwner==self&&cusTextEq(out,g_cusLastHeading))return;
    g_cusHeadingGeneration=g_globalNativeStopGeneration;g_cusHeadingOwner=self;copyW(g_cusLastHeading,512,out);queueSpeech(out);
}
static void cusMenu2Tap(void*self,const FStringRaw*text,u8 opaque){
    WCHAR out[CUS_MENU2_TEXT];out[0]=0;BOOL have=cusResolve(text,out,CUS_MENU2_TEXT);
    if(g_cusMenu2Orig)g_cusMenu2Orig(self,text,opaque);
    if(!have)return;
    const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_cusMenu2Lock);
    if(g_cusMenu2Owner!=self || !g_cusMenu2LastAdd || now-g_cusMenu2LastAdd>250ULL){
        g_cusMenu2Owner=self;g_cusMenu2Count=0;for(int i=0;i<CUS_MENU2_LABELS;i++)g_cusMenu2Labels[i][0]=0;
    }
    BOOL dup=FALSE;for(int i=0;i<g_cusMenu2Count;i++)if(cusTextEq(g_cusMenu2Labels[i],out)){dup=TRUE;break;}
    if(!dup&&g_cusMenu2Count<CUS_MENU2_LABELS)copyW(g_cusMenu2Labels[g_cusMenu2Count++],CUS_MENU2_TEXT,out);
    g_cusMenu2LastAdd=now;g_cusMenu2Due=now+120ULL;
    ReleaseSRWLockExclusive(&g_cusMenu2Lock);
}
static void customizationTextCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();
    WCHAR labels[CUS_MENU2_LABELS][CUS_MENU2_TEXT];for(int i=0;i<CUS_MENU2_LABELS;i++)labels[i][0]=0;int count=0;
    AcquireSRWLockExclusive(&g_cusMenu2Lock);
    if(g_cusMenu2Due&&now>=g_cusMenu2Due){count=g_cusMenu2Count;if(count>CUS_MENU2_LABELS)count=CUS_MENU2_LABELS;for(int i=0;i<count;i++)copyW(labels[i],CUS_MENU2_TEXT,g_cusMenu2Labels[i]);g_cusMenu2Due=0;}
    ReleaseSRWLockExclusive(&g_cusMenu2Lock);
    if(count<1)return;WCHAR speech[4096];speech[0]=0;unsigned int pos=0;
    for(int i=0;i<count;i++){if(!labels[i][0])continue;if(pos)pos=appendW(speech,4096,pos,(const WCHAR*)L", ");pos=appendW(speech,4096,pos,labels[i]);}
    if(!speech[0])return;BOOL dup=FALSE;AcquireSRWLockExclusive(&g_cusMenu2Lock);dup=cusTextEq(speech,g_cusMenu2LastSpeech)&&now-g_cusMenu2LastSpeechAt<1500ULL;if(!dup){copyW(g_cusMenu2LastSpeech,4096,speech);g_cusMenu2LastSpeechAt=now;copyW(out,(unsigned int)cap,speech);}ReleaseSRWLockExclusive(&g_cusMenu2Lock);
}

static BOOL installCustomizationTextCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kCusTextSites)/sizeof(kCusTextSites[0]));if(count!=3)return FALSE;
    for(int i=0;i<count;i++){
        const CustomizationTextSite&s=kCusTextSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Character Customization exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kCusTextSites[0].site);
    if(!relay){append("ERROR: Character Customization relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&cusAddHelpTap);
    emitAbsJump(relay+0x20,(const void*)&cusHeadingTap);
    emitAbsJump(relay+0x40,(const void*)&cusMenu2Tap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kCusTextSites[i].site+5,relay+kCusTextSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Character Customization relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Character Customization relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Character Customization relay protection failed.\r\n");return FALSE;
    }
    g_cusAddHelpOrig=(PFN_CusTwoText)(g_moduleBase+0x02C5F990ULL);
    g_cusHeadingOrig=(PFN_CusText)(g_moduleBase+0x02C683A0ULL);
    g_cusMenu2Orig=(PFN_CusTextByte)(g_moduleBase+0x02C5EAD0ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kCusTextSites[i].site,relay+kCusTextSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kCusTextSites[j].site,g_moduleBase+kCusTextSites[j].target))restored=FALSE;
        append(restored?"ERROR: Character Customization install rolled back.\r\n":"ERROR: Character Customization rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Character Customization text completion installed: 3 exact direct CALL sites.\r\n");
    append("Character Customization: exact help-pair, model-viewer heading, and settled Menu2 label-list text active; Menu2 opaque byte remains uninterpreted.\r\n");
    return TRUE;
}
