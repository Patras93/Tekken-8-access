#include "../src/Tekken8UIReader.cpp"
#include "../src/LobbyPauseTabsCompletion.h"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0;static WCHAR heard[1600]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static long WINAPI readerTest(){return 0;}static long WINAPI readerSay(const WCHAR*s){++spoken;copyW(heard,1600,s);return 0;}static long WINAPI readerCancel(){return 0;}
static void* names(void*out,const WCHAR*s,i32 find){CHECK(find==0);u64 n=0;if(extendedEqual(s,(const WCHAR*)L"WBP_UI_TabMenu_C"))n=11;else if(extendedEqual(s,(const WCHAR*)L"WBP_UI_LobbyMenu_C"))n=12;else if(extendedEqual(s,(const WCHAR*)L"WBP_UI_TabButton_Text_C"))n=13;else if(extendedEqual(s,(const WCHAR*)L"ExecuteUbergraph_WBP_UI_TabMenu"))n=14;else if(extendedEqual(s,(const WCHAR*)L"Play Hover"))n=15;else if(extendedEqual(s,(const WCHAR*)L"Play Unhover"))n=16;memcpy(out,&n,8);return out;}
static void settle(){processSpeech();g_globalNativeStopFenceUntil=0;g_lobbyPauseTabDue=GetTickCount64();processSpeech();}
struct Fixture{
 u8 menuClass[0x60]={},rootClass[0x60]={},buttonClass[0x60]={},menu[0x200]={},root[0x100]={},button[0x200]={},other[0x200]={},textA[0x50]={},textB[0x50]={},parentProp[0x60]={},titleProp[0x60]={},animProp[0x60]={},node[0x40]={},hover[0x40]={},unhover[0x40]={},frame[0x80]={},caption[0x700]={},focus[0x100]={};const u8*menuTypes[3]={},*buttonTypes[3]={};
 Fixture(){put(menuClass,0x18,(u64)11);put(rootClass,0x18,(u64)12);put(buttonClass,0x18,(u64)13);menuTypes[2]=menuClass+0x30;buttonTypes[2]=buttonClass+0x30;put(menuClass,0x38,(i32)2);put(buttonClass,0x38,(i32)2);put(menuClass,0x30,menuTypes);put(buttonClass,0x30,buttonTypes);put(menu,0x10,menuClass);put(root,0x10,rootClass);put(button,0x10,buttonClass);put(other,0x10,buttonClass);
 u8*props[]={parentProp,titleProp,animProp};for(int i=0;i<3;i++){put(props[i],0x10,i?buttonClass:menuClass);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)8);put(props[i],0x4C,(i32)(i==2?0x88:0x80));}put(menu,0x80,root);put(button,0x80,textA);put(other,0x80,textB);put(button,0x88,(void*)0xABCD);put(other,0x88,(void*)0xABCD);put(node,0x18,(u64)14);put(node,0x20,menuClass);put(hover,0x18,(u64)15);put(unhover,0x18,(u64)16);put(hover,0x20,buttonClass);put(unhover,0x20,buttonClass);
 caption[0]=0x4C;caption[0xF]=caption[0x6DD]=caption[0x6DE]=0x19;caption[0x10]=caption[0x6F4]=1;put(caption,0x11,parentProp);put(caption,0x6F5,titleProp);caption[0x709]=0x1C;caption[0x712]=0;caption[0x71B]=0x16;focus[0]=0x4C;focus[5]=0x14;focus[6]=1;focus[0x59]=0x1C;focus[0x62]=1;put(focus,0x63,animProp);const u8 args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(focus+0x6B,args,19);}
 void text(void*t,const wchar_t*s){put(frame,0x18,menu);put(frame,0x10,node);put(frame,0x20,caption+0x71C);wchar_t b[512];wcscpy_s(b,s);i32 n=(i32)wcslen(b)+1;FStringRaw raw={(WCHAR*)b,n,n};lobbyPauseTabsTextObserve(t,frame,&raw);memset(b,0,sizeof(b));memset(&raw,0,sizeof(raw));}
 void select(void*b,BOOL yes=TRUE,void*anim=(void*)0xABCD){put(frame,0x18,b);put(frame,0x10,yes?hover:unhover);put(frame,0x20,focus+0x7E);lobbyPauseTabsFocusObserve(b,frame,anim);}
};
int main(){g_hostTest=readerTest;g_hostSpeak=readerSay;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;Fixture f;
 put(f.menu,0x80,(void*)0);f.text(f.textA,L"Salon");f.text(f.textB,L"Społeczność");f.select(f.button);CHECK(!g_lobbyPauseTabFocused);put(f.menu,0x80,f.root);f.select(f.button);int before=spoken;++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Salon"));
 before=spoken;f.select(f.other);f.select(f.button,FALSE);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Społeczność"));
 before=spoken;f.select(f.other);settle();CHECK(spoken==before);f.select(f.other,FALSE);f.select(f.other);settle();CHECK(spoken==before+1);
 before=spoken;f.select(f.button);f.select(f.other);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Społeczność"));
 before=spoken;f.text(f.textB,L"");settle();CHECK(spoken==before&&!g_lobbyPauseTabPending[0]);f.text(f.textB,L"Znajomi");++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Znajomi"));
 before=spoken;f.text(f.textB,L"Przedawnione");g_lobbyPauseTabDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_lobbyPauseTabPending[0]);
 f.select(f.other,FALSE);f.select(f.button);before=spoken;g_globalNativeStopFenceUntil=GetTickCount64()+1000;g_lobbyPauseTabDue=GetTickCount64();WCHAR out[512]={};CHECK(!lobbyPauseTabsDrain(out,512)&&!out[0]&&g_lobbyPauseTabPending[0]);g_globalNativeStopFenceUntil=0;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Salon"));
 // Lobby ownership is required: identical shared TabMenu elsewhere is ignored.
 before=spoken;put(f.rootClass,0x18,(u64)99);f.text(f.textA,L"Other screen");put(f.rootClass,0x18,(u64)12);f.select(f.button,FALSE);f.select(f.button);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Salon"));
 before=spoken;f.select(f.other,TRUE,(void*)0xBAD);CHECK(g_lobbyPauseTabFocused==f.button);put(f.animProp,0x3C,(i32)4);f.select(f.other);CHECK(g_lobbyPauseTabFocused==f.button);put(f.animProp,0x3C,(i32)8);f.focus[0x59]=0;f.select(f.other);CHECK(g_lobbyPauseTabFocused==f.button);f.focus[0x59]=0x1C;settle();CHECK(spoken==before);
 printf("Lobby pause tabs production worker, owned text, Stop, latest focus, reentry and scope: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;}

