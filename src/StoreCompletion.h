// v1.8.59 STORE COMPLETION
// Static-only direct text hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// Scope:
// - Store / Black Pen direct FString text-id and warning channels.
// - StoreItemExclusiveDialog direct FString text channels, including four previously unowned warning lines.
// - Existing ExtendedText Store/BlackPen/GiveItem and global SetErrorText hooks are preserved
//   and are intentionally not patched a second time here.
//
// Intentionally silent in this build:
// - FText/reference-only fields (for example ChangeTitleTextID / header title text).
// - item/coin/expiry records and texture/object-only fields without proven direct FString semantics.
// - scalar category/rank/currency signals without a proven text label.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct StoreTextSite{u64 site,target;const u8*bytes;};

static const u8 kStoreB00[5]={0xE8,0xCA,0x07,0xDE,0xFF};
static const u8 kStoreB01[5]={0xE8,0x6D,0x15,0xDE,0xFF};
static const u8 kStoreB02[5]={0xE8,0x2D,0x62,0xDC,0xFF};
static const u8 kStoreB03[5]={0xE8,0xB6,0x61,0xDC,0xFF};
static const u8 kStoreB04[5]={0xE8,0x3D,0x61,0xDC,0xFF};
static const u8 kStoreB05[5]={0xE8,0xB9,0x60,0xDC,0xFF};
static const u8 kStoreB06[5]={0xE8,0xDD,0x5F,0xDC,0xFF};
static const u8 kStoreB07[5]={0xE8,0xC0,0x37,0xDA,0xFC};
static const u8 kStoreB08[5]={0xE8,0xE2,0xCD,0xDD,0xFF};
static const u8 kStoreB09[5]={0xE8,0x71,0x92,0xCC,0xFC};
static const u8 kStoreB10[5]={0xE8,0x38,0x92,0xCC,0xFC};
static const u8 kStoreB11[5]={0xE8,0x73,0x92,0xCC,0xFC};
static const u8 kStoreB12[5]={0xE8,0x2A,0x92,0xCC,0xFC};
static const u8 kStoreB13[5]={0xE8,0xDC,0x91,0xCC,0xFC};
static const u8 kStoreB14[5]={0xE8,0x2E,0xAC,0xCC,0xFC};
static const u8 kStoreB15[5]={0xE8,0xB3,0x93,0xCC,0xFC};
static const u8 kStoreB16[5]={0xE8,0x65,0x93,0xCC,0xFC};
static const u8 kStoreB17[5]={0xE8,0x25,0x93,0xCC,0xFC};
static const u8 kStoreB18[5]={0xE8,0xD7,0x92,0xCC,0xFC};

static const StoreTextSite kStoreTextSites[]={
    {0x02EA0DE1ULL,0x02C815B0ULL,kStoreB00}, // BlackPen MenuDetail AddWarningText
    {0x02EA0E7EULL,0x02C823F0ULL,kStoreB01}, // BlackPen MenuDetail SetPartTextID
    {0x02EC505EULL,0x02C8B290ULL,kStoreB02}, // Store AddWarningText #1
    {0x02EC50D5ULL,0x02C8B290ULL,kStoreB03}, // Store AddWarningText #2
    {0x02EC514EULL,0x02C8B290ULL,kStoreB04}, // Store AddWarningText #3
    {0x02EC51D2ULL,0x02C8B290ULL,kStoreB05}, // Store AddWarningText #4
    {0x02EC52AEULL,0x02C8B290ULL,kStoreB06}, // Store AddWarningText #5
    {0x05EE8B0BULL,0x02C8C2D0ULL,kStoreB07}, // Store SetPFTextID
    {0x02EAF599ULL,0x02C8C380ULL,kStoreB08}, // Store SetPartTextID
    {0x05FF8C8AULL,0x02CC1F00ULL,kStoreB09}, // ItemExclusiveDialog AddPartText #1
    {0x05FF8CC3ULL,0x02CC1F00ULL,kStoreB10}, // ItemExclusiveDialog AddPartText #2
    {0x05FF8D38ULL,0x02CC1FB0ULL,kStoreB11}, // ItemExclusiveDialog AddText #1
    {0x05FF8D81ULL,0x02CC1FB0ULL,kStoreB12}, // ItemExclusiveDialog AddText #2
    {0x05FF8DCFULL,0x02CC1FB0ULL,kStoreB13}, // ItemExclusiveDialog AddText #3
    {0x05FF8C3DULL,0x02CC3870ULL,kStoreB14}, // ItemExclusiveDialog SetPartText
    {0x05FF8E18ULL,0x02CC21D0ULL,kStoreB15}, // ItemExclusiveDialog AddWarningText #1
    {0x05FF8E66ULL,0x02CC21D0ULL,kStoreB16}, // ItemExclusiveDialog AddWarningText #2
    {0x05FF8EA6ULL,0x02CC21D0ULL,kStoreB17}, // ItemExclusiveDialog AddWarningText #3
    {0x05FF8EF4ULL,0x02CC21D0ULL,kStoreB18}  // ItemExclusiveDialog AddWarningText #4
};

