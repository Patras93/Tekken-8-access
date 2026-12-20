#include "../src/Tekken8UIReader.cpp"
#include <stdio.h>
#include <string.h>
static int failures=0,calls=0;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);++failures;}}while(0)
static void* receivedSelf=0;
static i32 receivedId=-1;
static u8 receivedIcon=0,receivedAdditional=0;
static void nativeCreate(void*self,i32 id,const FStringRaw*name,u8 icon,u8 additional){
 ++calls;receivedSelf=self;receivedId=id;receivedIcon=icon;receivedAdditional=additional;
 // The engine may consume its temporary FString after the callback.
 if(name&&name->data)memset(name->data,0,(size_t)name->num*sizeof(WCHAR));
}
int main(){
 WCHAR label[]={'T','a','b',0};FStringRaw value={label,4,4};
 void*self=(void*)0x1234;
 g_origCreateTab=&nativeCreate;
 onCreateTabTap(self,7,&value,0xA5,0x5A);
 CHECK(calls==1&&receivedSelf==self&&receivedId==7);
 CHECK(receivedIcon==0xA5&&receivedAdditional==0x5A);
 const WCHAR*cached=namedText(g_tabNames,64,7);
 CHECK(cached&&cached[0]=='T'&&cached[1]=='a'&&cached[2]=='b'&&cached[3]==0);
 printf("Main menu tab ABI: %d failures\n",failures);return failures?1:0;
}
