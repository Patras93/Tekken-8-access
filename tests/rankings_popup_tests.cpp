#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,calls=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static const WCHAR* W(const wchar_t*s){return (const WCHAR*)s;}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16(W(s))+1,(i32)wlen16(W(s))+1};return f;}
static void nativeUpdate(void*,const u8*desc,u8,u8){++calls;memset((void*)desc,0,0x38);++g_globalNativeStopGeneration;}
static void nativeSelect(void*,i32){++calls;++g_globalNativeStopGeneration;}
static void nativeChange(void*,i32,u8){++calls;++g_globalNativeStopGeneration;}
static void expect(const wchar_t*text){WCHAR out[2048]={0};CHECK(takeSpeech(out,2048));CHECK(extendedEqual(out,W(text)));}
static void descriptor(u8*desc,int id,FStringRaw*fields,int count,int index){memset(desc,0,0x38);FStringRaw label=F(L"Character");TArrayRaw a={fields,count,count};memcpy(desc,&id,4);memcpy(desc+8,&label,16);memcpy(desc+0x20,&a,16);memcpy(desc+0x30,&index,4);}
int main(){
    g_speechSeq=g_speechConsumed=0;g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;g_valueUpdate=nativeUpdate;g_valueSelect=nativeSelect;g_valueChange=nativeChange;
    void*owner=(void*)0x9876;u8 desc[0x38];FStringRaw fields[40];for(int i=0;i<40;i++)fields[i]=F(L"Other character");fields[39]=F(L"Jin");
    descriptor(desc,7,fields,40,39);valueUpdateTap(owner,desc,0,0);CHECK(!*(i32*)desc);valueSelectTap(owner,7);CHECK(globalNativeStopDrain());expect(L"Character. Jin");
    CHECK(valueRow(valueContext(owner),7,FALSE)->count==40);
    // Rebuilding an already selected row preserves its speech through native stop.
    fields[39]=F(L"Kazuya");descriptor(desc,7,fields,40,39);valueUpdateTap(owner,desc,0,0);CHECK(globalNativeStopDrain());expect(L"Character. Kazuya");
    // Actual keyed native index maps are copied before the change callback.
    u8 nativeOwner[0x180]={0},entries[16]={0};i32 id=7,index=38,count=1,size=1,next=-1;const u8*entryPtr=entries;
    memcpy(entries,&id,4);memcpy(entries+4,&index,4);memcpy(entries+8,&next,4);
    const int offsets[]={0xA8,0x58};for(int n=0;n<2;n++){int off=offsets[n];memset(nativeOwner,0,sizeof(nativeOwner));memcpy(nativeOwner+off,&entryPtr,8);memcpy(nativeOwner+off+8,&count,4);memcpy(nativeOwner+off+0x48,&size,4);if(n==0)valueChangeATap(owner,7,0,nativeOwner);else valueChangeBTap(owner,7,0,nativeOwner);CHECK(globalNativeStopDrain());expect(L"Character. Other character");}
    // Reject oversized or negative counts without creating a cached row.
    descriptor(desc,8,fields,129,0);valueUpdateTap(owner,desc,0,0);CHECK(!valueRow(valueContext(owner),8,FALSE));
    descriptor(desc,9,fields,-1,0);valueUpdateTap(owner,desc,0,0);CHECK(!valueRow(valueContext(owner),9,FALSE));
    // Empty arrays are valid descriptors and must not read a value.
    descriptor(desc,10,0,0,0);valueUpdateTap(owner,desc,0,0);valueSelectTap(owner,10);CHECK(globalNativeStopDrain());expect(L"Character");CHECK(valueRow(valueContext(owner),10,FALSE)->count==0);
    printf("Ranking popup extended character capacity, consumed descriptor and malformed bounds: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);
    return failures?1:0;
}