typedef void(*PFN_StoreText)(void*,const FStringRaw*);
static PFN_StoreText g_storeTextOriginals[19]={0};

#define STORE_TEXT_TAP(N,CH) \
static void storeTextTap##N(void*self,const FStringRaw*text){ \
    PFN_StoreText f=g_storeTextOriginals[N];if(f)f(self,text); \
    extendedCapture(CH,self,text,0); \
}
STORE_TEXT_TAP(0,31)
STORE_TEXT_TAP(1,32)
STORE_TEXT_TAP(2,33)
STORE_TEXT_TAP(3,34)
STORE_TEXT_TAP(4,35)
STORE_TEXT_TAP(5,36)
STORE_TEXT_TAP(6,37)
STORE_TEXT_TAP(7,38)
STORE_TEXT_TAP(8,39)
STORE_TEXT_TAP(9,40)
STORE_TEXT_TAP(10,41)
STORE_TEXT_TAP(11,42)
STORE_TEXT_TAP(12,43)
STORE_TEXT_TAP(13,44)
STORE_TEXT_TAP(14,45)
STORE_TEXT_TAP(15,46)
STORE_TEXT_TAP(16,47)
STORE_TEXT_TAP(17,48)
STORE_TEXT_TAP(18,49)
#undef STORE_TEXT_TAP

static BOOL installStoreCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kStoreTextSites)/sizeof(kStoreTextSites[0]));
    if(count!=19)return FALSE;
    for(int i=0;i<count;i++){
        const StoreTextSite&s=kStoreTextSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Store exact FString CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kStoreTextSites[0].site);
    if(!relay){append("ERROR: Store relay allocation failed.\r\n");return FALSE;}
    const void*taps[19]={
        (const void*)&storeTextTap0,(const void*)&storeTextTap1,(const void*)&storeTextTap2,
        (const void*)&storeTextTap3,(const void*)&storeTextTap4,(const void*)&storeTextTap5,
        (const void*)&storeTextTap6,(const void*)&storeTextTap7,(const void*)&storeTextTap8,
        (const void*)&storeTextTap9,(const void*)&storeTextTap10,(const void*)&storeTextTap11,
        (const void*)&storeTextTap12,(const void*)&storeTextTap13,(const void*)&storeTextTap14,
        (const void*)&storeTextTap15,(const void*)&storeTextTap16,(const void*)&storeTextTap17,
        (const void*)&storeTextTap18
    };
    for(int i=0;i<count;i++){
        emitAbsJump(relay+i*0x20,taps[i]);
        if(!rel32Fits(g_moduleBase+kStoreTextSites[i].site+5,relay+i*0x20)){
            VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Store relay outside rel32 range.\r\n");return FALSE;
        }
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,count*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Store relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Store relay protection failed.\r\n");return FALSE;
    }
    for(int i=0;i<count;i++)g_storeTextOriginals[i]=(PFN_StoreText)(g_moduleBase+kStoreTextSites[i].target);
    for(int i=0;i<count;i++){
        if(!patchCall(g_moduleBase+kStoreTextSites[i].site,relay+i*0x20)){
            BOOL restored=TRUE;
            for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kStoreTextSites[j].site,g_moduleBase+kStoreTextSites[j].target))restored=FALSE;
            append(restored?"ERROR: Store completion install rolled back.\r\n":"ERROR: Store completion rollback incomplete; restart game.\r\n");
            return FALSE;
        }
    }
    append("Store completion exact FString channel installed: 19 direct CALL sites.\r\n");
    append("Store Item Exclusive Dialog warning text completed with four exact AddWarningText paths; existing BlackPen/GiveItem/global error text channels preserved without duplicate hooks.\r\n");
    append("Store FText/record/texture/scalar-only fields intentionally remain silent when no direct FString semantic is proven.\r\n");
    return TRUE;
}
