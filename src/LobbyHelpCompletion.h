#pragma once
// Steam 27234463. HelpList Play Hovered / Play Unhovered return after
// PlayAnimation at 86/60. Help_subList uses 4D/73. Read the focused
// TB_title_ON on the game's callback thread, never the worker.
static ExtendedLock g_lobbyHelpLock={};
static void*g_lobbyHelpFocus=0;
static const void*g_lobbyHelpOwner=0;
static WCHAR g_lobbyHelpPending[768]={},g_lobbyHelpLast[768]={};
static u64 g_lobbyHelpDue=0;
static u32 g_lobbyHelpGeneration=0;
static BOOL lobbyHelpName(const void*object,const wchar_t*name,int offset=0x18){
 u64 expected=0,actual=0;
 if(!object||!g_storyFNameCtorOrig||!rd((const u8*)object+offset,&actual)||!actual)return FALSE;
 __try{g_storyFNameCtorOrig(&expected,(const WCHAR*)name,0);}__except(1){return FALSE;}
 return expected==actual;
}
static BOOL lobbyHelpField(void*w,const void*field,const void*owner,void**out){
 const void*checked=0;i32 off=0,size=0;
 return ghostFocusProperty(w,field,&off,&checked)&&checked==owner&&
  rd((const u8*)field+0x3C,&size)&&size==8&&rd((const u8*)w+off,out)&&*out;
}
static BOOL focusedWidgetCaption(void*w,const void*owner,const void*anim,WCHAR*text,const wchar_t*fieldName){
 const u8*field=0;void*block=0;BOOL found=FALSE;
 if(!rd((const u8*)owner+0x50,&field))return FALSE;
 for(int i=0;field&&i<256;i++){
  const void*fieldOwner=0;
  if(!rd(field+0x10,&fieldOwner)||fieldOwner!=owner)return FALSE;
  if(field==anim)found=TRUE;
  if(lobbyHelpName(field,fieldName,0x28)){
   if(block||!lobbyHelpField(w,field,owner,&block))return FALSE;
  }
  if(!rd(field+0x20,&field))return FALSE;
 }
 return !field&&found&&block&&nativeTextBlockCapture(block,text,768)&&text[0];
}
// A single settled selection is shared by mutually exclusive screens.
static void focusedCaptionSchedule(void*w,const void*owner,const void*prop,BOOL selected,const wchar_t*fieldName){
 WCHAR text[768]={};BOOL valid=selected&&focusedWidgetCaption(w,owner,prop,text,fieldName);
 AcquireSRWLockExclusive(&g_lobbyHelpLock);
 BOOL same=g_lobbyHelpFocus==w&&g_lobbyHelpOwner==owner;
 if(selected||same){
  if(!same||!valid){g_lobbyHelpPending[0]=0;g_lobbyHelpLast[0]=0;}
  g_lobbyHelpFocus=selected?w:0;g_lobbyHelpOwner=selected?owner:0;
  if(valid){
   if(g_lobbyHelpGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_lobbyHelpLast))g_lobbyHelpPending[0]=0;
   else if(!extendedEqual(text,g_lobbyHelpPending)){copyW(g_lobbyHelpPending,768,text);g_lobbyHelpDue=GetTickCount64()+60;}
  }
 }
 ReleaseSRWLockExclusive(&g_lobbyHelpLock);
}
static void lobbyHelpFocusObserve(void*w,const void*frame,void*animation){
 const u8*node=0,*code=0;void*instance=0;TArrayRaw script={};
 if(!w||!frame||!animation||!rd((const u8*)frame+0x18,&instance)||instance!=w||
    !rd((const u8*)frame+0x10,&node)||!node||!rd(node+0x60,&script)||!script.data||
    script.max<script.num||script.max>65536)return;
 BOOL sub=script.num==0x50||script.num==0x76;
 BOOL selected=script.num==0x89||script.num==0x50;
 if(!sub&&!selected&&script.num!=0x63)return;
 const u8*s=(const u8*)script.data;int end=script.num-3;
 if(!rd((const u8*)frame+0x20,&code)||code!=s+end)return;
 const u8 tail[]={0x16,4,0x0B,0x53},call[]={0x1C},inst[]={1},assign[]={0x14,1};
 if(!ghostFocusBytes(s,0,assign,2)||!ghostFocusBytes(s,end-1,tail,4)||
    !ghostFocusBytes(s,end-0x25,call,1)||!ghostFocusBytes(s,end-0x1C,inst,1))return;
 const void*owner=0,*prop=0;void*actual=0;
 if(!rd(node+0x20,&owner)||!owner||
    !lobbyHelpName(node,selected?L"Play Hovered":L"Play Unhovered")||
    !lobbyHelpName(owner,sub?L"WBP_UI_LobbyMenu_Help_subList_C":L"WBP_UI_LobbyMenu_HelpList_C")||
    !rd(s+end-0x1B,&prop)||!lobbyHelpField(w,prop,owner,&actual)||actual!=animation||
    !lobbyHelpName(prop,selected?L"Anim_Hover":L"Anim_Normal",0x28))return;
 focusedCaptionSchedule(w,owner,prop,selected,L"TB_title_ON");
}
static BOOL lobbyHelpDrain(WCHAR*out,int cap){
 u64 now=GetTickCount64();if(!out||cap<2||now<g_globalNativeStopFenceUntil)return FALSE;
 BOOL spoken=FALSE;AcquireSRWLockExclusive(&g_lobbyHelpLock);
 if(g_lobbyHelpPending[0]&&now>=g_lobbyHelpDue){
  if(g_lobbyHelpFocus&&now-g_lobbyHelpDue<1500){
   copyW(out,cap,g_lobbyHelpPending);copyW(g_lobbyHelpLast,768,g_lobbyHelpPending);
   g_lobbyHelpGeneration=g_globalNativeStopGeneration;spoken=TRUE;
  }
  g_lobbyHelpPending[0]=0;
 }
 ReleaseSRWLockExclusive(&g_lobbyHelpLock);
 if(spoken)g_lastOutputHash=0;return spoken;
}
static BOOL installLobbyHelpCompletion(){return g_storyFNameCtorOrig&&g_nativeTextBlockReaderReady;}
