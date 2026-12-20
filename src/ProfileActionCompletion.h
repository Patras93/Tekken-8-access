#pragma once
// UPolarisUMGDialog, Polaris Steam build 27234463. Exact direct calls; no guessed labels.
// UpdateButton: self, row ordinal, exact localized FString, six byte flags.
// InvokeSelectCallback: self, same row ordinal. Native exec registration proof
// work/profile_dialog_registration_audit.py; source BP_Profile_Menu OpenDialog.
struct ProfileActionContext{void*owner;u32 stamp,generation;i32 selected,last;BOOL known,valid[128];WCHAR labels[128][1536];};
static ProfileActionContext g_profileActions[4];static u32 g_profileActionStamp=0;static BOOL g_profileActionOpenPending=FALSE;
static void profileActionResetContext(ProfileActionContext*c){
 if(!c)return;sessionMenuFocusClear(c->owner);c->selected=c->last=-1;c->generation=0;c->known=FALSE;for(int i=0;i<128;i++){c->valid[i]=FALSE;c->labels[i][0]=0;}
}
static ProfileActionContext* profileActionOpenedContext(ProfileActionContext*c){
 if(g_profileActionOpenPending){g_profileActionOpenPending=FALSE;profileActionResetContext(c);}
 return c;
}
typedef void(*ProfileActionAddFn)(void*,i32,const FStringRaw*,u8,u8,u8,u8,u8,u8);
static ProfileActionAddFn g_profileActionAdd=0;
static ProfileActionContext* profileActionContext(void*self){
 if(!self)return 0;int pick=0;
 for(int i=0;i<4;i++){if(g_profileActions[i].owner==self){g_profileActions[i].stamp=++g_profileActionStamp;return profileActionOpenedContext(&g_profileActions[i]);}if(g_profileActions[i].stamp<g_profileActions[pick].stamp)pick=i;}
 ProfileActionContext*c=&g_profileActions[pick];c->owner=self;c->stamp=++g_profileActionStamp;profileActionResetContext(c);return profileActionOpenedContext(c);
}
static void profileActionSpeak(ProfileActionContext*c){
 if(!c||c->selected<0||c->selected>=128||!c->valid[c->selected]||!c->labels[c->selected][0]){sessionMenuFocusClear(0);return;}
 if(c->last==c->selected&&c->generation==g_globalNativeStopGeneration)return;
 c->last=c->selected;c->generation=g_globalNativeStopGeneration;
 if(!sessionMenuFocusObserve(c->owner,0,c->labels[c->selected]))queueSpeech(c->labels[c->selected]);
 logSigned("Profile Dialog action selected: ",c->selected);
}
static void profileActionAddTap(void*self,i32 id,const FStringRaw*text,u8 a,u8 b,u8 c,u8 d,u8 e,u8 f){
 WCHAR raw[512]={0},out[1536]={0};if(text&&copyFStringAt((const u8*)text,0,raw,512))optionsResolve(raw,out,1536);
 ProfileActionContext*ctx=profileActionContext(self);if(ctx&&id>=0&&id<128){BOOL changed=!ctx->valid[id]||!extendedEqual(ctx->labels[id],out);ctx->known=TRUE;ctx->valid[id]=TRUE;copyW(ctx->labels[id],1536,out);if(ctx->selected==id&&changed)ctx->last=-1;}
 if(g_profileActionAdd)g_profileActionAdd(self,id,text,a,b,c,d,e,f);
 profileActionSpeak(ctx);
}
static BOOL profileActionSelectObserve(void*self,i32 id){
 ProfileActionContext*c=profileActionContext(self);if(c)c->selected=(id>=0&&id<128)?id:-1;
 profileActionSpeak(c);return c!=0;
}
static void profileActionClearTap(void*self){
 sessionMenuFocusClear(self);
 ProfileActionContext*c=profileActionContext(self);if(c){c->selected=c->last=-1;c->generation=0;c->known=FALSE;for(int i=0;i<128;i++){c->valid[i]=FALSE;c->labels[i][0]=0;}}
}
static void profileActionResetAll(){
 sessionMenuFocusClear(0);
 g_profileActionOpenPending=FALSE;
 for(int j=0;j<4;j++){ProfileActionContext*c=&g_profileActions[j];c->owner=0;c->stamp=0;c->known=FALSE;c->selected=c->last=-1;c->generation=0;for(int i=0;i<128;i++){c->valid[i]=FALSE;c->labels[i][0]=0;}}
}
static void profileActionOpenObserve(void*,const void*,void*){sessionMenuFocusClear(0);g_profileActionOpenPending=TRUE;}
static BOOL installProfileActionCompletion(){
 struct Site{u64 call,target;u8 bytes[5];u32 relayOffset;};
 const Site sites[]={
 {0x05E93CE9ULL,0x02C6E620ULL,{0xE8,0x32,0xA9,0xDD,0xFC},0},
 {0x02C0E835ULL,0x02E9C5C0ULL,{0xE8,0x86,0xDD,0x28,0x00},0x40},
 {0x02C0E407ULL,0x02E9C290ULL,{0xE8,0x84,0xDE,0x28,0x00},0x200}};
 for(int i=0;i<3;i++)if(!verifyCall(g_moduleBase+sites[i].call,sites[i].bytes,g_moduleBase+sites[i].target))return FALSE;
 u8*relay=allocRelayPageNear(g_moduleBase+sites[0].call);if(!relay)return FALSE;
 emitAbsJump(relay,(const void*)&profileActionAddTap);
 unsigned int sizeA=ghostFocusEmitRelay(relay+0x40,(const void*)&profileActionOpenObserve,g_moduleBase+sites[1].target);
 unsigned int sizeB=ghostFocusEmitRelay(relay+0x200,(const void*)&profileActionOpenObserve,g_moduleBase+sites[2].target);
 if(sizeA>0x1C0||sizeB+0x200>0x1000){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 for(int i=0;i<3;i++)if(!rel32Fits(g_moduleBase+sites[i].call+5,relay+sites[i].relayOffset)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 DWORD old=0;if(!FlushInstructionCache(GetCurrentProcess(),relay,sizeB+0x200)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 g_profileActionAdd=(ProfileActionAddFn)(g_moduleBase+sites[0].target);
 for(int i=0;i<3;i++)if(!patchCall(g_moduleBase+sites[i].call,relay+sites[i].relayOffset)){
  BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j].call,g_moduleBase+sites[j].target))restored=FALSE;
  append(restored?"ERROR: Profile dialog actions rolled back.\r\n":"ERROR: Profile dialog actions rollback incomplete; restart game.\r\n");return FALSE;
 }
 append("Profile Dialog actions installed: exact labels, OpenDialog/OpenDialogEx2 owner reset, shared selected cursor.\r\n");return TRUE;
}
