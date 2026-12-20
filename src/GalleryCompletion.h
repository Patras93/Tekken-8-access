// v1.8.26 GALLERY COMPLETION
// Static-only hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
// Exact GalleryListInfo layout comes from Polaris metadata + native construction:
//   stride 0x18: +0x00 Index, +0x08 visual object, +0x10 Price,
//                +0x14 Unlocked, +0x15 NewIcon, +0x16 LockHidden.
// Visual-only textures/positions/scales/movie sizes stay intentionally silent.

struct GallerySite{u64 site,target;const u8*bytes;i32 hook;};

static const u8 kGalleryB00[5]={0xE8,0x22,0x9D,0xDC,0xFC};
static const u8 kGalleryB01[5]={0xE8,0x16,0x59,0xDB,0xFC};
static const u8 kGalleryB02[5]={0xE8,0xB4,0x54,0xDB,0xFC};
static const u8 kGalleryB03[5]={0xE8,0x4E,0x9A,0xDC,0xFC};
static const u8 kGalleryB04[5]={0xE8,0xB6,0x57,0xDB,0xFC};
static const u8 kGalleryB05[5]={0xE8,0x83,0xE7,0xDC,0xFC};
static const u8 kGalleryB06[5]={0xE8,0x42,0x5A,0xDB,0xFC};
static const u8 kGalleryB07[5]={0xE8,0xF7,0x56,0xDB,0xFC};
static const u8 kGalleryB08[5]={0xE8,0x56,0x1C,0xDC,0xFC};
static const u8 kGalleryB09[5]={0xE8,0x32,0x78,0xDC,0xFC};
static const u8 kGalleryB10[5]={0xE8,0xA1,0xEB,0xDC,0xFC};
static const u8 kGalleryB11[5]={0xE8,0xB6,0x53,0xDB,0xFC};
static const u8 kGalleryB12[5]={0xE8,0x9A,0x52,0xDB,0xFC};
static const u8 kGalleryB13[5]={0xE8,0xD2,0x1B,0xDC,0xFC};
static const u8 kGalleryB14[5]={0xE8,0xC2,0xCF,0xDB,0xFC};
static const u8 kGalleryB15[5]={0xE8,0x75,0xA3,0xDC,0xFC};
static const u8 kGalleryB16[5]={0xE8,0x05,0xA1,0xDC,0xFC};
static const u8 kGalleryB17[5]={0xE8,0x44,0xA5,0xDC,0xFC};
static const u8 kGalleryB18[5]={0xE8,0x18,0xA5,0xDC,0xFC};
static const u8 kGalleryB19[5]={0xE8,0x24,0xA2,0xDC,0xFC};
static const u8 kGalleryB20[5]={0xE8,0xF8,0xA1,0xDC,0xFC};
static const u8 kGalleryB21[5]={0xE8,0x32,0x59,0xDB,0xFC};
static const u8 kGalleryB22[5]={0xE8,0x35,0x58,0xDB,0xFC};
static const u8 kGalleryB23[5]={0xE8,0x47,0x56,0xDB,0xFC};
static const u8 kGalleryB24[5]={0xE8,0xA9,0x59,0xDB,0xFC};
static const u8 kGalleryB25[5]={0xE8,0x03,0x58,0xDB,0xFC};
static const u8 kGalleryB26[5]={0xE8,0x49,0x59,0xDB,0xFC};
static const u8 kGalleryB27[5]={0xE8,0xB3,0x57,0xDB,0xFC};
static const u8 kGalleryB28[5]={0xE8,0x61,0xF0,0xDC,0xFC};
static const u8 kGalleryB29[5]={0xE8,0x81,0x5A,0xDB,0xFC};
static const u8 kGalleryB30[5]={0xE8,0x84,0x59,0xDB,0xFC};

