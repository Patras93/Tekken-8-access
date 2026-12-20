#pragma once
// Steam 27234463. Select the property whose resolved animation was actually
// passed to PlayAnimation. Ignore mouseover, intro, click and exit effects.
static void customizationFocusObserve(void*w,const void*frame,void*animation){
 const u8*node=0,*code=0;void*instance=0;const void*owner=0;TArrayRaw script={};
 if(!w||!frame||!animation||!rd((const u8*)frame+0x18,&instance)||instance!=w||
    !rd((const u8*)frame+0x10,&node)||!node||!rd(node+0x60,&script)||
    !script.data||script.max<script.num||script.max>65536)return;
 const BOOL tab=script.num==0xBF;
 if(!tab&&script.num!=0x47A)return;
 const u8*s=(const u8*)script.data;const int end=script.num-3;
 const u8 tail[]={0x16,4,0x0B,0x53},call[]={0x1C,},choice[]={0x69};
 if(!rd((const u8*)frame+0x20,&code)||code!=s+end||
    !ghostFocusBytes(s,end-1,tail,4)||!ghostFocusBytes(s,tab?0x25:0x1FA,call,1)||
    !ghostFocusBytes(s,tab?0x2E:0x203,choice,1)||
    !rd(node+0x20,&owner)||!owner||
    !lobbyHelpName(node,tab?L"PlayTabAnim":L"RequestAnim")||
    !lobbyHelpName(owner,tab?L"WBP_UI_CUS_CH_TabButton_Text_C":L"WBP_UI_CUS_PL_MenuBtn_C"))return;
 const int offsets[]={0x63,0x72,0x2D4,0x2E3,0x23E,0x24D};
 const wchar_t*names[]={L"Anim_Hover",L"Anim_Normal",L"Anim_Hover",L"Anim_Normal",L"Anim_GreyedOut_Hover",L"Anim_GreyedOut_Normal"};
 for(int i=tab?0:2;i<(tab?2:6);++i){
  const void*prop=0;void*anim=0;u8 op=0;
  if(!rd(s+offsets[i]-1,&op)||op!=1||!rd(s+offsets[i],&prop)||
     !lobbyHelpField(w,prop,owner,&anim)||anim!=animation||!lobbyHelpName(prop,names[i],0x28))continue;
  focusedCaptionSchedule(w,owner,prop,(i%2)==0,tab?L"TB_Tab":L"TB_text_ON");
  return;
 }
}
