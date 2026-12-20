#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0, nativeCalls=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static const WCHAR* W(const wchar_t*s){return (const WCHAR*)s;}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16(W(s))+1,(i32)wlen16(W(s))+1};return f;}
// Mock only the engine conversion of opaque FText, not the row field selection.
static FStringRaw* ftextToString(FStringRaw*out,const void*text){
    const wchar_t*label=0;memcpy(&label,text,sizeof(label));
    if(!label){*out={0,0,0};return out;}
    *out=F(label);return out;
}
static void nativeCursor(void*,i32){++nativeCalls;++g_globalNativeStopGeneration;}
static void nativeCursorNoStop(void*,i32){++nativeCalls;}
static void nativeRows(void*,i32,const TArrayRaw*items,i32){
    ++nativeCalls;
    // Native is allowed to overwrite its temporary row buffer on return.
    memset(items->data,0,(SIZE_T)items->num*0x88);
}
static void nativeRowsDestroyName(void*,i32,const TArrayRaw*items,i32){
    ++nativeCalls;
    for(int i=0;i<items->num;i++){
        wchar_t*name=0;memcpy(&name,(u8*)items->data+i*0x88+0x30,sizeof(name));
        if(name)memset(name,0,(wlen16(W(name))+1)*sizeof(WCHAR));
    }
    memset(items->data,0,(SIZE_T)items->num*0x88);
}
static void row(u8*data,int index,const wchar_t*name){
    u8*r=data+index*0x88;
    // Generated metadata: CosmosId FString +18, Name FText +30,
    // OnlineID FText +48, PolarisID FText +60. All have distinct contents.
    FStringRaw id=F(L"028030230719075838");memcpy(r+0x18,&id,sizeof(id));
    memcpy(r+0x30,&name,sizeof(name));
    const wchar_t*online=L"Platform account";const wchar_t*polaris=L"Polaris account";
    memcpy(r+0x48,&online,sizeof(online));memcpy(r+0x60,&polaris,sizeof(polaris));
}
static void expect(const wchar_t*text){WCHAR out[1024]={0};g_globalNativeStopFenceUntil=0;g_rankFocusDue=g_rankFocusWaitUntil=GetTickCount64();CHECK(rankDrain(out,1024));CHECK(extendedEqual(out,W(text)));}
int main(){
    void*owner=(void*)0x1234;u8 rows[3*0x88]={0};TArrayRaw array={rows,3,3};
    rankReset(owner);g_speechSeq=g_speechConsumed=0;
    g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;
    g_rankCursorOrig=nativeCursor;g_rankSubmitRowsOrig=nativeRows;
    g_onlineStructFTextToString=ftextToString;g_unrealStringFree=0;
    row(rows,0,L"Alice");row(rows,1,L"Bob");row(rows,2,L"Carol");
    rankSubmitRowsTap(owner,1,&array,100);CHECK(g_rankVisibleCount==3);CHECK(g_speechSeq==g_speechConsumed);
    rankCursorTap(owner,0);CHECK(globalNativeStopDrain());expect(L"1 of 100. Alice");
    rankCursorTap(owner,1);rankCursorTap(owner,1);CHECK(globalNativeStopDrain());expect(L"2 of 100. Bob");
    rankCursorTap(owner,2);CHECK(globalNativeStopDrain());expect(L"3 of 100. Carol");
    // Same selection forwards native but emits no duplicate announcement.
    g_rankCursorOrig=nativeCursorNoStop;
    int before=nativeCalls;rankCursorTap(owner,2);CHECK(nativeCalls==before+1);WCHAR out[1024]={0};CHECK(!takeSpeech(out,1024));
    g_rankCursorOrig=nativeCursor;
    // Page rows are copied before original destroys its temporary buffer.
    row(rows,0,L"Page Two A");row(rows,1,L"Page Two B");row(rows,2,L"Page Two C");
    rankSubmitRowsTap(owner,51,&array,100);CHECK(!g_rankFocusPending);CHECK(g_rankVisibleCount==6);
    rankCursorTap(owner,50);CHECK(globalNativeStopDrain());expect(L"51 of 100. Page Two A");
    rankCursorTap(owner,51);CHECK(globalNativeStopDrain());expect(L"52 of 100. Page Two B");
    rankCursorTap(owner,0);CHECK(globalNativeStopDrain());expect(L"1 of 100. Alice");
    // Clear/re-enter must discard previous names and permit the same index.
    rankClearTap(owner);rankDataNumTap(owner,4);rankCursorTap(owner,0);CHECK(globalNativeStopDrain());expect(L"1 of 4");
    rankCursorTap(owner,-1);CHECK(!takeSpeech(out,1024));
    // Cursor can precede an asynchronous response; populated names must replay.
    rankClearTap(owner);rankDataNumTap(owner,100);rankCursorTap(owner,1);
    CHECK(globalNativeStopDrain());expect(L"2 of 100");
    row(rows,0,L"First");row(rows,1,L"Gracz Łukasz");row(rows,2,L"Third");
    rankSubmitRowsTap(owner,1,&array,100);expect(L"2 of 100. Gracz Łukasz");
    // An empty incremental page updates no rows and must preserve prior names.
    TArrayRaw empty={0,0,0};rankSubmitRowsTap(owner,1,&empty,100);
    CHECK(g_rankVisibleCount==3);CHECK(!g_rankFocusPending);rankCursorTap(owner,1);CHECK(globalNativeStopDrain());expect(L"2 of 100. Gracz \u0141ukasz");
    // Changing widget ownership invalidates both the cursor and prior player names.
    row(rows,0,L"New owner");row(rows,1,L"Other");row(rows,2,L"Last");
    void*owner2=(void*)0x5678;rankSubmitRowsTap(owner2,1,&array,3);
    CHECK(g_rankCursor==-1);CHECK(!takeSpeech(out,1024));
    rankCursorTap(owner2,0);CHECK(globalNativeStopDrain());expect(L"1 of 3. New owner");
    // Invalid page bounds cannot destroy already validated cached names.
    TArrayRaw invalid={rows,3,2};g_rankSubmitRowsOrig=0;
    rankSubmitRowsTap(owner2,1,&invalid,3);CHECK(g_rankVisibleCount==3);CHECK(!g_rankFocusPending);
    // The source text itself can be freed/reused, not merely its FString record.
    wchar_t transient[]=L"Owned player name";u8 oneRow[0x88]={0};row(oneRow,0,transient);
    TArrayRaw one={oneRow,1,1};g_rankSubmitRowsOrig=nativeRowsDestroyName;
    rankSubmitRowsTap(owner2,1,&one,1);CHECK(transient[0]==0);expect(L"1 of 1. Owned player name");
    rankCursorTap(owner2,0);CHECK(globalNativeStopDrain());expect(L"1 of 1. Owned player name");
    // A numeric nickname is legitimate; account IDs must not become a fallback.
    g_rankSubmitRowsOrig=nativeRows;row(oneRow,0,L"123456");
    rankSubmitRowsTap(owner2,1,&one,1);expect(L"1 of 1. 123456");
    // Player-created text can resemble a localization identifier and stays literal.
    row(oneRow,0,L"TEXT_CUSTOM");
    rankSubmitRowsTap(owner2,1,&one,1);expect(L"1 of 1. TEXT_CUSTOM");
    row(oneRow,0,L"");rankSubmitRowsTap(owner2,1,&one,1);expect(L"1 of 1");
    // An unavailable conversion is also silence for the name, never CosmosId.
    g_onlineStructFTextToString=0;row(oneRow,0,L"Correct nickname");
    rankSubmitRowsTap(owner2,1,&one,1);CHECK(!g_rankFocusPending);
    // Every added movement site must target the cursor callback, never a string ABI.
    CHECK(sizeof(kRankSites)/sizeof(kRankSites[0])==31);
    int cursorSites=0,clearSites=0;
    for(unsigned int i=0;i<sizeof(kRankSites)/sizeof(kRankSites[0]);i++){
        if(kRankSites[i].hook==4){++cursorSites;CHECK(kRankSites[i].target==0x02C97C00ULL);}
        if(kRankSites[i].hook==5){++clearSites;CHECK(kRankSites[i].target==0x02C95880ULL);}
    }
    CHECK(cursorSites==8);CHECK(clearSites==2);
    printf("Ranking cursor names, native Stop ordering, incremental pages and duplicate suppression: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);
    return failures?1:0;
}
