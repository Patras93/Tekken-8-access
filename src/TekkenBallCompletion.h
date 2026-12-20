// v1.8.34 TEKKEN BALL COMPLETION
// Exact direct-text hooks grounded in the preserved Polaris Steam build 27234463 executable.
//
// Safe native coverage:
// - SetBallInformation(self, opaque, FString, FString, FString) exposes the
//   selected ball's exact three user-facing strings. The opaque RDX field is
//   deliberately ignored.
// - UpdateBall(self, int32, FString, bool) exposes exact game text used by the
//   Tekken Ball HUD.
// - UpdateBallDamage(self, int32, FString, bool) exposes exact game text used
//   by the Tekken Ball damage HUD.
//
// No names are invented from slot numbers, textures or enums. Scalar-only
// OnDecideDamageUMG / OnDecideSlotUMG / cursor events remain intentionally
// silent until a unique user-facing text mapping is proven.

struct TekkenBallSite{u64 site,target;const u8*bytes;i32 hook;};
static const u8 kTekkenBallB00[5]={0xE8,0xC9,0x10,0xD8,0xFC}; // SetBallInformation
static const u8 kTekkenBallB01[5]={0xE8,0x6F,0xE0,0xCE,0xFC}; // UpdateBall
static const u8 kTekkenBallB02[5]={0xE8,0xD9,0xDF,0xCE,0xFC}; // UpdateBallDamage
static const TekkenBallSite kTekkenBallSites[]={
    {0x05F1AB12ULL,0x02C9BBE0ULL,kTekkenBallB00,0},
    {0x05FC235CULL,0x02CB03D0ULL,kTekkenBallB01,1},
    {0x05FC24B2ULL,0x02CB0490ULL,kTekkenBallB02,2},
};

typedef void(*PFN_TekkenBallInformation)(void*,const void*,const FStringRaw*,const FStringRaw*,const FStringRaw*);
typedef void(*PFN_TekkenBallHudText)(void*,i32,const FStringRaw*,u8);
static PFN_TekkenBallInformation g_tekkenBallInfoOrig=0;
static PFN_TekkenBallHudText g_tekkenBallUpdateOrig=0;
static PFN_TekkenBallHudText g_tekkenBallDamageOrig=0;

static BOOL tekkenBallEq(const WCHAR*a,const WCHAR*b){
    if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;
}
static BOOL tekkenBallResolve(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];if(!out||cap<2)return FALSE;out[0]=raw[0]=0;
    return f&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap)&&out[0];
}
static void tekkenBallAppend(WCHAR*out,int cap,const WCHAR*part){
    if(!out||cap<2||!part||!*part)return;
    // Do not repeat an identical complete part already present as the whole output.
    if(tekkenBallEq(out,part))return;
    int n=0;while(n<cap-1&&out[n])n++;
    if(n&&n<cap-1){out[n++]='.';if(n<cap-1)out[n++]=' ';}
    for(int i=0;part[i]&&n<cap-1;i++)out[n++]=part[i];out[n]=0;
}

struct TekkenBallInfoCache{void*owner;WCHAR last[768];};
static TekkenBallInfoCache g_tekkenBallInfoCache[4];
static i32 g_tekkenBallInfoReplace=0;
static TekkenBallInfoCache* tekkenBallInfoCache(void*owner){
    if(!owner)return 0;
    for(int i=0;i<4;i++)if(g_tekkenBallInfoCache[i].owner==owner)return &g_tekkenBallInfoCache[i];
    for(int i=0;i<4;i++)if(!g_tekkenBallInfoCache[i].owner){g_tekkenBallInfoCache[i].owner=owner;g_tekkenBallInfoCache[i].last[0]=0;return &g_tekkenBallInfoCache[i];}
    TekkenBallInfoCache*c=&g_tekkenBallInfoCache[g_tekkenBallInfoReplace++&3];c->owner=owner;c->last[0]=0;return c;
}
static void tekkenBallInformationTap(void*self,const void*opaque,const FStringRaw*a,const FStringRaw*b,const FStringRaw*c){
    WCHAR pa[256],pb[256],pc[256],speech[768];pa[0]=pb[0]=pc[0]=speech[0]=0;
    tekkenBallResolve(a,pa,256);tekkenBallResolve(b,pb,256);tekkenBallResolve(c,pc,256);
    tekkenBallAppend(speech,768,pa);
    if(!tekkenBallEq(pb,pa))tekkenBallAppend(speech,768,pb);
    if(!tekkenBallEq(pc,pa)&&!tekkenBallEq(pc,pb))tekkenBallAppend(speech,768,pc);
    PFN_TekkenBallInformation f=g_tekkenBallInfoOrig;if(f)f(self,opaque,a,b,c);
    if(!speech[0])return;
    TekkenBallInfoCache*cache=tekkenBallInfoCache(self);if(cache&&tekkenBallEq(cache->last,speech))return;
    if(cache)copyW(cache->last,768,speech);queueSpeech(speech);
}