static const GallerySite kGallerySites[]={
 {0x05EA75D9ULL,0x02C71300ULL,kGalleryB00,0},{0x05EBB9E5ULL,0x02C71300ULL,kGalleryB01,0},{0x05EBBE47ULL,0x02C71300ULL,kGalleryB02,0},
 {0x05EA78FDULL,0x02C71350ULL,kGalleryB03,1},{0x05EBBB95ULL,0x02C71350ULL,kGalleryB04,1},
 {0x05EA2C18ULL,0x02C713A0ULL,kGalleryB05,2},{0x05EBB959ULL,0x02C713A0ULL,kGalleryB06,2},{0x05EBBCA4ULL,0x02C713A0ULL,kGalleryB07,2},
 {0x05EAF785ULL,0x02C713E0ULL,kGalleryB08,3},{0x05EA9DE9ULL,0x02C71620ULL,kGalleryB09,4},
 {0x05EA2B7AULL,0x02C71720ULL,kGalleryB10,5},{0x05EBC365ULL,0x02C71720ULL,kGalleryB11,5},{0x05EBC481ULL,0x02C71720ULL,kGalleryB12,5},
 {0x05EAFBA9ULL,0x02C71780ULL,kGalleryB13,6},{0x05EB47B9ULL,0x02C71780ULL,kGalleryB14,6},
 {0x05EA74D6ULL,0x02C71850ULL,kGalleryB15,7},{0x05EA77F6ULL,0x02C71900ULL,kGalleryB16,8},
 {0x05EA7537ULL,0x02C71A80ULL,kGalleryB17,9},{0x05EA7563ULL,0x02C71A80ULL,kGalleryB18,9},{0x05EA7857ULL,0x02C71A80ULL,kGalleryB19,9},{0x05EA7883ULL,0x02C71A80ULL,kGalleryB20,9},{0x05EBC149ULL,0x02C71A80ULL,kGalleryB21,9},{0x05EBC246ULL,0x02C71A80ULL,kGalleryB22,9},{0x05EBC434ULL,0x02C71A80ULL,kGalleryB23,9},
 {0x05EBC122ULL,0x02C71AD0ULL,kGalleryB24,10},{0x05EBC318ULL,0x02C71B20ULL,kGalleryB25,11},
 {0x05EBC222ULL,0x02C71B70ULL,kGalleryB26,12},{0x05EBC408ULL,0x02C71BC0ULL,kGalleryB27,13},
 {0x05EA2BAAULL,0x02C71C10ULL,kGalleryB28,14},{0x05EBC18AULL,0x02C71C10ULL,kGalleryB29,14},{0x05EBC287ULL,0x02C71C10ULL,kGalleryB30,14}
};

#pragma pack(push,1)
struct GalleryListInfoRaw{i32 index;i32 reserved;void*visual;i32 price;u8 unlocked;u8 newIcon;u8 lockHidden;u8 reserved2;};
#pragma pack(pop)
static_assert(sizeof(GalleryListInfoRaw)==0x18,"GalleryListInfoRaw must match Polaris 0x18-byte layout");
struct GalleryItemCache{i32 valid;i32 price;u8 unlocked;u8 newIcon;u8 lockHidden;};
static GalleryItemCache g_galleryIllust[256],g_galleryMovie[256];
static i32 g_galleryIllustCount=0,g_galleryMovieCount=0,g_galleryIllustCursor=-1,g_galleryMovieCursor=-1,g_galleryTitleCursor=-1;
static WCHAR g_galleryTitles[128][512];static i32 g_galleryTitleUnlock[128],g_galleryTitleTotal[128];static u8 g_galleryTitleCountValid[128],g_galleryTitleNew[128];
static i32 g_galleryOverallUnlock=-1,g_galleryOverallTotal=-1;static u64 g_galleryFightMoney=~0ULL;

