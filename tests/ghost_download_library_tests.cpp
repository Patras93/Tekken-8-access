#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static WCHAR returnedName[]={'D','o','w','n','l','o','a','d','e','d',' ','P','l','a','y','e','r',0};
static const WCHAR expectedName[]={'D','o','w','n','l','o','a','d','e','d',' ','P','l','a','y','e','r',0};
static int getCalls=0,countValue=128,targetType=-1,targetIndex=-1;
static bool fakeGet(i32 index,FStringRaw*name,i32*rank,i32*fighter,i32*power,i64*date,bool*won){
    ++getCalls;
    if(index==7)return false;
    name->data=returnedName;name->num=name->max=18;
    *rank=29;*fighter=8;*power=123456;*date=456;*won=true;return true;
}
static i32 fakeCount(){return countValue;}
static void fakeTarget(i32 type,i32 index){targetType=type;targetIndex=index;}
int main(){
    g_ghostDownloadGetOrig=&fakeGet;g_ghostDownloadCountOrig=&fakeCount;g_ghostDownloadTargetOrig=&fakeTarget;
    g_speechSeq=g_speechConsumed=0;
    memset(g_downloadedGhostPending,0,sizeof(g_downloadedGhostPending));
    memset(g_extendedEntries,0,sizeof(g_extendedEntries));
    BOOL ok=ghostDownloadCountTap()==128;
    FStringRaw name={0,0,0};i32 rank=-1,fighter=-1,power=-1;i64 date=-1;bool won=false;
    for(int i=0;i<6;i++)ok=ok&&ghostDownloadGetTap(i,&name,&rank,&fighter,&power,&date,&won);
    ok=ok&&getCalls==6&&name.data==returnedName&&rank==29&&fighter==8&&power==123456&&date==456&&won;
    ok=ok&&g_ghostDownloadRows[5].valid&&extendedEqual(g_ghostDownloadRows[5].name,expectedName);
    // Simulate caller destroying the engine output immediately after return.
    returnedName[0]=L'X';name.data=0;name.num=name.max=0;
    ok=ok&&extendedEqual(g_ghostDownloadRows[5].name,expectedName);
    ok=ok&&!ghostDownloadGetTap(7,&name,&rank,&fighter,&power,&date,&won)&&!g_ghostDownloadRows[7].valid;
    // Same capacity does not discard rows; changed capacity invalidates them.
    ok=ok&&ghostDownloadCountTap()==128&&g_ghostDownloadRows[5].valid;
    countValue=64;ok=ok&&ghostDownloadCountTap()==64&&!g_ghostDownloadRows[5].valid;
    ok=ok&&extendedEqual(g_ghostDownloadRows[5].name,expectedName);
    ghostDownloadTargetTap(2,5);ok=ok&&targetType==2&&targetIndex==5;
    WCHAR speech[1024]={0};ok=ok&&!takeSpeech(speech,1024)&&!speech[0];
    for(int i=0;i<3;i++)ok=ok&&!g_downloadedGhostPending[i].pending;
    for(int i=0;i<64;i++)ok=ok&&!g_extendedEntries[i].pending;
    printf("Ghost Download library ABI, lifetime and no enumeration speech: %s\n",ok?"PASSED":"FAILED");
    return ok?0:1;
}

