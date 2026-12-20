// Polaris Steam build 27234463: Ghost_RESULTmenu builds WBP_UI_Ghost_CPUlist children.
// The post-fight chooser uses these children for downloaded/player/CPU ghosts.
// Exact CPUlist bytecode, not the separate DLlist focus fingerprint.
struct NextOpponentProperties{const void*owner;const void*name;const void*fighter;};
static NextOpponentProperties g_nextOpponentProperties[8]={};
static ExtendedLock g_nextOpponentLock={0};
static void*g_nextOpponentPendingWidget=0,*g_nextOpponentLastWidget=0;
static WCHAR g_nextOpponentPending[896]={0},g_nextOpponentLast[896]={0};
static u64 g_nextOpponentDue=0;
static u32 g_nextOpponentLastGeneration=0;
static unsigned int g_nextOpponentEvents=0;

static BOOL nextOpponentDiscoverProperties(void*widget,const u8*node,const u8*script,const void*owner){
    const u8*nodeOwner=0;TArrayRaw current={};
    if(!node||!rd(node+0x20,&nodeOwner)||nodeOwner!=owner||!rd(node+0x60,&current)||
       current.data!=script||current.num!=0xEB8||current.max<current.num||current.max>0x10000)return FALSE;
    AcquireSRWLockExclusive(&g_nextOpponentLock);
    BOOL found=FALSE;for(int i=0;i<8;i++)if(g_nextOpponentProperties[i].owner==owner){found=TRUE;break;}
    ReleaseSRWLockExclusive(&g_nextOpponentLock);if(found)return TRUE;
    const u8*children[128]={};const u8*child=0;int count=0;BOOL containsNode=FALSE;
    if(!rd((const u8*)owner+0x48,&child))return FALSE;
    while(child&&count<128){
        for(int i=0;i<count;i++)if(children[i]==child)return FALSE;
        const u8*childOwner=0;if(!rd(child+0x20,&childOwner)||childOwner!=owner)return FALSE;
        children[count++]=child;if(child==node)containsNode=TRUE;
        if(!rd(child+0x28,&child))return FALSE;
    }
    if(child||!containsNode)return FALSE;
    for(int n=0;n<count;n++){
        TArrayRaw a={};if(!rd(children[n]+0x60,&a)||!a.data||a.num!=0xB0||a.max<a.num||a.max>0x10000)continue;
        const u8*s=(const u8*)a.data;const void*properties[5]={};BOOL exact=TRUE;
        static const unsigned int starts[]={0,0x1B,0x36,0x51,0x6C};
        static const u8 let[]={0x0F},instance[]={1},local[]={0},tail[]={4,0x0B,0x53};
        for(int i=0;i<5;i++){
            const unsigned int p=starts[i];const void*assigned=0;const void*readBack=0;const void*fieldOwner=0;
            const u8*input=0;const u8*inputOwner=0;i32 off=0,size=0,dim=0,inputSize=0;
            if(!ghostFocusBytes(s,p,let,1)||!ghostFocusBytes(s,p+9,instance,1)||!ghostFocusBytes(s,p+0x12,local,1)||
               !rd(s+p+1,&assigned)||!rd(s+p+0xA,&readBack)||assigned!=readBack||
               !ghostFocusProperty(widget,assigned,&off,&fieldOwner)||fieldOwner!=owner||
               !rd((const u8*)assigned+0x3C,&size)||size!=(i==2?16:4)||
               !rd(s+p+0x13,&input)||!input||!rd(input+0x10,&inputOwner)||inputOwner!=children[n]||
               !rd(input+0x38,&dim)||dim!=1||!rd(input+0x3C,&inputSize)||inputSize!=size){exact=FALSE;break;}
            properties[i]=assigned;
        }
        static const u8 boolLet[]={0x14,1},boolLocal[]={0};
        for(int i=0;i<2&&exact;i++){
            const unsigned int p=i?0x9A:0x87;const void*prop=0,*fieldOwner=0;const u8*input=0,*inputOwner=0;i32 off=0,size=0,dim=0;
            if(!ghostFocusBytes(s,p,boolLet,2)||!ghostFocusBytes(s,p+0xA,boolLocal,1)||!rd(s+p+2,&prop)||
               !ghostFocusProperty(widget,prop,&off,&fieldOwner)||fieldOwner!=owner||
               !rd((const u8*)prop+0x3C,&size)||size!=1||!rd(s+p+0xB,&input)||!input||
               !rd(input+0x10,&inputOwner)||inputOwner!=children[n]||!rd(input+0x38,&dim)||dim!=1||
               !rd(input+0x3C,&size)||size!=1)exact=FALSE;
        }
        if(!exact||!ghostFocusBytes(s,0xAD,tail,3))continue;
        AcquireSRWLockExclusive(&g_nextOpponentLock);
        int slot=-1;for(int i=0;i<8;i++)if(g_nextOpponentProperties[i].owner==owner){slot=i;break;}
        if(slot<0)for(int i=0;i<8;i++)if(!g_nextOpponentProperties[i].owner){slot=i;break;}
        if(slot>=0){g_nextOpponentProperties[slot].owner=owner;g_nextOpponentProperties[slot].name=properties[2];g_nextOpponentProperties[slot].fighter=properties[0];}
        ReleaseSRWLockExclusive(&g_nextOpponentLock);
        if(slot>=0)append("Next opponent CPUlist exact Name/Fighter properties resolved.\r\n");return slot>=0;
    }
    return FALSE;
}
static BOOL nextOpponentFocusedText(void*widget,WCHAR*out,int cap){
    if(!widget||!out||cap<2)return FALSE;out[0]=0;NextOpponentProperties properties[8];
    AcquireSRWLockExclusive(&g_nextOpponentLock);for(int i=0;i<8;i++)properties[i]=g_nextOpponentProperties[i];ReleaseSRWLockExclusive(&g_nextOpponentLock);
    for(int i=0;i<8;i++){
        const NextOpponentProperties&e=properties[i];i32 nameOff=0,fighterOff=0;const void*nameOwner=0,*fighterOwner=0;
        if(!e.owner||!ghostFocusProperty(widget,e.name,&nameOff,&nameOwner)||!ghostFocusProperty(widget,e.fighter,&fighterOff,&fighterOwner)||
           nameOwner!=e.owner||fighterOwner!=e.owner)continue;
        WCHAR name[512]={0},fighter[256]={0};i32 id=-1;
        if(!copyFStringAt((const u8*)widget,nameOff,name,512)||!name[0]||!rd((const u8*)widget+fighterOff,&id))return FALSE;
        copyW(out,cap,name);
        if(id>=0&&id<512&&characterNameFromPolaris(widget,id,fighter,256)&&fighter[0])extendedAppend(out,cap,fighter);
        return TRUE;
    }
    return FALSE;
}
static void nextOpponentFocusObserve(void*widget,const void*frame,void*animation){
    if(!widget||!frame||!animation)return;
    const u8*code=0,*node=0;if(!rd((const u8*)frame+0x20,&code)||!rd((const u8*)frame+0x10,&node)||!code||!node)return;
    static const u8 call[]={0x1C},instance[]={1},end[]={0x16},selectTail[]={0x14};
    static const u8 hoverArgs[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
    static const u8 normalArgs[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
    for(int kind=0;kind<2;kind++){
        const unsigned int pc=kind?0xE4E:0x99F;if((u64)code<pc)continue;const u8*s=code-pc;
        const unsigned int callAt=kind?0xE29:0x97A,animAt=kind?0xE33:0x984,argsAt=kind?0xE3B:0x98C;
        if(!ghostFocusBytes(s,callAt,call,1)||!ghostFocusBytes(s,animAt-1,instance,1)||
           !ghostFocusBytes(s,argsAt,kind?normalArgs:hoverArgs,sizeof(hoverArgs))||
           !ghostFocusBytes(s,0x97A,call,1)||!ghostFocusBytes(s,0x958,instance,1)||
           !ghostFocusBytes(s,0x961,end,1)||!ghostFocusBytes(s,0x99F,selectTail,1))continue;
        const void*prop=0,*owner=0;void*actual=0;i32 off=0,size=0;
        if(!rd(s+animAt,&prop)||!ghostFocusProperty(widget,prop,&off,&owner)||
           !rd((const u8*)prop+0x3C,&size)||size!=8||!rd((const u8*)widget+off,&actual)||actual!=animation)continue;
        const u8*nodeOwner=0;TArrayRaw current={};if(!rd(node+0x20,&nodeOwner)||nodeOwner!=owner||!rd(node+0x60,&current)||
           current.data!=s||current.num!=0xEB8||current.max<current.num||current.max>0x10000)continue;
        if(kind){AcquireSRWLockExclusive(&g_nextOpponentLock);if(g_nextOpponentPendingWidget==widget){g_nextOpponentPending[0]=0;g_nextOpponentDue=0;g_nextOpponentPendingWidget=0;}if(g_nextOpponentLastWidget==widget)g_nextOpponentLastWidget=0;ReleaseSRWLockExclusive(&g_nextOpponentLock);return;}
        if(!nextOpponentDiscoverProperties(widget,node,s,owner))return;
        WCHAR text[896]={0};BOOL valid=nextOpponentFocusedText(widget,text,896);
        AcquireSRWLockExclusive(&g_nextOpponentLock);
        if(valid&&(g_nextOpponentLastWidget!=widget||g_nextOpponentLastGeneration!=g_globalNativeStopGeneration||!extendedEqual(g_nextOpponentLast,text))){
            if(g_nextOpponentPendingWidget!=widget||!g_nextOpponentDue||!extendedEqual(g_nextOpponentPending,text)){
                copyW(g_nextOpponentPending,896,text);g_nextOpponentPendingWidget=widget;g_nextOpponentDue=GetTickCount64()+60ULL;
            }
        }else{g_nextOpponentPending[0]=0;g_nextOpponentPendingWidget=0;g_nextOpponentDue=0;}
        ReleaseSRWLockExclusive(&g_nextOpponentLock);
        if(g_nextOpponentEvents++<32)logN("Next opponent CPUlist actual selected row captured: ",valid?1:0);return;
    }
}
static void nextOpponentDrain(WCHAR*out,int cap){
    if(!out||cap<2||out[0])return;const u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return;
    AcquireSRWLockExclusive(&g_nextOpponentLock);
    if(g_nextOpponentDue&&now>=g_nextOpponentDue){
        if(g_nextOpponentPending[0]&&now-g_nextOpponentDue<1500ULL){copyW(out,cap,g_nextOpponentPending);copyW(g_nextOpponentLast,896,g_nextOpponentPending);g_nextOpponentLastWidget=g_nextOpponentPendingWidget;g_nextOpponentLastGeneration=g_globalNativeStopGeneration;}
        g_nextOpponentPending[0]=0;g_nextOpponentPendingWidget=0;g_nextOpponentDue=0;
    }
    ReleaseSRWLockExclusive(&g_nextOpponentLock);
}