static unsigned int galleryAppendU64(WCHAR*out,unsigned int cap,unsigned int p,u64 v){WCHAR t[32];unsigned int n=0;do{t[n++]=(WCHAR)('0'+(v%10));v/=10;}while(v&&n<31);while(n&&p+1<cap)out[p++]=t[--n];out[p]=0;return p;}
static unsigned int galleryAppendLit(WCHAR*out,unsigned int cap,unsigned int p,const WCHAR*s){return optionsAppendW(out,cap,p,s);}
static void galleryComma(WCHAR*out,unsigned int cap,unsigned int*p){static const WCHAR c[]={',',' ',0};*p=galleryAppendLit(out,cap,*p,c);}
static void galleryAppendNum(WCHAR*out,unsigned int cap,unsigned int*p,i32 v){if(v<0){if(*p+1<cap)out[(*p)++]='-';out[*p]=0;*p=optionsAppendUInt(out,cap,*p,(unsigned int)(-(v+1))+1U);}else *p=optionsAppendUInt(out,cap,*p,(unsigned int)v);}
static BOOL galleryResolve(const FStringRaw*f,WCHAR*out,int cap){WCHAR raw[512];raw[0]=out[0]=0;return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);}
static BOOL galleryEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static void gallerySpeakItem(BOOL movie,i32 index){
    GalleryItemCache*c=0;i32 count=movie?g_galleryMovieCount:g_galleryIllustCount;
    if(index>=0&&index<256)c=movie?&g_galleryMovie[index]:&g_galleryIllust[index];
    WCHAR s[512];unsigned int p=0;s[0]=0;
    static const WCHAR mov[]={'M','o','v','i','e',' ',0};static const WCHAR ill[]={'I','l','l','u','s','t','r','a','t','i','o','n',' ',0};
    p=galleryAppendLit(s,512,p,movie?mov:ill);p=optionsAppendUInt(s,512,p,(unsigned int)(index>=0?index+1:0));
    if(count>0){static const WCHAR of[]={' ','o','f',' ',0};p=galleryAppendLit(s,512,p,of);p=optionsAppendUInt(s,512,p,(unsigned int)count);}
    if(c&&c->valid){
        galleryComma(s,512,&p);static const WCHAR un[]={'U','n','l','o','c','k','e','d',0};static const WCHAR lo[]={'L','o','c','k','e','d',0};p=galleryAppendLit(s,512,p,c->unlocked?un:lo);
        if(c->newIcon){galleryComma(s,512,&p);static const WCHAR nw[]={'N','e','w',0};p=galleryAppendLit(s,512,p,nw);}
        if(c->price>0){galleryComma(s,512,&p);static const WCHAR pr[]={'P','r','i','c','e',' ',0};p=galleryAppendLit(s,512,p,pr);p=optionsAppendUInt(s,512,p,(unsigned int)c->price);}
    }
    queueSpeech(s);
}
static void gallerySpeakTitle(i32 index){
    WCHAR s[1024];unsigned int p=0;s[0]=0;
    if(index>=0&&index<128&&g_galleryTitles[index][0])p=galleryAppendLit(s,1024,p,g_galleryTitles[index]);
    else{static const WCHAR ti[]={'T','i','t','l','e',' ',0};p=galleryAppendLit(s,1024,p,ti);p=optionsAppendUInt(s,1024,p,(unsigned int)(index>=0?index+1:0));}
    if(index>=0&&index<128&&g_galleryTitleCountValid[index]){galleryComma(s,1024,&p);p=optionsAppendUInt(s,1024,p,(unsigned int)g_galleryTitleUnlock[index]);static const WCHAR of[]={' ','o','f',' ',0};p=galleryAppendLit(s,1024,p,of);p=optionsAppendUInt(s,1024,p,(unsigned int)g_galleryTitleTotal[index]);}
    if(index>=0&&index<128&&g_galleryTitleNew[index]){galleryComma(s,1024,&p);static const WCHAR nw[]={'N','e','w',0};p=galleryAppendLit(s,1024,p,nw);}
    queueSpeech(s);
}
static void galleryLoadList(const TArrayRaw*rows,GalleryItemCache*dst,i32*count){
    *count=0;for(int i=0;i<256;i++){dst[i].valid=0;dst[i].price=0;dst[i].unlocked=dst[i].newIcon=dst[i].lockHidden=0;}
    TArrayRaw a;if(!rows||!rd(rows,&a)||a.num<0||a.num>256||a.max<a.num||(a.num&&!a.data))return;*count=a.num;
    for(int i=0;i<a.num;i++){GalleryListInfoRaw r;if(!rd((const u8*)a.data+(u64)i*0x18ULL,&r))continue;i32 k=(r.index>=0&&r.index<256)?r.index:i;dst[k].valid=1;dst[k].price=r.price;dst[k].unlocked=r.unlocked?1:0;dst[k].newIcon=r.newIcon?1:0;dst[k].lockHidden=r.lockHidden?1:0;}
}

