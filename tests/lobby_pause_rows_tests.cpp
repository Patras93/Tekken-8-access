#include "../src/Tekken8UIReader.cpp"

#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0;static WCHAR heard[1600]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static long WINAPI testReader(){return 0;}static long WINAPI sayReader(const WCHAR*s){++spoken;copyW(heard,1600,s);return 0;}static long WINAPI cancelReader(){return 0;}
static void* names(void*out,const WCHAR*s,i32 find){CHECK(find==0);const wchar_t*ns[]={L"WBP_UI_LobbyMenu_Shortcut_Button_C",L"WBP_UI_LobbyMenu_MapGrid_TextButton_C",L"ExecuteUbergraph_WBP_UI_LobbyMenu_Shortcut_Button",L"Setup",L"PlayAnimSelect",L"PlayAnimUnselect",L"ExecuteUbergraph_WBP_UI_LobbyMenu_MapGrid_TextButton",L"WBP_UI_LobbyMenu_HelpList_C"};u64 n=0;for(int i=0;i<8;i++)if(extendedEqual(s,(const WCHAR*)ns[i]))n=11+i;memcpy(out,&n,8);return out;}
static void settle(){processSpeech();g_globalNativeStopFenceUntil=0;g_lobbyPauseRowsDue=GetTickCount64();processSpeech();}
struct Fixture{u8 owner[0x60]={},widget[0x200]={},text[0x40]={},textProp[0x60]={},animProp[0x60]={},node[0x80]={},selectNode[0x80]={},unselectNode[0x80]={},frame[0x80]={},caption[0x200]={},focus[0x200]={};const u8*types[3]={};BOOL grid;
 Fixture(BOOL g):grid(g){put(owner,0x18,(u64)(g?12:11));put(owner,0x38,(i32)2);types[2]=owner+0x30;put(owner,0x30,types);put(widget,0x10,owner);u8*props[]={textProp,animProp};for(int i=0;i<2;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)8);put(props[i],0x4C,(i32)(0x80+i*8));}put(widget,0x80,text);put(widget,0x88,(void*)0xABCD);put(node,0x18,(u64)(g?14:13));put(selectNode,0x18,(u64)(g?17:15));put(unselectNode,0x18,(u64)(g?17:16));put(node,0x20,owner);put(selectNode,0x20,owner);put(unselectNode,0x20,owner);TArrayRaw labelScript={caption,g?0x92:0x156,0x200},focusScript={focus,g?0x159:0x50,0x200};
 put(node,0x60,labelScript);put(selectNode,0x60,focusScript);put(unselectNode,0x60,focusScript);
 focus[0x1D]=focus[0xAD]=focus[0xE6]=0x1C;
 int target=g?0x1D:0xF9,call=g?0x31:0x10D,end=g?0x44:0x120;caption[target-1]=1;put(caption,target,textProp);caption[call]=0x1C;caption[end-1]=0x16;if(g){focus[0xB6]=focus[0xEF]=1;put(focus,0xB7,animProp);put(focus,0xF0,animProp);focus[0xD1]=focus[0x10A]=0x16;}else{focus[0x26]=1;put(focus,0x27,animProp);focus[0x41]=0x16;}}
 void label(const wchar_t*s){put(frame,0x18,widget);put(frame,0x10,node);put(frame,0x20,caption+(grid?0x44:0x120));wchar_t b[512];wcscpy_s(b,s);i32 n=(i32)wcslen(b)+1;FStringRaw f={(WCHAR*)b,n,n};loungeJoinTabTextObserve(text,frame,&f);memset(b,0,sizeof(b));memset(&f,0,sizeof(f));}
 void select(BOOL yes=TRUE,void*anim=(void*)0xABCD){put(frame,0x18,widget);put(frame,0x10,yes?selectNode:unselectNode);put(frame,0x20,focus+(grid?(yes?0xD2:0x10B):0x42));ghostDownloadFocusObserve(widget,frame,anim);}
};
int main(){g_hostTest=testReader;g_hostSpeak=sayReader;g_hostCancel=cancelReader;g_storyFNameCtorOrig=names;Fixture shortcut(FALSE),map(TRUE);shortcut.select();CHECK(g_lobbyPauseRowsFocused==shortcut.widget&&!g_lobbyPauseRowsPending[0]);shortcut.label(L"Lista znajomych");int before=spoken;++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Lista znajomych"));map.label(L"Sala treningowa");before=spoken;map.select();shortcut.select(FALSE);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Sala treningowa"));before=spoken;map.select();settle();CHECK(spoken==before);map.select(FALSE);map.select();settle();CHECK(spoken==before+1);
 before=spoken;shortcut.select();map.select();settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Sala treningowa"));before=spoken;map.label(L"");settle();CHECK(spoken==before&&!g_lobbyPauseRowsPending[0]);map.label(L"WejÄąâ€şcie do salonu");++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"WejÄąâ€şcie do salonu"));
 before=spoken;map.label(L"Przedawnione");g_lobbyPauseRowsDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_lobbyPauseRowsPending[0]);
 before=spoken;shortcut.select(TRUE,(void*)0xBAD);CHECK(g_lobbyPauseRowsFocused==map.widget);put(shortcut.owner,0x18,(u64)99);shortcut.select();CHECK(g_lobbyPauseRowsFocused==map.widget);put(shortcut.owner,0x18,(u64)11);put(shortcut.animProp,0x3C,(i32)4);shortcut.select();CHECK(g_lobbyPauseRowsFocused==map.widget);put(shortcut.animProp,0x3C,(i32)8);settle();CHECK(spoken==before);
 map.select(FALSE);shortcut.select();before=spoken;
 g_lobbyPauseTabFocused=map.widget;copyW(g_lobbyPauseTabPending,512,(const WCHAR*)L"Skróty");
 g_lobbyPauseTabDue=GetTickCount64();g_lobbyPauseRowsDue=GetTickCount64()+1000;
 processSpeech();CHECK(spoken==before);settle();
 CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Skróty. Lista znajomych"));
 shortcut.label(L"Nieaktualne");shortcut.label(L"Lista znajomych");before=spoken;settle();CHECK(spoken==before);
 shortcut.select(FALSE);put(shortcut.selectNode,0x68,(i32)0x4F);shortcut.select();settle();
 CHECK(!g_lobbyPauseRowsFocused&&spoken==before);
 printf("Lobby pause Shortcut/Map full production speech, late text, Stop, owned data and focus: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;}
