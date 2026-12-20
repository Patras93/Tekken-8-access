// v1.8.47-preview: exact TAM Button2 calls, formerly owned by Practice.
// Preserve native strings and rate. Scalar flags are forwarded, not interpreted
// as completion: their task-state semantics have not been established.
struct AQDetailRow { WCHAR title[512], value[512]; i32 rate; BOOL hasRate; };
struct AQDetailContext {
    void*self; u32 stamp; i32 count, cursor; AQDetailRow rows[64];
    WCHAR last[1200]; i32 lastIndex;
};
static AQDetailContext g_aqDetail[8]={0};
static u32 g_aqDetailStamp=0;
static ExtendedLock g_aqDetailLock={0};
static PFN_PracticeAdd2 g_aqDetailAdd=0;
static PFN_PracticeClear g_aqDetailClear=0;
static PFN_PracticeCursor g_aqDetailCursor=0;
static PFN_PracticeUpdateData g_aqDetailUpdate=0;
static PFN_PracticeUpdateRate g_aqDetailRate=0;
static AQDetailContext* aqDetailContext(void*self){
    if(!self)return 0;
    int slot=0;u32 oldest=0xFFFFFFFFU;
    for(int i=0;i<8;i++){
        if(g_aqDetail[i].self==self){g_aqDetail[i].stamp=++g_aqDetailStamp;return &g_aqDetail[i];}
        if(g_aqDetail[i].stamp<oldest){oldest=g_aqDetail[i].stamp;slot=i;}
    }
    AQDetailContext*c=&g_aqDetail[slot];*c=AQDetailContext{};
    c->self=self;c->cursor=-1;c->lastIndex=-1;c->stamp=++g_aqDetailStamp;return c;
}
// Caller holds the lock. Queue under the same lock to preserve event order.
static void aqDetailSpeak(AQDetailContext*c){
    if(!c||c->cursor<0||c->cursor>=c->count||c->cursor>=64)return;
    AQDetailRow&r=c->rows[c->cursor];
    WCHAR title[512]={0},value[512]={0},speech[1200]={0};
    arcadeQuestTaskResolve(r.title,title,512);arcadeQuestTaskResolve(r.value,value,512);
    if(!title[0]&&!value[0])return;
    unsigned int n=appendW(speech,1200,0,title);
    if(value[0]&&!arcadeQuestTaskEq(title,value)){
        if(n)n=appendW(speech,1200,n,(const WCHAR*)L", ");
        n=appendW(speech,1200,n,value);
    }
    if(r.hasRate){
        WCHAR rate[32];practiceIntText(r.rate,rate,32);
        if(!arcadeQuestTaskEq(rate,value)){
            if(n)n=appendW(speech,1200,n,(const WCHAR*)L", ");
            n=appendW(speech,1200,n,rate);
        }
    }
    if(c->lastIndex==c->cursor&&arcadeQuestTaskEq(c->last,speech))return;
    copyW(c->last,1200,speech);c->lastIndex=c->cursor;queueSpeech(speech);
}
static void aqDetailAddTap(void*self,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 x,u8 y){
    WCHAR title[512]={0},value[512]={0};practiceCopyFString(t,title,512);practiceCopyFString(v,value,512);
    AcquireSRWLockExclusive(&g_aqDetailLock);
    AQDetailContext*c=aqDetailContext(self);
    if(c&&c->count<64){
        int i=c->count++;AQDetailRow&r=c->rows[i];r=AQDetailRow{};
        copyW(r.title,512,title);copyW(r.value,512,value);
        if(c->cursor==i)aqDetailSpeak(c);
    }
    ReleaseSRWLockExclusive(&g_aqDetailLock);
    if(g_aqDetailAdd)g_aqDetailAdd(self,t,v,a,b,x,y);
}
static void aqDetailClearTap(void*self){
    AcquireSRWLockExclusive(&g_aqDetailLock);
    AQDetailContext*c=aqDetailContext(self);
    if(c){c->count=0;c->cursor=-1;c->last[0]=0;c->lastIndex=-1;for(int i=0;i<64;i++)c->rows[i]=AQDetailRow{};}
    ReleaseSRWLockExclusive(&g_aqDetailLock);
    if(g_aqDetailClear)g_aqDetailClear(self);
}
static void aqDetailCursorTap(void*self,i32 i){
    AcquireSRWLockExclusive(&g_aqDetailLock);
    AQDetailContext*c=aqDetailContext(self);
    if(c){if(c->cursor!=i){c->last[0]=0;c->lastIndex=-1;}c->cursor=i;aqDetailSpeak(c);}
    ReleaseSRWLockExclusive(&g_aqDetailLock);
    if(g_aqDetailCursor)g_aqDetailCursor(self,i);
}
static void aqDetailUpdateTap(void*self,i32 i,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 x,u8 y,u8 z){
    WCHAR title[512]={0},value[512]={0};practiceCopyFString(t,title,512);practiceCopyFString(v,value,512);
    AcquireSRWLockExclusive(&g_aqDetailLock);
    AQDetailContext*c=aqDetailContext(self);
    if(c&&i>=0&&i<64){
        if(c->count<=i)c->count=i+1;
        if(t)copyW(c->rows[i].title,512,title);
        if(v)copyW(c->rows[i].value,512,value);
        if(c->cursor==i)aqDetailSpeak(c);
    }
    ReleaseSRWLockExclusive(&g_aqDetailLock);
    if(g_aqDetailUpdate)g_aqDetailUpdate(self,i,t,v,a,b,x,y,z);
}
static void aqDetailRateTap(void*self,i32 i,i32 rate){
    AcquireSRWLockExclusive(&g_aqDetailLock);
    AQDetailContext*c=aqDetailContext(self);
    if(c&&i>=0&&i<64){
        if(c->count<=i)c->count=i+1;
        c->rows[i].rate=rate;c->rows[i].hasRate=TRUE;
        if(c->cursor==i)aqDetailSpeak(c);
    }
    ReleaseSRWLockExclusive(&g_aqDetailLock);
    if(g_aqDetailRate)g_aqDetailRate(self,i,rate);
}
struct AQDetailSite {u64 call,target;u8 bytes[5];const void*tap;};
static const AQDetailSite kAQDetailSites[]={
    {0x05EB4170ULL,0x02CAAAA0ULL,{0xE8,0x2B,0x69,0xDF,0xFC},(const void*)&aqDetailAddTap},
    {0x05EB3F0FULL,0x02CAAF60ULL,{0xE8,0x4C,0x70,0xDF,0xFC},(const void*)&aqDetailClearTap},
    {0x05EAF06DULL,0x02CAC180ULL,{0xE8,0x0E,0xD1,0xDF,0xFC},(const void*)&aqDetailCursorTap},
    {0x05EB4551ULL,0x02CAC9D0ULL,{0xE8,0x7A,0x84,0xDF,0xFC},(const void*)&aqDetailUpdateTap},
    {0x05EB826DULL,0x02CAC9D0ULL,{0xE8,0x5E,0x47,0xDF,0xFC},(const void*)&aqDetailUpdateTap},
    {0x05EB836AULL,0x02CACB10ULL,{0xE8,0xA1,0x47,0xDF,0xFC},(const void*)&aqDetailRateTap},
};
static BOOL installArcadeQuestDetail(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<6;i++){const AQDetailSite&s=kAQDetailSites[i];
        if(!verifyCall(g_moduleBase+s.call,s.bytes,g_moduleBase+s.target)){logHex("ERROR: AQ detail CALL mismatch ",s.call);return FALSE;}}
    u8*relay=allocRelayPageNear(g_moduleBase+kAQDetailSites[0].call);if(!relay)return FALSE;
    for(int i=0;i<6;i++){
        emitAbsJump(relay+i*32,kAQDetailSites[i].tap);
        if(!rel32Fits(g_moduleBase+kAQDetailSites[i].call+5,relay+i*32)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    }
    DWORD old=0;
    if(!FlushInstructionCache(GetCurrentProcess(),relay,192)||!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_aqDetailAdd=(PFN_PracticeAdd2)(g_moduleBase+0x02CAAAA0);
    g_aqDetailClear=(PFN_PracticeClear)(g_moduleBase+0x02CAAF60);
    g_aqDetailCursor=(PFN_PracticeCursor)(g_moduleBase+0x02CAC180);
    g_aqDetailUpdate=(PFN_PracticeUpdateData)(g_moduleBase+0x02CAC9D0);
    g_aqDetailRate=(PFN_PracticeUpdateRate)(g_moduleBase+0x02CACB10);
    for(int i=0;i<6;i++)if(!patchCall(g_moduleBase+kAQDetailSites[i].call,relay+i*32))return FALSE;
    append("Arcade Quest detail v1.8.47-preview: selected label/value/rate and early cursor installed.\r\n");return TRUE;
}
