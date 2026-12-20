#pragma once
// Actual online lounge pause children; no ordinary battle Pause_Menu assumptions.
// Shortcut_Button Ubergraph: displayed TB_Title.SetTextID PC120, propertyF9.
// MapGrid_TextButton Setup: displayed TB_title.SetTextID PC44, property1D.
// Keyboard selection calls the same child PlayAnimation routes as mouse hover.
struct LobbyPauseRow {void*widget;const void*owner;WCHAR text[768];};
static LobbyPauseRow g_lobbyPauseRows[128]={};
static ExtendedLock g_lobbyPauseRowsLock={};
static u64 g_lobbyPauseRowsNames[7]={};
static void*g_lobbyPauseRowsFocused=0;static const void*g_lobbyPauseRowsOwner=0;
static WCHAR g_lobbyPauseRowsPending[768]={},g_lobbyPauseRowsLast[768]={};
static void*g_lobbyPauseRowsLastWidget=0;static u32 g_lobbyPauseRowsGeneration=0;
static u64 g_lobbyPauseRowsDue=0;
static BOOL lobbyPauseRowsResolve(){
 if(!g_storyFNameCtorOrig)return FALSE;
 const WCHAR*names[]={(const WCHAR*)L"WBP_UI_LobbyMenu_Shortcut_Button_C",(const WCHAR*)L"WBP_UI_LobbyMenu_MapGrid_TextButton_C",(const WCHAR*)L"ExecuteUbergraph_WBP_UI_LobbyMenu_Shortcut_Button",(const WCHAR*)L"Setup",(const WCHAR*)L"PlayAnimSelect",(const WCHAR*)L"PlayAnimUnselect",(const WCHAR*)L"ExecuteUbergraph_WBP_UI_LobbyMenu_MapGrid_TextButton"};
 __try{for(int i=0;i<7;i++)if(!g_lobbyPauseRowsNames[i])g_storyFNameCtorOrig(&g_lobbyPauseRowsNames[i],names[i],0);}__except(1){return FALSE;}return TRUE;
}
static BOOL lobbyPauseRowScript(const void*node,const u8*start,i32 length){
 TArrayRaw script={};
 return rd((const u8*)node+0x60,&script)&&script.data==start&&script.num==length&&script.max>=length&&script.max<=0x10000;
}
static BOOL lobbyPauseRowsNamed(const void*p,u64 n){u64 actual=0;return p&&n&&rd((const u8*)p+0x18,&actual)&&actual==n;}
static BOOL lobbyPauseRowsFrame(const void*f,void**w,const void**n,const u8**c){return lobbyPauseRowsResolve()&&f&&rd((const u8*)f+0x18,w)&&*w&&rd((const u8*)f+0x10,n)&&*n&&rd((const u8*)f+0x20,c)&&*c;}
static BOOL lobbyPauseRowsProperty(void*w,const void*p,const void**owner,i32*offset,u64 cls){i32 size=0;return ghostFocusProperty(w,p,offset,owner)&&lobbyPauseRowsNamed(*owner,cls)&&rd((const u8*)p+0x3C,&size)&&size==8;}
static void lobbyPauseRowsSchedule(){
 for(int i=0;i<128;i++){LobbyPauseRow&r=g_lobbyPauseRows[i];if(r.widget!=g_lobbyPauseRowsFocused||r.owner!=g_lobbyPauseRowsOwner)continue;
  if(!r.text[0]){g_lobbyPauseRowsPending[0]=0;return;}
  if(g_lobbyPauseRowsLastWidget==r.widget&&g_lobbyPauseRowsGeneration==g_globalNativeStopGeneration&&extendedEqual(r.text,g_lobbyPauseRowsLast)){g_lobbyPauseRowsPending[0]=0;return;}
  if(!extendedEqual(r.text,g_lobbyPauseRowsPending)){copyW(g_lobbyPauseRowsPending,768,r.text);g_lobbyPauseRowsDue=GetTickCount64()+60;}return;
 }
}
static void lobbyPauseRowsTextObserve(void*textBlock,const void*frame,void*input){
 void*w=0;const void*n=0;const u8*c=0;if(!input||!lobbyPauseRowsFrame(frame,&w,&n,&c))return;
 const unsigned ends[]={0x120,0x44},targets[]={0xF9,0x1D},calls[]={0x10D,0x31};
 for(int i=0;i<2;i++){
  if(!lobbyPauseRowsNamed(n,g_lobbyPauseRowsNames[i?3:2])||(u64)c<ends[i])continue;const u8*s=c-ends[i];u8 opcode=0,end=0,field=0;
  if(!lobbyPauseRowScript(n,s,i?0x92:0x156)||!rd(s+calls[i],&opcode)||opcode!=0x1C||!rd(c-1,&end)||end!=0x16||!rd(s+targets[i]-1,&field)||field!=1)continue;
  const void*p=0,*owner=0,*nodeOwner=0;void*actual=0;i32 offset=0;
  if(!rd(s+targets[i],&p)||!lobbyPauseRowsProperty(w,p,&owner,&offset,g_lobbyPauseRowsNames[i])||!rd((const u8*)w+offset,&actual)||actual!=textBlock||!rd((const u8*)n+0x20,&nodeOwner)||nodeOwner!=owner)continue;
  FStringRaw f={};if(!rd((const u8*)input,&f)||f.num<0||f.num>4096||f.max<f.num||(f.num&&!f.data))return;
  WCHAR raw[768]={},text[768]={};copyFStringAt((const u8*)input,0,raw,768);optionsResolve(raw,text,768);
  AcquireSRWLockExclusive(&g_lobbyPauseRowsLock);int slot=-1;for(int j=0;j<128;j++)if(g_lobbyPauseRows[j].widget==w&&g_lobbyPauseRows[j].owner==owner){slot=j;break;}
  if(slot<0)for(int j=0;j<128;j++)if(!g_lobbyPauseRows[j].widget){slot=j;break;}if(slot<0)slot=(int)(((u64)w>>4)%128);
  LobbyPauseRow&r=g_lobbyPauseRows[slot];r.widget=w;r.owner=owner;copyW(r.text,768,text);if(w==g_lobbyPauseRowsFocused&&owner==g_lobbyPauseRowsOwner)lobbyPauseRowsSchedule();ReleaseSRWLockExclusive(&g_lobbyPauseRowsLock);return;
 }
}
static void lobbyPauseRowsFocusObserve(void*w,const void*frame,void*animation){
 void*instance=0;const void*n=0;const u8*c=0;if(!w||!animation||!lobbyPauseRowsFrame(frame,&instance,&n,&c)||instance!=w)return;
 for(int i=0;i<4;i++){
  BOOL selected=(i%2)==0;BOOL grid=i>=2;unsigned end=grid?(selected?0xD2:0x10B):0x42;unsigned prop=grid?(selected?0xB7:0xF0):0x27;
  u64 node=g_lobbyPauseRowsNames[grid?6:(selected?4:5)];if(!lobbyPauseRowsNamed(n,node)||(u64)c<end)continue;const u8*s=c-end;u8 field=0,terminal=0;
  u8 call=0;if(!lobbyPauseRowScript(n,s,grid?0x159:0x50)||!rd(s+prop-10,&call)||call!=0x1C||!rd(s+prop-1,&field)||field!=1||!rd(c-1,&terminal)||terminal!=0x16)continue;
  const void*p=0,*owner=0,*nodeOwner=0;void*actual=0;i32 offset=0;
  if(!rd(s+prop,&p)||!lobbyPauseRowsProperty(w,p,&owner,&offset,g_lobbyPauseRowsNames[grid?1:0])||!rd((const u8*)w+offset,&actual)||actual!=animation||!rd((const u8*)n+0x20,&nodeOwner)||nodeOwner!=owner)continue;
  AcquireSRWLockExclusive(&g_lobbyPauseRowsLock);
  if(selected){if(w!=g_lobbyPauseRowsFocused||owner!=g_lobbyPauseRowsOwner){g_lobbyPauseRowsPending[0]=0;g_lobbyPauseRowsLastWidget=0;}g_lobbyPauseRowsFocused=w;g_lobbyPauseRowsOwner=owner;lobbyPauseRowsSchedule();}
  else if(g_lobbyPauseRowsFocused==w&&g_lobbyPauseRowsOwner==owner){g_lobbyPauseRowsFocused=0;g_lobbyPauseRowsOwner=0;g_lobbyPauseRowsPending[0]=0;g_lobbyPauseRowsLastWidget=0;}
  ReleaseSRWLockExclusive(&g_lobbyPauseRowsLock);return;
 }
}
static BOOL lobbyPauseRowsDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
 AcquireSRWLockExclusive(&g_lobbyPauseRowsLock);if(g_lobbyPauseRowsPending[0]&&now>=g_lobbyPauseRowsDue){if(g_lobbyPauseRowsFocused&&now-g_lobbyPauseRowsDue<1500){copyW(out,cap,g_lobbyPauseRowsPending);copyW(g_lobbyPauseRowsLast,768,g_lobbyPauseRowsPending);g_lobbyPauseRowsLastWidget=g_lobbyPauseRowsFocused;g_lobbyPauseRowsGeneration=g_globalNativeStopGeneration;emitted=TRUE;}g_lobbyPauseRowsPending[0]=0;}ReleaseSRWLockExclusive(&g_lobbyPauseRowsLock);if(emitted)g_lastOutputHash=0;return emitted;
}
static BOOL installLobbyPauseRowsCompletion(){append("Lobby pause actual Shortcut and Map text/focus routes ready.\r\n");return g_storyFNameCtorOrig!=0;}

