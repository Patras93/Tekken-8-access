// SelectValueDialog, verified against Polaris Steam build 27234463.
// Descriptor: id +0, label FString +8, values TArray<FString> +0x20,
// current value +0x30. UpdateButton consumes its descriptor: copy first.
// Character choices may exceed the original 32 entries. Keep a bounded,
// complete cache rather than rejecting an otherwise valid descriptor.
static const i32 VALUE_DIALOG_MAX_VALUES=128;
struct ValueRow {BOOL valid;i32 id,index,count;WCHAR label[256],values[VALUE_DIALOG_MAX_VALUES][256];};
struct ValueContext {void*self;u32 stamp;i32 selected;ValueRow rows[16];};
static ValueContext g_values[4];
static u32 g_valueStamp=0;
static ValueContext* valueContext(void*self){
    if(!self)return 0;int pick=0;
    for(int i=0;i<4;i++){
        if(g_values[i].self==self){g_values[i].stamp=++g_valueStamp;return &g_values[i];}
        if(g_values[i].stamp<g_values[pick].stamp)pick=i;
    }
    ValueContext*c=&g_values[pick];c->self=self;c->stamp=++g_valueStamp;c->selected=-1;
    for(int i=0;i<16;i++)c->rows[i].valid=FALSE;
    return c;
}
static ValueRow* valueRow(ValueContext*c,i32 id,BOOL create){
    if(!c)return 0;
    for(int i=0;i<16;i++)if(c->rows[i].valid&&c->rows[i].id==id)return &c->rows[i];
    if(create)for(int i=0;i<16;i++)if(!c->rows[i].valid){
        ValueRow*r=&c->rows[i];r->valid=TRUE;r->id=id;r->index=-1;r->count=0;r->label[0]=0;return r;
    }
    return 0;
}
static void valueSpeak(ValueRow*r){
    if(!r)return;WCHAR out[1024],part[512];out[0]=part[0]=0;
    optionsResolve(r->label,out,1024);
    if(r->index>=0&&r->index<r->count&&optionsResolve(r->values[r->index],part,512))
        extendedAppend(out,1024,part);
    if(out[0])queueSpeech(out);
}
static void valueCapture(void*self,const u8*desc){
    i32 id=0,index=0;TArrayRaw a;
    if(!desc||!rd(desc,&id)||!rd(desc+0x30,&index)||!rd(desc+0x20,&a))return;
    if(a.num<0||a.num>VALUE_DIALOG_MAX_VALUES||a.max<a.num||(a.num&&!a.data))return;
    ValueContext*c=valueContext(self);ValueRow*r=valueRow(c,id,TRUE);if(!r)return;
    r->label[0]=0;copyFStringAt(desc,8,r->label,256);r->index=index;r->count=a.num;
    for(int i=0;i<a.num;i++){
        r->values[i][0]=0;copyFStringAt((const u8*)a.data,(u64)i*16,r->values[i],256);
    }
}
// Exact keyed lookup in the native owner's integer map; no enumeration or
// UObject discovery. Input handler updates this map before SelectValue.
static BOOL valueNativeIndex(const u8*owner,int mapOffset,i32 id,i32*out){
    if(!owner||id<0)return FALSE;
    const u8*map=owner+mapOffset;const u8*entries=0;const u8*buckets=0;i32 size=0,count=0;
    if(!rd(map,&entries)||!rd(map+8,&count)||!rd(map+0x40,&buckets)||!rd(map+0x48,&size))return FALSE;
    if(!entries||count<=0||count>4096||size<=0||size>4096||(size&(size-1)))return FALSE;
    if(!buckets)buckets=map+0x38;
    i32 slot=-1;if(!rd(buckets+((u32)id&(size-1))*4,&slot))return FALSE;
    for(int n=0;n<count&&slot>=0&&slot<count;n++){
        const u8*entry=entries+(u64)slot*16;i32 key=0;
        if(!rd(entry,&key))return FALSE;
        if(key==id)return rd(entry+4,out);
        if(!rd(entry+8,&slot))return FALSE;
    }
    return FALSE;
}
typedef void(*ValueUpdateFn)(void*,const u8*,u8,u8);
typedef void(*ValueSelectFn)(void*,i32);
typedef void(*ValueChangeFn)(void*,i32,u8);
typedef void(*ValueCloseFn)(void*);
static ValueUpdateFn g_valueUpdate=0;static ValueSelectFn g_valueSelect=0;
static ValueChangeFn g_valueChange=0;static ValueCloseFn g_valueClose=0;
static void valueUpdateTap(void*self,const u8*desc,u8 a,u8 b){
    // UpdateButton consumes the descriptor. Cache it before dispatch, but
    // speak after native handlers have finished cancelling prior speech.
    i32 id=-1;BOOL hasId=desc&&rd(desc,&id);
    valueCapture(self,desc);g_valueUpdate(self,desc,a,b);
    ValueContext*c=valueContext(self);if(c&&hasId&&c->selected==id)valueSpeak(valueRow(c,id,FALSE));
}
static void valueSelectTap(void*self,i32 id){
    ValueContext*c=valueContext(self);if(c)c->selected=id;
    g_valueSelect(self,id);
    c=valueContext(self);if(c)valueSpeak(valueRow(c,id,FALSE));
}
static ValueRow* valueChanged(void*self,i32 id,const u8*owner,int mapOffset){
    i32 index=-1;ValueContext*c=valueContext(self);ValueRow*r=valueRow(c,id,FALSE);
    if(r&&valueNativeIndex(owner,mapOffset,id,&index)){
        r->index=index;c->selected=id;
        logSigned("Value dialog selected row=",id);logSigned("Value dialog actual value=",index);
        return r;
    }else append("Value dialog: missing cached row or native value.\r\n");
    return 0;
}
static void valueChangeATap(void*self,i32 id,u8 dir,const u8*owner){
    ValueRow*r=valueChanged(self,id,owner,0xA8);g_valueChange(self,id,dir);valueSpeak(r);
}
static void valueChangeBTap(void*self,i32 id,u8 dir,const u8*owner){
    ValueRow*r=valueChanged(self,id,owner,0x58);g_valueChange(self,id,dir);valueSpeak(r);
}
static void valueCloseTap(void*self){
    for(int i=0;i<4;i++)if(g_values[i].self==self){g_values[i].self=0;g_values[i].stamp=0;}
    g_valueClose(self);
}
#include "ValueDialogSites.h"
static BOOL installValueDialog(){
    const int count=sizeof(kValueSites)/sizeof(kValueSites[0]);
    for(int i=0;i<count;i++)if(!verifyCall(g_moduleBase+kValueSites[i].site,kValueSites[i].bytes,g_moduleBase+kValueSites[i].target))return FALSE;
    u8*relay=allocRelayPageNear(g_moduleBase+kValueSites[0].site);if(!relay)return FALSE;
    const void*taps[5]={(const void*)&valueUpdateTap,(const void*)&valueSelectTap,(const void*)&valueChangeATap,(const void*)&valueChangeBTap,(const void*)&valueCloseTap};
    for(int i=0;i<5;i++){
        u8*p=relay+i*32;
        // RDI is the native dialog owner at both audited input CALL sites.
        // Pass it as the extra volatile R9 argument; original ABI is unchanged.
        if(i==2||i==3){p[0]=0x4C;p[1]=0x8B;p[2]=0xCF;p+=3;}
        emitAbsJump(p,taps[i]);
    }
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kValueSites[i].site+5,relay+kValueSites[i].hook*32))return FALSE;
    DWORD old=0;if(!FlushInstructionCache(GetCurrentProcess(),relay,160)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old))return FALSE;
    g_valueUpdate=(ValueUpdateFn)(g_moduleBase+0x02CBAD70);g_valueSelect=(ValueSelectFn)(g_moduleBase+0x02CBA1F0);
    g_valueChange=(ValueChangeFn)(g_moduleBase+0x02CBA2D0);g_valueClose=(ValueCloseFn)(g_moduleBase+0x02CB9E00);
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kValueSites[i].site,relay+kValueSites[i].hook*32)){
        for(int j=0;j<i;j++)patchCall(g_moduleBase+kValueSites[j].site,g_moduleBase+kValueSites[j].target);
        append("ERROR: value dialog install failed; rollback attempted.\r\n");return FALSE;
    }
    logN("SelectValueDialog exact CALL sites installed: ",count);return TRUE;
}
