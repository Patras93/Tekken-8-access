#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,calls=0;
static u8 factory[0x40],inner[8],other[8];
static u8 receivedEnabled=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static const WCHAR* W(const wchar_t*s){return (const WCHAR*)s;}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16(W(s))+1,(i32)wlen16(W(s))+1};return f;}
static void* nativeFactory(){++calls;return factory;}
static void nativePanel(void*,i32,void*,const FStringRaw*label,u8 enabled){++calls;receivedEnabled=enabled;memset((void*)label,0,sizeof(FStringRaw));++g_globalNativeStopGeneration;}
static void nativeCursor(void*,i32,u8){++calls;++g_globalNativeStopGeneration;}
static void expect(const wchar_t*text){WCHAR out[1024]={0};CHECK(globalNativeStopDrain());CHECK(takeSpeech(out,1024));CHECK(extendedEqual(out,W(text)));}
static void silent(){WCHAR out[1024]={0};CHECK(!takeSpeech(out,1024));}
static void panel(void*widget,int index,const wchar_t*name,const u8*owner){FStringRaw label=F(name);rankCharacterPanelTap(widget,index,0,&label,1,owner);CHECK(!label.data);}
int main(){
    g_speechSeq=g_speechConsumed=0;g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;
    const u8*pointer=inner;memcpy(factory+0x38,&pointer,8);g_rankCharacterFactoryOrig=nativeFactory;g_rankCharacterPanelOrig=nativePanel;g_rankCharacterCursorOrig=nativeCursor;
    CHECK(rankCharacterFactoryTap()==factory);CHECK(g_rankCharacterInner==inner);
    void*widget=(void*)0x1111;rankCharacterCursorTap(widget,0,0,inner);silent();panel(widget,0,L"All characters",inner);expect(L"All characters");
    // Initial selection and movement use exact popup names copied before native consumes them.
    rankCharacterCursorTap(widget,0,0,inner);expect(L"All characters");
    panel(widget,39,L"Jin",inner);silent();rankCharacterCursorTap(widget,39,0,inner);expect(L"Jin");
    rankCharacterCursorTap(widget,40,0,inner);silent();panel(widget,40,L"Kazuya",inner);expect(L"Kazuya");
    rankCharacterCursorTap(widget,40,0,inner);expect(L"Kazuya"); // Same index after native stop must be restored.
    // Shared normal character selection must forward native without poisoning popup cache.
    panel((void*)0x2222,40,L"Wrong character",other);silent();CHECK(g_rankCharacterWidget==widget);
    rankCharacterCursorTap(widget,39,0,other);silent();CHECK(g_rankCharacterCursor==40);
    rankCharacterCursorTap((void*)0x2222,39,0,inner);silent();CHECK(g_rankCharacterCursor==40);
    rankCharacterCursorTap(widget,64,0,inner);silent();rankCharacterCursorTap(widget,-1,0,inner);silent();
    // Reopening factory discards old widget labels and selection.
    rankCharacterFactoryTap();CHECK(!g_rankCharacterWidget&&g_rankCharacterCursor==-1);CHECK(!g_rankCharacterLabels[39][0]);rankCharacterCursorTap(widget,39,0,inner);silent();
    // Execute the installed relay's real Windows x64 stack adjustment. The caller
    // supplies the native owner in nonvolatile R15 and the bool as argument five.
    u8*code=(u8*)VirtualAlloc(0,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);CHECK(code!=0);
    if(code){
        static const u8 begin[]={0x48,0x83,0xEC,0x38,0x4C,0x8B,0x54,0x24,0x60,0x4C,0x89,0x54,0x24,0x20,0x4C,0x89,0x7C,0x24,0x28,0x48,0xB8};
        static const u8 end[]={0xFF,0xD0,0x48,0x83,0xC4,0x38,0xC3};
        memcpy(code,begin,sizeof(begin));*(u64*)(code+21)=(u64)&rankCharacterPanelTap;memcpy(code+29,end,sizeof(end));
        // Preserve R15, copy argument five, bind owner, call the relay and return.
        u8*caller=code+0x80;static const u8 callBegin[]={0x41,0x57,0x48,0x83,0xEC,0x30,0x4C,0x8B,0x54,0x24,0x60,0x4C,0x89,0x54,0x24,0x20,0x49,0xBF};
        static const u8 callEnd[]={0xFF,0xD0,0x48,0x83,0xC4,0x30,0x41,0x5F,0xC3};
        memcpy(caller,callBegin,sizeof(callBegin));*(u64*)(caller+18)=(u64)inner;caller[26]=0x48;caller[27]=0xB8;*(u64*)(caller+28)=(u64)code;memcpy(caller+36,callEnd,sizeof(callEnd));FlushInstructionCache(GetCurrentProcess(),code,0x1000);
        FStringRaw label=F(L"Relay character");int prior=calls;((PFN_RankCharacterPanel)caller)(widget,42,(void*)0x1234,&label,0xA5);CHECK(calls==prior+1);CHECK(receivedEnabled==0xA5);CHECK(!label.data);CHECK(extendedEqual(g_rankCharacterLabels[42],W(L"Relay character")));CHECK(g_rankCharacterWidget==widget);
        VirtualFree(code,0,MEM_RELEASE);
    }
    printf("Ranking Character popup native owner binding, names, focus and stop recovery: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
