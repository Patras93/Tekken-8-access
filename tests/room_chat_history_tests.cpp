#define COMMUNITY_FIXTURE_ONLY
#include "community_search_tests.cpp"
static FStringRaw* chatConvert(FStringRaw*out,const void*text){const WCHAR*s=0;memcpy(&s,text,8);i32 n=s?(i32)wlen16(s)+1:0;*out={(WCHAR*)s,n,n};return out;}
struct ChatFixture{
 u8 owner[0x80]={},row[0x200]={},other[0x200]={},node[0x80]={},frame[0x90]={},script[0x45]={},props[3][0x60]={},text[0x340]={},otherText[0x340]={},classes[4][0x60]={};const u8*types[3]={},*chain[4]={};void*hover=(void*)0xCAFE2000ULL,*normal=(void*)0xCAFE3000ULL;
 ChatFixture(){
  types[2]=owner+0x30;put(owner,0x18,nameId(L"WBP_UI_Lobby_ChatList_C"));put(owner,0x38,(i32)2);put(owner,0x30,types);put(owner,0x50,props[0]);put(row,0x10,owner);put(other,0x10,owner);
  const wchar_t*labels[]={L"Anim_Select",L"Anim_Normal",L"TB_text"};for(int i=0;i<3;i++){put(props[i],0x10,owner);put(props[i],0x28,nameId(labels[i]));put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)8);put(props[i],0x4C,(i32)(0x80+i*8));if(i<2)put(props[i],0x20,props[i+1]);}
  put(row,0x80,hover);put(row,0x88,normal);put(row,0x90,text);put(other,0x80,hover);put(other,0x88,normal);put(other,0x90,otherText);
  const wchar_t*labels2[]={L"Object",L"Widget",L"TextLayoutWidget",L"TextBlock"};for(int i=0;i<4;i++){chain[i]=classes[i]+0x30;put(classes[i],0x18,nameId(labels2[i]));put(classes[i],0x38,(i32)i);put(classes[i],0x30,chain);}put(text,0x10,classes[3]);put(otherText,0x10,classes[3]);
  put(node,0x20,owner);TArrayRaw a={script,0x45,0x45};put(node,0x60,a);script[0]=script[0x1D]=0x1C;script[9]=script[0x26]=1;script[0x12]=0x16;script[0x13]=0x5F;script[0x42]=4;script[0x43]=0x0B;script[0x44]=0x53;
  const u8 args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(script+0x2F,args,19);
 }
 void late(u8*object,const wchar_t*message,BOOL wrong=FALSE){
  u8 body[0x2DF]={},fn[0x80]={},f[0x90]={};TArrayRaw a={body,0x2DF,0x2DF};
  put(fn,0x18,nameId(L"ConcreateMessage"));put(fn,0x20,owner);put(fn,0x60,a);
  put(f,0x10,fn);put(f,0x18,object);put(f,0x20,body+0x15E);
  body[0x14B]=0x68;body[0x15D]=body[0x18A]=0x16;body[0x15E]=body[0x18B]=0x19;
  body[0x15F]=body[0x18C]=1;body[0x174]=0x1B;
  put(body,0x130,props[0]);put(body,0x155,props[0]);put(body,0x143,props[1]);put(body,0x182,props[1]);put(body,0x160,props[wrong?0:2]);
  wchar_t buf[100];wcscpy_s(buf,message);i32 len=(i32)wcslen(buf)+1;FStringRaw input={(WCHAR*)buf,len,len};
  profileGhostNameObserve(0,f,&input);memset(buf,0,sizeof(buf));
 }
 void caption(u8*object,const wchar_t*s){put(object==row?text:otherText,0x170,W(s));}
 void focus(u8*object,BOOL selected=TRUE){put(node,0x18,nameId(selected?L"PlaySelectAnimation":L"PlayNormalAnimation"));put(script,0xA,props[selected?1:0]);put(script,0x27,props[selected?0:1]);script[0x35]=selected?0:1;put(frame,0x18,object);put(frame,0x10,node);put(frame,0x20,script+0x42);ghostDownloadFocusObserve(object,frame,selected?hover:normal);}
};
static void chatSettle(){if(g_globalNativeStopGeneration!=g_globalNativeStopHandledGeneration)processSpeech();g_globalNativeStopFenceUntil=0;g_roomChatDue=GetTickCount64();processSpeech();}
static void chatExpect(const wchar_t*s,int before){chatSettle();CHECK(spoken==before+1&&extendedEqual(heard,W(s)));}
int main(){g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;g_nativeTextBlockReaderReady=TRUE;g_onlineStructFTextToString=chatConvert;g_unrealStringFree=0;ChatFixture f;
 f.focus(f.row);CHECK(g_roomChatFocused==f.row&&!g_roomChatPending[0]);
 int prior=spoken;f.late(f.other,L"Not focused");f.late(f.row,L"Not TB_text",TRUE);chatSettle();CHECK(spoken==prior);
 f.late(f.row,L"Late message");chatExpect(L"Late message",prior);
 prior=spoken;f.late(f.row,L"Stale");f.late(f.row,L"");chatSettle();CHECK(spoken==prior);
 f.focus(f.row,FALSE);f.late(f.row,L"Closed");chatSettle();CHECK(spoken==prior);
 wchar_t transient[]=L"Alice";f.caption(f.row,transient);f.focus(f.row);memset(transient,0,sizeof(transient));int before=spoken;queueSpeech(W(L"Old help"));++g_globalNativeStopGeneration;chatExpect(L"Alice",before);
 before=spoken;f.caption(f.row,L"Alice");f.focus(f.row);chatSettle();CHECK(spoken==before);
 f.caption(f.row,L"Bob");f.focus(f.row);CHECK(g_roomChatPending[0]);f.caption(f.row,L"Alice");f.focus(f.row);chatSettle();CHECK(spoken==before&&!g_roomChatPending[0]);
 f.caption(f.other,L"Second message");f.focus(f.other);f.focus(f.row,FALSE);chatExpect(L"Second message",before);
 before=spoken;f.focus(f.row);chatExpect(L"Alice",before);before=spoken;f.focus(f.row,FALSE);f.focus(f.row);chatExpect(L"Alice",before);
 before=spoken;f.caption(f.row,L"Queued stale");f.focus(f.row);f.caption(f.row,L"");f.focus(f.row);chatSettle();CHECK(spoken==before&&!g_roomChatPending[0]);f.caption(f.row,L"Alice");f.focus(f.row);chatExpect(L"Alice",before);
 before=spoken;f.caption(f.row,L"Expired");f.focus(f.row);g_roomChatDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_roomChatPending[0]);
 f.caption(f.row,L"Fence message");f.focus(f.row);g_roomChatDue=GetTickCount64();g_globalNativeStopFenceUntil=GetTickCount64()+1000;processSpeech();CHECK(spoken==before&&g_roomChatPending[0]);g_globalNativeStopFenceUntil=0;processSpeech();CHECK(spoken==before+1&&extendedEqual(heard,W(L"Fence message")));
 before=spoken;f.caption(f.other,L"Wrong class");put(f.owner,0x18,nameId(L"WBP_UI_GenericDialog_C"));f.focus(f.other);chatSettle();CHECK(spoken==before&&g_roomChatFocused==f.row);put(f.owner,0x18,nameId(L"WBP_UI_Lobby_ChatList_C"));f.script[0x13]=0;f.focus(f.other);CHECK(g_roomChatFocused==f.row);
 printf("Room X actual chat history shared focus, native text ownership, Stop, rapid selection, empty and stale guards: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;}
