#pragma once
// Steam 27234463: SearchPlayer_Result virtualizes Follow_List_Button rows.
// Names come from the exact displayed SetPlayerName conversion, never account IDs.
struct CommunitySearchRow{void*widget;const void*owner;WCHAR name[512];};
static CommunitySearchRow g_communitySearchRows[64]={};
static ExtendedLock g_communitySearchLock={0};
static void*g_communitySearchFocused=0;static const void*g_communitySearchOwner=0;
static i32 g_communitySearchIndex=-1;
static WCHAR g_communitySearchPending[1024]={0},g_communitySearchLast[1024]={0};
static void*g_communitySearchLastWidget=0;static u32 g_communitySearchLastGeneration=0;
static u64 g_communitySearchDue=0;
static u64 g_communityFollowClass=0,g_communityFollowUber=0,g_communityFollowSetName=0;
static u64 g_communityResultClass=0,g_communityResultUber=0;
static u64 g_communityWidgetClass=0,g_communityListFieldName=0,g_communityTitleFieldName=0,g_communityNonFieldName=0,g_communityCanvasNonFieldName=0;
static void*g_communityResultWidget=0,*g_communityResultLastWidget=0;
static WCHAR g_communityResultPending[1536]={0},g_communityResultLast[1536]={0};
static u64 g_communityResultDue=0;static u32 g_communityResultLastGeneration=0;
typedef u8(*PFN_CommunitySearchVisibility)(void*);
static PFN_CommunitySearchVisibility g_communitySearchVisibility=0;
static BOOL g_communitySearchTextLayoutVerified=FALSE;
static unsigned int g_communitySearchEvents=0;
static BOOL communitySearchNamed(const void*object,u64*resolved,const WCHAR*name){
 if(!object||!resolved||!name)return FALSE;
 if(!*resolved){if(!g_storyFNameCtorOrig)return FALSE;__try{g_storyFNameCtorOrig(resolved,name,0);}__except(1){return FALSE;}}
 u64 actual=0;return *resolved&&rd((const u8*)object+0x18,&actual)&&actual==*resolved;
}
// End the old list lifetime at close, never at open: the next list can
// bind names before its opening animation runs.
static void communitySearchResetRowsLocked(){
 g_communitySearchFocused=0;g_communitySearchOwner=0;g_communitySearchIndex=-1;
 g_communitySearchPending[0]=0;g_communitySearchLastWidget=0;g_communitySearchDue=0;
 for(int i=0;i<64;i++){
  CommunitySearchRow&r=g_communitySearchRows[i];
  r.widget=0;r.owner=0;r.name[0]=0;
 }
}
static void communitySearchScheduleLocked(){
 if(!g_communitySearchFocused||g_communitySearchIndex<0)return;
 for(int i=0;i<64;i++){
  const CommunitySearchRow&r=g_communitySearchRows[i];
  if(r.widget!=g_communitySearchFocused||r.owner!=g_communitySearchOwner)continue;
  if(!r.name[0]){g_communitySearchPending[0]=0;g_communitySearchLastWidget=0;return;}
  WCHAR text[1024]={0};unsigned int p=optionsAppendUInt(text,1024,0,(unsigned int)(g_communitySearchIndex+1));
  p=optionsAppendW(text,1024,p,(const WCHAR*)L". ");optionsAppendW(text,1024,p,r.name);
  if(g_communitySearchLastWidget==r.widget&&g_communitySearchLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_communitySearchLast)){g_communitySearchPending[0]=0;return;}
  if(!extendedEqual(text,g_communitySearchPending)){copyW(g_communitySearchPending,1024,text);g_communitySearchDue=GetTickCount64()+60;}
  return;
 }
}
static void communitySearchNameObserve(void*,const void*frame,void*input){
 void*widget=0;const void*owner=0;BOOL lounge=FALSE;const void*node=0;
 if(!frame||!input||!rd((const u8*)frame+0x10,&node)||!communitySearchNamed(node,&g_communityFollowSetName,(const WCHAR*)L"SetPlayerName")||
    !loungeJoinTextSite(frame,&widget,&owner,&lounge)||lounge||!communitySearchNamed(owner,&g_communityFollowClass,(const WCHAR*)L"WBP_UI_Lobby_Follow_List_Button_C"))return;
 FStringRaw raw={};if(!rd((const u8*)input,&raw)||raw.num<0||raw.num>4096||raw.max<raw.num||(raw.num&&!raw.data))return;
 WCHAR name[512]={0};copyFStringAt((const u8*)input,0,name,512);
 AcquireSRWLockExclusive(&g_communitySearchLock);int slot=-1;
 for(int i=0;i<64;i++)if(g_communitySearchRows[i].widget==widget&&g_communitySearchRows[i].owner==owner){slot=i;break;}
 if(slot<0)for(int i=0;i<64;i++)if(!g_communitySearchRows[i].widget){slot=i;break;}
 if(slot<0)slot=(int)(((u64)widget>>4)%64);
 CommunitySearchRow&r=g_communitySearchRows[slot];r.widget=widget;r.owner=owner;copyW(r.name,512,name);
 if(widget==g_communitySearchFocused&&owner==g_communitySearchOwner)communitySearchScheduleLocked();
 ReleaseSRWLockExclusive(&g_communitySearchLock);
}
static BOOL communitySearchFollowFocus(void*widget,const void*frame,void*animation,BOOL*selected,i32*index,const void**owner){
 const u8*code=0;const void*node=0;if(!widget||!frame||!animation||!selected||!index||!owner||!rd((const u8*)frame+0x20,&code)||
    !rd((const u8*)frame+0x10,&node)||!communitySearchNamed(node,&g_communityFollowUber,(const WCHAR*)L"ExecuteUbergraph_WBP_UI_Lobby_Follow_List_Button"))return FALSE;
 for(int kind=0;kind<2;kind++){
  const unsigned int end=kind?0xC1:0x39;if((u64)code<end)continue;const u8*s=code-end;
  const u8 call[]={0x1C},instance[]={1},hoverJump[]={6,0x0A,0,0,0},normalJump[]={6,0xF7,2,0,0};
  const u8 hoverArgs[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  const u8 normalArgs[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  if(!ghostFocusBytes(s,0x14,call,1)||!ghostFocusBytes(s,0x9C,call,1)||!ghostFocusBytes(s,0x358,hoverJump,5)||!ghostFocusBytes(s,0x353,normalJump,5)||
     !ghostFocusBytes(s,kind?0xA5:0x1D,instance,1)||!ghostFocusBytes(s,kind?0xAE:0x26,kind?normalArgs:hoverArgs,19)||!ghostFocusBytes(s,0x2B6,instance,1))continue;
  const void*ap=0,*ip=0,*ao=0,*io=0,*nodeOwner=0;i32 off=0,idxOff=0,size=0;void*actual=0;TArrayRaw script={};
  if(!rd(s+(kind?0xA6:0x1E),&ap)||!rd(s+0x2B7,&ip)||!ghostFocusProperty(widget,ap,&off,&ao)||!ghostFocusProperty(widget,ip,&idxOff,&io)||ao!=io||
     !communitySearchNamed(ao,&g_communityFollowClass,(const WCHAR*)L"WBP_UI_Lobby_Follow_List_Button_C")||!rd((const u8*)ap+0x3C,&size)||size!=8||
     !rd((const u8*)ip+0x3C,&size)||size!=4||!rd((const u8*)widget+off,&actual)||actual!=animation||!rd((const u8*)widget+idxOff,index)||*index<0||*index>=4096||
     !rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=ao||!rd((const u8*)node+0x60,&script)||script.data!=s||script.num!=0xA47||script.max<script.num)continue;
  *owner=ao;*selected=!kind;return TRUE;
 }
 return FALSE;
}
// UWidget::GetVisibility is called by exec 04853350 and falls back to
// UWidget.Visibility at +E5. Text capture itself uses the shared verified
// native TextBlock reader, including the Slate-backed display value.
static BOOL communitySearchVerifyTextLayout(){
 if(g_communitySearchTextLayoutVerified)return g_communitySearchVisibility!=0;
 if(!g_moduleBase)return FALSE;
 static const u8 visibility[]={0x0F,0xB6,0xBB,0xE5,0,0,0};
 if(!ghostFocusBytes(g_moduleBase,0x0483348E,visibility,sizeof(visibility)))return FALSE;
 g_communitySearchVisibility=(PFN_CommunitySearchVisibility)(g_moduleBase+0x04833420ULL);
 g_communitySearchTextLayoutVerified=TRUE;return TRUE;
}
static BOOL communitySearchDerivesFrom(void*object,u64*resolved,const WCHAR*className){
 const u8*type=0;const u8*const*chain=0;i32 count=-1;
 if(!object||!rd((const u8*)object+0x10,&type)||!type||!rd(type+0x38,&count)||count<0||count>64||!rd(type+0x30,&chain)||!chain)return FALSE;
 for(int i=0;i<=count;i++){
  const u8*marker=0;if(!rd(chain+i,&marker)||(u64)marker<0x30)return FALSE;
  if(communitySearchNamed(marker-0x30,resolved,className))return TRUE;
 }
 return FALSE;
}
static BOOL communitySearchFieldNamed(const void*property,u64*resolved,const WCHAR*name){
 if(!property)return FALSE;
 if(!*resolved){if(!g_storyFNameCtorOrig)return FALSE;__try{g_storyFNameCtorOrig(resolved,name,0);}__except(1){return FALSE;}}
 u64 actual=0;return *resolved&&rd((const u8*)property+0x28,&actual)&&actual==*resolved;
}
static BOOL communitySearchRootFields(void*widget,const void*owner,const void*knownList,void**title,void**non,void**canvasNon){
 *title=*non=*canvasNon=0;
 if(!communitySearchFieldNamed(knownList,&g_communityListFieldName,(const WCHAR*)L"UI_PlayerSearch_List"))return FALSE;
 const u8*field=0;const u8*seen[256]={0};int count=0;BOOL knownSeen=FALSE;
 if(!rd((const u8*)owner+0x50,&field))return FALSE;
 while(field&&count<256){
  for(int i=0;i<count;i++)if(seen[i]==field)return FALSE;
  seen[count++]=field;const void*fieldOwner=0;
  if(!rd(field+0x10,&fieldOwner)||fieldOwner!=owner)return FALSE;
  if(field==knownList)knownSeen=TRUE;
  void**destination=0;
  if(communitySearchFieldNamed(field,&g_communityTitleFieldName,(const WCHAR*)L"TB_title"))destination=title;
  else if(communitySearchFieldNamed(field,&g_communityNonFieldName,(const WCHAR*)L"TB_Non"))destination=non;
  else if(communitySearchFieldNamed(field,&g_communityCanvasNonFieldName,(const WCHAR*)L"CanvasNon"))destination=canvasNon;
  if(destination){
   const void*actualOwner=0;i32 offset=0,size=0;
   if(*destination||!ghostFocusProperty(widget,field,&offset,&actualOwner)||actualOwner!=owner||!rd(field+0x3C,&size)||size!=8||!rd((const u8*)widget+offset,destination))return FALSE;
  }
  if(!rd(field+0x20,&field))return FALSE;
 }
 return !field&&knownSeen&&(*title||(*non&&*canvasNon));
}
static void communitySearchCaptureTextBlock(void*textBlock,WCHAR*out,int cap){
 if(!out||cap<2)return;out[0]=0;
 nativeTextBlockCapture(textBlock,out,cap);
}
static void communitySearchRootFocusObserve(void*widget,const void*frame,void*animation){
 const u8*code=0;const void*node=0;void*instance=0;
 if(!widget||!frame||!animation||!rd((const u8*)frame+0x18,&instance)||instance!=widget||!rd((const u8*)frame+0x10,&node)||
    !communitySearchNamed(node,&g_communityResultUber,(const WCHAR*)L"ExecuteUbergraph_WBP_UI_SearchPlayer_Result")||!rd((const u8*)frame+0x20,&code)||!code)return;
 struct Site{u32 end,call,property,args;BOOL selected;};
 static const Site sites[]={{0x484,0x45F,0x469,0x471,TRUE},{0x4B3,0x48E,0x498,0x4A0,TRUE},
                            {0xBC1,0xB9C,0xBA6,0xBAE,TRUE},{0xEC3,0xE9E,0xEA8,0xEB0,TRUE},{0x101B,0xFF6,0x1000,0x1008,FALSE}};
 static const u8 call[]={0x1C},inst[]={1},listContext[]={0x19,1};
 static const u8 args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 for(int i=0;i<5;i++){
  const Site&t=sites[i];if((u64)code<t.end)continue;const u8*s=code-t.end;
  if(!ghostFocusBytes(s,t.call,call,1)||!ghostFocusBytes(s,t.property-1,inst,1)||!ghostFocusBytes(s,t.args,args,sizeof(args))||
     !ghostFocusBytes(s,0x3A5,listContext,2)||!ghostFocusBytes(s,0x45F,call,1)||!ghostFocusBytes(s,0x48E,call,1))continue;
  const void*animProperty=0,*listProperty=0,*owner=0,*listOwner=0,*nodeOwner=0;void*actualAnimation=0;i32 animOffset=0,listOffset=0,size=0;TArrayRaw script={};
  if(!rd(s+t.property,&animProperty)||!rd(s+0x3A7,&listProperty)||!ghostFocusProperty(widget,animProperty,&animOffset,&owner)||
     !ghostFocusProperty(widget,listProperty,&listOffset,&listOwner)||owner!=listOwner||!communitySearchNamed(owner,&g_communityResultClass,(const WCHAR*)L"WBP_UI_SearchPlayer_Result_C")||
     !rd((const u8*)animProperty+0x3C,&size)||size!=8||!rd((const u8*)listProperty+0x3C,&size)||size!=8||
     !rd((const u8*)widget+animOffset,&actualAnimation)||actualAnimation!=animation||!rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=owner||
     !rd((const u8*)node+0x60,&script)||script.data!=s||script.num!=0x103E||script.max<script.num||script.max>0x10000)continue;
  if(!t.selected){
   AcquireSRWLockExclusive(&g_communitySearchLock);
   if(g_communityResultWidget==widget){g_communityResultWidget=0;g_communityResultPending[0]=0;g_communityResultLastWidget=0;communitySearchResetRowsLocked();}
   ReleaseSRWLockExclusive(&g_communitySearchLock);return;
  }
  void*titleBlock=0,*nonBlock=0,*canvasNon=0;if(!communitySearchRootFields(widget,owner,listProperty,&titleBlock,&nonBlock,&canvasNon))return;
  WCHAR title[768]={0},empty[768]={0},text[1536]={0};communitySearchCaptureTextBlock(titleBlock,title,768);
  BOOL emptyVisible=FALSE;
  if(canvasNon&&communitySearchVerifyTextLayout()&&communitySearchDerivesFrom(canvasNon,&g_communityWidgetClass,(const WCHAR*)L"Widget")){
   u8 visibility=255;__try{visibility=g_communitySearchVisibility(canvasNon);}__except(1){visibility=255;}
   emptyVisible=visibility==0||visibility==3||visibility==4;
   if(emptyVisible&&nonBlock)communitySearchCaptureTextBlock(nonBlock,empty,768);
  }
  if(title[0])extendedAppend(text,1536,title);
  if(empty[0]&&!extendedEqual(title,empty))extendedAppend(text,1536,empty);
  AcquireSRWLockExclusive(&g_communitySearchLock);g_communityResultWidget=widget;
  if(emptyVisible)communitySearchResetRowsLocked();
  if(text[0]&&(g_communityResultLastWidget!=widget||g_communityResultLastGeneration!=g_globalNativeStopGeneration||!extendedEqual(g_communityResultLast,text))){
   if(!extendedEqual(g_communityResultPending,text)){copyW(g_communityResultPending,1536,text);g_communityResultDue=GetTickCount64()+60;}
  }else g_communityResultPending[0]=0;
  ReleaseSRWLockExclusive(&g_communitySearchLock);
  if(g_communitySearchEvents++<32)append("Community search actual result window observed.\r\n");return;
 }
}
static void communitySearchFocusObserve(void*widget,const void*frame,void*animation){
 communitySearchRootFocusObserve(widget,frame,animation);
 BOOL selected=FALSE;i32 index=-1;const void*owner=0;if(!communitySearchFollowFocus(widget,frame,animation,&selected,&index,&owner))return;
 AcquireSRWLockExclusive(&g_communitySearchLock);
 if(selected){
  if(g_communitySearchFocused!=widget||g_communitySearchOwner!=owner){g_communitySearchPending[0]=0;g_communitySearchLastWidget=0;}
  g_communitySearchFocused=widget;g_communitySearchOwner=owner;g_communitySearchIndex=index;communitySearchScheduleLocked();
 }else{
  if(g_communitySearchFocused==widget&&g_communitySearchOwner==owner){g_communitySearchFocused=0;g_communitySearchOwner=0;g_communitySearchIndex=-1;g_communitySearchPending[0]=0;}
  if(g_communitySearchLastWidget==widget)g_communitySearchLastWidget=0;
 }
 ReleaseSRWLockExclusive(&g_communitySearchLock);
 if(selected&&g_communitySearchEvents++<32)append("Community search actual result row focused.\r\n");
}
// Static result captions are captured on the validated opening animation,
// so they do not require a SetTextID call.
static void communitySearchTextObserve(void*,const void*,void*){}
static BOOL communitySearchDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
 WCHAR merged[3072]={0};
 AcquireSRWLockExclusive(&g_communitySearchLock);
 // If both opening caption and selected row are pending, wait for both to
 // settle and speak them together instead of one overwriting the other.
 if((g_communityResultPending[0]&&now<g_communityResultDue)||(g_communitySearchPending[0]&&now<g_communitySearchDue)){ReleaseSRWLockExclusive(&g_communitySearchLock);return FALSE;}
 if(g_communityResultPending[0]&&now>=g_communityResultDue){
  if(g_communityResultWidget&&now-g_communityResultDue<1500){extendedAppend(merged,3072,g_communityResultPending);copyW(g_communityResultLast,1536,g_communityResultPending);g_communityResultLastWidget=g_communityResultWidget;g_communityResultLastGeneration=g_globalNativeStopGeneration;emitted=TRUE;}
  g_communityResultPending[0]=0;
 }
 if(g_communitySearchPending[0]&&now>=g_communitySearchDue){
  if(g_communitySearchFocused&&now-g_communitySearchDue<1500){extendedAppend(merged,3072,g_communitySearchPending);copyW(g_communitySearchLast,1024,g_communitySearchPending);g_communitySearchLastWidget=g_communitySearchFocused;g_communitySearchLastGeneration=g_globalNativeStopGeneration;emitted=TRUE;}
  g_communitySearchPending[0]=0;
 }
 ReleaseSRWLockExclusive(&g_communitySearchLock);if(emitted){copyW(out,cap,merged);g_lastOutputHash=0;}return emitted;
}
static BOOL installCommunitySearchCompletion(){
 if(!communitySearchVerifyTextLayout())append("WARNING: Community search empty-state visibility unavailable; title and row names remain enabled.\r\n");
 append("Community search exact result caption/focus channel ready.\r\n");return g_storyFNameCtorOrig!=0;
}