typedef void(*PFN_GallerySelect)(void*,i32,u8);typedef void(*PFN_GalleryIndex)(void*,i32);typedef void(*PFN_GalleryU64)(void*,u64);typedef void(*PFN_GalleryTitleText)(void*,i32,const FStringRaw*);typedef void(*PFN_Gallery3Int)(void*,i32,i32,i32);typedef void(*PFN_Gallery2Int)(void*,i32,i32);typedef void(*PFN_GalleryArray)(void*,const TArrayRaw*);typedef void(*PFN_GalleryIndexBool)(void*,i32,u8);
static PFN_GallerySelect g_gallerySelectIllust=0,g_gallerySelectMovie=0;static PFN_GalleryIndex g_gallerySelectTitle=0;static PFN_GalleryU64 g_galleryFightMoneyOrig=0;static PFN_GalleryTitleText g_galleryTitleTextOrig=0;static PFN_Gallery3Int g_galleryTitleUnlockOrig=0;static PFN_Gallery2Int g_galleryOverallOrig=0;static PFN_GalleryArray g_gallerySetupIllustOrig=0,g_gallerySetupMovieOrig=0;static PFN_GalleryIndexBool g_galleryCategoryNewOrig=0,g_galleryIllustNewOrig=0,g_galleryIllustUnlockOrig=0,g_galleryMovieNewOrig=0,g_galleryMovieUnlockOrig=0,g_galleryTitleNewOrig=0;

static void gallerySelectIllustTap(void*self,i32 index,u8 flag){g_gallerySelectIllust(self,index,flag);g_galleryIllustCursor=index;gallerySpeakItem(FALSE,index);}
static void gallerySelectMovieTap(void*self,i32 index,u8 flag){g_gallerySelectMovie(self,index,flag);g_galleryMovieCursor=index;gallerySpeakItem(TRUE,index);}
static void gallerySelectTitleTap(void*self,i32 index){g_gallerySelectTitle(self,index);g_galleryTitleCursor=index;gallerySpeakTitle(index);}
static void galleryFightMoneyTap(void*self,u64 money){g_galleryFightMoneyOrig(self,money);if(g_galleryFightMoney==money)return;g_galleryFightMoney=money;WCHAR s[96];unsigned int p=0;s[0]=0;static const WCHAR l[]={'F','i','g','h','t',' ','M','o','n','e','y',' ',0};p=galleryAppendLit(s,96,p,l);p=galleryAppendU64(s,96,p,money);queueHintSpeech(s);}
static void galleryTitleTextTap(void*self,i32 index,const FStringRaw*text){g_galleryTitleTextOrig(self,index,text);if(index<0||index>=128)return;WCHAR t[512];t[0]=0;if(galleryResolve(text,t,512)){BOOL changed=!galleryEq(g_galleryTitles[index],t);copyW(g_galleryTitles[index],512,t);if(changed&&g_galleryTitleCursor==index)gallerySpeakTitle(index);}}
static void galleryTitleUnlockTap(void*self,i32 index,i32 unlocked,i32 total){g_galleryTitleUnlockOrig(self,index,unlocked,total);if(index<0||index>=128)return;g_galleryTitleUnlock[index]=unlocked;g_galleryTitleTotal[index]=total;g_galleryTitleCountValid[index]=1;if(g_galleryTitleCursor==index)gallerySpeakTitle(index);}
static void galleryOverallTap(void*self,i32 unlocked,i32 total){g_galleryOverallOrig(self,unlocked,total);if(g_galleryOverallUnlock==unlocked&&g_galleryOverallTotal==total)return;g_galleryOverallUnlock=unlocked;g_galleryOverallTotal=total;WCHAR s[96];unsigned int p=0;s[0]=0;static const WCHAR l[]={'U','n','l','o','c','k','e','d',' ',0};p=galleryAppendLit(s,96,p,l);galleryAppendNum(s,96,&p,unlocked);static const WCHAR of[]={' ','o','f',' ',0};p=galleryAppendLit(s,96,p,of);galleryAppendNum(s,96,&p,total);queueHintSpeech(s);}
static void gallerySetupIllustTap(void*self,const TArrayRaw*rows){g_gallerySetupIllustOrig(self,rows);galleryLoadList(rows,g_galleryIllust,&g_galleryIllustCount);}
static void gallerySetupMovieTap(void*self,const TArrayRaw*rows){g_gallerySetupMovieOrig(self,rows);galleryLoadList(rows,g_galleryMovie,&g_galleryMovieCount);}
static void galleryCategoryNewTap(void*self,i32 index,u8 on){g_galleryCategoryNewOrig(self,index,on);}
static void galleryIllustNewTap(void*self,i32 index,u8 on){g_galleryIllustNewOrig(self,index,on);if(index>=0&&index<256){g_galleryIllust[index].newIcon=on?1:0;if(g_galleryIllustCursor==index)gallerySpeakItem(FALSE,index);}}
static void galleryIllustUnlockTap(void*self,i32 index,u8 on){g_galleryIllustUnlockOrig(self,index,on);if(index>=0&&index<256){g_galleryIllust[index].unlocked=on?1:0;if(g_galleryIllustCursor==index)gallerySpeakItem(FALSE,index);}}
static void galleryMovieNewTap(void*self,i32 index,u8 on){g_galleryMovieNewOrig(self,index,on);if(index>=0&&index<256){g_galleryMovie[index].newIcon=on?1:0;if(g_galleryMovieCursor==index)gallerySpeakItem(TRUE,index);}}
static void galleryMovieUnlockTap(void*self,i32 index,u8 on){g_galleryMovieUnlockOrig(self,index,on);if(index>=0&&index<256){g_galleryMovie[index].unlocked=on?1:0;if(g_galleryMovieCursor==index)gallerySpeakItem(TRUE,index);}}
static void galleryTitleNewTap(void*self,i32 index,u8 on){g_galleryTitleNewOrig(self,index,on);if(index>=0&&index<128){g_galleryTitleNew[index]=on?1:0;if(g_galleryTitleCursor==index)gallerySpeakTitle(index);}}

