#pragma once
// Steam build 27234463: WBP_UI_Lobby_ChatList is the actual history row
// shown by Xbox X in a Player Match room. No chat sending or bulk narration.
// PlaySelectAnimation/PlayNormalAnimation: runtime 0x45, PlayAnimation ends
// at 0x42. ConcreateMessage assigns the displayed TB_text via SetText;
// ConstructChatData clears that text before a virtualized row is reused.
struct RoomChatFields{const void*owner;const void*text;};
static RoomChatFields g_roomChatFields[8]={};
static ExtendedLock g_roomChatLock={0};
static u64 g_roomChatClassName=0,g_roomChatSelectName=0,g_roomChatNormalName=0,g_roomChatTextName=0;
static void*g_roomChatFocused=0,*g_roomChatLastWidget=0;
static const void*g_roomChatOwner=0;
static WCHAR g_roomChatPending[2048]={0},g_roomChatLast[2048]={0};
static u64 g_roomChatDue=0;
static u32 g_roomChatLastGeneration=0;
static unsigned int g_roomChatEvents=0;
static BOOL nativeTextBlockCapture(void*textBlock,WCHAR*out,int cap);
static BOOL roomChatNamed(const void*object,u64 expected){u64 value=0;return object&&expected&&rd((const u8*)object+0x18,&value)&&value==expected;}
static BOOL roomChatNames(){
 if(g_roomChatClassName&&g_roomChatSelectName&&g_roomChatNormalName&&g_roomChatTextName)return TRUE;
 if(!g_storyFNameCtorOrig)return FALSE;
 __try{
  g_storyFNameCtorOrig(&g_roomChatClassName,(const WCHAR*)L"WBP_UI_Lobby_ChatList_C",0);
  g_storyFNameCtorOrig(&g_roomChatSelectName,(const WCHAR*)L"PlaySelectAnimation",0);
  g_storyFNameCtorOrig(&g_roomChatNormalName,(const WCHAR*)L"PlayNormalAnimation",0);
  g_storyFNameCtorOrig(&g_roomChatTextName,(const WCHAR*)L"TB_text",0);
 }__except(1){return FALSE;}
 return g_roomChatClassName&&g_roomChatSelectName&&g_roomChatNormalName&&g_roomChatTextName;
}
static BOOL roomChatTextProperty(void*widget,const void*owner,const void*knownAnimation,const void**textProperty){
 AcquireSRWLockExclusive(&g_roomChatLock);
 const void*cached=0;for(int i=0;i<8;i++)if(g_roomChatFields[i].owner==owner){cached=g_roomChatFields[i].text;break;}
 ReleaseSRWLockExclusive(&g_roomChatLock);
 if(cached){*textProperty=cached;return TRUE;}
 // Resolve only this already validated class's own fields. Require the known
 // animation field in the chain before trusting its layout or the TB_text name.
 const u8*field=0;const u8*seen[256]={};int count=0;BOOL containsKnown=FALSE;const void*found=0;
 if(!rd((const u8*)owner+0x50,&field))return FALSE;
 while(field&&count<256){
  for(int i=0;i<count;i++)if(seen[i]==field)return FALSE;
  seen[count++]=field;
  const void*fieldOwner=0;u64 fieldName=0;
  if(!rd(field+0x10,&fieldOwner)||fieldOwner!=owner||!rd(field+0x28,&fieldName))return FALSE;
  if(field==knownAnimation)containsKnown=TRUE;
  if(fieldName==g_roomChatTextName){
   i32 off=0,size=0;const void*checkedOwner=0;
   if(found||!ghostFocusProperty(widget,field,&off,&checkedOwner)||checkedOwner!=owner||!rd(field+0x3C,&size)||size!=8)return FALSE;
   found=field;
  }
  if(!rd(field+0x20,&field))return FALSE;
 }
 if(field||!containsKnown||!found)return FALSE;
 AcquireSRWLockExclusive(&g_roomChatLock);
 int slot=-1;for(int i=0;i<8;i++)if(!g_roomChatFields[i].owner||g_roomChatFields[i].owner==owner){slot=i;break;}
 if(slot>=0){g_roomChatFields[slot].owner=owner;g_roomChatFields[slot].text=found;}
 ReleaseSRWLockExclusive(&g_roomChatLock);
 if(slot<0)return FALSE;*textProperty=found;return TRUE;
}
static BOOL roomChatHistoryFocus(void*widget,const void*frame,void*animation,BOOL*selected,const void**owner){
 if(!widget||!frame||!animation)return FALSE;
 const u8*code=0;const void*node=0;void*instance=0;
 if(!rd((const u8*)frame+0x18,&instance)||instance!=widget||!rd((const u8*)frame+0x10,&node)||!node||
    !rd((const u8*)frame+0x20,&code)||(u64)code<0x42)return FALSE;
 const u8*s=code-0x42;TArrayRaw script={};
 if(!rd((const u8*)node+0x60,&script)||script.data!=s||script.num!=0x45||script.max<script.num||script.max>0x10000||!roomChatNames())return FALSE;
 BOOL active=roomChatNamed(node,g_roomChatSelectName);
 if(!active&&!roomChatNamed(node,g_roomChatNormalName))return FALSE;
 const u8 call[]={0x1C},instanceOp[]={1},end[]={0x16},letObj[]={0x5F,0},tail[]={4,0x0B,0x53};
 const u8 argsSelect[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 const u8 argsNormal[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 if(!ghostFocusBytes(s,0,call,1)||!ghostFocusBytes(s,9,instanceOp,1)||!ghostFocusBytes(s,0x12,end,1)||
    !ghostFocusBytes(s,0x13,letObj,2)||!ghostFocusBytes(s,0x1D,call,1)||!ghostFocusBytes(s,0x26,instanceOp,1)||
    !ghostFocusBytes(s,0x2F,active?argsSelect:argsNormal,19)||!ghostFocusBytes(s,0x42,tail,3))return FALSE;
 const void*animProperty=0,*otherProperty=0,*animOwner=0,*otherOwner=0,*nodeOwner=0;void*actual=0,*other=0;
 i32 off=0,otherOff=0,size=0;
 if(!rd(s+0x27,&animProperty)||!rd(s+0xA,&otherProperty)||
    !ghostFocusProperty(widget,animProperty,&off,&animOwner)||!roomChatNamed(animOwner,g_roomChatClassName)||
    !ghostFocusProperty(widget,otherProperty,&otherOff,&otherOwner)||otherOwner!=animOwner||
    !rd((const u8*)animProperty+0x3C,&size)||size!=8||!rd((const u8*)otherProperty+0x3C,&size)||size!=8||
    !rd((const u8*)node+0x20,&nodeOwner)||nodeOwner!=animOwner||
    !rd((const u8*)widget+off,&actual)||actual!=animation||
    !rd((const u8*)widget+otherOff,&other)||other==animation)return FALSE;
 *selected=active;*owner=animOwner;return TRUE;
}
static void roomChatScheduleLocked(void*widget,const WCHAR*text){
 if(text&&text[0]){
  if(g_roomChatLastWidget!=widget||g_roomChatLastGeneration!=g_globalNativeStopGeneration||!extendedEqual(text,g_roomChatLast)){
   if(!extendedEqual(text,g_roomChatPending)){copyW(g_roomChatPending,2048,text);g_roomChatDue=GetTickCount64()+60;}
  }else g_roomChatPending[0]=0;
 }else{g_roomChatPending[0]=0;g_roomChatLastWidget=0;}
}
// ConcreateMessage: Get Message writes local 63, converted at 14B and
// assigned through local 57 to TB_text.SetText. Never retain the frame.
static void roomChatNameObserve(void*,const void*frame,void*input){
 const u8*node=0,*code=0;void*widget=0;const void*owner=0;
 if(!frame||!input||!rd((const u8*)frame+0x18,&widget)||!widget)return;
 AcquireSRWLockExclusive(&g_roomChatLock);
 if(widget==g_roomChatFocused)owner=g_roomChatOwner;
 ReleaseSRWLockExclusive(&g_roomChatLock);
 if(!owner||!rd((const u8*)frame+0x10,&node)||!node||!rd((const u8*)frame+0x20,&code))return;
 TArrayRaw script={};const void*nodeOwner=0;
 if(!rd(node+0x60,&script)||!script.data||script.num!=0x2DF||script.max<script.num||script.max>0x10000||
    code!=(const u8*)script.data+0x15E||!rd(node+0x20,&nodeOwner)||nodeOwner!=owner)return;
 static u64 messageName=0;
 if(!messageName&&g_storyFNameCtorOrig){__try{g_storyFNameCtorOrig(&messageName,(const WCHAR*)L"ConcreateMessage",0);}__except(1){return;}}
 if(!roomChatNamed(node,messageName)||!roomChatNamed(owner,g_roomChatClassName))return;
 const u8*s=(const u8*)script.data;
 const u8 context[]={0x16,0x19,1},convert[]={0x68},set[]={0x1B},finish[]={0x16,0x19,1};
 if(!ghostFocusBytes(s,0x14B,convert,1)||!ghostFocusBytes(s,0x15D,context,3)||
    !ghostFocusBytes(s,0x174,set,1)||!ghostFocusBytes(s,0x18A,finish,3))return;
 const void*field=0,*fieldOwner=0,*source=0,*arg=0,*dest=0,*value=0;
 i32 offset=0,size=0;u64 fieldName=0;void*block=0;
 if(!rd(s+0x130,&source)||!source||!rd(s+0x155,&arg)||source!=arg||
    !rd(s+0x143,&dest)||!dest||!rd(s+0x182,&value)||dest!=value||
    !rd(s+0x160,&field)||!field||!ghostFocusProperty(widget,field,&offset,&fieldOwner)||fieldOwner!=owner||
    !rd((const u8*)field+0x28,&fieldName)||fieldName!=g_roomChatTextName||
    !rd((const u8*)field+0x3C,&size)||size!=8||!rd((const u8*)widget+offset,&block)||!block)return;
 WCHAR text[2048]={};FStringRaw raw={};
 if(!rd((const u8*)input,&raw)||raw.num<0||raw.max<raw.num||raw.num>4096||(raw.num&&!raw.data))return;
 if(raw.num>1&&!copyFStringAt((const u8*)input,0,text,2048))return;
 AcquireSRWLockExclusive(&g_roomChatLock);
 if(widget==g_roomChatFocused&&owner==g_roomChatOwner)roomChatScheduleLocked(widget,text);
 ReleaseSRWLockExclusive(&g_roomChatLock);
}
static void roomChatFocusObserve(void*widget,const void*frame,void*animation){
 BOOL selected=FALSE;const void*owner=0;if(!roomChatHistoryFocus(widget,frame,animation,&selected,&owner))return;
 if(!selected){
  AcquireSRWLockExclusive(&g_roomChatLock);
  if(g_roomChatFocused==widget&&g_roomChatOwner==owner){g_roomChatFocused=0;g_roomChatOwner=0;g_roomChatPending[0]=0;}
  if(g_roomChatLastWidget==widget)g_roomChatLastWidget=0;
  ReleaseSRWLockExclusive(&g_roomChatLock);return;
 }
 const u8*code=0;const void*known=0,*textProperty=0;WCHAR text[2048]={0};void*textBlock=0;i32 off=0,size=0;const void*fieldOwner=0;
 BOOL valid=rd((const u8*)frame+0x20,&code)&&rd(code-0x42+0x27,&known)&&
  roomChatTextProperty(widget,owner,known,&textProperty)&&ghostFocusProperty(widget,textProperty,&off,&fieldOwner)&&fieldOwner==owner&&
  rd((const u8*)textProperty+0x3C,&size)&&size==8&&rd((const u8*)widget+off,&textBlock)&&textBlock&&
  nativeTextBlockCapture(textBlock,text,2048)&&text[0];
 AcquireSRWLockExclusive(&g_roomChatLock);
 if(g_roomChatFocused!=widget||g_roomChatOwner!=owner){g_roomChatPending[0]=0;g_roomChatLastWidget=0;}
 g_roomChatFocused=widget;g_roomChatOwner=owner;
 roomChatScheduleLocked(widget,valid?text:0);
 ReleaseSRWLockExclusive(&g_roomChatLock);
 if(g_roomChatEvents++<32)logN("Room chat actual focused message captured: ",valid?1:0);
}
static BOOL roomChatDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;BOOL emitted=FALSE;
 AcquireSRWLockExclusive(&g_roomChatLock);
 if(g_roomChatPending[0]&&now>=g_roomChatDue){
  if(g_roomChatFocused&&now-g_roomChatDue<1500){copyW(out,cap,g_roomChatPending);copyW(g_roomChatLast,2048,g_roomChatPending);g_roomChatLastWidget=g_roomChatFocused;g_roomChatLastGeneration=g_globalNativeStopGeneration;emitted=TRUE;}
  g_roomChatPending[0]=0;
 }
 ReleaseSRWLockExclusive(&g_roomChatLock);if(emitted)g_lastOutputHash=0;return emitted;
}
static BOOL installRoomChatHistoryCompletion(){append("Room chat exact selected history text channel ready.\r\n");return g_storyFNameCtorOrig!=0;}
