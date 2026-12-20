#pragma once
// WBP_UI_TabMenu (Elements), explicitly owned by WBP_UI_LobbyMenu.
// Construct sets the displayed child TB_Title, SetTextID returns PC 0x71C.
// EventChange: old child OnUnhovered PC 0x9D, new OnHovered PC 0x117.
// Child Play Hover/Play Unhover play Anim_Hover/Anim_Normal at PC 0x7E.
struct LobbyPauseTabLabel{void*textBlock;void*menu;void*root;WCHAR text[512];};
static LobbyPauseTabLabel g_lobbyPauseTabLabels[32]={};
static ExtendedLock g_lobbyPauseTabsLock={0};
static u64 g_lobbyPauseTabMenuName=0,g_lobbyPauseTabRootName=0,g_lobbyPauseTabButtonName=0,g_lobbyPauseTabUberName=0,g_lobbyPauseTabHoverName=0,g_lobbyPauseTabUnhoverName=0;
static const void*g_lobbyPauseTabTitleProperty=0,*g_lobbyPauseTabParentProperty=0;
static void*g_lobbyPauseTabFocused=0;static void*g_lobbyPauseTabFocusedText=0;
static WCHAR g_lobbyPauseTabPending[512]={0},g_lobbyPauseTabLast[512]={0};
static void*g_lobbyPauseTabLastWidget=0;static u32 g_lobbyPauseTabLastGeneration=0;static u64 g_lobbyPauseTabDue=0;
static unsigned int g_lobbyPauseTabTextEvents=0,g_lobbyPauseTabFocusEvents=0;
static BOOL lobbyPauseTabsNames(){
 if(g_lobbyPauseTabMenuName&&g_lobbyPauseTabRootName&&g_lobbyPauseTabButtonName&&g_lobbyPauseTabUberName&&g_lobbyPauseTabHoverName&&g_lobbyPauseTabUnhoverName)return TRUE;
 if(!g_storyFNameCtorOrig)return FALSE;
 __try{g_storyFNameCtorOrig(&g_lobbyPauseTabMenuName,(const WCHAR*)L"WBP_UI_TabMenu_C",0);g_storyFNameCtorOrig(&g_lobbyPauseTabRootName,(const WCHAR*)L"WBP_UI_LobbyMenu_C",0);g_storyFNameCtorOrig(&g_lobbyPauseTabButtonName,(const WCHAR*)L"WBP_UI_TabButton_Text_C",0);g_storyFNameCtorOrig(&g_lobbyPauseTabUberName,(const WCHAR*)L"ExecuteUbergraph_WBP_UI_TabMenu",0);g_storyFNameCtorOrig(&g_lobbyPauseTabHoverName,(const WCHAR*)L"Play Hover",0);g_storyFNameCtorOrig(&g_lobbyPauseTabUnhoverName,(const WCHAR*)L"Play Unhover",0);}__except(1){return FALSE;}
 return g_lobbyPauseTabMenuName&&g_lobbyPauseTabRootName&&g_lobbyPauseTabButtonName&&g_lobbyPauseTabUberName&&g_lobbyPauseTabHoverName&&g_lobbyPauseTabUnhoverName;
}
static BOOL lobbyPauseTabsNamed(const void*object,u64 name){u64 actual=0;return object&&name&&rd((const u8*)object+0x18,&actual)&&actual==name;}
static BOOL lobbyPauseTabsClass(const void*object,u64 name){const void*klass=0;return object&&rd((const u8*)object+0x10,&klass)&&lobbyPauseTabsNamed(klass,name);}
static void lobbyPauseTabsSchedule(){
 for(int i=0;i<32;i++)if(g_lobbyPauseTabLabels[i].textBlock==g_lobbyPauseTabFocusedText){
  const WCHAR*text=g_lobbyPauseTabLabels[i].text;
  if(!text[0]){g_lobbyPauseTabPending[0]=0;return;}
  if(g_lobbyPauseTabLastWidget==g_lobbyPauseTabFocused&&g_lobbyPauseTabLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_lobbyPauseTabLast))return;
  if(!extendedEqual(text,g_lobbyPauseTabPending)){copyW(g_lobbyPauseTabPending,512,text);g_lobbyPauseTabDue=GetTickCount64()+60;}return;
 }
}
static void lobbyPauseTabsTextObserve(void*textBlock,const void*frame,void*input){
 const u8*code=0;void*menu=0;const void*node=0;
 if(!frame||!input||!textBlock||!lobbyPauseTabsNames()||!rd((const u8*)frame+0x20,&code)||(u64)code<0x71C||!rd((const u8*)frame+0x18,&menu)||!lobbyPauseTabsClass(menu,g_lobbyPauseTabMenuName)||!rd((const u8*)frame+0x10,&node)||!lobbyPauseTabsNamed(node,g_lobbyPauseTabUberName))return;
 const u8*s=code-0x71C;const u8 start[]={0x4C},ctx[]={0x19},instance[]={1},call[]={0x1C},local[]={0},end[]={0x16};
 if(!ghostFocusBytes(s,0,start,1)||!ghostFocusBytes(s,0xF,ctx,1)||!ghostFocusBytes(s,0x10,instance,1)||!ghostFocusBytes(s,0x6DD,ctx,1)||!ghostFocusBytes(s,0x6DE,ctx,1)||!ghostFocusBytes(s,0x6F4,instance,1)||!ghostFocusBytes(s,0x709,call,1)||!ghostFocusBytes(s,0x712,local,1)||!ghostFocusBytes(s,0x71B,end,1))return;
 const void*parentProperty=0,*titleProperty=0,*owner=0,*nodeOwner=0,*titleOwner=0;void*root=0;i32 offset=0,size=0;
 if(!rd(s+0x11,&parentProperty)||!ghostFocusProperty(menu,parentProperty,&offset,&owner)||!lobbyPauseTabsNamed(owner,g_lobbyPauseTabMenuName)||!rd((const u8*)parentProperty+0x3C,&size)||size!=8||!rd((const u8*)menu+offset,&root)||(root&&!lobbyPauseTabsClass(root,g_lobbyPauseTabRootName))||!rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=owner)return;
 if(!rd(s+0x6F5,&titleProperty)||!titleProperty||!rd((const u8*)titleProperty+0x10,&titleOwner)||!lobbyPauseTabsNamed(titleOwner,g_lobbyPauseTabButtonName)||!rd((const u8*)titleProperty+0x3C,&size)||size!=8)return;
 FStringRaw value={};if(!rd((const u8*)input,&value)||value.num<0||value.num>4096||value.max<value.num||(value.num&&!value.data))return;
 WCHAR raw[512]={0},text[512]={0};copyFStringAt((const u8*)input,0,raw,512);optionsResolve(raw,text,512);
 AcquireSRWLockExclusive(&g_lobbyPauseTabsLock);g_lobbyPauseTabTitleProperty=titleProperty;g_lobbyPauseTabParentProperty=parentProperty;int slot=-1;
 for(int i=0;i<32;i++)if(g_lobbyPauseTabLabels[i].textBlock==textBlock){slot=i;break;}
 if(slot<0)for(int i=0;i<32;i++)if(!g_lobbyPauseTabLabels[i].textBlock){slot=i;break;}
 if(slot<0)slot=(int)(((u64)textBlock>>4)%32);
 LobbyPauseTabLabel&r=g_lobbyPauseTabLabels[slot];r.textBlock=textBlock;r.menu=menu;r.root=root;copyW(r.text,512,text);
 if(g_lobbyPauseTabFocusedText==textBlock)lobbyPauseTabsSchedule();
 ReleaseSRWLockExclusive(&g_lobbyPauseTabsLock);if(g_lobbyPauseTabTextEvents++<24)append("Lobby pause actual tab caption captured.\r\n");
}
static void lobbyPauseTabsFocusObserve(void*widget,const void*frame,void*animation){
 const u8*code=0;void*instance=0;const void*node=0;
 if(!widget||!animation||!frame||!lobbyPauseTabsNames()||!lobbyPauseTabsClass(widget,g_lobbyPauseTabButtonName)||!rd((const u8*)frame+0x18,&instance)||instance!=widget||!rd((const u8*)frame+0x10,&node)||!rd((const u8*)frame+0x20,&code)||(u64)code<0x7E)return;
 BOOL selected=lobbyPauseTabsNamed(node,g_lobbyPauseTabHoverName);if(!selected&&!lobbyPauseTabsNamed(node,g_lobbyPauseTabUnhoverName))return;
 const u8*s=code-0x7E;const u8 entry[]={0x4C},flag[]={0x14,1},call[]={0x1C},anim[]={1},args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 if(!ghostFocusBytes(s,0,entry,1)||!ghostFocusBytes(s,5,flag,2)||!ghostFocusBytes(s,0x59,call,1)||!ghostFocusBytes(s,0x62,anim,1)||!ghostFocusBytes(s,0x6B,args,19))return;
 const void*property=0,*owner=0,*nodeOwner=0,*titleOwner=0;i32 offset=0,titleOffset=0,size=0;void*actual=0,*textBlock=0;
 if(!rd(s+0x63,&property)||!ghostFocusProperty(widget,property,&offset,&owner)||!lobbyPauseTabsNamed(owner,g_lobbyPauseTabButtonName)||!rd((const u8*)property+0x3C,&size)||size!=8||!rd((const u8*)widget+offset,&actual)||actual!=animation||!rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=owner)return;
 AcquireSRWLockExclusive(&g_lobbyPauseTabsLock);
 if(!ghostFocusProperty(widget,g_lobbyPauseTabTitleProperty,&titleOffset,&titleOwner)||titleOwner!=owner||!rd((const u8*)widget+titleOffset,&textBlock)){ReleaseSRWLockExclusive(&g_lobbyPauseTabsLock);return;}
 BOOL known=FALSE;for(int i=0;i<32;i++)if(g_lobbyPauseTabLabels[i].textBlock==textBlock){
  const void*parentOwner=0;void*root=0;i32 parentOffset=0;void*menu=g_lobbyPauseTabLabels[i].menu;
  if(ghostFocusProperty(menu,g_lobbyPauseTabParentProperty,&parentOffset,&parentOwner)&&lobbyPauseTabsNamed(parentOwner,g_lobbyPauseTabMenuName)&&rd((const u8*)menu+parentOffset,&root)&&lobbyPauseTabsClass(root,g_lobbyPauseTabRootName)){g_lobbyPauseTabLabels[i].root=root;known=TRUE;}break;
 }
 if(known){if(selected){if(g_lobbyPauseTabFocused!=widget){g_lobbyPauseTabPending[0]=0;g_lobbyPauseTabLastWidget=0;}g_lobbyPauseTabFocused=widget;g_lobbyPauseTabFocusedText=textBlock;lobbyPauseTabsSchedule();}else{if(g_lobbyPauseTabFocused==widget){g_lobbyPauseTabFocused=0;g_lobbyPauseTabFocusedText=0;g_lobbyPauseTabPending[0]=0;}if(g_lobbyPauseTabLastWidget==widget)g_lobbyPauseTabLastWidget=0;}}
 ReleaseSRWLockExclusive(&g_lobbyPauseTabsLock);if(known&&selected&&g_lobbyPauseTabFocusEvents++<32)append("Lobby pause actual selected tab observed.\r\n");
}
static BOOL lobbyPauseTabsDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
 AcquireSRWLockExclusive(&g_lobbyPauseTabsLock);
 if(g_lobbyPauseTabPending[0]&&now>=g_lobbyPauseTabDue){if(g_lobbyPauseTabFocused&&now-g_lobbyPauseTabDue<1500){copyW(out,cap,g_lobbyPauseTabPending);copyW(g_lobbyPauseTabLast,512,g_lobbyPauseTabPending);g_lobbyPauseTabLastWidget=g_lobbyPauseTabFocused;g_lobbyPauseTabLastGeneration=g_globalNativeStopGeneration;emitted=TRUE;}g_lobbyPauseTabPending[0]=0;}
 ReleaseSRWLockExclusive(&g_lobbyPauseTabsLock);if(emitted)g_lastOutputHash=0;return emitted;
}
static BOOL installLobbyPauseTabsCompletion(){append("Lobby pause exact displayed tab caption/focus channel ready.\r\n");return g_storyFNameCtorOrig!=0;}
