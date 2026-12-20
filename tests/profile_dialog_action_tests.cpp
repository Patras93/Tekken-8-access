#include "../src/Tekken8UIReader.cpp"
#include "../src/ProfileActionCompletion.h"
#include <stdio.h>
#include <string.h>
static int failures=0,calls=0;static u8 received[6];
static int sharedCalls=0;static BOOL openArgsGood=FALSE;
static void sharedNative(void*,i32){++sharedCalls;++g_globalNativeStopGeneration;}
typedef u64(*Open11)(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
static u64 openNative(u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j,u64 k){openArgsGood=a==1&&b==2&&c==3&&d==4&&e==5&&f==6&&g==7&&h==8&&i==9&&j==10&&k==11;return 0x1122334455667788ULL;}
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16((const WCHAR*)s)+1,(i32)wlen16((const WCHAR*)s)+1};return f;}
static void nativeUpdate(void*,i32,const FStringRaw*text,u8 a,u8 b,u8 c,u8 d,u8 e,u8 f){++calls;received[0]=a;received[1]=b;received[2]=c;received[3]=d;received[4]=e;received[5]=f;memset((void*)text,0,sizeof(*text));++g_globalNativeStopGeneration;}
static void expect(const wchar_t*text){WCHAR out[2048]={0};globalNativeStopDrain();CHECK(takeSpeech(out,2048));CHECK(extendedEqual(out,(const WCHAR*)text));}
static void silent(){WCHAR out[2048]={0};CHECK(!takeSpeech(out,2048));}
static void update(void*owner,int id,const wchar_t*name){FStringRaw f=F(name);profileActionAddTap(owner,id,&f,0x81,2,3,4,5,0xA6);CHECK(!f.data);CHECK(received[0]==0x81&&received[1]==2&&received[2]==3&&received[3]==4&&received[4]==5&&received[5]==0xA6);}
int main(){
    void*owner=(void*)0x18841;void*other=(void*)0x18842;g_speechSeq=g_speechConsumed=0;g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;g_profileActionAdd=nativeUpdate;
    CHECK(profileActionSelectObserve(owner,0));silent();update(owner,0,L"Download Ghost");expect(L"Download Ghost");
    CHECK(profileActionSelectObserve(owner,0));silent();++g_globalNativeStopGeneration;CHECK(profileActionSelectObserve(owner,0));expect(L"Download Ghost");
    update(owner,1,L"Follow player");expect(L"Download Ghost");CHECK(profileActionSelectObserve(owner,1));expect(L"Follow player");
    CHECK(profileActionSelectObserve(other,1));silent();update(other,1,L"Other player action");expect(L"Other player action");
    CHECK(profileActionSelectObserve(owner,1));expect(L"Follow player");
    CHECK(profileActionSelectObserve(owner,-1));silent();CHECK(profileActionSelectObserve(owner,128));silent();
    profileActionClearTap(owner);CHECK(profileActionSelectObserve(owner,1));silent();update(owner,0,L"Reopened action");silent();update(owner,1,L"New player Download Ghost");expect(L"New player Download Ghost");
    update(owner,1,L"");silent();CHECK(profileActionSelectObserve(owner,1));silent();
    profileActionOpenObserve(0,0,0);CHECK(g_profileActionOpenPending);CHECK(profileActionSelectObserve(owner,0));silent();update(owner,0,L"Fresh dialog Download Ghost");expect(L"Fresh dialog Download Ghost");CHECK(calls==7);
    g_storyTournamentItemValid[0]=1;copyW(g_storyTournamentItems[0],512,(const WCHAR*)L"Wrong unrelated Story label");
    g_storyTournamentSelectOrig=sharedNative;g_storyTournamentDecideOrig=sharedNative;
    storyTournamentSelectTap(owner,0);expect(L"Fresh dialog Download Ghost");storyTournamentDecideTap(owner,0);expect(L"Fresh dialog Download Ghost");CHECK(sharedCalls==2);
    // Execute the actual reset relay with eleven arguments, including seven
    // stack arguments. Its observer marks the next actual dialog for reset.
    u8*relay=(u8*)VirtualAlloc(0,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);CHECK(relay!=0);
    if(relay){unsigned int size=ghostFocusEmitRelay(relay,(const void*)&profileActionOpenObserve,(const void*)&openNative);FlushInstructionCache(GetCurrentProcess(),relay,size);u64 result=((Open11)relay)(1,2,3,4,5,6,7,8,9,10,11);CHECK(openArgsGood&&result==0x1122334455667788ULL);CHECK(g_profileActionOpenPending);VirtualFree(relay,0,MEM_RELEASE);}
    void*child=(void*)0x18843;profileActionOpenObserve(0,0,0);CHECK(profileActionSelectObserve(child,0));silent();update(child,0,L"Child overlay action");expect(L"Child overlay action");CHECK(!g_profileActionOpenPending);
    ++g_globalNativeStopGeneration;CHECK(profileActionSelectObserve(owner,0));expect(L"Fresh dialog Download Ghost");
    profileActionOpenObserve(0,0,0);CHECK(profileActionSelectObserve(owner,0));silent();update(owner,0,L"Same owner reopened action");expect(L"Same owner reopened action");
    CHECK(profileActionSelectObserve(owner,1));silent();
    printf("Actual Dialog UpdateButton nine arguments, copied labels, late focus, Stop replay and owner reentry: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}


