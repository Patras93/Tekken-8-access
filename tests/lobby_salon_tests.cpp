#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0;
#define CHECK(v) do{if(!(v)){printf("FAIL %d %s\n",__LINE__,#v);++failures;}}while(0)
template<class T>static void put(u8*p,int o,T v){memcpy(p+o,&v,sizeof(v));}
static FStringRaw F(const wchar_t*s){i32 n=(i32)wlen16((const WCHAR*)s)+1;return {(WCHAR*)s,n,n};}
int main(){
 u8 script[0x220]={},anim[0x180]={},frame[0x90]={},row[0x200]={},other[0x200]={},owner[0x50]={},klass[0x50]={};
 const u8*types[3]={};types[2]=owner+0x30;put(owner,0x38,(i32)2);put(klass,0x38,(i32)2);put(klass,0x30,types);put(row,0x10,klass);put(other,0x10,klass);
 u8 idx[0x60]={},name[0x60]={},off[0x60]={},on[0x60]={},condition[0x60]={},hoverProp[0x60]={},normalProp[0x60]={};
 u8*props[]={idx,name,off,on,condition,hoverProp,normalProp};
 int offsets[]={0x80,0x88,0xA0,0xA8,0xB0,0xB8,0xC0},sizes[]={4,16,8,8,8,8,8};
 for(int i=0;i<7;i++){put(props[i],0x10,owner);put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)sizes[i]);put(props[i],0x4C,(i32)offsets[i]);}
 void*tbOff=(void*)0x123400,*tbOn=(void*)0x123500,*tbCondition=(void*)0x123600,*hover=(void*)0x123700,*normal=(void*)0x123800;
 u8*rows[]={row,other};for(u8*r:rows){put(r,0x80,(i32)(r==row?0:1));put(r,0xA0,tbOff);put(r,0xA8,tbOn);put(r,0xB0,tbCondition);put(r,0xB8,hover);put(r,0xC0,normal);}
 // SetValues fixture offsets independently decoded from export53, owner305.
 script[0]=0x0F;script[9]=1;put(script,0xA,idx);script[0x5A]=1;script[0xB4]=0x68;script[0xBD]=1;put(script,0xBE,name);script[0xC6]=0x16;script[0xC7]=0x19;script[0xC8]=1;put(script,0xC9,off);script[0xDD]=0x1C;script[0xE6]=0;script[0xEF]=0x28;script[0xF0]=0x16;
 script[0x140]=0x19;script[0x141]=1;put(script,0x142,condition);script[0x156]=0x1C;script[0x168]=0x16;
 // EventSelect/Unselect fixture from export50, index71 and animations5/9.
 anim[0]=0x4E;anim[1]=0;anim[0x39]=1;put(anim,0x3A,idx);
 const int calls[]={0x76,0xD5},ap[]={0x80,0xDF},args[]={0x88,0xE7};
 for(int i=0;i<2;i++){anim[calls[i]]=0x1C;anim[ap[i]-1]=1;put(anim,ap[i],i?normalProp:hoverProp);anim[args[i]]=0x1E;anim[args[i]+5]=0x1D;put(anim,args[i]+6,(i32)i);const u8 tail[]={0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};memcpy(anim+args[i]+10,tail,9);}
 WCHAR out[1024]={};put(frame,0x18,row);put(frame,0x20,anim+0x9B);lobbySalonFocusObserve(row,frame,hover);CHECK(g_lobbySalonFocused==row);CHECK(!g_lobbySalonPending[0]);
 wchar_t mutableName[]=L"Europe 001";FStringRaw caption=F(mutableName);put(frame,0x20,script+0xC7);lobbySalonNameObserve(0,frame,&caption);mutableName[0]=L'X';CHECK(extendedEqual(g_lobbySalonPending,(const WCHAR*)L"Europe 001"));
 put(frame,0x20,script+0x169);FStringRaw status=F(L"Available");lobbySalonConditionObserve(tbCondition,frame,&status);CHECK(extendedEqual(g_lobbySalonPending,(const WCHAR*)L"Europe 001. Available"));
 g_lobbySalonDue=GetTickCount64()-1;g_globalNativeStopFenceUntil=GetTickCount64()+100;lobbySalonDrain(out,1024);CHECK(!out[0]);g_globalNativeStopFenceUntil=0;lobbySalonDrain(out,1024);CHECK(extendedEqual(out,(const WCHAR*)L"Europe 001. Available"));
 put(frame,0x20,anim+0x9B);lobbySalonFocusObserve(row,frame,hover);CHECK(!g_lobbySalonPending[0]);++g_globalNativeStopGeneration;lobbySalonFocusObserve(row,frame,hover);CHECK(g_lobbySalonPending[0]);
 put(frame,0x20,anim+0xFA);lobbySalonFocusObserve(row,frame,normal);CHECK(!g_lobbySalonPending[0]);put(frame,0x20,anim+0x9B);lobbySalonFocusObserve(row,frame,hover);CHECK(g_lobbySalonPending[0]);
 // Reused row changes name before condition: stale condition must disappear.
 put(frame,0x20,script+0xC7);caption=F(L"Europe 002");lobbySalonNameObserve(0,frame,&caption);CHECK(extendedEqual(g_lobbySalonPending,(const WCHAR*)L"Europe 002"));
 FStringRaw empty={0,0,0};lobbySalonNameObserve(0,frame,&empty);CHECK(!g_lobbySalonPending[0]);CHECK(!g_lobbySalonRows[0].name[0]);
 // A different selected row cannot be cancelled by the old row's unselect.
 put(frame,0x18,other);caption=F(L"Asia 001");lobbySalonNameObserve(0,frame,&caption);put(frame,0x20,anim+0x9B);lobbySalonFocusObserve(other,frame,hover);CHECK(extendedEqual(g_lobbySalonPending,(const WCHAR*)L"Asia 001"));put(frame,0x20,anim+0xFA);lobbySalonFocusObserve(row,frame,normal);CHECK(g_lobbySalonFocused==other&&g_lobbySalonPending[0]);
 put(frame,0x20,script+0x169);lobbySalonConditionObserve(tbOff,frame,&status);CHECK(extendedEqual(g_lobbySalonPending,(const WCHAR*)L"Asia 001"));
 const void*gotOwner=0; i32 gotIndex=-1; BOOL selected=FALSE;put(frame,0x20,anim+0x9B);CHECK(!lobbySalonFocusSite(other,frame,normal,&gotOwner,&gotIndex,&selected));put(idx,0x3C,(i32)8);CHECK(!lobbySalonFocusSite(other,frame,hover,&gotOwner,&gotIndex,&selected));put(idx,0x3C,(i32)4);put(other,0x80,(i32)-1);CHECK(!lobbySalonFocusSite(other,frame,hover,&gotOwner,&gotIndex,&selected));
 printf("Actual salon label, condition, keyboard focus, Stop fence, reuse and unselect: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
