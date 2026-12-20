#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,forwarded=0;static i32 receivedId=-1,receivedPadding=-1;static const TArrayRaw*receivedStates=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16((const WCHAR*)s)+1,(i32)wlen16((const WCHAR*)s)+1};return f;}
static void nativeSelect(void*,i32 id,i32 padding,const TArrayRaw*states){
    ++forwarded;receivedId=id;receivedPadding=padding;receivedStates=states;
    // Native may destroy the state array, rewrite the menu/localization cache
    // and call StopSpeaking. The selected utterance must already be owned.
    if(states&&states->data)memset(states->data,0,states->num);
    CachedMenu*m=menuForSelect(id);if(m)for(int i=0;i<m->count;i++)copyW(m->items[i].textId,MAX_TEXT_ID,(const WCHAR*)L"Mutated native label");
    ++g_globalNativeStopGeneration;
}
static void expect(const wchar_t*text){WCHAR out[1024]={0};CHECK(g_pendingSpeechStopGeneration==g_globalNativeStopGeneration);globalNativeStopDrain();CHECK(takeSpeech(out,1024));CHECK(extendedEqual(out,(const WCHAR*)text));}
int main(){
    g_speechSeq=g_speechConsumed=0;g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;g_origSelect=nativeSelect;
    u8 rows[2][0x20]={0};i32 ids[2]={41,42};memcpy(rows[0],ids,4);memcpy(rows[1],ids+1,4);FStringRaw create=F(L"Create session"),search=F(L"Search session");memcpy(rows[0]+8,&create,sizeof(create));memcpy(rows[1]+8,&search,sizeof(search));TArrayRaw items={rows,2,2};
    onCreateMenusTap((void*)0x1885,7,1,&items);u8 state[2]={1,0};TArrayRaw states={state,2,2};onSelectMenusTap((void*)0x1885,7,0,&states);expect(L"Create session");CHECK(!state[0]&&!state[1]);
    onCreateMenusTap((void*)0x1885,7,1,&items);state[0]=0;state[1]=1;onSelectMenusTap((void*)0x1885,7,0,&states);expect(L"Search session");
    // A one-element visible page uses item_padding, rather than its local index.
    onCreateMenusTap((void*)0x1885,7,1,&items);state[0]=1;states.num=1;onSelectMenusTap((void*)0x1885,7,1,&states);expect(L"Search session");CHECK(receivedPadding==1&&receivedId==7&&receivedStates==&states&&forwarded==3);
    state[0]=2;onSelectMenusTap((void*)0x1885,7,0,&states);WCHAR out[1024]={0};CHECK(!takeSpeech(out,1024));CHECK(forwarded==4);
    printf("Actual main-menu selected text survives native Stop, consumed states and cache mutation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
