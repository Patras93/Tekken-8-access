#pragma once
// Exact WBP_UI_Lobby_Friend_List SetTabButtons / SetListNonText and
// WBP_UI_Lobby_FL_Tab_Button OnHovered / OnClicked animation script paths.
// Capture actual localized SetTextID FString; no enum-to-label guesses.
struct LoungeJoinTabLabel{void*widget;const void*owner;WCHAR text[512];};
static LoungeJoinTabLabel g_loungeJoinTabs[32]={};
static ExtendedLock g_loungeJoinTabsLock={0};
static void*g_loungeJoinTabFocused=0;static const void*g_loungeJoinTabOwner=0;
static WCHAR g_loungeJoinTabPending[512]={0},g_loungeJoinEmptyPending[512]={0};
static u64 g_loungeJoinTabDue=0,g_loungeJoinEmptyDue=0;
static void*g_loungeJoinEmptyOwner=0,*g_loungeJoinEmptyLastOwner=0,*g_loungeJoinTabLastWidget=0;
static const void*g_loungeJoinTabLastOwner=0;
static WCHAR g_loungeJoinEmptyLast[512]={0},g_loungeJoinTabLast[512]={0};
static u32 g_loungeJoinEmptyLastGeneration=0,g_loungeJoinTabLastGeneration=0;
static void loungeJoinTabPendingSet(const WCHAR*text){
 if(!text||!text[0])return;
 if(g_loungeJoinTabLastWidget==g_loungeJoinTabFocused&&g_loungeJoinTabLastOwner==g_loungeJoinTabOwner&&g_loungeJoinTabLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_loungeJoinTabLast))return;
 if(!extendedEqual(text,g_loungeJoinTabPending)){copyW(g_loungeJoinTabPending,512,text);g_loungeJoinTabDue=GetTickCount64()+60;}
}
static unsigned int g_loungeJoinTabEvents=0,g_loungeJoinEmptyEvents=0,g_loungeJoinTabTextEvents=0;
static BOOL loungeJoinPointerField(void*widget,const void*property,void**value,const void**owner){
 i32 offset=0,size=0;if(!ghostFocusProperty(widget,property,&offset,owner)||!rd((const u8*)property+0x3C,&size)||size!=8)return FALSE;
 return rd((const u8*)widget+offset,value)&&*value;
}
static BOOL loungeJoinTabTextSite(void*textBlock,const void*frame,void**tab,const void**owner,BOOL*empty){
 const u8*code=0;void*parent=0;if(!frame||!rd((const u8*)frame+0x20,&code)||!rd((const u8*)frame+0x18,&parent)||!parent)return FALSE;
 const unsigned int ends[]={0x462,0x7B2,0x852,0x8F2,0x992,0xA31,0xB44,0xBA8,0xC0C};
 const unsigned int tabs[]={0x406,0x756,0x7F6,0x896,0x936,0x9D6,0xAE8,0xB4C,0xBB0};
 const unsigned int titles[]={0x41B,0x76B,0x80B,0x8AB,0x94B,0x9EB,0xAFD,0xB61,0xBC5};
 for(int i=0;i<9;i++){
  if((u64)code<ends[i])continue;const u8*s=code-ends[i];const u8 start[]={0x4C,0x11,0x0C,0,0,0x0F};const u8 inst[]={0x01},end[]={0x16};
  if(!ghostFocusBytes(s,0,start,6)||!ghostFocusBytes(s,tabs[i]-1,inst,1)||!ghostFocusBytes(s,titles[i]-1,inst,1)||!ghostFocusBytes(s,ends[i]-1,end,1))continue;
  const void*tabProp=0,*titleProp=0;void*child=0,*actualText=0;const void*parentOwner=0,*childOwner=0;
  if(!rd(s+tabs[i],&tabProp)||!rd(s+titles[i],&titleProp)||!loungeJoinPointerField(parent,tabProp,&child,&parentOwner)||!loungeJoinPointerField(child,titleProp,&actualText,&childOwner)||actualText!=textBlock)continue;
  *tab=child;*owner=childOwner;*empty=FALSE;return TRUE;
 }
 // SetListNonText: the game selects a real loading/empty/restriction key in
 // its local FString, then sends it to this exact TB_NonText pointer.
 if((u64)code>=0x89){const u8*s=code-0x89;const u8 begin[]={0x45},branch[]={0x07,0x8E,0,0,0},ctx[]={0x19,0x01},last[]={0x16};
  if(ghostFocusBytes(s,0,begin,1)&&ghostFocusBytes(s,0x17,branch,5)&&ghostFocusBytes(s,0x60,ctx,2)&&ghostFocusBytes(s,0x88,last,1)){
   const void*property=0;void*actual=0;const void*actualOwner=0;
   if(rd(s+0x62,&property)&&loungeJoinPointerField(parent,property,&actual,&actualOwner)&&actual==textBlock){*tab=parent;*owner=actualOwner;*empty=TRUE;return TRUE;}
  }
 }
 return FALSE;
}
static void communitySearchTextObserve(void*textBlock,const void*frame,void*input);
static void lobbyPauseTabsTextObserve(void*textBlock,const void*frame,void*input);
static void lobbyPauseRowsTextObserve(void*textBlock,const void*frame,void*input);
static void pauseMenuTextObserve(void*textBlock,const void*frame,void*input);
static void loungeJoinTabTextObserve(void*textBlock,const void*frame,void*input){
 communitySearchTextObserve(textBlock,frame,input);
 lobbyPauseTabsTextObserve(textBlock,frame,input);
 lobbyPauseRowsTextObserve(textBlock,frame,input);
 pauseMenuTextObserve(textBlock,frame,input);
 lobbyRegionTextObserve(textBlock,frame,input);
 lobbySalonConditionObserve(textBlock,frame,input);
 sessionSearchKeyTextObserve(textBlock,frame,input);
 void*widget=0;const void*owner=0;BOOL empty=FALSE;WCHAR raw[512]={0},text[512]={0};
 if(!loungeJoinTabTextSite(textBlock,frame,&widget,&owner,&empty)||!input||!copyFStringAt((const u8*)input,0,raw,512)||!optionsResolve(raw,text,512))return;
 AcquireSRWLockExclusive(&g_loungeJoinTabsLock);
 if(empty){
  BOOL spoken=g_loungeJoinEmptyLastOwner==widget&&g_loungeJoinEmptyLastGeneration==g_globalNativeStopGeneration&&extendedEqual(g_loungeJoinEmptyLast,text);
  if(!spoken&&(g_loungeJoinEmptyOwner!=widget||!extendedEqual(g_loungeJoinEmptyPending,text))){g_loungeJoinEmptyOwner=widget;copyW(g_loungeJoinEmptyPending,512,text);g_loungeJoinEmptyDue=GetTickCount64()+60;if(g_loungeJoinEmptyEvents++<24)append("Lounge Join actual empty/loading text captured.\r\n");}
 }
 else{int slot=-1;for(int i=0;i<32;i++)if(g_loungeJoinTabs[i].widget==widget){slot=i;break;}if(slot<0)for(int i=0;i<32;i++)if(!g_loungeJoinTabs[i].widget){slot=i;break;}if(slot<0)slot=(int)(((u64)widget>>4)%32);
  if(g_loungeJoinTabTextEvents++<24)append("Lounge Join actual tab label captured.\r\n");
  LoungeJoinTabLabel&e=g_loungeJoinTabs[slot];e.widget=widget;e.owner=owner;copyW(e.text,512,text);
  if(widget==g_loungeJoinTabFocused&&owner==g_loungeJoinTabOwner)loungeJoinTabPendingSet(text);
 }
 ReleaseSRWLockExclusive(&g_loungeJoinTabsLock);
}
static BOOL loungeJoinTabFocusSite(void*widget,const void*frame,void*animation,const void**owner){
 const u8*code=0;if(!widget||!frame||!animation||!rd((const u8*)frame+0x20,&code))return FALSE;
 const unsigned int ends[]={0x117,0x39};
 for(int i=0;i<2;i++){
  if((u64)code<ends[i])continue;const u8*s=code-ends[i];
  const u8 begin[]={0x4E,0x00},call[]={0x1C},instance[]={0x01},args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0xF2,call,1)||!ghostFocusBytes(s,0xFB,instance,1)||!ghostFocusBytes(s,0x104,args,19)||!ghostFocusBytes(s,0x42,instance,1)||!ghostFocusBytes(s,0x4B,instance,1))continue;
  if(i==1){
   const void*clickedAnim=0,*hoverAnim=0;
   if(!ghostFocusBytes(s,0x14,call,1)||!ghostFocusBytes(s,0x1D,instance,1)||!ghostFocusBytes(s,0x26,args,19)||!rd(s+0x1E,&clickedAnim)||!rd(s+0xFC,&hoverAnim)||clickedAnim!=hoverAnim)continue;
  }
  const void*animProp=0,*typeProp=0;const void*animOwner=0,*typeOwner=0;void*actual=0;i32 typeOff=0,size=0;
  if(!rd(s+0xFC,&animProp)||!rd(s+0x4C,&typeProp)||!loungeJoinPointerField(widget,animProp,&actual,&animOwner)||actual!=animation||!ghostFocusProperty(widget,typeProp,&typeOff,&typeOwner)||typeOwner!=animOwner||!rd((const u8*)typeProp+0x3C,&size)||size!=1)continue;
  // The actual captured text identifies the tab; no enum value guess.
  *owner=animOwner;return TRUE;
 }
 return FALSE;
}
static void loungeJoinTabFocusObserve(void*widget,const void*frame,void*animation){
 const void*owner=0;if(!loungeJoinTabFocusSite(widget,frame,animation,&owner))return;
 AcquireSRWLockExclusive(&g_loungeJoinTabsLock);
 BOOL changed=g_loungeJoinTabFocused!=widget||g_loungeJoinTabOwner!=owner;
 if(changed){g_loungeJoinTabPending[0]=0;g_loungeJoinEmptyPending[0]=0;}
 g_loungeJoinTabFocused=widget;g_loungeJoinTabOwner=owner;
 for(int i=0;i<32;i++)if(g_loungeJoinTabs[i].widget==widget&&g_loungeJoinTabs[i].owner==owner&&g_loungeJoinTabs[i].text[0]){loungeJoinTabPendingSet(g_loungeJoinTabs[i].text);break;}
 if(g_loungeJoinTabEvents++<24)append("Lounge Join actual tab selected.\r\n");ReleaseSRWLockExclusive(&g_loungeJoinTabsLock);
}
static void loungeJoinTabsDrain(WCHAR*out,int cap){
 if(!out||cap<2)return;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return;
 AcquireSRWLockExclusive(&g_loungeJoinTabsLock);
 if(g_loungeJoinTabPending[0]&&now>=g_loungeJoinTabDue){
  if(now-g_loungeJoinTabDue<1500){extendedAppend(out,cap,g_loungeJoinTabPending);copyW(g_loungeJoinTabLast,512,g_loungeJoinTabPending);g_loungeJoinTabLastWidget=g_loungeJoinTabFocused;g_loungeJoinTabLastOwner=g_loungeJoinTabOwner;g_loungeJoinTabLastGeneration=g_globalNativeStopGeneration;}
  g_loungeJoinTabPending[0]=0;
 }
 if(g_loungeJoinEmptyPending[0]&&now>=g_loungeJoinEmptyDue){
  if(now-g_loungeJoinEmptyDue<1500){extendedAppend(out,cap,g_loungeJoinEmptyPending);copyW(g_loungeJoinEmptyLast,512,g_loungeJoinEmptyPending);g_loungeJoinEmptyLastOwner=g_loungeJoinEmptyOwner;g_loungeJoinEmptyLastGeneration=g_globalNativeStopGeneration;}
  g_loungeJoinEmptyPending[0]=0;
 }
 ReleaseSRWLockExclusive(&g_loungeJoinTabsLock);
}
static BOOL installLoungeJoinTabs(){
 // Regular PolarisTextBlock and PolarisRichTextBlock use separate execs.
 // The region/first-list controls use the regular class.
 const u64 sites[2]={0x02C56BEDULL,0x02C301DDULL};
 const u64 targets[2]={0x02EA6620ULL,0x02EA65F0ULL};
 static const u8 bytes[2][5]={{0xE8,0x2E,0xFA,0x24,0x00},{0xE8,0x0E,0x64,0x27,0x00}};
 for(int i=0;i<2;i++)if(!verifyCall(g_moduleBase+sites[i],bytes[i],g_moduleBase+targets[i]))return FALSE;
 u8*relay=allocRelayPageNear(g_moduleBase+sites[0]);if(!relay)return FALSE;DWORD old=0;
 for(int i=0;i<2;i++){
  unsigned int size=ghostFocusEmitRelay(relay+i*0x200,(const void*)&loungeJoinTabTextObserve,g_moduleBase+targets[i]);
  if(size>0x200||!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x200)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 }
 if(!FlushInstructionCache(GetCurrentProcess(),relay,0x400)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 for(int i=0;i<2;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x200)){
  BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+sites[j],g_moduleBase+targets[j]))restored=FALSE;
  append(restored?"Lounge label install rolled back.\r\n":"Lounge label rollback incomplete; restart game.\r\n");return FALSE;
 }
 append("Lounge labels installed: regular and rich SetTextID, exact animation focus, empty/loading text.\r\n");return TRUE;
}

