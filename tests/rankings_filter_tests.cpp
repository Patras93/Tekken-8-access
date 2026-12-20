#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0, calls=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static const WCHAR* W(const wchar_t*s){return (const WCHAR*)s;}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16(W(s))+1,(i32)wlen16(W(s))+1};return f;}
static void nativeCursor(void*,i32){++calls;}
static void nativeStopCursor(void*,i32){++calls;++g_globalNativeStopGeneration;}
static void nativeValues(void*,const TArrayRaw*items){++calls;if(items->data)memset(items->data,0,(SIZE_T)items->num*sizeof(FStringRaw));}
static void nativeHeader(void*,const FStringRaw*a,const FStringRaw*b,const FStringRaw*c,const FStringRaw*d){++calls;const FStringRaw*values[]={a,b,c,d};for(int i=0;i<4;i++)memset((void*)values[i],0,sizeof(FStringRaw));}
static void nativeMenuButton(void*,i32,const FStringRaw*a,const FStringRaw*b,BOOL){++calls;memset((void*)a,0,sizeof(FStringRaw));memset((void*)b,0,sizeof(FStringRaw));}
static void expect(const wchar_t*text){WCHAR out[2048]={0};CHECK(takeSpeech(out,2048));CHECK(extendedEqual(out,W(text)));}
static void silent(){WCHAR out[2048]={0};CHECK(!takeSpeech(out,2048));}
static void values(void*owner,const wchar_t*a,const wchar_t*b){FStringRaw fields[]={F(a),F(b)};TArrayRaw array={fields,2,2};rankSubValuesTap(owner,&array);CHECK(!fields[0].data&&!fields[1].data);}
static void menu(void*owner,int index,const wchar_t*label,const wchar_t*value){FStringRaw a=F(label),b=F(value);rankMenuButtonTap(owner,index,&a,&b,TRUE);CHECK(!a.data&&!b.data);}
int main(){
    void*owner=(void*)0x1234;
    rankReset(owner);g_speechSeq=g_speechConsumed=0;
    g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;
    g_rankSubValuesOrig=nativeValues;g_rankSubCursorOrig=nativeCursor;g_rankFilter4Orig=nativeHeader;
    // Cursor can be issued before the values are populated.
    rankSubCursorTap(owner,1);silent();values(owner,L"All characters",L"Jin");expect(L"Jin");
    rankSubCursorTap(owner,0);expect(L"All characters");rankSubCursorTap(owner,0);silent();
    // Rebuilding another filter at the same index must replace its label.
    values(owner,L"All platforms",L"Steam");expect(L"All platforms");
    rankSubCursorTap(owner,1);expect(L"Steam");
    // A native stop followed by the same cursor must restore the queued label.
    g_rankSubCursorOrig=nativeStopCursor;rankSubCursorTap(owner,1);CHECK(globalNativeStopDrain());expect(L"Steam");
    g_rankSubCursorOrig=nativeCursor;
    rankSubCursorTap(owner,-1);silent();rankSubCursorTap(owner,64);silent();
    // Invalid arrays clear previous labels; new owners cannot borrow old labels.
    TArrayRaw bad={0,2,2};rankSubValuesTap(owner,&bad); // Avoid native destructor for malformed input below.
    rankSubCursorTap(owner,1);silent();
    void*other=(void*)0x4321;rankSubCursorTap(other,0);silent();values(other,L"Worldwide",L"Europe");expect(L"Worldwide");
    FStringRaw a=F(L"Character"),b=F(L"Jin"),c=F(L"Platform"),d=F(L"Steam");
    rankFilter4Tap(other,&a,&b,&c,&d);expect(L"Character. Jin. Platform. Steam");
    // Actual ranking category rows carry the label and current value together.
    rankReset(owner);g_rankMenuButtonOrig=nativeMenuButton;g_rankMenuCursorOrig=nativeCursor;
    rankMenuCursorTap(owner,0);silent();menu(owner,0,L"Character",L"All characters");expect(L"Character. All characters");
    menu(owner,1,L"Platform",L"All platforms");silent();
    rankMenuCursorTap(owner,1);expect(L"Platform. All platforms");rankMenuCursorTap(owner,1);silent();
    // Changing value must speak even while the category cursor stays fixed.
    menu(owner,1,L"Platform",L"Steam");expect(L"Platform. Steam");
    menu(owner,0,L"Character",L"Jin");silent();rankMenuCursorTap(owner,0);expect(L"Character. Jin");rankMenuCursorTap(owner,1);expect(L"Platform. Steam");
    g_rankMenuCursorOrig=nativeStopCursor;rankMenuCursorTap(owner,1);CHECK(globalNativeStopDrain());expect(L"Platform. Steam");
    g_rankMenuCursorOrig=nativeCursor;rankMenuCursorTap(owner,-1);silent();rankMenuCursorTap(owner,16);silent();
    rankClearTap(owner);rankMenuCursorTap(owner,1);silent();
    CHECK(sizeof(kRankSites)/sizeof(kRankSites[0])==31);
    int chooserSites=0,menuRowsSites=0,menuCursorSites=0;
    for(unsigned int i=0;i<sizeof(kRankSites)/sizeof(kRankSites[0]);i++){
        if(kRankSites[i].hook==2){++chooserSites;CHECK(kRankSites[i].target==0x02C97C80ULL);}
        if(kRankSites[i].hook==10){++menuRowsSites;CHECK(kRankSites[i].target==0x02C97CC0ULL);}
        if(kRankSites[i].hook==11){++menuCursorSites;CHECK(kRankSites[i].target==0x02C97C40ULL);}
    }
    CHECK(chooserSites==2);CHECK(menuRowsSites==3);CHECK(menuCursorSites==3);
    printf("Ranking filter callback ordering, native buffer lifetime, stop recovery and owner isolation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);
    return failures?1:0;
}
