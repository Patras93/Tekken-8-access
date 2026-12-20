#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0;
static WCHAR heard[1024]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static long WINAPI readerTest(){return 0;}
static long WINAPI readerSpeak(const WCHAR*s){++spoken;copyW(heard,1024,s);return 0;}
static long WINAPI readerCancel(){return 0;}
static FStringRaw str(const wchar_t*s){i32 n=(i32)wlen16((WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
static FStringRaw* convert(FStringRaw*out,const void*text){const wchar_t*s=0;memcpy(&s,text,sizeof(s));*out=s?str(s):FStringRaw{0,0,0};return out;}
static void cursorNative(void*,i32){++g_globalNativeStopGeneration;}
static void rowsNative(void*,i32,const TArrayRaw*a,i32){memset(a->data,0,a->num*0x88);}
static void submit(void*owner,int first,const wchar_t*name,int total=10000){u8 r[0x88]={};FStringRaw id=str(L"028030230719075838");memcpy(r+0x18,&id,sizeof(id));memcpy(r+0x30,&name,sizeof(name));TArrayRaw a={r,1,1};rankSubmitRowsTap(owner,first,&a,total);CHECK(r[0x30]==0);}
static void settle(BOOL missing=FALSE){processSpeech();g_globalNativeStopFenceUntil=0;g_rankFocusDue=GetTickCount64();if(missing)g_rankFocusWaitUntil=0;processSpeech();}
static void expect(const wchar_t*s){CHECK(rankEq(heard,(WCHAR*)s));}
int main(){
 g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;
 g_rankCursorOrig=cursorNative;g_rankSubmitRowsOrig=rowsNative;g_onlineStructFTextToString=convert;g_unrealStringFree=0;
 void*owner=(void*)0x1234;rankReset(owner);
 submit(owner,1,L"Alice");submit(owner,51,L"Bob");
 // Many cursor events, native outer Stop events, and generic HUD text all occur
 // before the worker runs. Only the final row should reach the backend.
 rankCursorTap(owner,0);++g_globalNativeStopGeneration;rankCursorTap(owner,50);++g_globalNativeStopGeneration;
 queueSpeech((WCHAR*)L"Unfocused ranking heading");int before=spoken;settle();CHECK(spoken==before+1);expect(L"51 of 10000. Bob");
 // Late unrelated and out-of-order pages must not remove the current nickname.
 submit(owner,1,L"Alice updated");CHECK(!g_rankFocusPending);before=spoken;settle();CHECK(spoken==before);
 rankCursorTap(owner,0);++g_globalNativeStopGeneration;settle();expect(L"1 of 10000. Alice updated");
 rankCursorTap(owner,50);++g_globalNativeStopGeneration;settle();expect(L"51 of 10000. Bob");
 // Missing name waits briefly. A later response supplies the final selected
 // nickname, even if another page arrives before that response.
 rankCursorTap(owner,80);++g_globalNativeStopGeneration;before=spoken;settle();CHECK(spoken==before);CHECK(g_rankFocusPending);
 submit(owner,1,L"Alice latest");CHECK(g_rankFocusPending);submit(owner,81,L"Late player");settle();CHECK(spoken==before+1);expect(L"81 of 10000. Late player");
 // Overlapping empty names clear the matching row only; never use CosmosId.
 submit(owner,81,L"");before=spoken;settle(TRUE);CHECK(spoken==before+1);expect(L"81 of 10000");
 rankCursorTap(owner,50);++g_globalNativeStopGeneration;settle();expect(L"51 of 10000. Bob");
 // Numeric user nicknames remain valid literal text.
 submit(owner,51,L"123456");settle();expect(L"51 of 10000. 123456");
 // A delayed page must not revive ranking speech while the filter owns focus.
 g_rankCursorOrig=0; // Return to the same cursor with no new Stop generation.
 copyW(g_rankMenuRows[0],1024,(WCHAR*)L"Character filter");rankMenuCursorTap(owner,0);
 submit(owner,51,L"Updated during filter");before=spoken;settle();CHECK(spoken==before+1);expect(L"Character filter");CHECK(!g_rankFocusPending);
 rankCursorTap(owner,50);settle();expect(L"51 of 10000. Updated during filter");
 copyW(g_rankFilterValues[0],512,(WCHAR*)L"All characters");g_rankFilterCount=1;rankSubCursorTap(owner,0);
 submit(owner,51,L"Updated during chooser");before=spoken;settle();CHECK(spoken==before+1);expect(L"All characters");CHECK(!g_rankFocusPending);
 rankCursorTap(owner,50);settle();expect(L"51 of 10000. Updated during chooser");g_rankCursorOrig=cursorNative;
 // Reset and owner changes cancel pending announcements and old cache contents.
 rankCursorTap(owner,0);rankClearTap(owner);before=spoken;settle(TRUE);CHECK(spoken==before);
 submit((void*)0x5678,1,L"New owner",1);CHECK(g_rankCursor==-1);rankCursorTap((void*)0x5678,0);settle();expect(L"1 of 1. New owner");
 // A shrinking result cannot resurrect a name outside the new range.
 rankDataNumTap((void*)0x5678,0);CHECK(g_rankCursor==-1);before=spoken;settle(TRUE);CHECK(spoken==before);
 printf("Ranking fast cursor, incremental pages and native Stop production worker: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