struct TekkenBallHudCache{void*owner;i32 lane;WCHAR ball[256];WCHAR damage[256];};
static TekkenBallHudCache g_tekkenBallHudCache[8];
static i32 g_tekkenBallHudReplace=0;
static TekkenBallHudCache* tekkenBallHudCache(void*owner,i32 lane){
    if(!owner)return 0;
    for(int i=0;i<8;i++)if(g_tekkenBallHudCache[i].owner==owner&&g_tekkenBallHudCache[i].lane==lane)return &g_tekkenBallHudCache[i];
    for(int i=0;i<8;i++)if(!g_tekkenBallHudCache[i].owner){TekkenBallHudCache*c=&g_tekkenBallHudCache[i];c->owner=owner;c->lane=lane;c->ball[0]=c->damage[0]=0;return c;}
    TekkenBallHudCache*c=&g_tekkenBallHudCache[g_tekkenBallHudReplace++&7];c->owner=owner;c->lane=lane;c->ball[0]=c->damage[0]=0;return c;
}
static void tekkenBallHudSpeak(void*self,i32 lane,const FStringRaw*text,u8 visible,BOOL damage){
    TekkenBallHudCache*cache=tekkenBallHudCache(self,lane);
    if(!visible){if(cache){if(damage)cache->damage[0]=0;else cache->ball[0]=0;}return;}
    WCHAR out[256];out[0]=0;if(!tekkenBallResolve(text,out,256))return;
    WCHAR*last=cache?(damage?cache->damage:cache->ball):0;
    if(last&&tekkenBallEq(last,out))return;if(last)copyW(last,256,out);queueSpeech(out);
}
static void tekkenBallUpdateTap(void*self,i32 lane,const FStringRaw*text,u8 visible){
    PFN_TekkenBallHudText f=g_tekkenBallUpdateOrig;if(f)f(self,lane,text,visible);
    tekkenBallHudSpeak(self,lane,text,visible,FALSE);
}
static void tekkenBallDamageTap(void*self,i32 lane,const FStringRaw*text,u8 visible){
    PFN_TekkenBallHudText f=g_tekkenBallDamageOrig;if(f)f(self,lane,text,visible);
    tekkenBallHudSpeak(self,lane,text,visible,TRUE);
}

static BOOL installTekkenBallCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kTekkenBallSites)/sizeof(kTekkenBallSites[0]));if(count!=3)return FALSE;
    for(int i=0;i<count;i++){
        const TekkenBallSite&s=kTekkenBallSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Tekken Ball exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kTekkenBallSites[0].site);
    if(!relay){append("ERROR: Tekken Ball relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&tekkenBallInformationTap);
    emitAbsJump(relay+0x20,(const void*)&tekkenBallUpdateTap);
    emitAbsJump(relay+0x40,(const void*)&tekkenBallDamageTap);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kTekkenBallSites[i].site+5,relay+kTekkenBallSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Tekken Ball relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x60)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Tekken Ball relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Tekken Ball relay protection failed.\r\n");return FALSE;
    }
    g_tekkenBallInfoOrig=(PFN_TekkenBallInformation)(g_moduleBase+0x02C9BBE0ULL);
    g_tekkenBallUpdateOrig=(PFN_TekkenBallHudText)(g_moduleBase+0x02CB03D0ULL);
    g_tekkenBallDamageOrig=(PFN_TekkenBallHudText)(g_moduleBase+0x02CB0490ULL);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kTekkenBallSites[i].site,relay+kTekkenBallSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kTekkenBallSites[j].site,g_moduleBase+kTekkenBallSites[j].target))restored=FALSE;
        append(restored?"ERROR: Tekken Ball install rolled back.\r\n":"ERROR: Tekken Ball rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Tekken Ball completion installed: 3 exact direct-text CALL sites.\r\n");
    append("Tekken Ball: selected-ball information plus ball/damage HUD exact text enabled.\r\n");
    return TRUE;
}
