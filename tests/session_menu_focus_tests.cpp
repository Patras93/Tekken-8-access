#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0,forwarded=0;static WCHAR heard[1600]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static long WINAPI testReader(){return 0;}
static long WINAPI speakReader(const WCHAR*s){++spoken;copyW(heard,1600,s);return 0;}
static long WINAPI cancelReader(){return 0;}
static void consumeSelect(void*,i32,i32,const TArrayRaw*s){++forwarded;if(s&&s->data)memset(s->data,0,s->num);++g_globalNativeStopGeneration;}
static void consumeAction(void*,i32,const FStringRaw*f,u8,u8,u8,u8,u8,u8){if(f)memset((void*)f,0,sizeof(*f));++g_globalNativeStopGeneration;}
static void settle(){processSpeech();g_globalNativeStopFenceUntil=0;g_sessionMenuFocusDue=GetTickCount64();processSpeech();}
static void expect(const WCHAR*t,int before){settle();CHECK(spoken==before+1);if(!extendedEqual(heard,t))wprintf(L"Expected [%ls], heard [%ls]\n",(const wchar_t*)t,(const wchar_t*)heard);CHECK(extendedEqual(heard,t));}
static void localization(){
 static u8 data[4096]={};DataHeader*h=(DataHeader*)data;h->textOff=sizeof(DataHeader);h->textCount=5;h->blobOff=h->textOff+5*sizeof(TextEntry);TextEntry*e=(TextEntry*)(data+h->textOff);u32 p=0;
 const char*keys[]={"TEXT_000_UI_MAINMENU_044","TEXT_000_UI_MAINMENU_045","TEXT_000_UI_MAINMENU_046","TEXT_000_UI_MATCHING_033","TEXT_000_UI_MATCHING_034"};
 const char*labels[]={"Stw\xC3\xB3rz sesj\xC4\x99","Wyszukaj sesj\xC4\x99","Other mode","Stw\xC3\xB3rz sesj\xC4\x99","Wyszukaj sesj\xC4\x99"};
 for(int i=0;i<5;i++){e[i].keyOff=p;strcpy((char*)data+h->blobOff+p,keys[i]);p+=(u32)strlen(keys[i])+1;e[i].plOff=e[i].enOff=p;strcpy((char*)data+h->blobOff+p,labels[i]);p+=(u32)strlen(labels[i])+1;}
 h->blobSize=p;g_hdr=h;g_data=data;g_dataSize=h->blobOff+p;
}
int main(){
 localization();g_hostTest=testReader;g_hostSpeak=speakReader;g_hostCancel=cancelReader;g_origSelect=consumeSelect;
 void*owner=(void*)0x1494;CachedMenu*m=menuForCreate(4);m->valid=1;m->id=4;m->count=2;copyW(m->items[0].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044");copyW(m->items[1].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045");
 u8 states[2]={1,0};TArrayRaw a={states,2,2};int before=spoken;onSelectMenusTap(owner,4,0,&a);++g_globalNativeStopGeneration;expect((const WCHAR*)L"Stw\u00F3rz sesj\u0119",before);CHECK(!states[0]&&!states[1]);
 states[0]=0;states[1]=1;before=spoken;onSelectMenusTap(owner,4,0,&a);queueSpeech((const WCHAR*)L"Unfocused description");++g_globalNativeStopGeneration;expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);CHECK(forwarded==2);
 // Native 05EB9D66 submits the group-local state array and a cumulative
 // placement padding. Player Match group 8 contains only these two rows.
 CachedMenu*child=menuForCreate(8);child->valid=1;child->id=8;child->count=2;
 copyW(child->items[0].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044");
 copyW(child->items[1].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045");
 states[0]=1;states[1]=4;before=spoken;onSelectMenusTap(owner,8,3,&a);
 // Parent callbacks for OtherTier/OtherPart are not focus transitions.
 u8 parentStates[2]={2,3};TArrayRaw parent={parentStates,2,2};onSelectMenusTap((void*)0x3494,4,0,&parent);
 expect((const WCHAR*)L"Stw\u00F3rz sesj\u0119",before);
 states[0]=4;states[1]=1;before=spoken;onSelectMenusTap(owner,8,3,&a);expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);
 CHECK(!states[0]&&!states[1]);
 copyW(child->items[0].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MATCHING_033");
 copyW(child->items[1].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MATCHING_034");
 states[0]=1;states[1]=4;before=spoken;onSelectMenusTap(owner,8,3,&a);expect((const WCHAR*)L"Stw\u00F3rz sesj\u0119",before);
 states[0]=4;states[1]=1;before=spoken;onSelectMenusTap(owner,8,3,&a);expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);
 // Non-session menu groups still retain their existing placement semantics.
 CachedMenu*ordinary=menuForCreate(9);ordinary->valid=1;ordinary->id=9;ordinary->count=2;
 copyW(ordinary->items[0].textId,MAX_TEXT_ID,(const WCHAR*)L"Unresolved non-session label");
 copyW(ordinary->items[1].textId,MAX_TEXT_ID,(const WCHAR*)L"TEXT_000_UI_MAINMENU_046");
 states[0]=1;a.num=1;before=spoken;onSelectMenusTap(owner,9,1,&a);expect((const WCHAR*)L"Other mode",before);a.num=2;
 // The actual label is owned before its native source can be destroyed.
 wchar_t label[80]=L"Stw\u00F3rz sesj\u0119";before=spoken;CHECK(sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044",(WCHAR*)label));memset(label,0,sizeof(label));expect((const WCHAR*)L"Stw\u00F3rz sesj\u0119",before);
 // Rapid navigation settles on the most recent selected action only.
 before=spoken;sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044",(const WCHAR*)L"Stw\u00F3rz sesj\u0119");sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045",(const WCHAR*)L"Wyszukaj sesj\u0119");expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);
 before=spoken;CHECK(sessionMenuDialogFocusObserve(owner,(const WCHAR*)L"Stw\u00F3rz sesj\u0119"));++g_globalNativeStopGeneration;expect((const WCHAR*)L"Stw\u00F3rz sesj\u0119",before);
 // Real dialog callbacks: selection may precede creation of its visible text.
 void*dialog=(void*)0x2494;profileActionResetAll();g_profileActionAdd=consumeAction;
 before=spoken;profileActionSelectObserve(dialog,0);settle();CHECK(spoken==before);
 wchar_t lateLabel[]=L"Wyszukaj sesj\u0119";FStringRaw late={(WCHAR*)lateLabel,15,15};
 profileActionAddTap(dialog,0,&late,1,1,0,0,0,0);CHECK(!late.data);++g_globalNativeStopGeneration;expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);
 before=spoken;profileActionSelectObserve(dialog,0);profileActionClearTap(dialog);settle();CHECK(spoken==before);
 // Other screens keep the legacy channel, and cancel stale parent action text.
 before=spoken;sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045",(const WCHAR*)L"Wyszukaj sesj\u0119");CHECK(!sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_046",(const WCHAR*)L"Other mode"));queueSpeech((const WCHAR*)L"Other mode");expect((const WCHAR*)L"Other mode",before);
 before=spoken;sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045",(const WCHAR*)L"Wyszukaj sesj\u0119");sessionMenuFocusClear(owner);settle();CHECK(spoken==before);
 before=spoken;sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045",(const WCHAR*)L"Wyszukaj sesj\u0119");sessionMenuFocusClear((void*)0x99);expect((const WCHAR*)L"Wyszukaj sesj\u0119",before);
 before=spoken;sessionMenuFocusObserve(owner,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044",(const WCHAR*)L"Stw\u00F3rz sesj\u0119");g_sessionMenuFocusDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_sessionMenuFocusPending[0]);
 printf("Player Match parent actions production worker/native Stop/owned labels/localized matching/scope isolation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}