static void lobbyPauseSelectionDrain(WCHAR*out,int cap){
 const u64 now=GetTickCount64();
 AcquireSRWLockExclusive(&g_lobbyPauseTabsLock);
 BOOL tab=g_lobbyPauseTabPending[0]!=0;
 BOOL waitTab=tab&&now<g_lobbyPauseTabDue;
 ReleaseSRWLockExclusive(&g_lobbyPauseTabsLock);
 AcquireSRWLockExclusive(&g_lobbyPauseRowsLock);
 BOOL row=g_lobbyPauseRowsPending[0]!=0;
 BOOL waitRow=row&&now<g_lobbyPauseRowsDue;
 ReleaseSRWLockExclusive(&g_lobbyPauseRowsLock);
 AcquireSRWLockExclusive(&g_lobbyHelpLock);
 BOOL help=g_lobbyHelpPending[0]!=0;
 BOOL waitHelp=help&&now<g_lobbyHelpDue;
 ReleaseSRWLockExclusive(&g_lobbyHelpLock);
 if(tab&&(row||help)&&(waitTab||waitRow||waitHelp))return;
 WCHAR title[512]={},item[768]={};
 BOOL titleReady=lobbyPauseTabsDrain(title,512);
 BOOL itemReady=lobbyPauseRowsDrain(item,768);
 if(lobbyHelpDrain(item,768))itemReady=TRUE;
 if(titleReady)copyW(out,cap,title);
 if(itemReady){
  if(!titleReady)copyW(out,cap,item);
  else if(!extendedEqual(title,item))extendedAppend(out,cap,item);
 }
}
