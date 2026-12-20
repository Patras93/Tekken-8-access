#include "../src/Tekken8UIReader.cpp"
#include "../src/PauseMenuCompletion.h"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0,lookupCalls=0;static BOOL loaded=FALSE;static WCHAR heard[1600]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static long WINAPI testReader(){return 0;}
static long WINAPI speakReader(const WCHAR*s){++spoken;copyW(heard,1600,s);return 0;}
static long WINAPI cancelReader(){return 0;}
static void* names(void*out,const WCHAR*s,i32 find){++lookupCalls;CHECK(find==0);u64 n=0;if(loaded){if(extendedEqual(s,(const WCHAR*)L"WBP_UI_Pause_MenuButton_C"))n=11;else if(extendedEqual(s,(const WCHAR*)L"SetTitle"))n=12;else if(extendedEqual(s,(const WCHAR*)L"SetSub"))n=13;else n=14;}memcpy(out,&n,8);return out;}
static void settle(){processSpeech();g_globalNativeStopFenceUntil=0;g_pauseMenuDue=GetTickCount64();processSpeech();}
struct Fixture{
 u8 owner[0x60]={},klass[0x60]={},row[0x200]={},other[0x200]={},frame[0x80]={},titleNode[0x40]={},subNode[0x40]={},focusNode[0x40]={},off[0x60]={},on[0x60]={},selected[0x60]={},textScript[0x60]={},animScript[0x240]={};const u8*types[3]={};
 Fixture(){types[2]=owner+0x30;put(owner,0x38,(i32)2);put(owner,0x18,(u64)11);put(klass,0x38,(i32)2);put(klass,0x30,types);put(row,0x10,klass);put(other,0x10,klass);u8*props[]={off,on,selected};for(int i=0;i<3;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)(i==2?1:8));put(props[i],0x4C,(i32)(0x80+i*8));}put(row,0x80,(void*)0x2222);put(row,0x88,(void*)0x3333);put(other,0x80,(void*)0x2222);put(other,0x88,(void*)0x3333);
 put(titleNode,0x18,(u64)12);put(subNode,0x18,(u64)13);put(focusNode,0x18,(u64)14);put(titleNode,0x20,owner);put(subNode,0x20,owner);put(focusNode,0x20,owner);put(frame,0x18,row);
 textScript[0]=textScript[0x29]=0x19;textScript[1]=textScript[0x2A]=1;put(textScript,2,off);put(textScript,0x2B,on);textScript[0x16]=textScript[0x3F]=0x1C;textScript[0x28]=textScript[0x51]=0x16;textScript[0x52]=4;textScript[0x53]=0x0B;textScript[0x54]=0x53;
 animScript[0]=0x4C;animScript[0xF]=animScript[0x117]=0x14;animScript[0x10]=animScript[0x118]=1;put(animScript,0x119,selected);animScript[0xF2]=animScript[0x178]=0x1C;
 const u8 args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(animScript+0x104,args,19);memcpy(animScript+0x18A,args,19);animScript[0x190]=1;
 }
 void text(void*r,const wchar_t*s,BOOL sub=FALSE){put(frame,0x18,r);put(frame,0x10,sub?subNode:titleNode);put(frame,0x20,textScript+0x29);wchar_t buffer[512];wcscpy_s(buffer,s);i32 n=(i32)wcslen(buffer)+1;FStringRaw f={(WCHAR*)buffer,n,n};pauseMenuTextObserve((void*)0x2222,frame,&f);memset(buffer,0,sizeof(buffer));memset(&f,0,sizeof(f));}
 void focus(void*r,BOOL yes=TRUE){put(frame,0x18,r);put(frame,0x10,focusNode);put(frame,0x20,animScript+(yes?0x117:0x19D));pauseMenuFocusObserve(r,frame,(void*)0x4444);}
};
int main(){g_hostTest=testReader;g_hostSpeak=speakReader;g_hostCancel=cancelReader;g_storyFNameCtorOrig=names;Fixture f;f.focus(f.row);CHECK(!g_pauseMenuFocused&&lookupCalls==4);loaded=TRUE;f.focus(f.row);CHECK(g_pauseMenuFocused==f.row&&lookupCalls==8);CHECK(!g_pauseMenuPending[0]);f.text(f.row,L"Resume");f.text(f.row,L"Continue battle",TRUE);int before=spoken;++g_globalNativeStopGeneration;queueSpeech((const WCHAR*)L"Other help");settle();CHECK(spoken==before+1);CHECK(extendedEqual(heard,(const WCHAR*)L"Resume, Continue battle"));
 before=spoken;f.text(f.other,L"Exit");f.focus(f.other);f.focus(f.row,FALSE);CHECK(g_pauseMenuFocused==f.other);++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Exit"));
 before=spoken;f.focus(f.other,FALSE);f.focus(f.other);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Exit"));
 before=spoken;f.focus(f.row);f.focus(f.other);settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Exit"));
 before=spoken;f.focus(f.other);settle();CHECK(spoken==before);
 before=spoken;f.focus(f.row);f.text(f.row,L"");f.text(f.row,L"",TRUE);settle();CHECK(spoken==before&&!g_pauseMenuPending[0]);
 before=spoken;f.text(f.row,L"Resume");f.text(f.row,L"Resume",TRUE);++g_globalNativeStopGeneration;settle();CHECK(spoken==before+1&&extendedEqual(heard,(const WCHAR*)L"Resume"));
 before=spoken;f.text(f.row,L"Expired label");g_pauseMenuDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_pauseMenuPending[0]);
 f.text(f.row,L"");f.text(f.row,L"",TRUE);
 // Same function name on a different class must not capture or focus.
 put(f.owner,0x18,(u64)99);f.text(f.other,L"Wrong owner");f.focus(f.other);CHECK(g_pauseMenuFocused==f.row);put(f.owner,0x18,(u64)11);
 // Exact script/property guards reject unrelated callbacks.
 put(f.selected,0x3C,(i32)8);f.focus(f.other);CHECK(g_pauseMenuFocused==f.row);put(f.selected,0x3C,(i32)1);f.textScript[0x28]=0;f.text(f.row,L"Wrong script");CHECK(!g_pauseMenuPending[0]);f.textScript[0x28]=0x16;
 printf("Pause menu production worker late text, native Stop, owned labels, focus/reentry and class guards: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;}



