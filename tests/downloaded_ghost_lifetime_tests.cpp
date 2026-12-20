#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int forwarded=0;
static void consumeTitle(void*,i32 index,const FStringRaw*text){
    if(index==4)++forwarded;
    // Reproduce a setter that consumes the caller's string before returning.
    ((FStringRaw*)text)->data=0;((FStringRaw*)text)->num=0;
}
static void consumeOnlineId(void*,i32 index,const FStringRaw*text){
    if(index==1)++forwarded;
    ((FStringRaw*)text)->data=0;((FStringRaw*)text)->num=0;
    ++g_globalNativeStopGeneration;
}
static i32 receivedSelector=-1;
static const TArrayRaw*receivedItems=0;
static void forwardGhostList(void*,i32 selector,const TArrayRaw*items){
    receivedSelector=selector;receivedItems=items;
}
int main(){
    WCHAR title[]={'G','h','o','s','t',' ','t','i','t','l','e',0};
    FStringRaw value={title,12,12};
    memset(g_extendedEntries,0,sizeof(g_extendedEntries));
    g_extendedFirstPending=0;g_extendedOrder=0;
    g_downloadedGhostShogoOrig=&consumeTitle;
    downloadedGhostShogoTap((void*)1879,4,&value);
    WCHAR out[1024]={0};
    g_downloadedGhostSpeechDue=GetTickCount64();
    g_globalNativeStopFenceUntil=GetTickCount64()+90ULL;
    downloadedGhostDrain(out,1024);
    BOOL ok=forwarded==1&&!out[0]&&!value.data&&g_downloadedGhostPending[2].pending;
    g_globalNativeStopFenceUntil=0;downloadedGhostDrain(out,1024);
    ok=ok&&extendedEqual(out,title)&&!g_downloadedGhostPending[2].pending;
    out[0]=0;downloadedGhostDrain(out,1024);ok=ok&&!out[0];
    value.data=title;value.num=value.max=12;
    g_speechSeq=g_speechConsumed=0;g_onlineId=&consumeOnlineId;
    onlineIdTap((void*)1879,1,&value);
    out[0]=0;
    ok=ok&&forwarded==2&&takeSpeech(out,1024)&&extendedEqual(out,title)&&!value.data;
    ok=ok&&g_pendingSpeechStopGeneration==g_globalNativeStopGeneration;
    // The wrapper places EDX scalar and R8 array in separate parameters.
    // This older Ghost-vs-Ghost route is not proof of the user's screen.
    TArrayRaw items={0,0,0};g_ghostListOrig=&forwardGhostList;
    ghostListTap((void*)1880,42,&items);
    ok=ok&&receivedSelector==42&&receivedItems==&items;
    printf("Downloaded Ghost FString lifetime: %s\n",ok?"PASSED":"FAILED");
    return ok?0:1;
}
