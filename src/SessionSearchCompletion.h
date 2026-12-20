#pragma once
// Actual WBP_UI_PM_SessionList_Button displayed room and host text.
// SetRawText/SetTextID capture exact game output; no opaque row-struct guesses.
struct SessionSearchRow{void*widget;const void*owner;WCHAR text[3][512];};
static SessionSearchRow g_sessionSearchRows[64]={};static ExtendedLock g_sessionSearchLock={0};
static void*g_sessionSearchFocused=0,*g_sessionSearchLastWidget=0;static const void*g_sessionSearchFocusOwner=0,*g_sessionSearchLastOwner=0;
static WCHAR g_sessionSearchPending[1536]={0},g_sessionSearchLast[1536]={0};static u64 g_sessionSearchDue=0;static u32 g_sessionSearchLastGeneration=0;
static unsigned int g_sessionSearchTextEvents=0,g_sessionSearchFocusEvents=0;
static BOOL sessionSearchTextSite(void*textBlock,const void*frame,BOOL key,void**widget,const void**owner,i32*part){
 const u8*code=0;void*instance=0;if(!frame||!rd((const u8*)frame+0x20,&code)||!rd((const u8*)frame+0x18,&instance)||!instance)return FALSE;
 struct Site{u32 end,property;u8 kind,part;};
 const Site sites[]={
  {0x81,0x50,0,0},{0x49,0x19,1,0}, // SetSessionName
  {0xC8,0x97,3,1},{0x100,0xCF,3,1},{0x138,0x107,3,1}, // SetHostName
  {0x120,0xD9,4,1},{0x1E6,0x19F,4,1},{0x272,0x22B,4,1},{0x224,0x1ED,5,1} // SetName
 };
 for(int i=0;i<9;i++){
  const Site&t=sites[i];if((key&&(t.kind!=1&&t.kind!=5))||(!key&&(t.kind==1||t.kind==5))||(u64)code<t.end)continue;
  const u8*s=code-t.end;const u8 inst[]={0x01},end[]={0x16};
  if(!ghostFocusBytes(s,t.property-1,inst,1)||!ghostFocusBytes(s,t.end-1,end,1))continue;
  if(t.kind<=1){const u8 begin[]={0x07,0x4E,0,0,0,0x42},ctx[]={0x19,0x01},tail[]={0x04,0x0B,0x53};
   if(!ghostFocusBytes(s,0,begin,6)||!ghostFocusBytes(s,0x17,ctx,2)||!ghostFocusBytes(s,0x4E,ctx,2)||!ghostFocusBytes(s,0x81,tail,3))continue;
   const void*a=0,*b=0;if(!rd(s+0x19,&a)||!rd(s+0x50,&b)||a!=b)continue;
  }else if(t.kind==2){const u8 begin[]={0x19,0x01},tail[]={0x04,0x0B,0x53};if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0x59,tail,3))continue;
  }else{const u8 begin[]={0x14,0x00},math[]={0x68},tail[]={0x04,0x0B,0x53};
   if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0xA,math,1)||!ghostFocusBytes(s,t.kind==3?0x138:0x272,tail,3))continue;
   if(t.kind>=4){const u8 currentData[]={0x19,0x01};if(!ghostFocusBytes(s,0x13,currentData,2))continue;}
  }
  const void*property=0,*actualOwner=0;void*actual=0;if(!rd(s+t.property,&property)||!lobbyRegionPointer(instance,property,&actual,&actualOwner)||actual!=textBlock)continue;
  *widget=instance;*owner=actualOwner;*part=(i32)t.part;return TRUE;
 }
 return FALSE;
}
static SessionSearchRow* sessionSearchRow(void*widget,const void*owner){
 int slot=-1;for(int i=0;i<64;i++)if(g_sessionSearchRows[i].widget==widget){slot=i;break;}
 if(slot<0)for(int i=0;i<64;i++)if(!g_sessionSearchRows[i].widget){slot=i;break;}
 if(slot<0)slot=(int)(((u64)widget>>4)%64);SessionSearchRow*r=&g_sessionSearchRows[slot];
 if(r->widget!=widget||r->owner!=owner)for(int i=0;i<3;i++)r->text[i][0]=0;
 r->widget=widget;r->owner=owner;return r;
}
static void sessionSearchSchedule(){
 for(int i=0;i<64;i++){
  const SessionSearchRow&r=g_sessionSearchRows[i];if(r.widget!=g_sessionSearchFocused||r.owner!=g_sessionSearchFocusOwner)continue;
  WCHAR out[1536]={0};for(int j=0;j<3;j++)if(r.text[j][0]){BOOL same=FALSE;for(int k=0;k<j;k++)if(extendedEqual(r.text[k],r.text[j]))same=TRUE;if(!same)extendedAppend(out,1536,r.text[j]);}
  if(!out[0]){g_sessionSearchPending[0]=0;g_sessionSearchLastWidget=0;g_sessionSearchLastOwner=0;return;}
  if(r.widget==g_sessionSearchLastWidget&&r.owner==g_sessionSearchLastOwner&&g_sessionSearchLastGeneration==g_globalNativeStopGeneration&&extendedEqual(out,g_sessionSearchLast))return;
  if(!extendedEqual(out,g_sessionSearchPending)){copyW(g_sessionSearchPending,1536,out);g_sessionSearchDue=GetTickCount64()+60;}return;
 }
}
static void sessionSearchTextObserve(void*textBlock,const void*frame,void*input,BOOL key){
 void*widget=0;const void*owner=0;i32 part=-1;WCHAR raw[512]={0},text[512]={0};
 if(!sessionSearchTextSite(textBlock,frame,key,&widget,&owner,&part)||!input)return;
 FStringRaw supplied={0,0,0};if(!rd((const u8*)input,&supplied)||supplied.num<0||supplied.num>4096||supplied.max<supplied.num||(supplied.num>0&&!supplied.data))return;
 copyFStringAt((const u8*)input,0,raw,512);if(key)optionsResolve(raw,text,512);else copyW(text,512,raw);
 AcquireSRWLockExclusive(&g_sessionSearchLock);SessionSearchRow*r=sessionSearchRow(widget,owner);copyW(r->text[part],512,text);
 if(widget==g_sessionSearchFocused&&owner==g_sessionSearchFocusOwner)sessionSearchSchedule();
 if(g_sessionSearchTextEvents++<32)logSigned("Session Search actual displayed field captured: ",part);
 ReleaseSRWLockExclusive(&g_sessionSearchLock);
}
static void sessionSearchRawTextObserve(void*textBlock,const void*frame,void*input){sessionSearchTextObserve(textBlock,frame,input,FALSE);}
static void sessionSearchKeyTextObserve(void*textBlock,const void*frame,void*input){sessionSearchTextObserve(textBlock,frame,input,TRUE);}
static BOOL sessionSearchFocusSite(void*widget,const void*frame,void*animation,const void**owner,BOOL*selected){
 const u8*code=0;if(!widget||!frame||!animation||!rd((const u8*)frame+0x20,&code)||(u64)code<0x110)return FALSE;
 const u8*s=code-0x110;const u8 begin[]={0x14,0x00},stop[]={0x1C},play[]={0x1C},sw[]={0x69,2,0,0xF9,0,0,0},inst[]={0x01},tail[]={0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16,0x04,0x0B,0x53};
 if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0x30,stop,1)||!ghostFocusBytes(s,0xBB,play,1)||!ghostFocusBytes(s,0xC4,sw,7)||!ghostFocusBytes(s,0xD9,inst,1)||!ghostFocusBytes(s,0xE7,inst,1)||!ghostFocusBytes(s,0x107,tail,12))return FALSE;
 const void*hoverProp=0,*normalProp=0,*hoverOwner=0,*normalOwner=0;void*hover=0,*normal=0;
 if(!rd(s+0xE8,&hoverProp)||!rd(s+0xDA,&normalProp)||!lobbyRegionPointer(widget,hoverProp,&hover,&hoverOwner)||!lobbyRegionPointer(widget,normalProp,&normal,&normalOwner)||hoverOwner!=normalOwner||hover==normal)return FALSE;
 if(animation!=hover&&animation!=normal)return FALSE;*owner=hoverOwner;*selected=animation==hover;return TRUE;
}
static void sessionSearchFocusObserve(void*widget,const void*frame,void*animation){
 const void*owner=0;BOOL selected=FALSE;if(!sessionSearchFocusSite(widget,frame,animation,&owner,&selected))return;
 AcquireSRWLockExclusive(&g_sessionSearchLock);
 if(!selected){if(widget==g_sessionSearchLastWidget&&owner==g_sessionSearchLastOwner){g_sessionSearchLastWidget=0;g_sessionSearchLastOwner=0;}if(widget==g_sessionSearchFocused&&owner==g_sessionSearchFocusOwner){g_sessionSearchFocused=0;g_sessionSearchFocusOwner=0;g_sessionSearchPending[0]=0;}ReleaseSRWLockExclusive(&g_sessionSearchLock);return;}
 if(widget!=g_sessionSearchFocused||owner!=g_sessionSearchFocusOwner)g_sessionSearchPending[0]=0;
 g_sessionSearchFocused=widget;g_sessionSearchFocusOwner=owner;sessionSearchSchedule();
 if(g_sessionSearchFocusEvents++<32)append("Session Search actual selected result observed.\r\n");
 ReleaseSRWLockExclusive(&g_sessionSearchLock);
}
static void sessionSearchBeginList(i32 count){
 AcquireSRWLockExclusive(&g_sessionSearchLock);
 for(int i=0;i<64;i++){g_sessionSearchRows[i].widget=0;g_sessionSearchRows[i].owner=0;for(int j=0;j<3;j++)g_sessionSearchRows[i].text[j][0]=0;}
 g_sessionSearchFocused=g_sessionSearchLastWidget=0;g_sessionSearchFocusOwner=g_sessionSearchLastOwner=0;g_sessionSearchPending[0]=g_sessionSearchLast[0]=0;
 ReleaseSRWLockExclusive(&g_sessionSearchLock);logSigned("Session Search native results count: ",count);
}
static void sessionSearchDrain(WCHAR*out,int cap){
 if(!out||cap<2)return;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return;
 AcquireSRWLockExclusive(&g_sessionSearchLock);
 if(g_sessionSearchPending[0]&&now>=g_sessionSearchDue){if(now-g_sessionSearchDue<1500){extendedAppend(out,cap,g_sessionSearchPending);copyW(g_sessionSearchLast,1536,g_sessionSearchPending);g_sessionSearchLastWidget=g_sessionSearchFocused;g_sessionSearchLastOwner=g_sessionSearchFocusOwner;g_sessionSearchLastGeneration=g_globalNativeStopGeneration;}g_sessionSearchPending[0]=0;}
 ReleaseSRWLockExclusive(&g_sessionSearchLock);
}
static BOOL installSessionSearchCompletion(){
 const u64 site=0x02C56B45ULL,target=0x02EA4EA0ULL;static const u8 bytes[]={0xE8,0x56,0xE3,0x24,0x00};
 if(!verifyCall(g_moduleBase+site,bytes,g_moduleBase+target))return FALSE;
 u8*relay=allocRelayPageNear(g_moduleBase+site);if(!relay)return FALSE;
 unsigned int size=ghostFocusEmitRelay(relay,(const void*)&sessionSearchRawTextObserve,g_moduleBase+target);DWORD old=0;
 if(size>0x1000||!rel32Fits(g_moduleBase+site+5,relay)||!FlushInstructionCache(GetCurrentProcess(),relay,size)||!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return FALSE;}
 if(!patchCall(g_moduleBase+site,relay))return FALSE;
 append("Session Search results installed: actual displayed fields, selected row and refresh reset.\r\n");return TRUE;
}
