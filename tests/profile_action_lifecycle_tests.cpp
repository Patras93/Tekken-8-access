#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,forwarded=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16((const WCHAR*)s)+1,(i32)wlen16((const WCHAR*)s)+1};return f;}
static void consume(const FStringRaw*f){if(f)memset((void*)f,0,sizeof(*f));}
static void addNative(void*,const FStringRaw*f,u8){++forwarded;consume(f);++g_globalNativeStopGeneration;}
static void cursorNative(void*,i32){++forwarded;++g_globalNativeStopGeneration;}
static void currentNative(void*,const FStringRaw*a,const FStringRaw*b,i32){++forwarded;consume(a);consume(b);++g_globalNativeStopGeneration;}
static void commandNative(void*,const FStringRaw*f){++forwarded;consume(f);++g_globalNativeStopGeneration;}
static void expect(const wchar_t*text){WCHAR out[2048]={0};globalNativeStopDrain();CHECK(takeSpeech(out,2048));CHECK(extendedEqual(out,(const WCHAR*)text));}
static void silent(){WCHAR out[2048]={0};if(takeSpeech(out,2048)){printf("unexpected speech first=%u gen=%u\n",out[0],g_globalNativeStopGeneration);CHECK(FALSE);}}
int main(){
    g_speechSeq=g_speechConsumed=0;g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;
    g_loungeAddButtonOrig=addNative;g_loungeCursorOrig=cursorNative;g_loungeCurrentOrig=currentNative;g_loungeAddCommandOrig=commandNative;
    void*owner=(void*)0x1884;void*other=(void*)0x1885;
    loungeClearButtonTap(owner);loungeCursorTap(owner,0);silent();
    FStringRaw first=F(L"Download Ghost");loungeAddButtonTap(owner,&first,1);CHECK(!first.data);expect(L"Download Ghost");
    loungeCursorTap(owner,0);expect(L"Download Ghost");g_loungeCursorOrig=0;loungeCursorTap(owner,0);silent();g_loungeCursorOrig=cursorNative;
    FStringRaw second=F(L"View profile");loungeAddButtonTap(owner,&second,1);expect(L"Download Ghost");loungeCursorTap(owner,1);expect(L"View profile");
    loungeCursorTap(other,0);silent();CHECK(g_loungeButtonOwner==other);CHECK(!g_loungeButtons[0][0]);
    loungeCursorTap(owner,-1);silent();loungeCursorTap(owner,128);silent();
    loungeClearButtonTap(owner);loungeCursorTap(owner,1);silent();
    first=F(L"New player action");loungeAddButtonTap(owner,&first,1);silent();second=F(L"Follow player");loungeAddButtonTap(owner,&second,1);expect(L"Follow player");
    loungeClearButtonTap(other);CHECK(!g_loungeButtons[0][0]);loungeCursorTap(other,0);silent();first=F(L"Other profile");loungeAddButtonTap(other,&first,1);expect(L"Other profile");
    // Native setters destroy the input: capture must happen before forwarding.
    FStringRaw a=F(L"Current profile"),b=F(L"Platform Steam");loungeCurrentTap(other,&a,&b,3);CHECK(!a.data&&!b.data);
    BOOL found=FALSE;for(int i=0;i<64;i++)if(g_extendedEntries[i].pending&&g_extendedEntries[i].text[0])found=TRUE;CHECK(found);
    a=F(L"Download Ghost command");loungeAddCommandTap(other,&a);CHECK(!a.data);
    found=FALSE;for(int i=0;i<64;i++)if(g_extendedEntries[i].pending&&extendedEqual(g_extendedEntries[i].text,(const WCHAR*)L"Download Ghost command"))found=TRUE;CHECK(found);
    CHECK(forwarded>=12);
    printf("Profile actions late text, stop recovery, consumed buffers, bounds and owner reentry: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}





