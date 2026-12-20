#include "../src/Tekken8UIReader.cpp"
#include "../src/GhostDownloadFocusCompletion.h"
#include <stdio.h>
#include <string.h>
template<class T>static void put(u8*data,unsigned int off,T value){memcpy(data+off,&value,sizeof(value));}
static BOOL nativeGood=FALSE;static int observerCalls=0;static void*observedWidget=0;static void*observedAnimation=0;
typedef void*(*TestNative)(void*,void*,float,i32,u8,float,bool);
static void*testNative(void*widget,void*animation,float start,i32 loops,u8 mode,float speed,bool restore){
    nativeGood=widget==(void*)0x12340000&&animation==(void*)0x56780000&&start==0.625f&&loops==37&&mode==2&&speed==1.75f&&restore;
    return (void*)0x1122334455667788ULL;
}
static void(*clobberVolatile)()=0;
static void testObserver(void*widget,const void*,void*animation){++observerCalls;observedWidget=widget;observedAnimation=animation;clobberVolatile();}
int main(){
    int failures=0;
#define CHECK(value) do{if(!(value)){++failures;printf("FAIL line %d: %s\n",__LINE__,#value);}}while(0)
    u8 script[0xEC0]={0},frame[0x90]={0},widget[0x200]={0},owner[0x50]={0},objectClass[0x50]={0};
    u8 indexProperty[0x60]={0},animationProperty[0x60]={0};const u8*types[3]={0};types[2]=owner+0x30;
    put(owner,0x38,(i32)2);put(objectClass,0x38,(i32)2);put(objectClass,0x30,types);put(widget,0x10,objectClass);
    put(indexProperty,0x10,owner);put(indexProperty,0x38,(i32)1);put(indexProperty,0x3C,(i32)4);put(indexProperty,0x4C,(i32)0x80);
    put(animationProperty,0x10,owner);put(animationProperty,0x38,(i32)1);put(animationProperty,0x3C,(i32)8);put(animationProperty,0x4C,(i32)0x88);
    void*animation=(void*)0xCAFED000;put(widget,0x80,(i32)5);put(widget,0x88,animation);put(frame,0x20,script+0xA56);
    script[0xC1]=0x68;const u8 launch[]={0x1D,2,0,0,0,1};memcpy(script+0xCA,launch,sizeof(launch));put(script,0xD0,indexProperty);script[0xD8]=0x16;
    const u8 entry[]={6,0xBA,0x0E,0,0,0x0F};memcpy(script+0x609,entry,sizeof(entry));script[0xA31]=0x1C;script[0xA3A]=1;put(script,0xA3B,animationProperty);
    const u8 args[]={0x1E,0,0,0,0,0x1D,0,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16,0x14};memcpy(script+0xA43,args,sizeof(args));
    i32 index=-1;CHECK(ghostDownloadFocusIndex(widget,animation,frame,&index)&&index==5);
    // A normal/unselect animation or different Blueprint must not read rows.
    CHECK(!ghostDownloadFocusIndex(widget,(void*)0xCAFED001,frame,&index));
    script[0x60E]=0x0E;CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));script[0x60E]=0x0F;
    put(frame,0x20,script+0xABD);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(frame,0x20,script+0xA56);
    // Field ownership, scalar size, capacity, safe invalid reads and bounds.
    types[2]=objectClass;CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));types[2]=owner+0x30;
    put(objectClass,0x38,(i32)1);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(objectClass,0x38,(i32)2);
    put(indexProperty,0x3C,(i32)8);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(indexProperty,0x3C,(i32)4);
    put(indexProperty,0x38,(i32)2);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(indexProperty,0x38,(i32)1);
    put(indexProperty,0x4C,(i32)0x100001);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(indexProperty,0x4C,(i32)0x80);
    put(widget,0x80,(i32)-1);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(widget,0x80,(i32)128);CHECK(!ghostDownloadFocusIndex(widget,animation,frame,&index));put(widget,0x80,(i32)5);
    CHECK(!ghostDownloadFocusIndex((void*)1,animation,frame,&index));CHECK(!ghostDownloadFocusIndex(widget,animation,(void*)1,&index));
    // Cache misses stay silent. A validated selected cached row is deferred.
    memset(g_downloadedGhostPending,0,sizeof(g_downloadedGhostPending));g_ghostDownloadMaximum=64;g_ghostDownloadRows[5].valid=FALSE;
    ghostDownloadFocusObserve(widget,frame,animation);CHECK(!g_downloadedGhostPending[0].pending);
    copyW(g_ghostDownloadRows[5].name,512,(const WCHAR*)L"Ghost Five");g_ghostDownloadRows[5].valid=TRUE;
    ghostDownloadFocusObserve(widget,frame,animation);CHECK(!g_downloadedGhostPending[0].pending); // Stale global local rows never describe this widget.
    u8 nameProperty[0x60]={0},fighterProperty[0x60]={0};
    put(nameProperty,0x10,owner);put(nameProperty,0x38,(i32)1);put(nameProperty,0x3C,(i32)16);put(nameProperty,0x4C,(i32)0xA0);
    put(fighterProperty,0x10,owner);put(fighterProperty,0x38,(i32)1);put(fighterProperty,0x3C,(i32)4);put(fighterProperty,0x4C,(i32)0xB0);
    g_profileGhostProperties[0]={owner,nameProperty,fighterProperty};WCHAR*actualName=(WCHAR*)L"Online player ghost";FStringRaw actual={actualName,20,20};put(widget,0xA0,actual);put(widget,0xB0,(i32)-1);
    ghostDownloadFocusObserve(widget,frame,animation);CHECK(g_downloadedGhostPending[0].pending&&extendedEqual(g_downloadedGhostPending[0].text,(const WCHAR*)L"Duch: 6. Online player ghost"));
    memset(g_downloadedGhostPending,0,sizeof(g_downloadedGhostPending));g_ghostDownloadMaximum=5;put(widget,0xA0,FStringRaw{});ghostDownloadFocusObserve(widget,frame,animation);CHECK(!g_downloadedGhostPending[0].pending);

    // Execute emitted relay. The observer actively destroys all volatile GPRs
    // and XMM0..5; native must still receive integer, float and stack arguments.
    u8*memory=(u8*)VirtualAlloc(0,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);CHECK(memory!=0);
    if(memory){
        unsigned int p=0;const u8 xorXmm[]={0x0F,0x57,0xC0};
        for(int i=0;i<6;i++){memory[p++]=xorXmm[0];memory[p++]=xorXmm[1];memory[p++]=(u8)(0xC0+i*9);}
        const u8 regCodes[7]={0,1,2,0,1,2,3};
        for(int i=0;i<7;i++){memory[p++]=(i<3?0x48:0x49);memory[p++]=(u8)(0xB8+regCodes[i]);for(int j=0;j<8;j++)memory[p++]=(u8)(0xA0+i);}
        memory[p++]=0xC3;clobberVolatile=(void(*)())memory;
        unsigned int size=ghostFocusEmitRelay(memory+0x100,(const void*)&testObserver,(const void*)&testNative);CHECK(size<0x200);
        FlushInstructionCache(GetCurrentProcess(),memory,0x1000);
        void*result=((TestNative)(memory+0x100))((void*)0x12340000,(void*)0x56780000,0.625f,37,2,1.75f,true);
        CHECK(nativeGood&&result==(void*)0x1122334455667788ULL&&observerCalls==1&&observedWidget==(void*)0x12340000&&observedAnimation==(void*)0x56780000);
        // Tail jump must use RIP-indirect encoding, so RAX is not overwritten.
        CHECK(memory[0x100+size-14]==0xFF&&memory[0x100+size-13]==0x25);
        VirtualFree(memory,0,MEM_RELEASE);
    }
    printf("Ghost Download focus fingerprint, ownership, silence, deferred name and executed relay ABI: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);
    return failures?1:0;
}


