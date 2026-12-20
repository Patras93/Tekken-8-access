#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,forwarded=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(const wchar_t*s){i32 n=(i32)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
static void desc(u8*d,const wchar_t*label,const wchar_t*value){memset(d,0,0x58);FStringRaw a=F(label),b=F(value);memcpy(d+8,&a,16);memcpy(d+24,&b,16);}
static void stopSelect(void*,i32){++forwarded;++g_globalNativeStopGeneration;}
static void consumeAdd(void*,const u8*d,i32){++forwarded;memset((void*)d,0,0x58);++g_globalNativeStopGeneration;}
static void consumeValue(void*,i32,const u8*d){++forwarded;memset((void*)d,0,0x58);++g_globalNativeStopGeneration;}
static void consumeSub(void*,const FStringRaw*f){++forwarded;memset((void*)f,0,sizeof(*f));++g_globalNativeStopGeneration;}
static BOOL pending(const wchar_t*s){WCHAR out[1024]={};BOOL ready=takeSpeech(out,1024);CHECK(!ready||g_pendingSpeechStopGeneration==g_globalNativeStopGeneration);g_optionsFocusDue=GetTickCount64();if(optionsFocusDrain(out,1024))ready=TRUE;return ready&&optionsCmpW(out,(const WCHAR*)s)==0;}
int main(){
 void*a=(void*)0x1234,*b=(void*)0x5678;u8 d[0x58];
 g_optionsOrigSelect=stopSelect;g_optionsOrigAddItem=consumeAdd;g_optionsOrigSetValue=consumeValue;g_optionsOrigSelectSub=stopSelect;g_optionsOrigAddSub=consumeSub;
 optionsReset(a);optionsSelectTap(a,0);desc(d,L"Graphics",L"High");optionsAddItemTap(a,d,1);CHECK(!d[8]);CHECK(pending(L"Graphics, High"));
 optionsSelectTap(a,0);CHECK(pending(L"Graphics, High"));optionsSelectTap(a,0);CHECK(pending(L"Graphics, High"));
 desc(d,L"",L"Low");optionsSetValueTap(a,0,d);CHECK(pending(L"Graphics, Low"));
 optionsReset(b);desc(d,L"Audio",L"80");optionsAddItemTap(b,d,1);CHECK(!pending(L"Audio, 80"));optionsSelectTap(b,0);CHECK(pending(L"Audio, 80"));optionsSelectTap(a,0);CHECK(pending(L"Graphics, Low"));
 optionsClearSub(a);optionsSelectSubTap(a,0);FStringRaw f=F(L"Stereo");optionsAddSubTap(a,&f);CHECK(!f.data);CHECK(pending(L"Stereo"));optionsSelectSubTap(a,0);CHECK(pending(L"Stereo"));
 optionsReset(a);optionsSelectTap(a,0);CHECK(!pending(L"Graphics, Low"));desc(d,L"Display",L"Windowed");optionsAddItemTap(a,d,1);CHECK(pending(L"Display, Windowed"));
 optionsSelectTap(a,-1);optionsSelectTap(a,OPTIONS_ROWS);CHECK(!pending(L"Display, Windowed"));
 g_optionsOrigSetText=consumeSub;f=F(L"Display settings");optionsSetTextTap(a,&f);CHECK(!f.data);CHECK(pending(L"Display settings"));
 // Legacy pre-Stop payloads are erased, while the deferred focus is retained.
 // The full worker and backend lifecycle is tested in options_outer_stop_tests.
 optionsSpeakRow(a,0);++g_globalNativeStopGeneration;globalNativeStopDrain();WCHAR out[1024]={};CHECK(!takeSpeech(out,1024));g_optionsFocusDue=GetTickCount64();CHECK(optionsFocusDrain(out,1024));CHECK(optionsCmpW(out,(const WCHAR*)L"Display, Windowed")==0);
 optionsSelectTap(a,0);globalNativeStopDrain();g_optionsFocusDue=GetTickCount64();CHECK(optionsFocusDrain(out,1024));CHECK(optionsCmpW(out,(const WCHAR*)L"Display, Windowed")==0);g_globalNativeStopFenceUntil=0;CHECK(!globalNativeStopFenceDrain(out,1024,TRUE));CHECK(out[0]);
 // Adjacent settings menus use the same Stop lifecycle. Cache the real
 // label events, then verify each focus wrapper publishes after native Stop.
 g_bmOrigMenu1Hover=stopSelect;g_bmOrigMenu2Hover=stopSelect;
 f=F(L"Button mapping");bmSetMenu1Tap(a,1,0,&f,1);bmMenu1HoverTap(a,1);CHECK(pending(L"Button mapping"));
 f=F(L"Left punch");bmSetMenu2Tap(a,2,&f,0);bmMenu2HoverTap(a,2);CHECK(pending(L"Left punch"));
 g_bmOrigSetTitle=consumeSub;f=F(L"Configure buttons");bmSetTitleTap(a,&f);CHECK(!f.data);CHECK(pending(L"Configure buttons"));
 g_csOrigSetCurrentTab=stopSelect;g_csOrigSetCursorIndex=stopSelect;
 f=F(L"Controller one");csSetTabNameTextTap(a,1,&f,1);csSetCurrentTabTap(a,1);CHECK(pending(L"Controller one"));
 f=F(L"Vibration");csSetNameTextTap(a,2,&f,1);csSetCursorIndexTap(a,2);CHECK(pending(L"Vibration"));
 CHECK(forwarded>=15);printf("Options production callbacks: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
