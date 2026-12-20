#include "../src/Tekken8UIReader.cpp"
#include "../src/GhostDownloadFocusCompletion.h"
#include "../src/LoungeJoinRows.h"
#include "../src/LoungeJoinTabs.h"
#include <stdio.h>
#include <string.h>
static int failures=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static FStringRaw F(const wchar_t*s){i32 n=(i32)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
int main(){
 u8 script[0xD00]={},focus[0x400]={},frame[0x90]={},parent[0x200]={},tab[0x200]={},owner[0x50]={},klass[0x50]={};const u8*types[3]={};types[2]=owner+0x30;put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);put(parent,0x10,klass);put(tab,0x10,klass);
 u8 childProp[0x60]={},titleProp[0x60]={},animProp[0x60]={},typeProp[0x60]={};u8*props[]={childProp,titleProp,animProp,typeProp};for(int i=0;i<4;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)(i==3?1:8));put(props[i],0x4C,(i32)(0x80+i*8));}
 void*title=(void*)0xBEEF0000ULL;void*animation=(void*)0xCAFE0000ULL;put(parent,0x80,tab);put(tab,0x88,title);put(tab,0x90,animation);tab[0x98]=2;
 const u8 start[]={0x4C,0x11,0x0C,0,0,0x0F};memcpy(script,start,6);script[0x7F5]=1;put(script,0x7F6,childProp);script[0x80A]=1;put(script,0x80B,titleProp);script[0x851]=0x16;put(frame,0x18,parent);put(frame,0x20,script+0x852);
 void*actual=0;const void*actualOwner=0;BOOL empty=TRUE;CHECK(loungeJoinTabTextSite(title,frame,&actual,&actualOwner,&empty)&&actual==tab&&actualOwner==owner&&!empty);CHECK(!loungeJoinTabTextSite((void*)0xBADULL,frame,&actual,&actualOwner,&empty));
 focus[0]=0x4E;focus[1]=0;focus[0xF2]=0x1C;focus[0xFB]=1;put(focus,0xFC,animProp);focus[0x42]=1;focus[0x4B]=1;put(focus,0x4C,typeProp);const u8 args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(focus+0x104,args,19);put(frame,0x20,focus+0x117);
 CHECK(loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));loungeJoinTabFocusObserve(tab,frame,animation);CHECK(!g_loungeJoinTabPending[0]);put(frame,0x20,script+0x852);FStringRaw label=F(L"Friends");loungeJoinTabTextObserve(title,frame,&label);memset(&label,0,sizeof(label));CHECK(extendedEqual(g_loungeJoinTabPending,(const WCHAR*)L"Friends"));
 g_loungeJoinTabDue=GetTickCount64()-1;WCHAR out[1024]={};loungeJoinTabsDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"Friends"));
 put(frame,0x20,focus+0x117);++g_globalNativeStopGeneration;loungeJoinTabFocusObserve(tab,frame,animation);CHECK(g_loungeJoinTabPending[0]);put(frame,0x20,focus+0xDE);CHECK(!loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));put(frame,0x20,focus+0x117);CHECK(!loungeJoinTabFocusSite(tab,frame,(void*)0xBADULL,&actualOwner));tab[0x98]=255;CHECK(loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));put(typeProp,0x3C,(i32)2);CHECK(!loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));put(typeProp,0x3C,(i32)1);tab[0x98]=2;types[2]=klass;CHECK(!loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));types[2]=owner+0x30;
 // All nine actual SetTabButtons branches share the same validated pair.
 const int ends[]={0x462,0x7B2,0x852,0x8F2,0x992,0xA31,0xB44,0xBA8,0xC0C},tabs[]={0x406,0x756,0x7F6,0x896,0x936,0x9D6,0xAE8,0xB4C,0xBB0},titles[]={0x41B,0x76B,0x80B,0x8AB,0x94B,0x9EB,0xAFD,0xB61,0xBC5};for(int i=0;i<9;i++){script[tabs[i]-1]=1;put(script,tabs[i],childProp);script[titles[i]-1]=1;put(script,titles[i],titleProp);script[ends[i]-1]=0x16;put(frame,0x20,script+ends[i]);CHECK(loungeJoinTabTextSite(title,frame,&actual,&actualOwner,&empty)&&actual==tab&&!empty);}
 // Repeated selected-label refreshes must not extend the delay forever.
 put(frame,0x20,script+0x852);label=F(L"Friends");loungeJoinTabTextObserve(title,frame,&label);u64 due=g_loungeJoinTabDue;loungeJoinTabTextObserve(title,frame,&label);CHECK(g_loungeJoinTabDue==due);g_loungeJoinTabDue=GetTickCount64()-1;out[0]=0;g_globalNativeStopFenceUntil=GetTickCount64()+1000;loungeJoinTabsDrain(out,1024);CHECK(!out[0]&&g_loungeJoinTabPending[0]);g_globalNativeStopFenceUntil=0;loungeJoinTabsDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"Friends"));loungeJoinTabTextObserve(title,frame,&label);CHECK(!g_loungeJoinTabPending[0]);++g_globalNativeStopGeneration;loungeJoinTabTextObserve(title,frame,&label);CHECK(g_loungeJoinTabPending[0]);
 // Actual clicked animation uses the same FProperty as keyboard hover.
 focus[0x14]=0x1C;focus[0x1D]=1;put(focus,0x1E,animProp);memcpy(focus+0x26,args,19);put(frame,0x20,focus+0x39);CHECK(loungeJoinTabFocusSite(tab,frame,animation,&actualOwner));
 // SetListNonText forwards the actual restriction/empty/loading message.
 u8 blank[0x200]={};blank[0]=0x45;const u8 branch[]={7,0x8E,0,0,0};memcpy(blank+0x17,branch,5);blank[0x60]=0x19;blank[0x61]=1;put(blank,0x62,childProp);blank[0x88]=0x16;put(parent,0x80,title);put(frame,0x20,blank+0x89);label=F(L"No players found");loungeJoinTabTextObserve(title,frame,&label);CHECK(extendedEqual(g_loungeJoinEmptyPending,(const WCHAR*)L"No players found"));
 printf("Lounge actual tab labels, keyboard focus, copied strings, wrong owner and empty message: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}


