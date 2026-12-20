// Character Customization exact-text completion for Polaris Steam build 27234463.
//
// AddMenu2AccBtnLabel receives an exact game FString in R8. Its int32 and
// pointer payloads remain opaque; only the supplied text is retained.
// SetMenu3RarityIconAndItemName likewise receives the exact item name in R8.
// Its int32 payload is not described as rarity, slot or cursor by this hook.

struct CustomizationExactTextSite{u64 site,target;const u8*bytes;i32 hook;};

static const u8 kCusExactB00[5]={0xE8,0x09,0x8A,0xE0,0xFC};
static const u8 kCusExactB01[5]={0xE8,0xD7,0x89,0xE0,0xFC};
static const u8 kCusExactB02[5]={0xE8,0x97,0x89,0xE0,0xFC};
static const u8 kCusExactB03[5]={0xE8,0x70,0xB6,0xE0,0xFC};
static const u8 kCusExactB04[5]={0xE8,0x4F,0xB5,0xE0,0xFC};
static const u8 kCusExactB05[5]={0xE8,0xE5,0xB4,0xE0,0xFC};
static const u8 kCusExactB06[5]={0xE8,0x69,0xB4,0xE0,0xFC};
static const u8 kCusExactB07[5]={0xE8,0xD8,0xB3,0xE0,0xFC};
static const u8 kCusExactB08[5]={0xE8,0xE5,0xA0,0xE0,0xFC};
static const u8 kCusExactB09[5]={0xE8,0xC4,0x9F,0xE0,0xFC};
static const u8 kCusExactB10[5]={0xE8,0x5D,0x9F,0xE0,0xFC};
static const u8 kCusExactB11[5]={0xE8,0xE0,0x9D,0xE0,0xFC};
static const u8 kCusExactB12[5]={0xE8,0xCE,0x9C,0xE0,0xFC};
static const u8 kCusExactB13[5]={0xE8,0x58,0x9C,0xE0,0xFC};
static const u8 kCusExactB14[5]={0xE8,0x1E,0x99,0xE0,0xFC};

static const CustomizationExactTextSite kCusExactSites[]={
    {0x05E56002ULL,0x02C5EA10ULL,kCusExactB00,0},
    {0x05E56034ULL,0x02C5EA10ULL,kCusExactB01,0},
    {0x05E56074ULL,0x02C5EA10ULL,kCusExactB02,0},
    {0x05E55BBBULL,0x02C61230ULL,kCusExactB03,1},
    {0x05E55CDCULL,0x02C61230ULL,kCusExactB04,1},
    {0x05E55D46ULL,0x02C61230ULL,kCusExactB05,1},
    {0x05E55DC2ULL,0x02C61230ULL,kCusExactB06,1},
    {0x05E55E53ULL,0x02C61230ULL,kCusExactB07,1},
    {0x05E57146ULL,0x02C61230ULL,kCusExactB08,1},
    {0x05E57267ULL,0x02C61230ULL,kCusExactB09,1},
    {0x05E572CEULL,0x02C61230ULL,kCusExactB10,1},
    {0x05E5744BULL,0x02C61230ULL,kCusExactB11,1},
    {0x05E5755DULL,0x02C61230ULL,kCusExactB12,1},
    {0x05E575D3ULL,0x02C61230ULL,kCusExactB13,1},
    {0x05E5790DULL,0x02C61230ULL,kCusExactB14,1},
};

typedef void(*PFN_CusExactAccLabel)(void*,i32,const FStringRaw*,void*);
typedef void(*PFN_CusExactItemName)(void*,i32,const FStringRaw*);
static PFN_CusExactAccLabel g_cusExactAccOrig=0;
static PFN_CusExactItemName g_cusExactItemOrig=0;

#define CUS_EXACT_LABELS 24
#define CUS_EXACT_TEXT 512
static ExtendedLock g_cusExactLock={0};
static void* g_cusExactAccOwner=0;
static WCHAR g_cusExactAccLabels[CUS_EXACT_LABELS][CUS_EXACT_TEXT];
static i32 g_cusExactAccCount=0;
static u64 g_cusExactAccLastAdd=0;
static u64 g_cusExactAccDue=0;
static WCHAR g_cusExactPendingItem[CUS_EXACT_TEXT];
static u64 g_cusExactItemDue=0;
static WCHAR g_cusExactLastSpeech[4096];
static u64 g_cusExactLastSpeechAt=0;

