// Polaris Steam build 27234463. Capture resolved DLlist instance properties from the
// statically decoded SetName and SetFighterId Blueprint functions. On focus
// read THIS widget, never a global row-index cache from another player's list.
struct ProfileGhostProperties{const void*owner;const void*name;const void*fighter;};
static ProfileGhostProperties g_profileGhostProperties[8]={};
static ExtendedLock g_profileGhostPropertyLock={0};
static unsigned int g_profileGhostPropertyEvents=0,g_profileGhostFocusEvents=0;
// Local downloaded ghosts use SetDownloadGhostData, which assigns the two
// instance fields directly. It never executes the observed SetName/SetFighterId
// conversions. Resolve that exact function in this proved DLlist class only.
static BOOL profileGhostDiscoverFocusProperties(void*widget,const void*frame){
    const u8*code=0;const u8*node=0;const u8*script=0;const u8*nodeOwner=0;
    const void*indexProperty=0;const void*owner=0;i32 offset=0;
    if(!widget||!frame||!rd((const u8*)frame+0x20,&code)||(u64)code<0xA56ULL||
       !rd((const u8*)frame+0x10,&node)||!node)return FALSE;
    script=code-0xA56;
    if(!rd(script+0xD0,&indexProperty)||!ghostFocusProperty(widget,indexProperty,&offset,&owner)||
       !rd(node+0x20,&nodeOwner)||nodeOwner!=owner)return FALSE;
    TArrayRaw current={};
    // Validate the reflection layout against the CURRENT executing function.
    // The asset declares 0xEBD runtime bytes for this exact Ubergraph.
    if(!rd(node+0x60,&current)||current.data!=script||current.num!=0xEBD||current.max<current.num||current.max>0x10000)return FALSE;
    AcquireSRWLockExclusive(&g_profileGhostPropertyLock);
    BOOL registered=FALSE;
    for(int i=0;i<8;i++)if(g_profileGhostProperties[i].owner==owner&&g_profileGhostProperties[i].name&&g_profileGhostProperties[i].fighter){registered=TRUE;break;}
    ReleaseSRWLockExclusive(&g_profileGhostPropertyLock);
    if(registered)return TRUE;
    const u8*children[128]={};const u8*child=0;int count=0;BOOL containsNode=FALSE;
    if(!rd((const u8*)owner+0x48,&child))return FALSE;
    while(child&&count<128){
        for(int i=0;i<count;i++)if(children[i]==child)return FALSE;
        const u8*childOwner=0;
        if(!rd(child+0x20,&childOwner)||childOwner!=owner)return FALSE;
        children[count++]=child;if(child==node)containsNode=TRUE;
        if(!rd(child+0x28,&child))return FALSE;
    }
    if(child||!containsNode)return FALSE;
    for(int n=0;n<count;n++){
        TArrayRaw candidate={};
        if(!rd(children[n]+0x60,&candidate)||candidate.num!=0xB8||candidate.max<candidate.num||candidate.max>0x10000||!candidate.data)continue;
        const u8*s=(const u8*)candidate.data;const unsigned int starts[6]={0,0x1B,0x36,0x51,0x6C,0x9A};
        const void*properties[6]={};BOOL exact=TRUE;const u8 let[]={0x0F},instance[]={1},local[]={0},tail[]={4,0x0B,0x53};
        for(int i=0;i<6;i++){
            const unsigned int p=starts[i];const void*assigned=0;const void*readBack=0;const void*propertyOwner=0;const void*input=0;const void*inputOwner=0;i32 fieldOff=0,size=0,inputSize=0,inputDim=0;
            if(!ghostFocusBytes(s,p,let,1)||!ghostFocusBytes(s,p+9,instance,1)||!ghostFocusBytes(s,p+0x12,local,1)||
               !rd(s+p+1,&assigned)||!rd(s+p+0xA,&readBack)||assigned!=readBack||
               !ghostFocusProperty(widget,assigned,&fieldOff,&propertyOwner)||propertyOwner!=owner||
               !rd((const u8*)assigned+0x3C,&size)||size!=(i==0?16:(i==4?8:4))||
               !rd(s+p+0x13,&input)||!input||!rd((const u8*)input+0x10,&inputOwner)||inputOwner!=children[n]||
               !rd((const u8*)input+0x38,&inputDim)||inputDim!=1||!rd((const u8*)input+0x3C,&inputSize)||inputSize!=size){exact=FALSE;break;}
            properties[i]=assigned;
        }
        const u8 booleanLet[]={0x14,1};const void*booleanProperty=0;const void*booleanOwner=0;i32 booleanOffset=0,booleanSize=0;
        if(!exact||!ghostFocusBytes(s,0x87,booleanLet,2)||!ghostFocusBytes(s,0x91,local,1)||!ghostFocusBytes(s,0xB5,tail,3)||
           !rd(s+0x89,&booleanProperty)||!ghostFocusProperty(widget,booleanProperty,&booleanOffset,&booleanOwner)||booleanOwner!=owner||
           !rd((const u8*)booleanProperty+0x3C,&booleanSize)||booleanSize!=1)continue;
        AcquireSRWLockExclusive(&g_profileGhostPropertyLock);
        int slot=-1;
        for(int i=0;i<8;i++)if(g_profileGhostProperties[i].owner==owner){slot=i;break;}
        if(slot<0)for(int i=0;i<8;i++)if(!g_profileGhostProperties[i].owner||!g_profileGhostProperties[i].name||!g_profileGhostProperties[i].fighter){slot=i;break;}
        if(slot>=0){g_profileGhostProperties[slot].owner=owner;g_profileGhostProperties[slot].name=properties[0];g_profileGhostProperties[slot].fighter=properties[1];}
        ReleaseSRWLockExclusive(&g_profileGhostPropertyLock);
        if(slot>=0)append("Ghost Download local data properties resolved from exact class function.\r\n");
        return slot>=0;
    }
    return FALSE;
}
static BOOL profileGhostSetterProperty(const void*frame,BOOL fighter,void**widget,const void**property,const void**owner){
    const u8*code=0;void*instance=0;
    const unsigned int end=fighter?0x26:0x25;
    if(!frame||!rd((const u8*)frame+0x20,&code)||(u64)code<end||!rd((const u8*)frame+0x18,&instance)||!instance)return FALSE;
    const u8*script=code-end;
    const u8 let[]={0x0F},local[]={0},call[]={0x68},field[]={1},last[]={0x16},no[]={0x28};
    if(!ghostFocusBytes(script,0,let,1)||!ghostFocusBytes(script,9,local,1)||
       !ghostFocusBytes(script,0x12,call,1)||!ghostFocusBytes(script,0x1B,field,1)||
       !ghostFocusBytes(script,fighter?0x25:0x24,last,1)||
       (fighter&&!ghostFocusBytes(script,0x24,no,1)))return FALSE;
    // The following expression differs: FighterId continues with another
    // EX_Let, while SetName continues with the TB_name context setter.
    const u8 next[]={fighter?(u8)0x0F:(u8)0x19};
    if(!ghostFocusBytes(script,end,next,1))return FALSE;
    const void*prop=0;const void*type=0;i32 off=0,size=0;
    if(!rd(script+0x1C,&prop)||!ghostFocusProperty(instance,prop,&off,&type)||
       !rd((const u8*)prop+0x3C,&size)||size!=(fighter?4:16))return FALSE;
    if(!fighter){
        // SetName next calls TB_name.SetText. Validate that exact context,
        // its object-property ownership, and the virtual setter opcode.
        const u8 contextArg[]={1},skip[]={0x17,0,0,0},virtualCall[]={0x1B};
        const void*textBlockProperty=0;const void*textOwner=0;i32 textOffset=0,textSize=0;
        if(!ghostFocusBytes(script,0x26,contextArg,1)||!ghostFocusBytes(script,0x2F,skip,4)||
           !ghostFocusBytes(script,0x3B,virtualCall,1)||!rd(script+0x27,&textBlockProperty)||
           !ghostFocusProperty(instance,textBlockProperty,&textOffset,&textOwner)||textOwner!=type||
           !rd((const u8*)textBlockProperty+0x3C,&textSize)||textSize!=8)return FALSE;
    }
    *widget=instance;*property=prop;*owner=type;return TRUE;
}
static void profileGhostRegisterProperty(const void*frame,BOOL fighter){
    void*widget=0;const void*property=0;const void*owner=0;
    if(!profileGhostSetterProperty(frame,fighter,&widget,&property,&owner))return;
    AcquireSRWLockExclusive(&g_profileGhostPropertyLock);
    int slot=-1;
    for(int i=0;i<8;i++)if(g_profileGhostProperties[i].owner==owner){slot=i;break;}
    if(slot<0)for(int i=0;i<8;i++)if(!g_profileGhostProperties[i].owner){slot=i;break;}
    // Other widgets may have a superficially similar string setter. Such
    // incomplete candidates must not exhaust the cache before DLlist opens.
    if(slot<0)for(int i=0;i<8;i++)if(!g_profileGhostProperties[i].name||!g_profileGhostProperties[i].fighter){slot=i;break;}
    if(slot>=0){
        ProfileGhostProperties&e=g_profileGhostProperties[slot];
        if(e.owner!=owner){e.name=0;e.fighter=0;}e.owner=owner;
        if(fighter)e.fighter=property;else e.name=property;
    }
    ReleaseSRWLockExclusive(&g_profileGhostPropertyLock);
    if(g_profileGhostPropertyEvents++<16)logN("Profile Ghost resolved property registered (name=0 fighter=1): ",fighter?1:0);
}
static void roomChatNameObserve(void*,const void*,void*);
static void communitySearchNameObserve(void*out,const void*frame,void*text);
static void profileGhostNameObserve(void*out,const void*frame,void*text){roomChatNameObserve(out,frame,text);communitySearchNameObserve(out,frame,text);loungeJoinTextObserve(out,frame,text);lobbySalonNameObserve(out,frame,text);profileGhostRegisterProperty(frame,FALSE);}
static void profileGhostFighterObserve(void*,const void*frame,void*){profileGhostRegisterProperty(frame,TRUE);}
static BOOL profileGhostFocusedText(void*widget,i32 index,WCHAR*out,int cap){
    if(!widget||index<0||index>=128||!out||cap<2)return FALSE;
    ProfileGhostProperties candidates[8];
    AcquireSRWLockExclusive(&g_profileGhostPropertyLock);
    for(int i=0;i<8;i++)candidates[i]=g_profileGhostProperties[i];
    ReleaseSRWLockExclusive(&g_profileGhostPropertyLock);
    for(int i=0;i<8;i++){
        const ProfileGhostProperties&e=candidates[i];i32 nameOff=0,fighterOff=0;const void*nameOwner=0;const void*fighterOwner=0;
        if(!e.name||!e.fighter||!ghostFocusProperty(widget,e.name,&nameOff,&nameOwner)||
           !ghostFocusProperty(widget,e.fighter,&fighterOff,&fighterOwner)||nameOwner!=e.owner||fighterOwner!=e.owner)continue;
        WCHAR name[512]={0},fighter[256]={0};i32 id=-1;
        if(!copyFStringAt((const u8*)widget,nameOff,name,512)||!name[0]||!rd((const u8*)widget+fighterOff,&id))return FALSE;
        out[0]=0;unsigned int p=0;static const WCHAR prefix[]={'D','u','c','h',':',' ',0};static const WCHAR sep[]={'.',' ',0};
        p=optionsAppendW(out,cap,p,prefix);p=optionsAppendUInt(out,cap,p,(unsigned int)(index+1));
        p=optionsAppendW(out,cap,p,sep);p=optionsAppendW(out,cap,p,name);
        if(id>=0&&id<512&&characterNameFromPolaris(widget,id,fighter,256)&&fighter[0]){
            p=optionsAppendW(out,cap,p,sep);optionsAppendW(out,cap,p,fighter);
        }
        if(g_profileGhostFocusEvents++<32)logN("Profile Ghost actual widget row spoken index: ",(DWORD)index);
        return TRUE;
    }
    return FALSE;
}
static BOOL installProfileGhostListCompletion(){
    const u64 sites[2]={0x04AD0D57ULL,0x02CD51B8ULL},targets[2]={0x05027450ULL,0x02E40A40ULL};
    const u8 bytes[2][5]={{0xE8,0xF4,0x66,0x55,0x00},{0xE8,0x83,0xB8,0x16,0x00}};
    const void*observers[2]={(const void*)&profileGhostNameObserve,(const void*)&profileGhostFighterObserve};
    if(!g_moduleBase)return FALSE;
    for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i]))return FALSE;
    u8*relay=allocRelayPageNear(g_moduleBase+sites[0]);if(!relay)return FALSE;DWORD old=0;
    for(int i=0;i<2;i++){
        unsigned int size=ghostFocusEmitRelay(relay+i*0x200,observers[i],g_moduleBase+targets[i]);
        if(size>0x200||!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x200)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,0x400)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    if(!patchCall(g_moduleBase+sites[0],relay)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
    if(!patchCall(g_moduleBase+sites[1],relay+0x200)){patchCall(g_moduleBase+sites[0],g_moduleBase+targets[0]);return FALSE;}
    append("Profile Ghost list: exact SetName/SetFighterId properties; actual focused widget name and character enabled.\r\n");return TRUE;
}
