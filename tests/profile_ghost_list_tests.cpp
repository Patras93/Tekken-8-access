#include "../src/Tekken8UIReader.cpp"
#include "../src/GhostDownloadFocusCompletion.h"

#include <stdio.h>
#include <string.h>
static int failures=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
template<class T>static void put(u8*d,int off,T value){memcpy(d+off,&value,sizeof(value));}
static FStringRaw F(const wchar_t*s){FStringRaw f={(WCHAR*)s,(i32)wlen16((const WCHAR*)s)+1,(i32)wlen16((const WCHAR*)s)+1};return f;}
static int requestedId=-1;
static void fighterName(void*,i32 id,FStringRaw*out){requestedId=id;*out=F(id==9?L"Jin":L"Kazuya");}
int main(){
    u8 scriptName[0x80]={0},scriptFighter[0x80]={0},frame[0x90]={0},widget[0x200]={0},other[0x200]={0},owner[0x50]={0},objectClass[0x50]={0};
    u8 nameProperty[0x60]={0},fighterProperty[0x60]={0},textProperty[0x60]={0};const u8*types[3]={0};types[2]=owner+0x30;
    put(owner,0x38,(i32)2);put(objectClass,0x38,(i32)2);put(objectClass,0x30,types);put(widget,0x10,objectClass);put(other,0x10,objectClass);
    put(nameProperty,0x10,owner);put(nameProperty,0x38,(i32)1);put(nameProperty,0x3C,(i32)16);put(nameProperty,0x4C,(i32)0x80);
    put(fighterProperty,0x10,owner);put(fighterProperty,0x38,(i32)1);put(fighterProperty,0x3C,(i32)4);put(fighterProperty,0x4C,(i32)0xA0);
    for(int i=0;i<2;i++){u8*s=i?scriptFighter:scriptName;s[0]=0x0F;s[9]=0;s[0x12]=0x68;s[0x1B]=1;put(s,0x1C,i?fighterProperty:nameProperty);if(i){s[0x24]=0x28;s[0x25]=0x16;s[0x26]=0x0F;}else{s[0x24]=0x16;s[0x25]=0x19;}}
    put(textProperty,0x10,owner);put(textProperty,0x38,(i32)1);put(textProperty,0x3C,(i32)8);put(textProperty,0x4C,(i32)0xB0);scriptName[0x26]=1;put(scriptName,0x27,textProperty);scriptName[0x2F]=0x17;scriptName[0x3B]=0x1B;put(frame,0x18,widget);put(frame,0x20,scriptName+0x25);profileGhostRegisterProperty(frame,FALSE);
    put(frame,0x20,scriptFighter+0x26);profileGhostRegisterProperty(frame,TRUE);
    CHECK(g_profileGhostProperties[0].name==nameProperty&&g_profileGhostProperties[0].fighter==fighterProperty);
    g_getFighterNameTextId=fighterName;g_unrealStringFree=0;
    put(widget,0x80,F(L"Player Alpha"));put(widget,0xA0,(i32)9);WCHAR out[640]={0};
    copyW(g_ghostDownloadRows[3].name,512,(const WCHAR*)L"Stale local ghost");g_ghostDownloadRows[3].valid=TRUE;g_ghostDownloadMaximum=64;
    CHECK(profileGhostFocusedText(widget,3,out,640));CHECK(extendedEqual(out,(const WCHAR*)L"Duch: 4. Player Alpha. Jin"));CHECK(requestedId==9);
    put(other,0x80,F(L"Player Beta"));put(other,0xA0,(i32)11);CHECK(profileGhostFocusedText(other,3,out,640));CHECK(extendedEqual(out,(const WCHAR*)L"Duch: 4. Player Beta. Kazuya"));
    // Values are reread on focus: same widget/index can now represent another player's row.
    put(widget,0x80,F(L"Player Gamma"));put(widget,0xA0,(i32)-1);CHECK(profileGhostFocusedText(widget,3,out,640));CHECK(extendedEqual(out,(const WCHAR*)L"Duch: 4. Player Gamma"));
    put(widget,0x80,F(L""));CHECK(!profileGhostFocusedText(widget,3,out,640));
    put(widget,0x80,F(L"Player Delta"));CHECK(!profileGhostFocusedText(widget,-1,out,640));CHECK(!profileGhostFocusedText(widget,128,out,640));
    types[2]=objectClass;CHECK(!profileGhostFocusedText(widget,0,out,640));types[2]=owner+0x30;
    // Wrong setter signature must not register a property from another method.
    memset(g_profileGhostProperties,0,sizeof(g_profileGhostProperties));scriptName[0x25]=0x0F;put(frame,0x20,scriptName+0x25);profileGhostRegisterProperty(frame,FALSE);CHECK(!g_profileGhostProperties[0].name);
    scriptName[0x25]=0x19;scriptName[0x3B]=0x1C;profileGhostRegisterProperty(frame,FALSE);CHECK(!g_profileGhostProperties[0].name);scriptName[0x3B]=0x1B;put(textProperty,0x10,objectClass);profileGhostRegisterProperty(frame,FALSE);CHECK(!g_profileGhostProperties[0].name);put(textProperty,0x10,owner);put(nameProperty,0x3C,(i32)8);profileGhostRegisterProperty(frame,FALSE);CHECK(!g_profileGhostProperties[0].name);
    printf("Profile ghost property capture, actual player names/characters, reentry, empty lists and local-cache isolation: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}



