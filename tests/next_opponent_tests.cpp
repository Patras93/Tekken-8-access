#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
template<class T>static void put(u8*d,int o,T v){memcpy(d+o,&v,sizeof(v));}
static int failures=0;
#define CHECK(x) do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(wchar_t*s){int n=(int)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
// Reconstructed runtime pointer references follow the extracted CPUlist asset:
// Ubergraph EB8, OnButtonSelect PlayAnimation end99F, Unselect endE4E;
// SetCpuGhostData B0 assigns FighterId, RankId, Name, TekkenPower, Index.
struct Fixture{
 u8 script[0xEB8],data[0xB0],frame[0x90],widget[0x200],owner[0x80],klass[0x50],node[0x80],dataNode[0x80],props[9][0x60],inputs[7][0x60];const u8*types[3];void*hover;void*normal;
 Fixture(){memset(this,0,sizeof(*this));hover=(void*)0xCAFED000ULL;normal=(void*)0xCAFEE000ULL;types[2]=owner+0x30;put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);put(widget,0x10,klass);
 int sizes[]={4,4,16,4,4,1,1,8,8},offs[]={0xA0,0xA4,0xA8,0xB8,0xBC,0xC0,0xC1,0xC8,0xD0};
 for(int i=0;i<9;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)sizes[i]);put(props[i],0x4C,(i32)offs[i]);}
 put(widget,0xA0,(i32)-1);put(widget,0xC8,hover);put(widget,0xD0,normal);put(frame,0x10,node);put(frame,0x18,widget);put(frame,0x20,script+0x99F);
 put(node,0x20,owner);put(node,0x28,dataNode);put(node,0x60,TArrayRaw{script,0xEB8,0xEB8});put(owner,0x48,node);put(dataNode,0x20,owner);put(dataNode,0x60,TArrayRaw{data,0xB0,0xB0});
 unsigned starts[]={0,0x1B,0x36,0x51,0x6C};for(int i=0;i<7;i++){put(inputs[i],0x10,dataNode);put(inputs[i],0x38,(i32)1);put(inputs[i],0x3C,(i32)sizes[i]);if(i<5){int p=starts[i];data[p]=0x0F;put(data,p+1,props[i]);data[p+9]=1;put(data,p+10,props[i]);data[p+0x12]=0;put(data,p+0x13,inputs[i]);}else{int p=i==5?0x87:0x9A;data[p]=0x14;data[p+1]=1;put(data,p+2,props[i]);data[p+0xA]=0;put(data,p+0xB,inputs[i]);}}
 data[0xAD]=4;data[0xAE]=0x0B;data[0xAF]=0x53;script[0x958]=1;script[0x961]=0x16;script[0x99F]=0x14;
 const u8 args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
 for(int i=0;i<2;i++){int call=i?0xE29:0x97A,at=i?0xE33:0x984,arg=i?0xE3B:0x98C;script[call]=0x1C;script[at-1]=1;put(script,at,props[7+i]);memcpy(script+arg,args,sizeof(args));if(i)script[arg+6]=1;}
 }
 void select(){put(frame,0x20,script+0x99F);nextOpponentFocusObserve(widget,frame,hover);}
 void unselect(){put(frame,0x20,script+0xE4E);nextOpponentFocusObserve(widget,frame,normal);}
};
static void reset(){memset(g_nextOpponentProperties,0,sizeof(g_nextOpponentProperties));g_nextOpponentPendingWidget=g_nextOpponentLastWidget=0;g_nextOpponentPending[0]=g_nextOpponentLast[0]=0;g_nextOpponentDue=0;g_globalNativeStopFenceUntil=0;g_globalNativeStopGeneration=0;g_nextOpponentLastGeneration=0;}
static void drain(WCHAR*out){out[0]=0;g_nextOpponentDue=GetTickCount64();nextOpponentDrain(out,1024);}
int main(){Fixture a,b;reset();WCHAR out[1024]={0};
 a.select();CHECK(!g_nextOpponentPending[0]);wchar_t name[]=L"Downloaded opponent";put(a.widget,0xA8,F(name));a.select();CHECK(g_nextOpponentPendingWidget==a.widget);CHECK(g_nextOpponentProperties[0].name==a.props[2]);CHECK(g_nextOpponentProperties[0].fighter==a.props[0]);u64 due=g_nextOpponentDue;a.select();CHECK(g_nextOpponentDue==due);
 // Snapshot survives caller mutation and native Stop; drain waits for fence.
 name[0]=L'X';put(a.widget,0xA8,FStringRaw{});++g_globalNativeStopGeneration;g_globalNativeStopFenceUntil=GetTickCount64()+10000;g_nextOpponentDue=GetTickCount64();nextOpponentDrain(out,1024);CHECK(!out[0]&&g_nextOpponentPending[0]);g_globalNativeStopFenceUntil=0;nextOpponentDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"Downloaded opponent"));
 wchar_t fresh[]=L"Player opponent",other[]=L"CPU opponent";put(a.widget,0xA8,F(fresh));a.select();drain(out);CHECK(extendedEqual(out,(const WCHAR*)fresh));a.select();CHECK(!g_nextOpponentDue);a.unselect();a.select();CHECK(g_nextOpponentDue);a.unselect();CHECK(!g_nextOpponentDue);put(b.widget,0xA8,F(other));b.select();a.unselect();drain(out);CHECK(extendedEqual(out,(const WCHAR*)other));
 b.select();CHECK(!g_nextOpponentDue);a.select();CHECK(g_nextOpponentDue);b.select();CHECK(!g_nextOpponentDue);
 // DLlist/other graphs and malformed reflection must not inherit CPU fields.
 reset();put(a.node,0x60,TArrayRaw{a.script,0xEBD,0xEBD});a.select();CHECK(!g_nextOpponentPending[0]);put(a.node,0x60,TArrayRaw{a.script,0xEB8,0xEB8});a.script[0x958]=0;a.select();CHECK(!g_nextOpponentPending[0]);a.script[0x958]=1;
 a.data[0x36]=0;a.select();CHECK(!g_nextOpponentPending[0]);a.data[0x36]=0x0F;put(a.inputs[2],0x3C,(i32)4);a.select();CHECK(!g_nextOpponentPending[0]);put(a.inputs[2],0x3C,(i32)16);put(a.dataNode,0x28,a.node);a.select();CHECK(!g_nextOpponentPending[0]);put(a.dataNode,0x28,(void*)0);a.select();CHECK(g_nextOpponentPending[0]);
 printf("CPUlist asset route, selected field lifetime, Stop, reentry and scope: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}


