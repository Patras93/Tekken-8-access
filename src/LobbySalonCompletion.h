#pragma once
// Actual WBP_UI_LobbySelect_LobbyListButton displayed lounge name and condition.
// No record layout guesses: exact converted string + game SetTextID condition.
struct LobbySalonRow{void*widget;const void*owner;i32 index;WCHAR name[512],condition[256];};
static LobbySalonRow g_lobbySalonRows[64]={};static ExtendedLock g_lobbySalonLock={0};
static void*g_lobbySalonFocused=0,*g_lobbySalonLastWidget=0;static const void*g_lobbySalonFocusedOwner=0,*g_lobbySalonLastOwner=0;
static WCHAR g_lobbySalonPending[896]={0},g_lobbySalonLast[896]={0};static u64 g_lobbySalonDue=0;static u32 g_lobbySalonLastGeneration=0;
static unsigned int g_lobbySalonTextEvents=0,g_lobbySalonFocusEvents=0,g_lobbySalonConditionEvents=0;
static BOOL lobbySalonIndex(void*widget,const void*property,i32*index,const void**owner){
 i32 off=0,size=0;if(!ghostFocusProperty(widget,property,&off,owner)||!rd((const u8*)property+0x3C,&size)||size!=4||!rd((const u8*)widget+off,index)||*index<0||*index>4096)return FALSE;return TRUE;
}
static BOOL lobbySalonWidgetSite(const void*frame,u32 end,void**widget,const void**owner,i32*index,const u8**script){
 const u8*code=0;void*instance=0;if(!frame||!rd((const u8*)frame+0x20,&code)||(u64)code<end||!rd((const u8*)frame+0x18,&instance)||!instance)return FALSE;
 const u8*s=code-end;const u8 begin[]={0x0F},inst[]={0x01},math[]={0x68},last[]={0x16};
 if(!ghostFocusBytes(s,0,begin,1)||!ghostFocusBytes(s,9,inst,1)||!ghostFocusBytes(s,0x5A,inst,1)||!ghostFocusBytes(s,0xB4,math,1)||!ghostFocusBytes(s,0xBD,inst,1)||!ghostFocusBytes(s,0xC6,last,1))return FALSE;
 // The new game has one TB_name, set through SetRawText(FText,false),
 // replacing the old duplicated OFF/ON caption blocks. Keep the same proven
 // LoungeName conversion, but validate the current setter and its owner.
 const u8 context[]={0x19,0x01},rawCall[]={0x1C},local[]={0},rawEnd[]={0x28,0x16};
 if(!ghostFocusBytes(s,0xC7,context,2)||!ghostFocusBytes(s,0xDD,rawCall,1)||!ghostFocusBytes(s,0xE6,local,1)||!ghostFocusBytes(s,0xEF,rawEnd,2))return FALSE;
 const void*indexProp=0,*nameProp=0,*textProp=0;const void*indexOwner=0,*nameOwner=0,*textOwner=0;void*textBlock=0;i32 dim=0,size=0;
 if(!rd(s+0xA,&indexProp)||!rd(s+0xBE,&nameProp)||!rd(s+0xC9,&textProp)||!lobbySalonIndex(instance,indexProp,index,&indexOwner)||!rd((const u8*)nameProp+0x10,&nameOwner)||nameOwner!=indexOwner||!rd((const u8*)nameProp+0x38,&dim)||dim!=1||!rd((const u8*)nameProp+0x3C,&size)||size!=16||!lobbyRegionPointer(instance,textProp,&textBlock,&textOwner)||textOwner!=indexOwner)return FALSE;
 *widget=instance;*owner=indexOwner;if(script)*script=s;return TRUE;
}
static LobbySalonRow* lobbySalonRow(void*widget,const void*owner,i32 index){
 int slot=-1;for(int i=0;i<64;i++)if(g_lobbySalonRows[i].widget==widget){slot=i;break;}
 if(slot<0)for(int i=0;i<64;i++)if(!g_lobbySalonRows[i].widget){slot=i;break;}
 if(slot<0)slot=(int)(((u64)widget>>4)%64);LobbySalonRow*r=&g_lobbySalonRows[slot];
 if(r->widget!=widget||r->owner!=owner||r->index!=index){r->name[0]=r->condition[0]=0;}r->widget=widget;r->owner=owner;r->index=index;return r;
}
static void lobbySalonSchedule(){
 for(int i=0;i<64;i++){
  const LobbySalonRow&r=g_lobbySalonRows[i];if(r.widget!=g_lobbySalonFocused||r.owner!=g_lobbySalonFocusedOwner||!r.name[0])continue;
  WCHAR text[896]={0};copyW(text,896,r.name);if(r.condition[0])extendedAppend(text,896,r.condition);
  if(g_lobbySalonLastWidget==r.widget&&g_lobbySalonLastOwner==r.owner&&g_lobbySalonLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_lobbySalonLast))return;
  if(!extendedEqual(text,g_lobbySalonPending)){copyW(g_lobbySalonPending,896,text);g_lobbySalonDue=GetTickCount64()+60;}return;
 }
}
static void lobbySalonNameObserve(void*,const void*frame,void*input){
 void*widget=0;const void*owner=0;i32 index=-1;WCHAR raw[512]={0},text[512]={0};
 if(!lobbySalonWidgetSite(frame,0xC7,&widget,&owner,&index,0)||!input)return;
 FStringRaw supplied={0,0,0};if(!rd((const u8*)input,&supplied)||supplied.num<0||supplied.num>4096||supplied.max<supplied.num||(supplied.num&&!supplied.data))return;
 copyFStringAt((const u8*)input,0,raw,512);optionsResolve(raw,text,512);
 AcquireSRWLockExclusive(&g_lobbySalonLock);LobbySalonRow*r=lobbySalonRow(widget,owner,index);copyW(r->name,512,text);r->condition[0]=0;
 if(!text[0]){if(g_lobbySalonFocused==widget&&g_lobbySalonFocusedOwner==owner)g_lobbySalonPending[0]=0;if(g_lobbySalonLastWidget==widget&&g_lobbySalonLastOwner==owner){g_lobbySalonLastWidget=0;g_lobbySalonLastOwner=0;}}
 else if(g_lobbySalonFocused==widget&&g_lobbySalonFocusedOwner==owner)lobbySalonSchedule();
 if(g_lobbySalonTextEvents++<24)logSigned("Lobby Salon actual displayed name captured index: ",index);
 ReleaseSRWLockExclusive(&g_lobbySalonLock);
}
static void lobbySalonConditionObserve(void*textBlock,const void*frame,void*input){
 void*widget=0;const void*owner=0;i32 index=-1;const u8*s=0;WCHAR raw[256]={0},text[256]={0};
 if(!lobbySalonWidgetSite(frame,0x169,&widget,&owner,&index,&s)||!input)return;
 const u8 context[]={0x19,0x01},call[]={0x1C},last[]={0x16};const void*property=0;const void*textOwner=0;void*actual=0;
 if(!ghostFocusBytes(s,0x140,context,2)||!ghostFocusBytes(s,0x156,call,1)||!ghostFocusBytes(s,0x168,last,1)||!rd(s+0x142,&property)||!lobbyRegionPointer(widget,property,&actual,&textOwner)||actual!=textBlock||textOwner!=owner)return;
 FStringRaw supplied={0,0,0};if(!rd((const u8*)input,&supplied)||supplied.num<0||supplied.num>4096||supplied.max<supplied.num||(supplied.num&&!supplied.data))return;
 copyFStringAt((const u8*)input,0,raw,256);optionsResolve(raw,text,256);
 AcquireSRWLockExclusive(&g_lobbySalonLock);LobbySalonRow*r=lobbySalonRow(widget,owner,index);copyW(r->condition,256,text);
 if(widget==g_lobbySalonFocused&&owner==g_lobbySalonFocusedOwner)lobbySalonSchedule();
 if(g_lobbySalonConditionEvents++<24)logSigned("Lobby Salon actual condition captured index: ",index);
 ReleaseSRWLockExclusive(&g_lobbySalonLock);
}
static BOOL lobbySalonFocusSite(void*widget,const void*frame,void*animation,const void**owner,i32*index,BOOL*selected){
 const u8*code=0;if(!widget||!frame||!animation||!rd((const u8*)frame+0x20,&code))return FALSE;
 const u32 ends[]={0x9B,0xFA},calls[]={0x76,0xD5},props[]={0x80,0xDF},args[]={0x88,0xE7};
 for(int i=0;i<2;i++){
  if((u64)code<ends[i])continue;const u8*s=code-ends[i];const u8 start[]={0x4E,0x00},inst[]={0x01},call[]={0x1C},end[]={0x16},argHead[]={0x1E,0,0,0,0,0x1D},argTail[]={0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  if(!ghostFocusBytes(s,0,start,2)||!ghostFocusBytes(s,0x39,inst,1)||!ghostFocusBytes(s,calls[i],call,1)||!ghostFocusBytes(s,props[i]-1,inst,1)||!ghostFocusBytes(s,args[i],argHead,6)||!ghostFocusBytes(s,args[i]+10,argTail,9)||!ghostFocusBytes(s,ends[i]-1,end,1))continue;
  i32 loops=-1;if(!rd(s+args[i]+6,&loops)||loops!=i)continue;
  const void*indexProp=0,*animationProp=0,*indexOwner=0,*animOwner=0;void*actual=0;
  if(!rd(s+0x3A,&indexProp)||!rd(s+props[i],&animationProp)||!lobbySalonIndex(widget,indexProp,index,&indexOwner)||!lobbyRegionPointer(widget,animationProp,&actual,&animOwner)||animOwner!=indexOwner||actual!=animation)continue;
  *owner=animOwner;*selected=i==0;return TRUE;
 }
 return FALSE;
}
static void lobbySalonFocusObserve(void*widget,const void*frame,void*animation){
 const void*owner=0;i32 index=-1;BOOL selected=FALSE;if(!lobbySalonFocusSite(widget,frame,animation,&owner,&index,&selected))return;
 AcquireSRWLockExclusive(&g_lobbySalonLock);
 if(!selected){if(widget==g_lobbySalonLastWidget&&owner==g_lobbySalonLastOwner){g_lobbySalonLastWidget=0;g_lobbySalonLastOwner=0;}if(widget==g_lobbySalonFocused&&owner==g_lobbySalonFocusedOwner){g_lobbySalonFocused=0;g_lobbySalonFocusedOwner=0;g_lobbySalonPending[0]=0;}ReleaseSRWLockExclusive(&g_lobbySalonLock);return;}
 if(widget!=g_lobbySalonFocused||owner!=g_lobbySalonFocusedOwner)g_lobbySalonPending[0]=0;
 g_lobbySalonFocused=widget;g_lobbySalonFocusedOwner=owner;lobbySalonSchedule();
 if(g_lobbySalonFocusEvents++<24)logSigned("Lobby Salon actual selected row index: ",index);
 ReleaseSRWLockExclusive(&g_lobbySalonLock);
}
static void lobbySalonDrain(WCHAR*out,int cap){
 if(!out||cap<2)return;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return;
 AcquireSRWLockExclusive(&g_lobbySalonLock);
 if(g_lobbySalonPending[0]&&now>=g_lobbySalonDue){if(now-g_lobbySalonDue<1500){extendedAppend(out,cap,g_lobbySalonPending);copyW(g_lobbySalonLast,896,g_lobbySalonPending);g_lobbySalonLastWidget=g_lobbySalonFocused;g_lobbySalonLastOwner=g_lobbySalonFocusedOwner;g_lobbySalonLastGeneration=g_globalNativeStopGeneration;}g_lobbySalonPending[0]=0;}
 ReleaseSRWLockExclusive(&g_lobbySalonLock);
}