static BOOL cusExactEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL cusExactCopyResolveBeforeOriginal(const FStringRaw*text,WCHAR*out,int cap){
    WCHAR raw[CUS_EXACT_TEXT];if(!out||cap<2)return FALSE;raw[0]=out[0]=0;
    if(!text||!copyFStringAt((const u8*)text,0,raw,CUS_EXACT_TEXT)||!raw[0])return FALSE;
    if(startsWAscii(raw,"TEXT_"))return resolveTextId(raw,out,cap)&&out[0];
    copyW(out,(unsigned int)cap,raw);return out[0]!=0;
}
static void cusExactAccTap(void*self,i32 opaque,const FStringRaw*text,void*asset){
    WCHAR resolved[CUS_EXACT_TEXT];resolved[0]=0;
    const BOOL have=cusExactCopyResolveBeforeOriginal(text,resolved,CUS_EXACT_TEXT);
    PFN_CusExactAccLabel f=g_cusExactAccOrig;if(f)f(self,opaque,text,asset);
    if(!have)return;const u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_cusExactLock);
    if(g_cusExactAccOwner!=self||!g_cusExactAccLastAdd||now-g_cusExactAccLastAdd>250ULL){
        g_cusExactAccOwner=self;g_cusExactAccCount=0;
        for(int i=0;i<CUS_EXACT_LABELS;i++)g_cusExactAccLabels[i][0]=0;
    }
    BOOL dup=FALSE;for(int i=0;i<g_cusExactAccCount;i++)if(cusExactEq(g_cusExactAccLabels[i],resolved)){dup=TRUE;break;}
    if(!dup&&g_cusExactAccCount<CUS_EXACT_LABELS)copyW(g_cusExactAccLabels[g_cusExactAccCount++],CUS_EXACT_TEXT,resolved);
    g_cusExactAccLastAdd=now;g_cusExactAccDue=now+120ULL;
    ReleaseSRWLockExclusive(&g_cusExactLock);
}
static void cusExactItemTap(void*self,i32 opaque,const FStringRaw*text){
    WCHAR resolved[CUS_EXACT_TEXT];resolved[0]=0;
    const BOOL have=cusExactCopyResolveBeforeOriginal(text,resolved,CUS_EXACT_TEXT);
    PFN_CusExactItemName f=g_cusExactItemOrig;if(f)f(self,opaque,text);
    if(!have)return;AcquireSRWLockExclusive(&g_cusExactLock);
    copyW(g_cusExactPendingItem,CUS_EXACT_TEXT,resolved);g_cusExactItemDue=GetTickCount64()+40ULL;
    ReleaseSRWLockExclusive(&g_cusExactLock);
}
static void customizationExactTextCompletionDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();
    WCHAR speech[4096];speech[0]=0;
    AcquireSRWLockExclusive(&g_cusExactLock);
    if(g_cusExactItemDue&&now>=g_cusExactItemDue){copyW(speech,4096,g_cusExactPendingItem);g_cusExactPendingItem[0]=0;g_cusExactItemDue=0;}
    else if(g_cusExactAccDue&&now>=g_cusExactAccDue){
        unsigned int p=0;for(int i=0;i<g_cusExactAccCount;i++)if(g_cusExactAccLabels[i][0]){
            if(p)p=appendW(speech,4096,p,(const WCHAR*)L", ");p=appendW(speech,4096,p,g_cusExactAccLabels[i]);
        }g_cusExactAccDue=0;
    }
    if(speech[0]&&!(cusExactEq(speech,g_cusExactLastSpeech)&&now-g_cusExactLastSpeechAt<1200ULL)){
        copyW(g_cusExactLastSpeech,4096,speech);g_cusExactLastSpeechAt=now;copyW(out,(unsigned int)cap,speech);
    }
    ReleaseSRWLockExclusive(&g_cusExactLock);
}

static BOOL installCustomizationExactTextCompletion(){
    if(!g_moduleBase)return FALSE;const int count=(int)(sizeof(kCusExactSites)/sizeof(kCusExactSites[0]));if(count!=15)return FALSE;
    for(int i=0;i<count;i++){const CustomizationExactTextSite&s=kCusExactSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){logHex("ERROR: Customization exact-text CALL mismatch at RVA ",s.site);return FALSE;}
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kCusExactSites[0].site);
    if(!relay){append("ERROR: Customization exact-text relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&cusExactAccTap);emitAbsJump(relay+0x20,(const void*)&cusExactItemTap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kCusExactSites[i].site+5,relay+kCusExactSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Customization exact-text relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x40)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Customization exact-text relay flush failed.\r\n");return FALSE;}
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Customization exact-text relay protection failed.\r\n");return FALSE;}
    g_cusExactAccOrig=(PFN_CusExactAccLabel)(g_moduleBase+0x02C5EA10ULL);g_cusExactItemOrig=(PFN_CusExactItemName)(g_moduleBase+0x02C61230ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kCusExactSites[i].site,relay+kCusExactSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kCusExactSites[j].site,g_moduleBase+kCusExactSites[j].target))restored=FALSE;
        if(restored)VirtualFree(relay,0,MEM_RELEASE);
        append(restored?"ERROR: Customization exact-text install rolled back.\r\n":"ERROR: Customization exact-text rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Customization exact text: 3 Menu2 accessibility labels and 12 Menu3 item-name calls installed.\r\n");return TRUE;
}
