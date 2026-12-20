#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,spoken=0;
static WCHAR heard[1024]={};
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static long WINAPI testReader(){return 0;}
static long WINAPI speakReader(const WCHAR*s){++spoken;copyW(heard,1024,s);return 0;}
static long WINAPI cancelReader(){return 0;}
static FStringRaw text(const WCHAR*s){i32 n=(i32)wlen16(s)+1;return {(WCHAR*)s,n,n};}
static void consumeAdd(void*,const u8*d,i32){memset((void*)d,0,0x58);}
static void nativeSelect(void*,i32){++g_globalNativeStopGeneration;}
// Exercise the production worker and backend callbacks. Stop may occur in the
// outer Blueprint event, after the hooked Select native function has returned.
static void settle(){processSpeech();g_globalNativeStopFenceUntil=0;g_optionsFocusDue=GetTickCount64();processSpeech();}
int main(){
 g_hostTest=testReader;g_hostSpeak=speakReader;g_hostCancel=cancelReader;
 g_optionsOrigAddItem=consumeAdd;g_optionsOrigSelect=nativeSelect;
 u8 owner[256]={};void*self=owner;optionsReset(self);
 for(int i=0;i<14;++i){
  wchar_t label[80],value[80];swprintf_s(label,L"Setting %d",i);swprintf_s(value,L"Value %d",i);
  u8 desc[0x58]={};FStringRaw l=text((WCHAR*)label),v=text((WCHAR*)value);memcpy(desc+8,&l,16);memcpy(desc+24,&v,16);
  optionsAddItemTap(self,desc,1);CHECK(!desc[8]);
 }
 CHECK(optionsContext(self,FALSE)->count==14);
 for(int i=0;i<14;++i){
  wchar_t expected[160];swprintf_s(expected,L"Setting %d, Value %d",i,i);
  int before=spoken;optionsSelectTap(self,i);
  ++g_globalNativeStopGeneration; // Actual outer event Stop after Select.
  settle();CHECK(spoken==before+1);CHECK(optionsCmpW(heard,(WCHAR*)expected)==0);
 }
 // Rapid navigation must settle on the newest row, without a stale intermediate.
 int before=spoken;optionsSelectTap(self,4);++g_globalNativeStopGeneration;
 optionsSelectTap(self,9);++g_globalNativeStopGeneration;
 settle();CHECK(spoken==before+1);CHECK(optionsCmpW(heard,(const WCHAR*)L"Setting 9, Value 9")==0);
 // A separate HUD SetText event can overwrite the legacy single speech slot.
 g_optionsOrigSelect=0; // No Stop occurred in the authoritative failing run.
 before=spoken;optionsSelectTap(self,6);queueSpeech((const WCHAR*)L"Unfocused help text");g_optionsFocusDue=GetTickCount64();
 settle();CHECK(spoken==before+1);CHECK(optionsCmpW(heard,(const WCHAR*)L"Setting 6, Value 6")==0);
 // A reset or focus on an empty row must cancel an older deferred selection.
 before=spoken;optionsSelectTap(self,3);optionsReset(self);settle();CHECK(spoken==before);
 before=spoken;optionsSelectTap(self,13);settle();CHECK(spoken==before);
 printf("Options outer Stop production worker: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);
 return failures?1:0;
}
