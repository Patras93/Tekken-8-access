#define COMMUNITY_FIXTURE_ONLY
#include "community_search_tests.cpp"
static FStringRaw* rootConvert(FStringRaw*out,const void*text){const WCHAR*s=0;memcpy(&s,text,8);i32 n=s?(i32)wlen16(s)+1:0;*out={(WCHAR*)s,n,n};return out;}
static u8 visibility(void*object){return *((u8*)object+0xE5);}
struct SearchWindowFixture{
 u8 owner[0x80]={},widget[0x200]={},node[0x80]={},frame[0x90]={},script[0x103E]={};
 u8 props[6][0x60]={},textClasses[4][0x60]={},title[0x340]={},empty[0x340]={},canvas[0x100]={};
 const u8*rootTypes[3]={},*textTypes[4]={};void*animation=(void*)0xC0011000ULL;void*outAnimation=(void*)0xC0012000ULL;
 SearchWindowFixture(){
  put(owner,0x18,nameId(L"WBP_UI_SearchPlayer_Result_C"));put(owner,0x38,(i32)2);rootTypes[2]=owner+0x30;put(owner,0x30,rootTypes);put(widget,0x10,owner);put(owner,0x50,props[0]);
  const wchar_t*fieldNames[]={L"UI_PlayerSearch_List",L"TB_title",L"TB_Non",L"CanvasNon",L"Anim_In",L"Anim_Out"};
  for(int i=0;i<6;i++){put(props[i],0x10,owner);put(props[i],0x28,nameId(fieldNames[i]));put(props[i],0x38,(i32)1);put(props[i],0x3C,(i32)8);put(props[i],0x4C,(i32)(0x80+i*8));put(props[i],0x20,i==5?(u8*)0:props[i+1]);}
  put(widget,0x80,(void*)0xC0010000ULL);put(widget,0x88,title);put(widget,0x90,empty);put(widget,0x98,canvas);put(widget,0xA0,animation);put(widget,0xA8,outAnimation);
  const wchar_t*baseNames[]={L"Object",L"Widget",L"TextLayoutWidget",L"TextBlock"};
  for(int i=0;i<4;i++){textTypes[i]=textClasses[i]+0x30;put(textClasses[i],0x18,nameId(baseNames[i]));put(textClasses[i],0x38,(i32)i);put(textClasses[i],0x30,textTypes);}
  put(title,0x10,textClasses[3]);put(empty,0x10,textClasses[3]);put(canvas,0x10,textClasses[1]);put(canvas,0xE5,(u8)0);
  put(title,0x170,W(L"Search results"));put(empty,0x170,W(L"No players found"));
  put(node,0x18,nameId(L"ExecuteUbergraph_WBP_UI_SearchPlayer_Result"));put(node,0x20,owner);TArrayRaw code={script,0x103E,0x103E};put(node,0x60,code);put(frame,0x10,node);put(frame,0x18,widget);
  script[0x3A5]=0x19;script[0x3A6]=1;put(script,0x3A7,props[0]);
  const int calls[]={0x45F,0x48E,0xB9C,0xE9E,0xFF6},fields[]={0x469,0x498,0xBA6,0xEA8,0x1000},argsAt[]={0x471,0x4A0,0xBAE,0xEB0,0x1008};
  const u8 args[]={0x1E,0,0,0,0,0x1D,1,0,0,0,0x24,0,0x1E,0,0,0x80,0x3F,0x28,0x16};
  for(int i=0;i<5;i++){script[calls[i]]=0x1C;script[fields[i]-1]=1;put(script,fields[i],props[i==4?5:4]);memcpy(script+argsAt[i],args,19);}
 }
 void show(BOOL yes=TRUE,int end=0x484){put(frame,0x20,script+(yes?end:0x101B));ghostDownloadFocusObserve(widget,frame,yes?animation:outAnimation);}
};
static void settleWindow(){g_communityResultDue=GetTickCount64();settle();}
static void expectWindow(const wchar_t*s,int before){settleWindow();CHECK(spoken==before+1&&extendedEqual(heard,W(s)));}
int main(){
 g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;g_nativeTextBlockReaderReady=TRUE;g_onlineStructFTextToString=rootConvert;g_unrealStringFree=0;g_communitySearchTextLayoutVerified=TRUE;g_communitySearchVisibility=visibility;
 SearchWindowFixture root;int before=spoken;root.show();++g_globalNativeStopGeneration;expectWindow(L"Search results. No players found",before);
 // A hidden empty-state container must not be announced as the current result.
 put(root.canvas,0xE5,(u8)2);before=spoken;root.show(TRUE,0x4B3);expectWindow(L"Search results",before);
 put(root.canvas,0xE5,(u8)3);before=spoken;root.show(TRUE,0xBC1);expectWindow(L"Search results. No players found",before);
 put(root.canvas,0xE5,(u8)1);before=spoken;root.show(TRUE,0xEC3);expectWindow(L"Search results",before);
 // The exact opening caption and selected row are coalesced in one utterance.
 FollowFixture row;put(root.title,0x170,W(L"Updated search results"));root.show();row.caption(row.row,L"Player Found");row.focus(row.row);before=spoken;expectWindow(L"Updated search results. 1. Player Found",before);
 // Closing cancels deferred rows and late captions may not resurrect them.
 root.show(FALSE);CHECK(!g_communityResultWidget&&!g_communitySearchFocused);row.caption(row.row,L"Late closed result");before=spoken;settleWindow();CHECK(spoken==before);
 before=spoken;root.show();expectWindow(L"Updated search results",before);
 // Reusing a row after close must not replay its old label before rebinding.
 root.show(FALSE);row.caption(row.row,L"Prebound");root.show();row.focus(row.row);
 before=spoken;expectWindow(L"Updated search results. 1. Prebound",before);
 root.show(FALSE);root.show();row.focus(row.row);before=spoken;expectWindow(L"Updated search results",before);
 row.caption(row.row,L"Fresh");before=spoken;expectWindow(L"1. Fresh",before);
 // A visible empty state supersedes an already pending row, even without a title.
 row.caption(row.row,L"Stale");put(root.canvas,0xE5,(u8)4);put(root.widget,0x88,(void*)0);
 root.show();before=spoken;expectWindow(L"No players found",before);
 CHECK(!g_communitySearchFocused&&!g_communitySearchPending[0]);
 put(root.widget,0x88,root.title);put(root.canvas,0xE5,(u8)1);
 // Invalid reflection chains cannot supply unrelated static labels.
 root.show(FALSE);put(root.props[0],0x20,root.props[0]);root.show();CHECK(!g_communityResultWidget&&!g_communityResultPending[0]);put(root.props[0],0x20,root.props[1]);
 put(root.owner,0x50,root.props[1]);root.show();CHECK(!g_communityResultWidget);put(root.owner,0x50,root.props[0]);
 put(root.owner,0x18,(u64)99);root.show();CHECK(!g_communityResultWidget);put(root.owner,0x18,nameId(L"WBP_UI_SearchPlayer_Result_C"));
 put(root.props[1],0x3C,(i32)16);root.show();CHECK(!g_communityResultWidget);put(root.props[1],0x3C,(i32)8);
 before=spoken;root.show();g_communityResultDue=GetTickCount64()-2000;processSpeech();CHECK(spoken==before&&!g_communityResultPending[0]);
 printf("Community result window static/displayed captions, empty visibility, merged row, close and field ownership: %s (%d failures)\n",failures?"FAILED":"PASSED",failures);return failures?1:0;
}
