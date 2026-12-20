#pragma once
// Steam 27234463 UTextBlock::execGetText, 04852FD0. Follow the native
// getter's displayed Slate attribute, including its bound-value refresh.
// Borrow the owning FText only during the game callback; never copy its
// internal shared-reference representation or retain widget-owned text.
typedef void(*PFN_NativeTextAttributeRefresh)(void*,void*,BOOL);
static PFN_NativeTextAttributeRefresh g_nativeTextAttributeRefresh=0;
static BOOL g_nativeTextBlockReaderReady=FALSE;
static u64 g_nativeTextBlockBaseName=0;
static BOOL nativeTextBlockClass(void*object){
 if(!object||!g_storyFNameCtorOrig)return FALSE;
 if(!g_nativeTextBlockBaseName){__try{g_storyFNameCtorOrig(&g_nativeTextBlockBaseName,(const WCHAR*)L"TextBlock",0);}__except(1){return FALSE;}}
 if(!g_nativeTextBlockBaseName)return FALSE;
 const u8*type=0;const u8*const*parents=0;i32 depth=-1;
 if(!rd((const u8*)object+0x10,&type)||!type||!rd(type+0x38,&depth)||depth<0||depth>=128||!rd(type+0x30,&parents)||!parents)return FALSE;
 for(int i=0;i<=depth;i++){
  const u8*chain=0;if(!rd(parents+i,&chain)||(u64)chain<0x30)return FALSE;
  const u8*baseClass=chain-0x30;i32 actual=-1;u64 name=0;
  if(!rd(baseClass+0x38,&actual)||actual!=i||!rd(baseClass+0x18,&name))return FALSE;
  if(name==g_nativeTextBlockBaseName)return TRUE;
 }
 return FALSE;
}
static BOOL nativeTextBlockCapture(void*textBlock,WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;out[0]=0;
 if(!g_nativeTextBlockReaderReady||!nativeTextBlockClass(textBlock))return FALSE;
 const u8*slate=0;const void*text=0;
 if(!rd((const u8*)textBlock+0x328,&slate))return FALSE;
 if(slate){
  u8 flags=0;if(!rd(slate+0x658,&flags))return FALSE;
  if(flags&1){
   if(!g_nativeTextAttributeRefresh)return FALSE;
   __try{g_nativeTextAttributeRefresh((void*)(slate+0x1F8),(void*)slate,FALSE);}__except(1){return FALSE;}
  }
  text=slate+0x1F8;
 }else text=(const u8*)textBlock+0x170;
 onlineStructCaptureFText(text,out,cap,FALSE);return out[0]!=0;
}
static BOOL installNativeTextBlockReader(){
 if(!g_moduleBase)return FALSE;
 static const u8 slate[]={0x48,0x8B,0x91,0x28,0x03,0,0};
 static const u8 flags[]={0xF6,0x82,0x58,0x06,0,0,1};
 static const u8 attribute[]={0x48,0x8D,0x9A,0xF8,0x01,0,0};
 static const u8 refresh[]={0xE8,0x17,0x6C,0xAC,0xFE};
 static const u8 fallback[]={0x48,0x8B,0x91,0x70,0x01,0,0};
 if(!ghostFocusBytes(g_moduleBase,0x0485BBD2,slate,7)||!ghostFocusBytes(g_moduleBase,0x0485BBDE,flags,7)||
    !ghostFocusBytes(g_moduleBase,0x0485BBE5,attribute,7)||!ghostFocusBytes(g_moduleBase,0x0485BC15,fallback,7)||
    !verifyCall(g_moduleBase+0x0485BBF4,refresh,g_moduleBase+0x03322810))return FALSE;
 g_nativeTextAttributeRefresh=(PFN_NativeTextAttributeRefresh)(g_moduleBase+0x03322810);
 g_nativeTextBlockReaderReady=TRUE;append("Native TextBlock displayed-text reader validated.\r\n");return TRUE;
}
