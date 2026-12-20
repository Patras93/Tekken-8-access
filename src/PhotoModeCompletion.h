// v1.8.33 PHOTO MODE COMPLETION
// Exact-event hooks grounded in the preserved Polaris Steam build 27234463 executable.
//
// Safe native coverage:
// - OnCreateTab(self,FString,...) supplies exact game-provided tab text.
// - OnSetItemValueAndText(self,index,float,FString) supplies an exact row/value text.
// - OnSelectItem(self,index) supplies the native selected-row index.
//
// The value callback is used primarily as a silent text cache. It speaks only
// when it updates the currently selected row, so initialization does not dump
// every Photo Mode item into NVDA. OnSelectItem speaks the cached exact text.
// No guessed option names, no UObject/FName/FProperty/widget scan, no Probe.

struct PhotoModeSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kPhotoB00[5]={0xE8,0x49,0xEF,0x15,0xFD}; // OnCreateTab
static const u8 kPhotoB01[5]={0xE8,0xE2,0x17,0x16,0xFD}; // OnSelectItem path A
static const u8 kPhotoB02[5]={0xE8,0x41,0x72,0x15,0xFD}; // OnSelectItem path B
static const u8 kPhotoB03[5]={0xE8,0x1E,0x3C,0x16,0xFD}; // OnSetItemValueAndText path A
static const u8 kPhotoB04[5]={0xE8,0x1B,0xEE,0x14,0xFD}; // OnSetItemValueAndText path B
static const PhotoModeSite kPhotoSites[]={
    {0x05ACA7F2ULL,0x02C29740ULL,kPhotoB00,0},
    {0x05AC80B9ULL,0x02C298A0ULL,kPhotoB01,1},
    {0x05AD265AULL,0x02C298A0ULL,kPhotoB02,1},
    {0x05AC5DEDULL,0x02C29A10ULL,kPhotoB03,2},
    {0x05ADABF0ULL,0x02C29A10ULL,kPhotoB04,2},
};

typedef void(*PFN_PhotoCreateTab)(void*,const FStringRaw*,const void*);
typedef void(*PFN_PhotoSelectItem)(void*,i32);
typedef void(*PFN_PhotoSetItemValueText)(void*,i32,float,const FStringRaw*);
static PFN_PhotoCreateTab g_photoCreateTabOrig=0;
static PFN_PhotoSelectItem g_photoSelectItemOrig=0;
static PFN_PhotoSetItemValueText g_photoSetValueTextOrig=0;

struct PhotoModeCache{
    void* owner;
    i32 selected;
    BOOL valid[64];
    WCHAR text[64][256];
    WCHAR lastTab[256];
};
static PhotoModeCache g_photoCache[4];
static i32 g_photoCacheReplace=0;

static BOOL photoEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL photoResolve(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];if(!out||cap<2)return FALSE;out[0]=raw[0]=0;
    return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap)&&out[0];
}
static void photoClear(PhotoModeCache*c,void*owner){
    if(!c)return;c->owner=owner;c->selected=-1;c->lastTab[0]=0;
    for(int i=0;i<64;i++){c->valid[i]=FALSE;c->text[i][0]=0;}
}
static PhotoModeCache* photoGet(void*owner,BOOL create){
    if(!owner)return 0;
    for(int i=0;i<4;i++)if(g_photoCache[i].owner==owner)return &g_photoCache[i];
    if(!create)return 0;
    for(int i=0;i<4;i++)if(!g_photoCache[i].owner){photoClear(&g_photoCache[i],owner);return &g_photoCache[i];}
    PhotoModeCache*c=&g_photoCache[g_photoCacheReplace++&3];photoClear(c,owner);return c;
}
static void photoCreateTabTap(void*self,const FStringRaw*title,const void*data){
    if(g_photoCreateTabOrig)g_photoCreateTabOrig(self,title,data);
    WCHAR out[256];out[0]=0;if(!photoResolve(title,out,256))return;
    PhotoModeCache*c=photoGet(self,TRUE);if(!c)return;
    if(photoEq(c->lastTab,out))return;copyW(c->lastTab,256,out);queueSpeech(out);
}
static void photoSelectTap(void*self,i32 index){
    if(g_photoSelectItemOrig)g_photoSelectItemOrig(self,index);
    PhotoModeCache*c=photoGet(self,TRUE);if(!c)return;c->selected=index;
    if(index<0||index>=64||!c->valid[index]||!c->text[index][0])return;
    queueSpeech(c->text[index]);
}
static void photoSetValueTextTap(void*self,i32 index,float value,const FStringRaw*text){
    if(g_photoSetValueTextOrig)g_photoSetValueTextOrig(self,index,value,text);
    (void)value;
    if(index<0||index>=64)return;
    WCHAR out[256];out[0]=0;if(!photoResolve(text,out,256))return;
    PhotoModeCache*c=photoGet(self,TRUE);if(!c)return;
    const BOOL changed=!c->valid[index]||!photoEq(c->text[index],out);
    copyW(c->text[index],256,out);c->valid[index]=TRUE;
    if(changed&&c->selected==index)queueSpeech(out);
}

static BOOL installPhotoModeCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kPhotoSites)/sizeof(kPhotoSites[0]));if(count!=5)return FALSE;
    for(int i=0;i<count;i++){
        const PhotoModeSite&s=kPhotoSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Photo Mode exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kPhotoSites[0].site);
    if(!relay){append("ERROR: Photo Mode relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&photoCreateTabTap);
    emitAbsJump(relay+0x20,(const void*)&photoSelectTap);
    emitAbsJump(relay+0x40,(const void*)&photoSetValueTextTap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kPhotoSites[i].site+5,relay+kPhotoSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Photo Mode relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Photo Mode relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Photo Mode relay protection failed.\r\n");return FALSE;
    }
    g_photoCreateTabOrig=(PFN_PhotoCreateTab)(g_moduleBase+0x02C29740ULL);
    g_photoSelectItemOrig=(PFN_PhotoSelectItem)(g_moduleBase+0x02C298A0ULL);
    g_photoSetValueTextOrig=(PFN_PhotoSetItemValueText)(g_moduleBase+0x02C29A10ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kPhotoSites[i].site,relay+kPhotoSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kPhotoSites[j].site,g_moduleBase+kPhotoSites[j].target))restored=FALSE;
        append(restored?"ERROR: Photo Mode install rolled back.\r\n":"ERROR: Photo Mode rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Photo Mode completion installed: 5 exact direct CALL sites.\r\n");
    append("Photo Mode: native tab text, selected-row text and selected value-text updates enabled.\r\n");
    return TRUE;
}
