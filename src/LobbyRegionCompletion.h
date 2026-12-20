#pragma once
// WBP_UI_LobbySelect_AreaListButton exact Blueprint label and selection paths.
// Actual Map_Find/Conv_NameToString game label is observed at SetTextID.
struct LobbyRegionLabel{void*widget;const void*owner;WCHAR text[512];};
static LobbyRegionLabel g_lobbyRegionLabels[64]={};static ExtendedLock g_lobbyRegionLock={0};
static void*g_lobbyRegionFocused=0,*g_lobbyRegionLastWidget=0;
static const void*g_lobbyRegionFocusOwner=0,*g_lobbyRegionLastOwner=0;
static WCHAR g_lobbyRegionPending[512]={0},g_lobbyRegionLast[512]={0};
static u64 g_lobbyRegionDue=0;static u32 g_lobbyRegionLastGeneration=0;
static unsigned int g_lobbyRegionTextEvents=0,g_lobbyRegionFocusEvents=0;
static BOOL lobbyRegionPointer(void*widget,const void*property,void**value,const void**owner){
 i32 offset=0,size=0;if(!ghostFocusProperty(widget,property,&offset,owner)||!rd((const u8*)property+0x3C,&size)||size!=8)return FALSE;
 return rd((const u8*)widget+offset,value)&&*value;
}
static BOOL lobbyRegionTextSite(void*textBlock,const void*frame,void**widget,const void**owner){
 const u8*code=0;void*instance=0;if(!frame||!rd((const u8*)frame+0x20,&code)||!rd((const u8*)frame+0x18,&instance)||!instance)return FALSE;
 const unsigned int ends[]={0xE6,0x10F},props[]={0xBF,0xE8};
 for(int i=0;i<2;i++){
  if((u64)code<ends[i])continue;const u8*s=code-ends[i];
  const u8 begin[]={0x14,0x00},branch[]={0x07,0x0F,1,0,0},map[]={0x01},convert[]={0x68},member[]={0x01},last[]={0x16};
  if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0x45,branch,5)||!ghostFocusBytes(s,0x29,map,1)||!ghostFocusBytes(s,0xAA,convert,1)||!ghostFocusBytes(s,props[i]-1,member,1)||!ghostFocusBytes(s,ends[i]-1,last,1))continue;
  const void*textProp=0,*mapProp=0,*mapOwner=0,*textOwner=0;void*actual=0;
  if(!rd(s+props[i],&textProp)||!rd(s+0x2A,&mapProp)||!rd((const u8*)mapProp+0x10,&mapOwner)||!lobbyRegionPointer(instance,textProp,&actual,&textOwner)||actual!=textBlock||mapOwner!=textOwner)continue;
  *widget=instance;*owner=textOwner;return TRUE;
 }
 // Initial selection buttons (recommended/friend list/choose region):
 // Set Widget Text ID converts the game FText parameter into this FString.
 const unsigned int firstEnds[]={0x4E,0x77},firstProps[]={0x27,0x50};
 for(int i=0;i<2;i++){
  if((u64)code<firstEnds[i])continue;const u8*s=code-firstEnds[i];
  const u8 begin[]={0x0F},local[]={0x00},convert[]={0x68},ctx[]={0x19,0x01},tail[]={0x04,0x0B,0x53};
  if(!ghostFocusBytes(s,0,begin,1)||!ghostFocusBytes(s,9,local,1)||!ghostFocusBytes(s,0x12,convert,1)||!ghostFocusBytes(s,0x25,ctx,2)||!ghostFocusBytes(s,0x4E,ctx,2)||!ghostFocusBytes(s,0x77,tail,3))continue;
  const void*offProp=0,*onProp=0,*offOwner=0,*onOwner=0;void*offText=0,*onText=0;
  if(!rd(s+0x27,&offProp)||!rd(s+0x50,&onProp)||!lobbyRegionPointer(instance,offProp,&offText,&offOwner)||!lobbyRegionPointer(instance,onProp,&onText,&onOwner)||offOwner!=onOwner||(i==0?offText:onText)!=textBlock)continue;
  *widget=instance;*owner=offOwner;return TRUE;
 }
 // Initial button PreConstruct initializes default TextID directly in its
 // ubergraph; this differs from the dynamic Set Widget Text ID method above.
 const unsigned int initEnds[]={0x7F,0xA8},initProps[]={0x58,0x81};
 for(int i=0;i<2;i++){
  if((u64)code<initEnds[i])continue;const u8*s=code-initEnds[i];
  const u8 begin[]={0x4E,0x00},ctx[]={0x19,0x01},inputOp[]={0x01},end[]={0x16},jump[]={0x06,0x56,0,0,0};
  if(!ghostFocusBytes(s,0,begin,2)||!ghostFocusBytes(s,0x56,ctx,2)||!ghostFocusBytes(s,0x7F,ctx,2)||!ghostFocusBytes(s,0x75,inputOp,1)||!ghostFocusBytes(s,0x9E,inputOp,1)||!ghostFocusBytes(s,0x7E,end,1)||!ghostFocusBytes(s,0xA7,end,1)||!ghostFocusBytes(s,0x107,jump,5))continue;
  const void*offProp=0,*onProp=0,*offOwner=0,*onOwner=0,*inputOff=0,*inputOn=0,*inputOwner=0;void*offText=0,*onText=0;i32 dim=0,size=0;
  if(!rd(s+0x58,&offProp)||!rd(s+0x81,&onProp)||!rd(s+0x76,&inputOff)||!rd(s+0x9F,&inputOn)||inputOff!=inputOn||!rd((const u8*)inputOff+0x10,&inputOwner)||!rd((const u8*)inputOff+0x38,&dim)||dim!=1||!rd((const u8*)inputOff+0x3C,&size)||size!=16||!lobbyRegionPointer(instance,offProp,&offText,&offOwner)||!lobbyRegionPointer(instance,onProp,&onText,&onOwner)||offOwner!=onOwner||offOwner!=inputOwner||(i==0?offText:onText)!=textBlock)continue;
  *widget=instance;*owner=offOwner;return TRUE;
 }
 return FALSE;
}
static void lobbyRegionSchedule(const WCHAR*text){
 if(!text||!text[0])return;
 if(g_lobbyRegionLastWidget==g_lobbyRegionFocused&&g_lobbyRegionLastOwner==g_lobbyRegionFocusOwner&&g_lobbyRegionLastGeneration==g_globalNativeStopGeneration&&extendedEqual(text,g_lobbyRegionLast))return;
 if(!extendedEqual(text,g_lobbyRegionPending)){copyW(g_lobbyRegionPending,512,text);g_lobbyRegionDue=GetTickCount64()+60;}
}
static void lobbyRegionTextObserve(void*textBlock,const void*frame,void*input){
 void*widget=0;const void*owner=0;WCHAR raw[512]={0},text[512]={0};
 if(!lobbyRegionTextSite(textBlock,frame,&widget,&owner)||!input)return;
 FStringRaw supplied={0,0,0};if(!rd((const u8*)input,&supplied)||supplied.num<0||supplied.num>4096||supplied.max<supplied.num||(supplied.num&&!supplied.data))return;
 copyFStringAt((const u8*)input,0,raw,512);optionsResolve(raw,text,512);
 AcquireSRWLockExclusive(&g_lobbyRegionLock);int slot=-1;
 for(int i=0;i<64;i++)if(g_lobbyRegionLabels[i].widget==widget){slot=i;break;}
 if(slot<0)for(int i=0;i<64;i++)if(!g_lobbyRegionLabels[i].widget){slot=i;break;}
 if(slot<0)slot=(int)(((u64)widget>>4)%64);
 LobbyRegionLabel&e=g_lobbyRegionLabels[slot];e.widget=widget;e.owner=owner;copyW(e.text,512,text);
 if(!text[0]){
  if(g_lobbyRegionFocused==widget&&g_lobbyRegionFocusOwner==owner)g_lobbyRegionPending[0]=0;
  if(g_lobbyRegionLastWidget==widget&&g_lobbyRegionLastOwner==owner){g_lobbyRegionLastWidget=0;g_lobbyRegionLastOwner=0;}
 }else if(g_lobbyRegionFocused==widget&&g_lobbyRegionFocusOwner==owner)lobbyRegionSchedule(text);
 if(g_lobbyRegionTextEvents++<24)append("Lobby Region actual displayed label captured.\r\n");
 ReleaseSRWLockExclusive(&g_lobbyRegionLock);
}
static BOOL lobbyRegionFocusSite(void*widget,const void*frame,void*animation,const void**owner,BOOL*selected){
 const u8*code=0;if(!widget||!frame||!animation||!rd((const u8*)frame+0x20,&code)||(u64)code<0x42)return FALSE;
 const u8*s=code-0x42;const u8 call[]={0x1C},instance[]={0x01},stopEnd[]={0x16,0x5F,0x00},argsA[]={0x1E,0,0,0,0,0x1D},argsB[]={0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16,0x04,0x0B,0x53};
 if(!ghostFocusBytes(s,0,call,1)||!ghostFocusBytes(s,9,instance,1)||!ghostFocusBytes(s,0x12,stopEnd,3)||!ghostFocusBytes(s,0x1D,call,1)||!ghostFocusBytes(s,0x26,instance,1)||!ghostFocusBytes(s,0x2F,argsA,6)||!ghostFocusBytes(s,0x39,argsB,12))return FALSE;
 i32 loops=-1;if(!rd(s+0x35,&loops)||(loops!=0&&loops!=1))return FALSE;
 const void*stopProp=0,*animProp=0,*stopOwner=0,*animOwner=0;void*stoppedAnimation=0,*actual=0;
 if(!rd(s+0xA,&stopProp)||!rd(s+0x27,&animProp)||!lobbyRegionPointer(widget,stopProp,&stoppedAnimation,&stopOwner)||!lobbyRegionPointer(widget,animProp,&actual,&animOwner)||stopOwner!=animOwner||actual!=animation||stoppedAnimation==animation)return FALSE;
 *owner=animOwner;*selected=loops==0;return TRUE;
}
static void lobbyRegionFocusObserve(void*widget,const void*frame,void*animation){
 const void*owner=0;BOOL selected=FALSE;if(!lobbyRegionFocusSite(widget,frame,animation,&owner,&selected))return;
 AcquireSRWLockExclusive(&g_lobbyRegionLock);
 if(!selected){
  if(widget==g_lobbyRegionLastWidget&&owner==g_lobbyRegionLastOwner){g_lobbyRegionLastWidget=0;g_lobbyRegionLastOwner=0;}
  if(widget==g_lobbyRegionFocused&&owner==g_lobbyRegionFocusOwner){g_lobbyRegionFocused=0;g_lobbyRegionFocusOwner=0;g_lobbyRegionPending[0]=0;}ReleaseSRWLockExclusive(&g_lobbyRegionLock);return;}
 if(widget!=g_lobbyRegionFocused||owner!=g_lobbyRegionFocusOwner)g_lobbyRegionPending[0]=0;
 g_lobbyRegionFocused=widget;g_lobbyRegionFocusOwner=owner;
 BOOL known=FALSE;for(int i=0;i<64;i++)if(g_lobbyRegionLabels[i].widget==widget&&g_lobbyRegionLabels[i].owner==owner&&g_lobbyRegionLabels[i].text[0]){known=TRUE;lobbyRegionSchedule(g_lobbyRegionLabels[i].text);break;}
 if(known&&g_lobbyRegionFocusEvents++<24)append("Lobby Region actual selected button observed.\r\n");
 ReleaseSRWLockExclusive(&g_lobbyRegionLock);
}
static void lobbyRegionDrain(WCHAR*out,int cap){
 if(!out||cap<2)return;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return;
 AcquireSRWLockExclusive(&g_lobbyRegionLock);
 if(g_lobbyRegionPending[0]&&now>=g_lobbyRegionDue){
  if(now-g_lobbyRegionDue<1500){extendedAppend(out,cap,g_lobbyRegionPending);copyW(g_lobbyRegionLast,512,g_lobbyRegionPending);g_lobbyRegionLastWidget=g_lobbyRegionFocused;g_lobbyRegionLastOwner=g_lobbyRegionFocusOwner;g_lobbyRegionLastGeneration=g_globalNativeStopGeneration;}
  g_lobbyRegionPending[0]=0;
 }
 ReleaseSRWLockExclusive(&g_lobbyRegionLock);
}

