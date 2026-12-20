// 1.8.48-preview: native indexed task-completion notice.
// OnCompleteIn is a visual completion event, OnCompleteOut hides it (not undo).
// No association with the separate Practice/Button list is assumed.
struct TaskNoticeName {u64 name;WCHAR text[512];BOOL used;};
struct TaskNoticeRow {void*self;i32 index;BOOL used,complete;u64 name;WCHAR text[512];};
static TaskNoticeName g_taskNames[64]={0};
static TaskNoticeRow g_taskNotices[64]={0};
static unsigned int g_taskNameNext=0,g_taskNoticeNext=0;
static ExtendedLock g_taskNoticeLock={0};
typedef void(*TaskNoticeSetFn)(void*,i32,u64);
typedef void(*TaskNoticeIndexFn)(void*,i32);
static TaskNoticeSetFn g_taskNoticeSet=0;
static TaskNoticeIndexFn g_taskNoticeIn=0,g_taskNoticeOut=0;
static void taskNoticeRemember(void*fname,const WCHAR*key){
    u64 name=0;__try{if(!fname)return;name=*(const u64*)fname;}__except(1){return;}
    WCHAR text[512]={0};if(!key||!startsWAscii(key,"TEXT_")||!resolveTextId(key,text,512)||!text[0])return;
    AcquireSRWLockExclusive(&g_taskNoticeLock);
    TaskNoticeName*n=0;
    for(int i=0;i<64;i++)if(g_taskNames[i].used&&g_taskNames[i].name==name){n=&g_taskNames[i];break;}
    if(!n)n=&g_taskNames[g_taskNameNext++%64];
    n->used=TRUE;n->name=name;copyW(n->text,512,text);
    ReleaseSRWLockExclusive(&g_taskNoticeLock);
}
static TaskNoticeRow*taskNoticeRow(void*self,i32 index){
    if(!self||index<0)return 0;
    for(int i=0;i<64;i++)if(g_taskNotices[i].used&&g_taskNotices[i].self==self&&g_taskNotices[i].index==index)return &g_taskNotices[i];
    TaskNoticeRow*r=&g_taskNotices[g_taskNoticeNext++%64];*r=TaskNoticeRow{};
    r->used=TRUE;r->self=self;r->index=index;return r;
}
static void taskNoticeSetTap(void*self,i32 index,u64 name){
    AcquireSRWLockExclusive(&g_taskNoticeLock);
    TaskNoticeRow*r=taskNoticeRow(self,index);
    if(r){
        if(r->name!=name){r->complete=FALSE;r->text[0]=0;}r->name=name;
        for(int i=0;i<64;i++)if(g_taskNames[i].used&&g_taskNames[i].name==name){copyW(r->text,512,g_taskNames[i].text);break;}
    }
    ReleaseSRWLockExclusive(&g_taskNoticeLock);
    if(g_taskNoticeSet)g_taskNoticeSet(self,index,name);
}
static void taskNoticeInTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_taskNoticeLock);
    TaskNoticeRow*r=taskNoticeRow(self,index);
    if(r&&!r->complete){
        r->complete=TRUE;WCHAR speech[1024]={0};
        unsigned int n=appendW(speech,1024,0,(const WCHAR*)L"Zadanie uko\u0144czone");
        if(r->text[0]){n=appendW(speech,1024,n,(const WCHAR*)L". ");appendW(speech,1024,n,r->text);}
        queueSpeech(speech);
    }
    ReleaseSRWLockExclusive(&g_taskNoticeLock);
    if(g_taskNoticeIn)g_taskNoticeIn(self,index);
}
static void taskNoticeOutTap(void*self,i32 index){
    AcquireSRWLockExclusive(&g_taskNoticeLock);
    // Remove the cached lifetime on dismissal. Hiding does not mean incomplete.
    for(int i=0;i<64;i++)if(g_taskNotices[i].used&&g_taskNotices[i].self==self&&g_taskNotices[i].index==index)g_taskNotices[i]=TaskNoticeRow{};
    ReleaseSRWLockExclusive(&g_taskNoticeLock);
    if(g_taskNoticeOut)g_taskNoticeOut(self,index);
}
struct TaskNoticeSite{u64 site,target;u8 bytes[5];const void*tap;};
static const TaskNoticeSite kTaskNoticeSites[]={
{0x0603035CULL,0x02CCB950ULL,{0xE8,0xEF,0xB5,0xC9,0xFC},(const void*)&taskNoticeSetTap},
{0x06030654ULL,0x02CCB950ULL,{0xE8,0xF7,0xB2,0xC9,0xFC},(const void*)&taskNoticeSetTap},
{0x06030569ULL,0x02CCAD20ULL,{0xE8,0xB2,0xA7,0xC9,0xFC},(const void*)&taskNoticeInTap},
{0x06030C0FULL,0x02CCAD60ULL,{0xE8,0x4C,0xA1,0xC9,0xFC},(const void*)&taskNoticeOutTap},
};
static BOOL installTaskNotice(){
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<4;i++){const TaskNoticeSite&s=kTaskNoticeSites[i];if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target))return FALSE;}
    u8*relay=allocRelayPageNear(g_moduleBase+kTaskNoticeSites[0].site);if(!relay)return FALSE;
    for(int i=0;i<4;i++){emitAbsJump(relay+i*32,kTaskNoticeSites[i].tap);if(!rel32Fits(g_moduleBase+kTaskNoticeSites[i].site+5,relay+i*32)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}}
    DWORD old=0;if(!FlushInstructionCache(GetCurrentProcess(),relay,128)||!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    g_taskNoticeSet=(TaskNoticeSetFn)(g_moduleBase+0x02CCB950);
    g_taskNoticeIn=(TaskNoticeIndexFn)(g_moduleBase+0x02CCAD20);
    g_taskNoticeOut=(TaskNoticeIndexFn)(g_moduleBase+0x02CCAD60);
    for(int i=0;i<4;i++)if(!patchCall(g_moduleBase+kTaskNoticeSites[i].site,relay+i*32))return FALSE;
    append("Task completion notice v1.8.48-preview installed.\r\n");return TRUE;
}
