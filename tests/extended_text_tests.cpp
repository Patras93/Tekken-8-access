#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0;
#define CHECK(x) do { if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);failures++;} }while(0)
static const WCHAR* W(const wchar_t*s){return (const WCHAR*)s;}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16(W(s))+1,(i32)wlen16(W(s))+1};return f;}
static FStringRaw* rankingFTextToString(FStringRaw*out,const void*text){
    const wchar_t*label=0;memcpy(&label,text,sizeof(label));
    if(label)*out=F(label);else *out={0,0,0};return out;
}
static void reset(){memset(g_extendedEntries,0,sizeof(g_extendedEntries));g_extendedFirstPending=0;g_extendedOrder=0;g_extendedOverflow=FALSE;}
static BOOL takeOptionsSpeech(WCHAR*out,int cap){BOOL ready=takeSpeech(out,cap);g_optionsFocusDue=GetTickCount64();if(optionsFocusDrain(out,cap))ready=TRUE;return ready;}
static void* gotSelf;static const FStringRaw*gotA,*gotB;static u8 gotFlag;static int calls;
static void original2(void*s,const FStringRaw*a,const FStringRaw*b,u8 flag){gotSelf=s;gotA=a;gotB=b;gotFlag=flag;++calls;}
static void valueTestNativeChange(void*,i32,u8){}
static DWORD WINAPI produce(LPVOID arg){
    int channel=(int)(SIZE_T)arg;FStringRaw f=F(L"Concurrent text");
    for(int i=0;i<1000;i++)extendedCapture(channel,(void*)(SIZE_T)(channel+1),&f,0);
    return 0;
}
extern "C" __declspec(dllimport) DWORD WINAPI WaitForSingleObject(HANDLE,DWORD);
int main(){
    WCHAR out[8192];FStringRaw a=F(L"Title"),b=F(L"Description"),c=F(L"Updated"),empty=F(L"");
    void*self=(void*)1;
    reset();extendedCapture(0,self,&a,0);extendedCapture(1,self,&b,0);out[0]=0;extendedDrain(out,8192,TRUE);
    CHECK(extendedEqual(out,W(L"Title. Description")));
    extendedCapture(0,self,&a,0);out[0]=0;extendedDrain(out,8192,TRUE);CHECK(!out[0]);
    reset();extendedCapture(0,self,&a,0);extendedCapture(0,self,&c,0);out[0]=0;extendedDrain(out,8192,TRUE);CHECK(extendedEqual(out,W(L"Updated")));
    reset();extendedCapture(0,self,&a,0);extendedCapture(0,self,&empty,0);out[0]=0;extendedDrain(out,8192,TRUE);CHECK(!out[0]);
    reset();extendedCapture(0,self,&a,&b);copyW(out,8192,W(L"Menu"));extendedDrain(out,8192,TRUE);CHECK(extendedEqual(out,W(L"Menu. Title. Description")));
    reset();extendedCapture(0,self,&a,0);out[0]=0;extendedDrain(out,8192,FALSE);CHECK(!out[0]);Sleep(65);extendedDrain(out,8192,FALSE);CHECK(extendedEqual(out,W(L"Title")));
    reset();FStringRaw bad={(WCHAR*)1,50,50};extendedCapture(0,self,&bad,0);out[0]=0;extendedDrain(out,8192,TRUE);CHECK(!out[0]);
    reset();extendedCapture(0,self,&a,0);out[0]=0;extendedDrain(out,3,TRUE);CHECK(!out[0]);
    reset();HANDLE threads[4];for(int i=0;i<4;i++)threads[i]=CreateThread(0,0,produce,(LPVOID)(SIZE_T)i,0,0);
    for(int i=0;i<4;i++){CHECK(threads[i]!=0);WaitForSingleObject(threads[i],0xffffffffUL);CloseHandle(threads[i]);}
    out[0]=0;extendedDrain(out,8192,TRUE);CHECK(out[0]!=0);CHECK(!g_extendedFirstPending);
    // Verify the most complex added ABI forwards both string pointers and its byte unchanged.
    reset();int channel=-1;
    // New-build SetSortText wrapper, independently anchored by its event name.
    for(int i=0;i<(int)(sizeof(kExtendedSites)/sizeof(kExtendedSites[0]));i++)if(kExtendedSites[i].target==0x02CB5510ULL)channel=kExtendedSites[i].channel;
    CHECK(channel>=0);g_extendedOriginals[channel]=(void*)&original2;
    typedef void(*Tap)(void*,const FStringRaw*,const FStringRaw*,u8);
    ((Tap)kExtendedTaps[channel])(self,&a,&b,0xA5);
    CHECK(calls==1&&gotSelf==self&&gotA==&a&&gotB==&b&&gotFlag==0xA5);
    out[0]=0;extendedDrain(out,8192,TRUE);CHECK(extendedEqual(out,W(L"Title. Description")));
    // A mismatch in the final site must leave every earlier instruction intact.
    u8*fake=(u8*)VirtualAlloc(0,0x0A746000ULL,MEM_RESERVE|MEM_COMMIT,0x04);
    CHECK(fake!=0);
    if(fake){
        g_moduleBase=fake;const int count=sizeof(kExtendedSites)/sizeof(kExtendedSites[0]);
        for(int i=0;i<count;i++)memcpy(fake+kExtendedSites[i].site,kExtendedSites[i].bytes,5);
        fake[kExtendedSites[count-1].site]=0x90;
        CHECK(!installExtendedText());
        for(int i=0;i<count-1;i++)CHECK(memcmp(fake+kExtendedSites[i].site,kExtendedSites[i].bytes,5)==0);
        for(int i=0;i<6;i++)memcpy(fake+kAQDetailSites[i].call,kAQDetailSites[i].bytes,5);
        fake[kAQDetailSites[5].call]=0x90;
        CHECK(!installArcadeQuestDetail());
        for(int i=0;i<5;i++)CHECK(memcmp(fake+kAQDetailSites[i].call,kAQDetailSites[i].bytes,5)==0);
        for(int i=0;i<4;i++)memcpy(fake+kTaskNoticeSites[i].site,kTaskNoticeSites[i].bytes,5);
        fake[kTaskNoticeSites[3].site]=0x90;CHECK(!installTaskNotice());
        for(int i=0;i<3;i++)CHECK(memcmp(fake+kTaskNoticeSites[i].site,kTaskNoticeSites[i].bytes,5)==0);
        VirtualFree(fake,0,MEM_RELEASE);g_moduleBase=0;
    }
    // Ranked-search style left/right change: SetValue has no label FString.
    reset();memset(g_options,0,sizeof(g_options));
    g_speechSeq=g_speechConsumed=0;g_hasPrimarySpeech=FALSE;
    u8 initial[0x30]={0},changed[0x30]={0};
    FStringRaw label=F(L"Rank range"),oldValue=F(L"Within 3 ranks"),newValue=F(L"Any rank");
    memcpy(initial+8,&label,sizeof(label));memcpy(initial+0x18,&oldValue,sizeof(oldValue));
    memcpy(changed+0x18,&newValue,sizeof(newValue));
    optionsAddRow(self,initial,4);optionsSelectTap(self,0);
    out[0]=0;CHECK(takeOptionsSpeech(out,8192));CHECK(extendedEqual(out,W(L"Rank range, Within 3 ranks")));
    optionsSetValueTap(self,0,changed);
    FStringRaw help=F(L"Change the search conditions");
    informationBarOnSetMessageTap(self,0,0,0,&help);
    out[0]=0;CHECK(takeOptionsSpeech(out,8192));CHECK(extendedEqual(out,W(L"Rank range, Any rank")));
    CHECK(extendedEqual(optionsContext(self,FALSE)->rows[0].label,W(L"Rank range")));
    // A help callback immediately after consumption must not interrupt the value.
    informationBarOnSetMessageTap(self,0,0,0,&help);out[0]=0;CHECK(!takeOptionsSpeech(out,8192));
    // Callback order reversed; primary selection replaces pending help.
    g_hasPrimarySpeech=FALSE;informationBarOnSetMessageTap(self,0,0,0,&help);
    optionsSetValueTap(self,0,initial);out[0]=0;CHECK(takeOptionsSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Rank range, Within 3 ranks")));
    // Updating a different row never changes selection or announces its value.
    optionsAddRow(self,initial,4);optionsSetValueTap(self,1,changed);
    out[0]=0;CHECK(!takeOptionsSpeech(out,8192));CHECK(optionsContext(self,FALSE)->cursor==0);
    // Selection can arrive before descriptors; retain its index until update.
    void*early=(void*)22;optionsSelectTap(early,0);optionsAddRow(early,initial,4);
    optionsSetValueTap(early,0,changed);out[0]=0;CHECK(takeOptionsSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Rank range, Any rank")));
    // The old value must disappear when the game clears it.
    u8 cleared[0x30]={0};optionsSetValueTap(early,0,cleared);
    out[0]=0;CHECK(takeOptionsSpeech(out,8192));CHECK(extendedEqual(out,W(L"Rank range")));
    // Standalone help remains available after the short priority grace window.
    Sleep(210);informationBarOnSetMessageTap(self,0,0,0,&help);
    out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Change the search conditions")));
    // The matching dialog uses a separate descriptor + native integer map.
    memset(g_values,0,sizeof(g_values));g_speechSeq=g_speechConsumed=0;
    u8 vd[0x40]={0},owner[0x200]={0},entries[32]={0};
    i32 id=1,current=1;FStringRaw vl=F(L"Connection quality");
    FStringRaw choices[4]={F(L"5 only"),F(L"4 or above"),F(L"3 or above"),F(L"No restrictions")};
    TArrayRaw va={choices,4,4};memcpy(vd,&id,4);memcpy(vd+8,&vl,16);memcpy(vd+0x20,&va,16);memcpy(vd+0x30,&current,4);
    valueCapture(self,vd);ValueContext*vc=valueContext(self);vc->selected=1;
    valueSpeak(valueRow(vc,1,FALSE));out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Connection quality. 4 or above")));
    // Both input routes retrieve the actual committed integer, not a direction counter.
    for(int offset=0x58;offset<=0xA8;offset+=0x50){
        u8*ep=entries;i32 num=1,size=1,slot=0,next=-1,actual=3;
        memcpy(owner+offset,&ep,8);memcpy(owner+offset+8,&num,4);memcpy(owner+offset+0x48,&size,4);memcpy(owner+offset+0x38,&slot,4);
        memcpy(entries,&id,4);memcpy(entries+4,&actual,4);memcpy(entries+8,&next,4);
        i32 got=-1;CHECK(valueNativeIndex(owner,offset,1,&got)&&got==3);
        CHECK(!valueNativeIndex(owner,offset,2,&got));
        g_valueChange=valueTestNativeChange;
        if(offset==0x58)valueChangeBTap(self,1,0,owner);else valueChangeATap(self,1,0,owner);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Connection quality. No restrictions")));
        actual=0;memcpy(entries+4,&actual,4);if(offset==0x58)valueChangeBTap(self,1,0,owner);else valueChangeATap(self,1,0,owner);
        out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Connection quality. 5 only")));
        // Invalid buckets must not be followed.
        slot=100;memcpy(owner+offset+0x38,&slot,4);CHECK(!valueNativeIndex(owner,offset,1,&got));
    }
    // Empty labels retain their ordinal position; no shifting to a neighboring value.
    choices[1]=F(L"");valueCapture(self,vd);CHECK(valueRow(vc,1,FALSE)->count==4);
    CHECK(!valueRow(vc,1,FALSE)->values[1][0]);CHECK(extendedEqual(valueRow(vc,1,FALSE)->values[2],W(L"3 or above")));
    // Arcade Quest: real selection before content must survive both channels.
    memset(g_aqDetail,0,sizeof(g_aqDetail));g_speechSeq=g_speechConsumed=0;
    void*aq=(void*)1847;FStringRaw task=F(L"Task"), status=F(L"In progress"),done=F(L"Complete");
    aqDetailCursorTap(aq,1);
    aqDetailAddTap(aq,&task,&status,0,0,0,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    aqDetailAddTap(aq,&task,&status,0,0,0,0);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Task, In progress")));
    // No repeated announcements for an unchanged active row.
    aqDetailUpdateTap(aq,1,&task,&status,0,0,0,0,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    aqDetailUpdateTap(aq,0,&task,&done,0,0,0,0,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    aqDetailUpdateTap(aq,1,&task,&done,0,0,0,0,0);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Task, Complete")));
    aqDetailRateTap(aq,1,3);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Task, Complete, 3")));
    aqDetailRateTap(aq,1,3);out[0]=0;CHECK(!takeSpeech(out,8192));
    aqDetailCursorTap(aq,-1);aqDetailCursorTap(aq,1);out[0]=0;CHECK(takeSpeech(out,8192));
    aqDetailClearTap(aq);aqDetailCursorTap(aq,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    FStringRaw unknown=F(L"TEXT_NONEXISTENT_AQ_1847");
    aqDetailAddTap(aq,&unknown,&unknown,0,0,0,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    aqDetailUpdateTap(aq,64,&task,&done,0,0,0,0,0);aqDetailRateTap(aq,-1,9);out[0]=0;CHECK(!takeSpeech(out,8192));
    // Lists rebuild silently without a selected row, empty rows preserve indexing.
    aqDetailClearTap(aq);aqDetailAddTap(aq,0,0,0,0,0,0);aqDetailAddTap(aq,&task,&status,0,0,0,0);
    out[0]=0;CHECK(!takeSpeech(out,8192));aqDetailCursorTap(aq,1);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Task, In progress")));
    memset(g_arcadeQuestTask,0,sizeof(g_arcadeQuestTask));g_arcadeQuestTaskLast[0]=0;
    arcadeQuestTaskCursorTap(aq,1);arcadeQuestTaskAddTap(aq,&task,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    arcadeQuestTaskAddTap(aq,&done,0);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Complete")));
    // Completion is announced only on the completion event, never on title/set/out.
    memset(g_taskNotices,0,sizeof(g_taskNotices));memset(g_taskNames,0,sizeof(g_taskNames));
    g_speechSeq=g_speechConsumed=0;
    g_taskNames[0].used=TRUE;g_taskNames[0].name=123;copyW(g_taskNames[0].text,512,W(L"Win a match"));
    taskNoticeSetTap(aq,4,123);out[0]=0;CHECK(!takeSpeech(out,8192));
    taskNoticeInTap(aq,4);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Zadanie uko\u0144czone. Win a match")));
    taskNoticeInTap(aq,4);out[0]=0;CHECK(!takeSpeech(out,8192));
    taskNoticeSetTap(aq,4,123);taskNoticeInTap(aq,4);out[0]=0;CHECK(!takeSpeech(out,8192));
    taskNoticeOutTap(aq,4);out[0]=0;CHECK(!takeSpeech(out,8192));
    taskNoticeSetTap(aq,4,999);taskNoticeInTap(aq,4);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Zadanie uko\u0144czone")));
    taskNoticeInTap(aq,-1);taskNoticeInTap(0,4);out[0]=0;CHECK(!takeSpeech(out,8192));
    taskNoticeSetTap((void*)1848,4,123);taskNoticeInTap((void*)1848,4);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Zadanie uko\u0144czone. Win a match")));
    // v1.8.72: a Stop must discard older speech but preserve speech queued
    // after that Stop, even when both arrive before the worker runs.
    g_speechSeq=g_speechConsumed=0;g_pendingSpeechStopGeneration=0;
    g_globalNativeStopGeneration=g_globalNativeStopHandledGeneration=0;
    g_globalNativeSpeakSeq=g_globalNativeSpeakConsumed=0;
    g_globalNativeSpeakPendingStopGeneration=0;g_globalNativeStopFenceUntil=0;
    FStringRaw oldSpeech=F(L"Old item"),newSpeech=F(L"New focused item");
    queueSpeech(W(L"Old item"));
    ++g_globalNativeStopGeneration;
    CHECK(globalNativeStopDrain());
    out[0]=0;CHECK(!takeSpeech(out,8192));
    queueSpeech(W(L"New focused item"));
    out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(!globalNativeStopFenceDrain(out,8192,TRUE));
    CHECK(extendedEqual(out,W(L"New focused item")));

    // The delayed native fallback obeys the same event ordering.
    g_globalNativeStopFenceUntil=0;
    globalNativeSpeakTap(self,&oldSpeech);
    ++g_globalNativeStopGeneration;
    CHECK(globalNativeStopDrain());
    out[0]=0;globalNativeSpeakDrain(out,8192);CHECK(!out[0]);
    globalNativeSpeakTap(self,&newSpeech);
    CHECK(!globalNativeStopFenceDrain(out,8192,FALSE));
    Sleep(65);out[0]=0;globalNativeSpeakDrain(out,8192);
    CHECK(extendedEqual(out,W(L"New focused item")));

    // Duplicate text after Stop is a new event and cannot be mistaken for
    // the identical pending line from the previous generation.
    g_globalNativeStopFenceUntil=0;
    globalNativeSpeakTap(self,&newSpeech);
    ++g_globalNativeStopGeneration;
    globalNativeSpeakTap(self,&newSpeech);
    CHECK(globalNativeStopDrain());
    CHECK(g_globalNativeSpeakSeq!=g_globalNativeSpeakConsumed);
    CHECK(g_globalNativeSpeakPendingStopGeneration==g_globalNativeStopHandledGeneration);
    // v1.8.73: Downloaded Ghost screen and selected-player speech settle
    // beyond the native Stop fence instead of disappearing during entry.
    g_globalNativeSpeakConsumed=g_globalNativeSpeakSeq;
    g_globalNativeSpeakPending[0]=0;
    g_globalNativeStopFenceUntil=GetTickCount64()+90ULL;
    copyW(g_ghostScreenPending,1200,W(L"Pobrany duch. Walcz przeciwko pobranym duchom. 2"));
    g_ghostScreenLast[0]=0;g_ghostScreenLastAt=0;g_ghostScreenDue=GetTickCount64()+25ULL;
    Sleep(30);out[0]=0;
    CHECK(globalNativeStopFenceDrain(out,8192,FALSE));CHECK(!out[0]);
    Sleep(65);out[0]=0;CHECK(!globalNativeStopFenceDrain(out,8192,FALSE));
    ghostBattleDrain(out,8192);
    CHECK(extendedEqual(out,W(L"Pobrany duch. Walcz przeciwko pobranym duchom. 2")));
    out[0]=0;ghostBattleDrain(out,8192);CHECK(!out[0]);
    // Immediate redraws remain quiet, while a later entry with the same count
    // must be announced again instead of being deduplicated forever.
    copyW(g_ghostScreenPending,1200,W(L"Pobrany duch. Walcz przeciwko pobranym duchom. 2"));
    g_ghostScreenDue=GetTickCount64();out[0]=0;ghostBattleDrain(out,8192);CHECK(!out[0]);
    g_ghostScreenLastAt=GetTickCount64()-1000ULL;
    copyW(g_ghostScreenPending,1200,W(L"Pobrany duch. Walcz przeciwko pobranym duchom. 2"));
    g_ghostScreenDue=GetTickCount64();out[0]=0;ghostBattleDrain(out,8192);
    CHECK(extendedEqual(out,W(L"Pobrany duch. Walcz przeciwko pobranym duchom. 2")));

    g_globalNativeStopFenceUntil=0;g_offlineGhostLast[0]=0;g_offlineGhostLastAt=0;
    FStringRaw ghostName=F(L"Player ghost, Jin");
    offlineGhostInfoTap((void*)1873,0,&ghostName,0);
    out[0]=0;offlineGhostInfoDrain(out,8192);CHECK(!out[0]);
    Sleep(145);offlineGhostInfoDrain(out,8192);
    CHECK(extendedEqual(out,W(L"Player ghost, Jin")));
    out[0]=0;offlineGhostInfoDrain(out,8192);CHECK(!out[0]);
    offlineGhostInfoTap((void*)1873,0,&ghostName,0);g_offlineGhostDue=GetTickCount64();
    out[0]=0;offlineGhostInfoDrain(out,8192);CHECK(!out[0]);
    g_offlineGhostLastAt=GetTickCount64()-750ULL;
    offlineGhostInfoTap((void*)1873,0,&ghostName,0);g_offlineGhostDue=GetTickCount64();
    out[0]=0;offlineGhostInfoDrain(out,8192);CHECK(extendedEqual(out,W(L"Player ghost, Jin")));
    // v1.8.74: cursor can arrive before the visible ranking records.  Once
    // the exact player-name FText is submitted, the active row is repeated
    // with its name instead of remaining an unlabeled numeric position.
    g_speechSeq=g_speechConsumed=0;rankReset((void*)1874);g_rankDataCount=2;
    rankCursorTap((void*)1874,0);g_rankFocusDue=g_rankFocusWaitUntil=GetTickCount64();out[0]=0;CHECK(rankDrain(out,8192));
    CHECK(extendedEqual(out,W(L"1 of 2")));
    u8 rankRecord[0x88]={0};FStringRaw rankId=F(L"028030230719075838");memcpy(rankRecord+0x18,&rankId,sizeof(rankId));
    const wchar_t*rankName=L"Alice";memcpy(rankRecord+0x30,&rankName,sizeof(rankName));
    PFN_OnlineStructFTextToString savedRankConverter=g_onlineStructFTextToString;
    g_onlineStructFTextToString=rankingFTextToString;
    TArrayRaw rankRows={rankRecord,1,1};rankSubmitRowsTap((void*)1874,1,&rankRows,2);
    g_rankFocusDue=GetTickCount64();out[0]=0;CHECK(rankDrain(out,8192));CHECK(extendedEqual(out,W(L"1 of 2. Alice")));
    rankCursorTap((void*)1874,1);g_rankFocusDue=g_rankFocusWaitUntil=GetTickCount64();out[0]=0;CHECK(rankDrain(out,8192));CHECK(extendedEqual(out,W(L"2 of 2")));
    TArrayRaw badRankRows={(void*)1,129,129};rankSubmitRowsTap((void*)1874,1,&badRankRows,2);
    CHECK(g_rankVisibleCount==1); // Invalid partial page cannot erase validated names.
    g_onlineStructFTextToString=savedRankConverter;
    // v1.8.75: exact action FString routes announce their supplied text and
    // suppress only an immediate duplicate redraw.
    g_speechSeq=g_speechConsumed=0;g_actionTextLast[0]=0;g_actionTextLastAt=0;
    FStringRaw confirmText=F(L"Confirm selection"),skipText=F(L"Skip movie");
    actionConfirmTap((void*)1875,&confirmText);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Confirm selection")));
    actionConfirmTap((void*)1875,&confirmText);out[0]=0;CHECK(!takeSpeech(out,8192));
    actionSkipTap((void*)1875,&skipText);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Skip movie")));
    FStringRaw unresolvedAction=F(L"TEXT_NONEXISTENT_ACTION_1875");
    actionWaitConfirmTap((void*)1875,&unresolvedAction);out[0]=0;CHECK(!takeSpeech(out,8192));
    // v1.8.76: structured session records are copied before their destructive
    // original wrappers and duplicate fields are emitted only once.
    g_speechSeq=g_speechConsumed=0;g_onlineStructLast[0]=0;g_onlineStructLastAt=0;
    u8 hostRecord[0x38]={0};FStringRaw hostA=F(L"Host Alice"),hostB=F(L"Europe"),hostC=F(L"Room 7");
    memcpy(hostRecord+0x00,&hostA,sizeof(hostA));memcpy(hostRecord+0x10,&hostB,sizeof(hostB));memcpy(hostRecord+0x20,&hostC,sizeof(hostC));
    onlineStructHostTap((void*)1876,hostRecord);out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Host Alice. Europe. Room 7")));
    onlineStructHostTap((void*)1876,hostRecord);out[0]=0;CHECK(!takeSpeech(out,8192));
    FStringRaw sideName=F(L"Player Two");onlineStructPlayerNameTap((void*)1876,1,&sideName);
    out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Player Two")));

    // Customization item names settle through their dedicated drain.
    g_cusExactLastSpeech[0]=0;g_cusExactItemDue=0;
    FStringRaw itemName=F(L"Leather Jacket");cusExactItemTap((void*)1876,4,&itemName);
    Sleep(80);out[0]=0;customizationExactTextCompletionDrain(out,8192);
    CHECK(extendedEqual(out,W(L"Leather Jacket")));

    // v1.8.77: SetCommand and CurrentCommand share the same exact native index.
    FStringRaw ccCommand=F(L"Left punch"),ccDetail=F(L"Right kick");
    ccExactSetTap((void*)1877,17,&ccCommand,&ccDetail);ccExactCurrentTap((void*)1877,17);
    out[0]=0;CHECK(takeSpeech(out,8192));
    CHECK(extendedEqual(out,W(L"Left punch, Right kick")));
    ccExactCurrentTap((void*)1877,17);out[0]=0;CHECK(!takeSpeech(out,8192));

    // Semantically proven battle events announce once and retain unknown
    // scalar payloads without assigning them a side or round number.
    g_battleRoundDedupe=BattleRoundDedupe{};g_speechSeq=g_speechConsumed=0;
    battleRoundTap((void*)1877,99);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Round")));
    battleKoTap((void*)1877,1);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Knockout")));
    battleDoubleKoTap((void*)1877);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Double knockout")));
    battleTimeUpTap((void*)1877);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Time up")));
    battleHeatTap((void*)1877,1,1);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Heat")));
    battleRageTap((void*)1877,1,1);out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Rage")));
    // Jukebox lists carry their exact FString at +8 in proven 0x20/0x28 rows.
    g_speechSeq=g_speechConsumed=0;u8 bgmRows[0x40]={0},tabRows[0x50]={0};
    FStringRaw bgm0=F(L"Karma"),bgm1=F(L"Moonlit Wilderness");
    FStringRaw tab0=F(L"TEKKEN 7"),tab1=F(L"TEKKEN 8");
    memcpy(bgmRows+0x08,&bgm0,sizeof(bgm0));memcpy(bgmRows+0x28,&bgm1,sizeof(bgm1));
    memcpy(tabRows+0x08,&tab0,sizeof(tab0));memcpy(tabRows+0x30,&tab1,sizeof(tab1));
    TArrayRaw bgms={bgmRows,2,2},tabs={tabRows,2,2};
    jukeSetupTap((void*)1878,0,&bgms);jukeSelectTap((void*)1878,1,1);
    out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"Moonlit Wilderness")));
    jukeTabsTap((void*)1878,&tabs);jukeTabSelectTap((void*)1878,0);
    out[0]=0;CHECK(takeSpeech(out,8192));CHECK(extendedEqual(out,W(L"TEKKEN 7")));
    jukeSelectTap((void*)1878,0,0);out[0]=0;CHECK(!takeSpeech(out,8192));
    printf("Extended text tests: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
