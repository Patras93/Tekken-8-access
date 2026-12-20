#define HELP_FIXTURE_ONLY
#include "lobby_help_tests.cpp"
static void focusCustom(HelpFixture&f,BOOL tab,BOOL on,BOOL grey=FALSE,BOOL bad=FALSE){
 u8 code[0x47A]={};
 const int size=tab?0xBF:0x47A;
 const int prop=tab?(on?0x63:0x72):(grey?(on?0x23E:0x24D):(on?0x2D4:0x2E3));
 const int idx=on?0:1;
 put(f.owner,0x18,nameId(tab?L"WBP_UI_CUS_CH_TabButton_Text_C":L"WBP_UI_CUS_PL_MenuBtn_C"));
 put(f.node,0x18,nameId(tab?L"PlayTabAnim":L"RequestAnim"));
 put(f.props[2],0x28,nameId(tab?L"TB_Tab":L"TB_text_ON"));
 put(f.props[idx],0x28,nameId(grey?(on?L"Anim_GreyedOut_Hover":L"Anim_GreyedOut_Normal"):(on?L"Anim_Hover":L"Anim_Normal")));
 TArrayRaw a={code,size,size};put(f.node,0x60,a);put(f.frame,0x10,f.node);put(f.frame,0x18,f.row);put(f.frame,0x20,code+size-3);
 code[size-4]=0x16;code[size-3]=4;code[size-2]=11;code[size-1]=0x53;
 code[tab?0x25:0x1FA]=bad?0:0x1C;code[tab?0x2E:0x203]=0x69;code[prop-1]=1;put(code,prop,f.props[idx]);
 ghostDownloadFocusObserve(f.row,f.frame,on?f.hover:f.normal);
}
static void consume(void*,const FStringRaw*t,u8 flag){CHECK(flag==9);memset(t->data,0,t->num*2);}
int main(){
 g_hostTest=readerTest;g_hostSpeak=readerSpeak;g_hostCancel=readerCancel;g_storyFNameCtorOrig=names;
 g_nativeTextBlockReaderReady=TRUE;g_onlineStructFTextToString=helpConvert;
 HelpFixture a,b;a.caption(a.row,L"Akcesoria");b.caption(b.row,L"Profil");
 focusCustom(a,TRUE,TRUE);helpSettle();CHECK(spoken==1&&extendedEqual(heard,W(L"Akcesoria")));
 focusCustom(a,TRUE,TRUE);helpSettle();CHECK(spoken==1);
 focusCustom(b,FALSE,TRUE);focusCustom(a,TRUE,FALSE);helpSettle();CHECK(spoken==2&&extendedEqual(heard,W(L"Profil")));
 focusCustom(b,FALSE,FALSE);focusCustom(b,FALSE,TRUE,TRUE);helpSettle();CHECK(spoken==3);
 focusCustom(a,TRUE,TRUE,FALSE,TRUE);helpSettle();CHECK(spoken==3);
 wchar_t raw[]=L"Okulary";FStringRaw v={(WCHAR*)raw,8,8};g_cusMenu2Orig=consume;cusMenu2Tap(a.row,&v,9);
 CHECK(!raw[0]);g_cusMenu2Due=GetTickCount64();g_globalNativeStopFenceUntil=GetTickCount64()+500;processSpeech();CHECK(spoken==3);
 helpSettle();CHECK(spoken==4&&extendedEqual(heard,W(L"Okulary")));
 printf("Customization labels and focus: %d failures\n",failures);return failures?1:0;
}
