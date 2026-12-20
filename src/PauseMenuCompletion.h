#pragma once
// Exact common WBP_UI_Pause_MenuButton Blueprint routes, Polaris Steam build 27234463.
// SetTitle/SetSub: two regular TextBlock.SetTextID calls, PCs 0x29/0x52.
// Ubergraph Select: GetAnimHover -> PlayAnimation PC0x117, selected=true.
// Unselect: GetAnimNormal -> PlayAnimation PC0x19D, loop=1.
struct PauseMenuRow{void*widget;const void*owner;WCHAR title[512];WCHAR sub[512];};
static PauseMenuRow g_pauseMenuRows[128]={};
static ExtendedLock g_pauseMenuLock={0};
static u64 g_pauseMenuClassName=0,g_pauseMenuTitleName=0,g_pauseMenuSubName=0,g_pauseMenuUberName=0;
static void*g_pauseMenuFocused=0;static const void*g_pauseMenuOwner=0;
static WCHAR g_pauseMenuPending[1536]={0},g_pauseMenuLast[1536]={0};
static void*g_pauseMenuLastWidget=0;static u32 g_pauseMenuLastGeneration=0;static u64 g_pauseMenuDue=0;
static unsigned int g_pauseMenuTextEvents=0,g_pauseMenuFocusEvents=0;
static BOOL pauseMenuResolveNames();
static BOOL pauseMenuNamed(const void*object,u64 expected){u64 name=0;return object&&expected&&rd((const u8*)object+0x18,&name)&&name==expected;}
static BOOL pauseMenuFrame(const void*frame,void**widget,const void**node,const u8**code){
 return pauseMenuResolveNames()&&frame&&rd((const u8*)frame+0x18,widget)&&*widget&&rd((const u8*)frame+0x10,node)&&*node&&rd((const u8*)frame+0x20,code)&&*code;
}
static BOOL pauseMenuProperty(void*widget,const void*property,const void**owner,i32*offset,int size){
 i32 actualSize=0;if(!ghostFocusProperty(widget,property,offset,owner)||!pauseMenuNamed(*owner,g_pauseMenuClassName)||!rd((const u8*)property+0x3C,&actualSize)||actualSize!=size)return FALSE;return TRUE;
}
static void pauseMenuSchedule(){
 for(int i=0;i<128;i++)if(g_pauseMenuRows[i].widget==g_pauseMenuFocused&&g_pauseMenuRows[i].owner==g_pauseMenuOwner){
  PauseMenuRow&r=g_pauseMenuRows[i];WCHAR text[1536]={0};unsigned int p=0;
  if(r.title[0])p=appendW(text,1536,p,r.title);
  if(r.sub[0]&&!extendedEqual(r.title,r.sub)){if(p)p=appendW(text,1536,p,(const WCHAR*)L", ");p=appendW(text,1536,p,r.sub);}
  if(!text[0]){g_pauseMenuPending[0]=0;return;}
  if(g_pauseMenuLastWidget==g_pauseMenuFocused&&g_pauseMenuLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_pauseMenuLast))return;
  if(!extendedEqual(text,g_pauseMenuPending)){copyW(g_pauseMenuPending,1536,text);g_pauseMenuDue=GetTickCount64()+60;}
  return;
 }
}
static void pauseMenuTextObserve(void*textBlock,const void*frame,void*input){
 void*widget=0;const void*node=0;const u8*code=0;if(!input||!pauseMenuFrame(frame,&widget,&node,&code))return;
 BOOL title=pauseMenuNamed(node,g_pauseMenuTitleName);if(!title&&!pauseMenuNamed(node,g_pauseMenuSubName))return;
 const unsigned int ends[]={0x29,0x52},props[]={2,0x2B};const void*owner=0;BOOL matched=FALSE;
 for(int i=0;i<2;i++){
  if((u64)code<ends[i])continue;const u8*s=code-ends[i];const u8 ctx[]={0x19,1},local[]={0},call[]={0x1C},end[]={0x16},tail[]={4,0x0B,0x53};
  if(!ghostFocusBytes(s,0,ctx,2)||!ghostFocusBytes(s,0x29,ctx,2)||!ghostFocusBytes(s,0x16,call,1)||!ghostFocusBytes(s,0x3F,call,1)||!ghostFocusBytes(s,0x1F,local,1)||!ghostFocusBytes(s,0x48,local,1)||!ghostFocusBytes(s,0x28,end,1)||!ghostFocusBytes(s,0x51,end,1)||!ghostFocusBytes(s,0x52,tail,3))continue;
  const void*property=0;void*actual=0;i32 offset=0;const void*nodeOwner=0;
  if(!rd(s+props[i],&property)||!pauseMenuProperty(widget,property,&owner,&offset,8)||!rd((const u8*)widget+offset,&actual)||actual!=textBlock||!rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=owner)continue;
  matched=TRUE;break;
 }
 if(!matched)return;
 FStringRaw f={};if(!rd((const u8*)input,&f)||f.num<0||f.num>4096||f.max<f.num||(f.num&&!f.data))return;
 WCHAR raw[512]={0},text[512]={0};copyFStringAt((const u8*)input,0,raw,512);optionsResolve(raw,text,512);
 AcquireSRWLockExclusive(&g_pauseMenuLock);int slot=-1;
 for(int i=0;i<128;i++)if(g_pauseMenuRows[i].widget==widget&&g_pauseMenuRows[i].owner==owner){slot=i;break;}
 if(slot<0)for(int i=0;i<128;i++)if(!g_pauseMenuRows[i].widget){slot=i;break;}
 if(slot<0)slot=(int)(((u64)widget>>4)%128);
 PauseMenuRow&r=g_pauseMenuRows[slot];if(r.widget!=widget||r.owner!=owner){r.title[0]=0;r.sub[0]=0;}r.widget=widget;r.owner=owner;
 copyW(title?r.title:r.sub,512,text);
 if(g_pauseMenuFocused==widget&&g_pauseMenuOwner==owner)pauseMenuSchedule();
 ReleaseSRWLockExclusive(&g_pauseMenuLock);
 if(g_pauseMenuTextEvents++<24)append("Pause Menu actual displayed text captured.\r\n");
}
static void pauseMenuFocusObserve(void*widget,const void*frame,void*animation){
 void*instance=0;const void*node=0;const u8*code=0;
 if(!widget||!animation||!pauseMenuFrame(frame,&instance,&node,&code)||instance!=widget||!pauseMenuNamed(node,g_pauseMenuUberName))return;
 for(int selected=1;selected>=0;selected--){
  unsigned int end=selected?0x117:0x19D;if((u64)code<end)continue;const u8*s=code-end;
  const u8 start[]={0x4C},entry[]={0x14,1},call[]={0x1C},hoverArgs[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  const u8 unhoverArgs[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  if(!ghostFocusBytes(s,0,start,1)||!ghostFocusBytes(s,0xF,entry,2)||!ghostFocusBytes(s,0xF2,call,1)||!ghostFocusBytes(s,0x178,call,1)||!ghostFocusBytes(s,0x104,hoverArgs,19)||!ghostFocusBytes(s,0x18A,unhoverArgs,19)||!ghostFocusBytes(s,0x117,entry,2))continue;
  const void*prop=0,*owner=0,*nodeOwner=0;i32 offset=0;if(!rd(s+0x119,&prop)||!pauseMenuProperty(widget,prop,&owner,&offset,1)||!rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=owner)continue;
  AcquireSRWLockExclusive(&g_pauseMenuLock);
  if(selected){if(g_pauseMenuFocused!=widget||g_pauseMenuOwner!=owner){g_pauseMenuPending[0]=0;g_pauseMenuLastWidget=0;}g_pauseMenuFocused=widget;g_pauseMenuOwner=owner;pauseMenuSchedule();}
  else{if(g_pauseMenuFocused==widget&&g_pauseMenuOwner==owner){g_pauseMenuFocused=0;g_pauseMenuOwner=0;g_pauseMenuPending[0]=0;}if(g_pauseMenuLastWidget==widget)g_pauseMenuLastWidget=0;}
  ReleaseSRWLockExclusive(&g_pauseMenuLock);
  if(selected&&g_pauseMenuFocusEvents++<32)append("Pause Menu actual selected button observed.\r\n");return;
 }
}
static BOOL pauseMenuDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
 AcquireSRWLockExclusive(&g_pauseMenuLock);
 if(g_pauseMenuPending[0]&&now>=g_pauseMenuDue){if(g_pauseMenuFocused&&now-g_pauseMenuDue<1500){copyW(out,cap,g_pauseMenuPending);copyW(g_pauseMenuLast,1536,g_pauseMenuPending);g_pauseMenuLastWidget=g_pauseMenuFocused;g_pauseMenuLastGeneration=g_globalNativeStopGeneration;emitted=TRUE;}g_pauseMenuPending[0]=0;}
 ReleaseSRWLockExclusive(&g_pauseMenuLock);
 // Worker-only: a newly focused pause row may repeat the previous label.
 // Module focus dedup handles idle repeats; allow legitimate reentry.
 if(emitted)g_lastOutputHash=0;return emitted;
}
static BOOL pauseMenuResolveNames(){
 if(g_pauseMenuClassName&&g_pauseMenuTitleName&&g_pauseMenuSubName&&g_pauseMenuUberName)return TRUE;
 if(!g_storyFNameCtorOrig)return FALSE;
 __try{
 g_storyFNameCtorOrig(&g_pauseMenuClassName,(const WCHAR*)L"WBP_UI_Pause_MenuButton_C",0);
 g_storyFNameCtorOrig(&g_pauseMenuTitleName,(const WCHAR*)L"SetTitle",0);
 g_storyFNameCtorOrig(&g_pauseMenuSubName,(const WCHAR*)L"SetSub",0);
 g_storyFNameCtorOrig(&g_pauseMenuUberName,(const WCHAR*)L"ExecuteUbergraph_WBP_UI_Pause_MenuButton",0);
 }__except(1){return FALSE;}
 return g_pauseMenuClassName&&g_pauseMenuTitleName&&g_pauseMenuSubName&&g_pauseMenuUberName;
}

static BOOL installPauseMenuCompletion(){append("Pause Menu exact generic child text/focus channel ready.\r\n");return g_storyFNameCtorOrig!=0;}