static BOOL installGalleryCompletion(){
    const void*taps[15]={(const void*)&gallerySelectIllustTap,(const void*)&gallerySelectMovieTap,(const void*)&gallerySelectTitleTap,(const void*)&galleryFightMoneyTap,(const void*)&galleryTitleTextTap,(const void*)&galleryTitleUnlockTap,(const void*)&galleryOverallTap,(const void*)&gallerySetupIllustTap,(const void*)&gallerySetupMovieTap,(const void*)&galleryCategoryNewTap,(const void*)&galleryIllustNewTap,(const void*)&galleryIllustUnlockTap,(const void*)&galleryMovieNewTap,(const void*)&galleryMovieUnlockTap,(const void*)&galleryTitleNewTap};
    const int count=(int)(sizeof(kGallerySites)/sizeof(kGallerySites[0]));
    if(!g_moduleBase)return FALSE;for(int i=0;i<count;i++)if(!verifyCall(g_moduleBase+kGallerySites[i].site,kGallerySites[i].bytes,g_moduleBase+kGallerySites[i].target)){logHex("ERROR: Gallery exact CALL mismatch at RVA ",kGallerySites[i].site);return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kGallerySites[0].site);if(!relay)return FALSE;for(int i=0;i<15;i++)emitAbsJump(relay+i*0x20,taps[i]);for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kGallerySites[i].site+5,relay+kGallerySites[i].hook*0x20)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}DWORD old=0;if(!FlushInstructionCache(GetCurrentProcess(),relay,15*0x20)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_gallerySelectIllust=(PFN_GallerySelect)(g_moduleBase+0x02C71300ULL);g_gallerySelectMovie=(PFN_GallerySelect)(g_moduleBase+0x02C71350ULL);g_gallerySelectTitle=(PFN_GalleryIndex)(g_moduleBase+0x02C713A0ULL);g_galleryFightMoneyOrig=(PFN_GalleryU64)(g_moduleBase+0x02C713E0ULL);g_galleryTitleTextOrig=(PFN_GalleryTitleText)(g_moduleBase+0x02C71620ULL);g_galleryTitleUnlockOrig=(PFN_Gallery3Int)(g_moduleBase+0x02C71720ULL);g_galleryOverallOrig=(PFN_Gallery2Int)(g_moduleBase+0x02C71780ULL);g_gallerySetupIllustOrig=(PFN_GalleryArray)(g_moduleBase+0x02C71850ULL);g_gallerySetupMovieOrig=(PFN_GalleryArray)(g_moduleBase+0x02C71900ULL);g_galleryCategoryNewOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71A80ULL);g_galleryIllustNewOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71AD0ULL);g_galleryIllustUnlockOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71B20ULL);g_galleryMovieNewOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71B70ULL);g_galleryMovieUnlockOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71BC0ULL);g_galleryTitleNewOrig=(PFN_GalleryIndexBool)(g_moduleBase+0x02C71C10ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kGallerySites[i].site,relay+kGallerySites[i].hook*0x20)){append("ERROR: Gallery completion install failed; restart game before retrying.\r\n");return FALSE;}
    append("Gallery completion installed: title/illustration/movie focus + exact title text + GalleryListInfo price/unlock/new state + counts + Fight Money.\r\n");append("Gallery texture/image/position/scale/movie-size fields remain silent because Polaris exposes visual data only.\r\n");return TRUE;
}
