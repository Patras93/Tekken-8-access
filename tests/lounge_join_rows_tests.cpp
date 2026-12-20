#include "../src/Tekken8UIReader.cpp"
#include "../src/GhostDownloadFocusCompletion.h"
#include "../src/LoungeJoinRows.h"
#include <stdio.h>
#include <string.h>
static int failures=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int off,T v){memcpy(d+off,&v,sizeof(v));}
static FStringRaw F(const wchar_t*s){i32 n=(i32)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
int main(){
 u8 textScript[0x400]={},focusScript[0x600]={},frame[0x90]={},widget[0x200]={},other[0x200]={},owner[0x50]={},klass[0x50]={};
 u8 info[0x60]={},tb[0x60]={},ip[0x60]={},ap[0x60]={};const u8*types[3]={};types[2]=owner+0x30;
 put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);put(widget,0x10,klass);put(other,0x10,klass);
 u8*props[]={info,tb,ip,ap};for(int i=0;i<4;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)(i==2?4:8));put(props[i],0x4C,(i32)(0x80+i*8));}
 put(widget,0x90,(i32)2);void*anim=(void*)0xCAFED000ULL;put(widget,0x98,anim);put(other,0x90,(i32)3);put(other,0x98,anim);
 const u8 begin[]={0x4C,0x8E,2,0,0,0x0F};memcpy(textScript,begin,6);textScript[0xFF]=0x68;textScript[0x108]=0x42;textScript[0x111]=1;put(textScript,0x112,info);textScript[0x11A]=0x16;
 const u8 context[]={0x4D,0x19,1};memcpy(textScript+0x136,context,3);put(textScript,0x139,tb);put(frame,0x18,widget);put(frame,0x20,textScript+0x11B);
 void*resolved=0;const void*resolvedOwner=0;BOOL lounge=TRUE;CHECK(loungeJoinTextSite(frame,&resolved,&resolvedOwner,&lounge)&&resolved==widget&&resolvedOwner==owner&&!lounge);
 const u8 jump[]={6,0x98,3,0,0},args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 memcpy(focusScript+0x403,jump,5);focusScript[0x412]=0x1C;focusScript[0x41B]=1;put(focusScript,0x41C,ap);focusScript[0x4C0]=1;put(focusScript,0x4C1,ip);memcpy(focusScript+0x424,args,sizeof(args));put(frame,0x20,focusScript+0x437);
 i32 index=-1;CHECK(loungeJoinRowFocusIndex(widget,frame,anim,&index,&resolvedOwner)&&index==2);
 CHECK(!loungeJoinRowFocusIndex(widget,frame,(void*)0xBADULL,&index,&resolvedOwner));put(frame,0x20,focusScript+0x3D9);CHECK(!loungeJoinRowFocusIndex(widget,frame,anim,&index,&resolvedOwner));put(frame,0x20,focusScript+0x437);
 types[2]=klass;CHECK(!loungeJoinRowFocusIndex(widget,frame,anim,&index,&resolvedOwner));types[2]=owner+0x30;
 put(ip,0x3C,(i32)8);CHECK(!loungeJoinRowFocusIndex(widget,frame,anim,&index,&resolvedOwner));put(ip,0x3C,(i32)4);
 // Keyboard selection can precede asynchronous displayed names.
 loungeJoinRowFocusObserve(widget,frame,anim);CHECK(!g_loungeJoinPending[0]);put(frame,0x20,textScript+0x11B);FStringRaw name=F(L"Player Alpha");loungeJoinTextObserve(0,frame,&name);memset(&name,0,sizeof(name));CHECK(extendedEqual(g_loungeJoinPending,(const WCHAR*)L"3. Player Alpha"));
 WCHAR out[1024]={};g_loungeJoinPendingDue=GetTickCount64()-1;g_globalNativeStopFenceUntil=GetTickCount64()+1000;loungeJoinRowsDrain(out,1024);CHECK(!out[0]&&g_loungeJoinPendingDue);g_globalNativeStopFenceUntil=0;loungeJoinRowsDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"3. Player Alpha"));CHECK(!g_loungeJoinPendingDue);
 // Another widget's text cannot describe the selected player.
 put(frame,0x18,other);name=F(L"Player Beta");loungeJoinTextObserve(0,frame,&name);CHECK(!g_loungeJoinPending[0]);put(frame,0x20,focusScript+0x437);loungeJoinRowFocusObserve(other,frame,anim);CHECK(extendedEqual(g_loungeJoinPending,(const WCHAR*)L"4. Player Beta"));
 put(frame,0x18,widget);put(frame,0x20,focusScript+0x437);loungeJoinRowFocusObserve(widget,frame,anim);CHECK(extendedEqual(g_loungeJoinPending,(const WCHAR*)L"3. Player Alpha"));
 // Actual SetLoungeName conversion appends the visible salon, then a
 // recycled row name clears it before a later salon update arrives.
 u8 salonScript[0x200]={};salonScript[0]=0x14;salonScript[1]=0;const u8 branch[]={7,0x79,0,0,0};memcpy(salonScript+0x1D,branch,5);salonScript[0x2B]=0x19;salonScript[0x2C]=1;put(salonScript,0x2D,info);salonScript[0xAD]=0x68;salonScript[0xBF]=0x16;salonScript[0xC0]=0x19;salonScript[0xC1]=1;put(salonScript,0xC2,tb);
 put(frame,0x20,salonScript+0xC0);name=F(L"Europe 001");loungeJoinTextObserve(0,frame,&name);CHECK(extendedEqual(g_loungeJoinPending,(const WCHAR*)L"3. Player Alpha. Salon: Europe 001"));put(frame,0x20,textScript+0x11B);name=F(L"Player Gamma");loungeJoinTextObserve(0,frame,&name);CHECK(extendedEqual(g_loungeJoinPending,(const WCHAR*)L"3. Player Gamma"));
 // Anim_Normal is the actual unhover call (parameter-end 0x3D9, PC 0x3DA).
 u8 normal[0x60]={};put(normal,0x10,owner);put(normal,0x38,(i32)1);put(normal,0x3C,(i32)8);put(normal,0x4C,(i32)0xA0);put(widget,0xA0,anim);put(other,0xA0,anim);focusScript[0x3B5]=0x1C;focusScript[0x3BE]=1;put(focusScript,0x3BF,normal);
 put(frame,0x20,focusScript+0x3DA);loungeJoinRowFocusObserve(other,frame,anim);CHECK(g_loungeJoinFocusedWidget==widget&&g_loungeJoinPending[0]);loungeJoinRowFocusObserve(widget,frame,anim);CHECK(!g_loungeJoinFocusedWidget&&!g_loungeJoinPending[0]);
 put(frame,0x20,focusScript+0x437);loungeJoinRowFocusObserve(widget,frame,anim);CHECK(g_loungeJoinPending[0]);
 // Empty refresh removes the cached selected name and pending stale speech.
 put(frame,0x20,textScript+0x11B);name=F(L"");loungeJoinTextObserve(0,frame,&name);CHECK(!g_loungeJoinRows[0].name[0]&&!g_loungeJoinPending[0]);
 printf("Lounge actual row fingerprints, keyboard focus, copied names, stop fence and owner isolation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}

