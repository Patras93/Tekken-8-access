#define COMMUNITY_FIXTURE_ONLY
#include "community_search_tests.cpp"
static FStringRaw* helpConvert(FStringRaw*out,const void*text){const WCHAR*s=0;memcpy(&s,text,8);i32 n=s?(i32)wlen16(s)+1:0;*out={(WCHAR*)s,n,n};return out;}
struct HelpFixture{ BOOL isSub;
 u8 owner[0x80]={},row[0x200]={},other[0x200]={},node[0x80]={},frame[0x90]={},script[0x89]={},props[3][0x60]={},text[0x340]={},otherText[0x340]={},classes[4][0x60]={};const u8*types[3]={},*chain[4]={};void*hover=(void*)0xCAFE2000ULL,*normal=(void*)0xCAFE3000ULL;
 HelpFixture(BOOL sub=FALSE):isSub(sub){
  types[2]=owner+0x30;put(owner,0x18,nameId(sub?L"WBP_UI_LobbyMenu_Help_subList_C":L"WBP_UI_LobbyMenu_HelpList_C"));put(owner,0x38,(i32)2);put(owner,0x30,types);put(owner,0x50,props[0]);put(row,0x10,owner);put(other,0x10,owner);
  const wchar_t*labels[]={L"Anim_Hover",L"Anim_Normal",L"TB_title_ON"};for(int i=0;i<3;i++){put(props[i],0x10,owner);put(props[i],0x28,nameId(labels[i]));put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)8);put(props[i],0x4C,(i32)(0x80+i*8));if(i<2)put(props[i],0x20,props[i+1]);}
  put(row,0x80,hover);put(row,0x88,normal);put(row,0x90,text);put(other,0x80,hover);put(other,0x88,normal);put(other,0x90,otherText);
  const wchar_t*labels2[]={L"Object",L"Widget",L"TextLayoutWidget",L"TextBlock"};for(int i=0;i<4;i++){chain[i]=classes[i]+0x30;put(classes[i],0x18,nameId(labels2[i]));put(classes[i],0x38,(i32)i);put(classes[i],0x30,chain);}put(text,0x10,classes[3]);put(otherText,0x10,classes[3]);

  put(node,0x20,owner);
 }
 void caption(u8*object,const wchar_t*s){put(object==row?text:otherText,0x170,W(s));}
 void focus(u8*object,BOOL selected=TRUE,BOOL corrupt=FALSE){
  const int count=isSub?(selected?0x50:0x76):(selected?0x89:0x63);
  const int field=isSub?(selected?0x32:0x58):(selected?0x6B:0x45);
  const int call=isSub?(selected?0x28:0x4E):(selected?0x61:0x3B);
  memset(script,0,sizeof(script));TArrayRaw a={script,count,count};put(node,0x60,a);
  put(node,0x18,nameId(selected?L"Play Hovered":L"Play Unhovered"));
  script[0]=0x14;script[1]=1;script[call]=corrupt?0:0x1C;script[field-1]=1;put(script,field,props[selected?0:1]);
  script[count-4]=0x16;script[count-3]=4;script[count-2]=0x0B;script[count-1]=0x53;
  put(frame,0x18,object);put(frame,0x10,node);put(frame,0x20,script+count-3);
  ghostDownloadFocusObserve(object,frame,selected?hover:normal);
 }
};
static void helpSettle(){g_globalNativeStopFenceUntil=0;g_lobbyHelpDue=GetTickCount64();processSpeech();}
#ifndef HELP_FIXTURE_ONLY
int main(){
 g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;
 g_nativeTextBlockReaderReady=TRUE;g_onlineStructFTextToString=helpConvert;g_unrealStringFree=0;
 HelpFixture mainList,sub(TRUE);
 wchar_t transient[]=L"Pomoc";mainList.caption(mainList.row,transient);mainList.focus(mainList.row);memset(transient,0,sizeof(transient));
 helpSettle();CHECK(spoken==1&&extendedEqual(heard,W(L"Pomoc")));
 mainList.caption(mainList.row,L"Pomoc");mainList.focus(mainList.row);helpSettle();CHECK(spoken==1);
 sub.caption(sub.row,L"Sterowanie");sub.focus(sub.row);mainList.focus(mainList.row,FALSE);helpSettle();CHECK(spoken==2&&extendedEqual(heard,W(L"Sterowanie")));
 sub.caption(sub.other,L"Inne");sub.focus(sub.other);sub.focus(sub.other,FALSE);helpSettle();CHECK(spoken==2);
 sub.focus(sub.row);g_globalNativeStopFenceUntil=GetTickCount64()+1000;processSpeech();CHECK(spoken==2&&g_lobbyHelpPending[0]);helpSettle();CHECK(spoken==3);
 sub.focus(sub.other,TRUE,TRUE);helpSettle();CHECK(spoken==3);
 sub.focus(sub.other);g_lobbyHelpDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==3);
 put(sub.props[2],0x28,nameId(L"TB_title_OFF"));sub.focus(sub.row);helpSettle();CHECK(spoken==3);
 printf("Lobby help and sublist focus: %d failures\n",failures);return failures?1:0;
}

#endif
