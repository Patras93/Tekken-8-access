#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,refreshes=0;static BOOL loaded=TRUE;static void*expectedSlate=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static const WCHAR*W(const wchar_t*s){return (const WCHAR*)s;}
static u64 id(const wchar_t*s){return (u64)hashW(W(s))+1;}
static void* ctor(void*out,const WCHAR*s,i32 find){CHECK(find==0);u64 n=loaded?(u64)hashW(s)+1:0;memcpy(out,&n,8);return out;}
static FStringRaw* convert(FStringRaw*out,const void*text){const WCHAR*s=0;memcpy(&s,text,8);i32 n=s?(i32)wlen16(s)+1:0;*out={(WCHAR*)s,n,n};return out;}
static void refresh(void*attribute,void*slate,BOOL flag){++refreshes;CHECK(slate==expectedSlate&&attribute==(u8*)slate+0x1F8&&!flag);put((u8*)slate,0x1F8,W(L"Fresh bound display"));put((u8*)slate,0x658,(u8)0);}
int main(){
 u8 object[0x340]={},slate[0x680]={},classes[5][0x60]={};const u8*chain[5]={};
 const wchar_t*names[]={L"Object",L"Widget",L"TextLayoutWidget",L"TextBlock",L"PolarisTextBlock"};
 for(int i=0;i<5;i++){chain[i]=classes[i]+0x30;put(classes[i],0x18,id(names[i]));put(classes[i],0x38,(i32)i);put(classes[i],0x30,chain);}
 put(object,0x10,classes[4]);put(object,0x170,W(L"Static displayed label"));
 g_storyFNameCtorOrig=ctor;g_nativeTextBlockReaderReady=TRUE;g_onlineStructFTextToString=convert;g_unrealStringFree=0;g_nativeTextAttributeRefresh=refresh;expectedSlate=slate;
 WCHAR out[1024]={};loaded=FALSE;CHECK(!nativeTextBlockCapture(object,out,1024));loaded=TRUE;
 CHECK(nativeTextBlockCapture(object,out,1024)&&extendedEqual(out,W(L"Static displayed label")));
 wchar_t transient[]=L"Owned copy";put(object,0x170,W(transient));CHECK(nativeTextBlockCapture(object,out,1024));memset(transient,0,sizeof(transient));CHECK(extendedEqual(out,W(L"Owned copy")));
 // A live Slate value takes precedence over the widget's old fallback field.
 put(object,0x170,W(L"Stale fallback"));put(object,0x328,slate);put(slate,0x1F8,W(L"Actual Slate display"));
 CHECK(nativeTextBlockCapture(object,out,1024)&&extendedEqual(out,W(L"Actual Slate display"))&&refreshes==0);
 put(slate,0x658,(u8)1);put(slate,0x1F8,W(L"Dirty cached text"));
 CHECK(nativeTextBlockCapture(object,out,1024)&&extendedEqual(out,W(L"Fresh bound display"))&&refreshes==1);
 CHECK(nativeTextBlockCapture(object,out,1024)&&refreshes==1);
 // Do not emit stale bound data when its native refresh is unavailable.
 put(slate,0x658,(u8)1);g_nativeTextAttributeRefresh=0;CHECK(!nativeTextBlockCapture(object,out,1024)&&!out[0]);g_nativeTextAttributeRefresh=refresh;put(slate,0x658,(u8)0);
 // Player-provided text is never interpreted as a localization key.
 put(slate,0x1F8,W(L"TEXT_CUSTOM"));CHECK(nativeTextBlockCapture(object,out,1024)&&extendedEqual(out,W(L"TEXT_CUSTOM")));
 put(slate,0x1F8,W(L""));CHECK(!nativeTextBlockCapture(object,out,1024)&&!out[0]);
 put(classes[3],0x18,id(L"NotTextBlock"));CHECK(!nativeTextBlockCapture(object,out,1024));put(classes[3],0x18,id(L"TextBlock"));
 put(classes[1],0x38,(i32)9);CHECK(!nativeTextBlockCapture(object,out,1024));put(classes[1],0x38,(i32)1);
 g_nativeTextBlockReaderReady=FALSE;CHECK(!nativeTextBlockCapture(object,out,1024));
 printf("Native TextBlock static/Slate display, dirty refresh, literal text and class validation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
