#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0;static BOOL namesLoaded=TRUE;static WCHAR heard[2048]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static const WCHAR*W(const wchar_t*s){return (const WCHAR*)s;}
static u64 nameId(const wchar_t*s){return (u64)hashW(W(s))+1;}
static void* names(void*out,const WCHAR*s,i32 find){CHECK(find==0);u64 value=namesLoaded?(u64)hashW(s)+1:0;memcpy(out,&value,8);return out;}
static long WINAPI readerTest(){return 0;}
static long WINAPI readerSpeak(const WCHAR*s){++spoken;copyW(heard,2048,s);return 0;}
static long WINAPI readerCancel(){return 0;}
static void settle(){if(g_globalNativeStopGeneration!=g_globalNativeStopHandledGeneration)processSpeech();g_globalNativeStopFenceUntil=0;g_communitySearchDue=GetTickCount64();processSpeech();}
static void expect(const wchar_t*s,int before){settle();CHECK(spoken==before+1);CHECK(extendedEqual(heard,W(s)));}
// Asset-derived SetPlayerName conversion ends 11B/1EC/272 and Follow row
// hover/unhover ends 39/C1. No cache entry is installed directly by this test.
struct FollowFixture{
 u8 owner[0x80]={},klass[0x80]={},row[0x200]={},other[0x200]={},frame[0x90]={};
 u8 nameNode[0x80]={},focusNode[0x80]={},info[0x60]={},textBlock[0x60]={},index[0x60]={},hover[0x60]={},normal[0x60]={};
 u8 nameScript[0x300]={},focusScript[0xA47]={};const u8*types[3]={};void*animation=(void*)0xCAFE1000ULL;
 FollowFixture(){
  types[2]=owner+0x30;put(owner,0x18,nameId(L"WBP_UI_Lobby_Follow_List_Button_C"));put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);
  put(row,0x10,klass);put(other,0x10,klass);
  u8*props[]={info,textBlock,index,hover,normal};for(int i=0;i<5;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)(i==2?4:8));put(props[i],0x4C,(i32)(0x80+i*8));}
  put(row,0x90,(i32)0);put(other,0x90,(i32)1);put(row,0x98,animation);put(other,0x98,animation);put(row,0xA0,animation);put(other,0xA0,animation);
  put(nameNode,0x18,nameId(L"SetPlayerName"));put(nameNode,0x20,owner);put(focusNode,0x18,nameId(L"ExecuteUbergraph_WBP_UI_Lobby_Follow_List_Button"));put(focusNode,0x20,owner);
  TArrayRaw script={focusScript,0xA47,0xA47};put(focusNode,0x60,script);
  const u8 start[]={0x4C,0x8E,2,0,0,0x0F},context[]={0x4D,0x19,1};memcpy(nameScript,start,6);memcpy(nameScript+0x136,context,3);put(nameScript,0x139,textBlock);
  const int ends[]={0x11B,0x1EC,0x272};for(int end:ends){nameScript[end-28]=0x68;nameScript[end-19]=0x42;nameScript[end-10]=1;put(nameScript,end-9,info);nameScript[end-1]=0x16;}
  focusScript[0x14]=focusScript[0x9C]=0x1C;focusScript[0x1D]=focusScript[0xA5]=focusScript[0x2B6]=1;put(focusScript,0x1E,hover);put(focusScript,0xA6,normal);put(focusScript,0x2B7,index);
  const u8 hoverArgs[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(focusScript+0x26,hoverArgs,19);memcpy(focusScript+0xAE,hoverArgs,19);focusScript[0xB4]=1;
  const u8 hoverJump[]={6,0x0A,0,0,0},normalJump[]={6,0xF7,2,0,0};memcpy(focusScript+0x358,hoverJump,5);memcpy(focusScript+0x353,normalJump,5);
 }
 void caption(void*widget,const wchar_t*s,int end=0x11B){put(frame,0x18,widget);put(frame,0x10,nameNode);put(frame,0x20,nameScript+end);wchar_t buffer[512];wcscpy_s(buffer,s);i32 n=(i32)wcslen(buffer)+1;FStringRaw f={(WCHAR*)buffer,n,n};profileGhostNameObserve(0,frame,&f);memset(buffer,0,sizeof(buffer));memset(&f,0,sizeof(f));}
 void focus(void*widget,BOOL selected=TRUE){put(frame,0x18,widget);put(frame,0x10,focusNode);put(frame,0x20,focusScript+(selected?0x39:0xC1));ghostDownloadFocusObserve(widget,frame,animation);}
};
#ifndef COMMUNITY_FIXTURE_ONLY
int main(){
 g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;FollowFixture f;
 namesLoaded=FALSE;f.focus(f.row);CHECK(!g_communitySearchFocused);namesLoaded=TRUE;
 f.focus(f.row);CHECK(g_communitySearchFocused==f.row&&!g_communitySearchPending[0]);
 f.caption(f.row,L"Player Alpha");CHECK(g_communitySearchPending[0]);int before=spoken;queueSpeech(W(L"Incidental help"));++g_globalNativeStopGeneration;expect(L"1. Player Alpha",before);
 f.caption(f.other,L"Player Beta",0x1EC);before=spoken;f.focus(f.other);f.focus(f.row,FALSE);CHECK(g_communitySearchFocused==f.other);expect(L"2. Player Beta",before);
 // All three displayed-name branches are copied before the native input dies.
 before=spoken;f.caption(f.other,L"Gracz Łukasz",0x272);expect(L"2. Gracz Łukasz",before);
 before=spoken;f.focus(f.other,FALSE);f.focus(f.other);expect(L"2. Gracz Łukasz",before);
 before=spoken;f.focus(f.row);f.focus(f.other);expect(L"2. Gracz Łukasz",before);
 before=spoken;f.focus(f.other);settle();CHECK(spoken==before);
 before=spoken;f.caption(f.other,L"123456");expect(L"2. 123456",before);
 before=spoken;f.caption(f.other,L"TEXT_CUSTOM");expect(L"2. TEXT_CUSTOM",before);
 before=spoken;f.caption(f.other,L"");settle();CHECK(spoken==before&&!g_communitySearchPending[0]);
 before=spoken;f.caption(f.other,L"TEXT_CUSTOM");expect(L"2. TEXT_CUSTOM",before);
 before=spoken;f.caption(f.other,L"Expired result");g_communitySearchDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_communitySearchPending[0]);
 f.caption(f.other,L"Ready result");g_globalNativeStopFenceUntil=GetTickCount64()+1000;g_communitySearchDue=GetTickCount64();before=spoken;processSpeech();CHECK(spoken==before&&g_communitySearchPending[0]);g_globalNativeStopFenceUntil=0;processSpeech();CHECK(spoken==before+1&&extendedEqual(heard,W(L"2. Ready result")));
 // Invalid class/field/script must never retarget focus or borrow another row.
 put(f.owner,0x18,(u64)99);f.focus(f.row);CHECK(g_communitySearchFocused==f.other);put(f.owner,0x18,nameId(L"WBP_UI_Lobby_Follow_List_Button_C"));
 put(f.index,0x3C,(i32)8);f.focus(f.row);CHECK(g_communitySearchFocused==f.other);put(f.index,0x3C,(i32)4);
 f.focusScript[0x14]=0;f.focus(f.row);CHECK(g_communitySearchFocused==f.other);f.focusScript[0x14]=0x1C;
 printf("Community displayed Follow results, real shared callbacks/worker, late names, Stop and ownership: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
#endif
