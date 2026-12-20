#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static int failures=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(wchar_t*s){int n=(int)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
struct Fixture{
 u8 script[0xEBD],data[0xB8],frame[0x90],widget[0x200],owner[0x80],klass[0x50],node[0x80],dataNode[0x80],props[9][0x60],inputs[6][0x60];const u8*types[3];void*animation;
 Fixture(){memset(this,0,sizeof(*this));animation=(void*)0xCAFED000ULL;types[2]=owner+0x30;put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);put(widget,0x10,klass);
  int sizes[9]={16,4,4,4,8,4,1,4,8};int offs[9]={0xA0,0xB0,0xB4,0xB8,0xC0,0xC8,0xCC,0x80,0x88};
  for(int i=0;i<9;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)sizes[i]);put(props[i],0x4C,(i32)offs[i]);}
  put(widget,0x80,(i32)5);put(widget,0x88,animation);put(widget,0xB0,(i32)-1);put(frame,0x10,node);put(frame,0x18,widget);put(frame,0x20,script+0xA56);
  put(node,0x20,owner);put(node,0x28,dataNode);put(node,0x60,TArrayRaw{script,0xEBD,0xEBD});put(owner,0x48,node);put(dataNode,0x20,owner);put(dataNode,0x60,TArrayRaw{data,0xB8,0xB8});
  unsigned starts[6]={0,0x1B,0x36,0x51,0x6C,0x9A};for(int i=0;i<6;i++){int p=starts[i];data[p]=0x0F;put(data,p+1,props[i]);data[p+9]=1;put(data,p+10,props[i]);data[p+0x12]=0;put(data,p+0x13,inputs[i]);put(inputs[i],0x10,dataNode);put(inputs[i],0x38,(i32)1);put(inputs[i],0x3C,(i32)sizes[i]);}
  data[0x87]=0x14;data[0x88]=1;put(data,0x89,props[6]);data[0x91]=0;data[0xB5]=4;data[0xB6]=0x0B;data[0xB7]=0x53;
  script[0xC1]=0x68;const u8 launch[]={0x1D,2,0,0,0,1};memcpy(script+0xCA,launch,6);put(script,0xD0,props[7]);script[0xD8]=0x16;
  const u8 entry[]={6,0xBA,0x0E,0,0,0x0F};memcpy(script+0x609,entry,6);script[0xA31]=0x1C;script[0xA3A]=1;put(script,0xA3B,props[8]);
  const u8 args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16,0x14};memcpy(script+0xA43,args,sizeof(args));
 }
};
static void clear(){memset(g_profileGhostProperties,0,sizeof(g_profileGhostProperties));memset(g_downloadedGhostPending,0,sizeof(g_downloadedGhostPending));g_downloadedGhostSpeechDue=0;}
int main(){
 Fixture a,b;clear();wchar_t name[]=L"Local downloaded player";put(a.widget,0xA0,F(name));
 // No SetName/SetFighterId observer occurs: actual local assignment route.
 ghostDownloadFocusObserve(a.widget,a.frame,a.animation);CHECK(g_profileGhostProperties[0].name==a.props[0]);CHECK(g_downloadedGhostPending[0].pending);CHECK(extendedEqual(g_downloadedGhostPending[0].text,(const WCHAR*)L"Duch: 6. Local downloaded player"));
 name[0]=L'X';put(a.widget,0xA0,FStringRaw{});WCHAR out[1024]={0};g_downloadedGhostSpeechDue=GetTickCount64();g_globalNativeStopFenceUntil=GetTickCount64()+1000;downloadedGhostDrain(out,1024);CHECK(!out[0]&&g_downloadedGhostPending[0].pending);g_globalNativeStopFenceUntil=0;downloadedGhostDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"Duch: 6. Local downloaded player"));
 // Missing/empty name cannot substitute an unrelated global downloaded row.
 clear();copyW(g_ghostDownloadRows[5].name,512,(const WCHAR*)L"Stale local row");g_ghostDownloadRows[5].valid=TRUE;ghostDownloadFocusObserve(a.widget,a.frame,a.animation);CHECK(!g_downloadedGhostPending[0].pending);
 // A later focus reads newly available fields; separate class owners resolve independently.
 wchar_t late[]=L"Arrived later",other[]=L"Other player";put(a.widget,0xA0,F(late));ghostDownloadFocusObserve(a.widget,a.frame,a.animation);CHECK(extendedEqual(g_downloadedGhostPending[0].text,(const WCHAR*)L"Duch: 6. Arrived later"));put(b.widget,0xA0,F(other));ghostDownloadFocusObserve(b.widget,b.frame,b.animation);CHECK(g_downloadedGhostPending[0].owner==b.widget);CHECK(extendedEqual(g_downloadedGhostPending[0].text,(const WCHAR*)L"Duch: 6. Other player"));
 clear();put(a.node,0x60,TArrayRaw{a.data,0xEBD,0xEBD});CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.node,0x60,TArrayRaw{a.script,0xEBD,0xEBD});
 put(a.dataNode,0x28,a.node);CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.dataNode,0x28,(void*)0);
 put(a.dataNode,0x20,b.owner);CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.dataNode,0x20,a.owner);
 a.data[0x1B]=0x0E;CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));a.data[0x1B]=0x0F;
 put(a.dataNode,0x60,TArrayRaw{a.data,0xB7,0xB7});CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.dataNode,0x60,TArrayRaw{a.data,0xB8,0xB8});
 put(a.props[0],0x10,b.owner);CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.props[0],0x10,a.owner);
 put(a.inputs[0],0x10,a.node);CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.inputs[0],0x10,a.dataNode);
 put(a.inputs[1],0x3C,(i32)8);CHECK(!profileGhostDiscoverFocusProperties(a.widget,a.frame));put(a.inputs[1],0x3C,(i32)4);CHECK(profileGhostDiscoverFocusProperties(a.widget,a.frame));
 printf("Downloaded local assignment discovery, focus lifetime, Stop and ownership: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
