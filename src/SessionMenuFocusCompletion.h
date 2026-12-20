#pragma once
// Only the two Player Match parent actions. Native constructor proof:
// TEXT_000_UI_MAINMENU_044/045 at 05EAFBCB/05EAFCB9.
// Their OnCreateMenus cache is group-local: 05EB141B/141F reset the
// array for every group, 05EB1427/142B load that group's item range,
// and 05EB1629/16B3 emit that group's id and array. OnSelectMenus
// builds group-local state bytes at 05EB9CBB..05EB9D2C. Its padding
// is a visual placement offset (05EBFB1A/FB2B), not a cache index.
// Actual UI text is captured by existing menu/dialog callbacks. This channel
// does not add patches or change session settings/results/profile actions.
static ExtendedLock g_sessionMenuFocusLock={0};
static WCHAR g_sessionMenuFocusPending[1536]={0};
static void* g_sessionMenuFocusOwner=0;
static u64 g_sessionMenuFocusDue=0;
static u32 g_sessionMenuFocusEvents=0;
static BOOL sessionMenuFocusKey(const WCHAR*key){
 return key&&(extendedEqual(key,(const WCHAR*)L"TEXT_000_UI_MAINMENU_044")||extendedEqual(key,(const WCHAR*)L"TEXT_000_UI_MAINMENU_045")||extendedEqual(key,(const WCHAR*)L"TEXT_000_UI_MATCHING_033")||extendedEqual(key,(const WCHAR*)L"TEXT_000_UI_MATCHING_034"));
}
static void sessionMenuFocusClear(void*owner){
 AcquireSRWLockExclusive(&g_sessionMenuFocusLock);
 if(!owner||owner==g_sessionMenuFocusOwner){g_sessionMenuFocusPending[0]=0;g_sessionMenuFocusOwner=0;}
 ReleaseSRWLockExclusive(&g_sessionMenuFocusLock);
}
static void sessionMenuFocusSchedule(void*owner,const WCHAR*displayed){
 AcquireSRWLockExclusive(&g_sessionMenuFocusLock);
 copyW(g_sessionMenuFocusPending,1536,displayed);g_sessionMenuFocusOwner=owner;
 g_sessionMenuFocusDue=GetTickCount64()+60;
 ReleaseSRWLockExclusive(&g_sessionMenuFocusLock);
 if(displayed&&displayed[0]){
  AcquireSRWLockExclusive(&g_speechLock);g_lastPrimarySpeechTick=GetTickCount64();g_hasPrimarySpeech=TRUE;ReleaseSRWLockExclusive(&g_speechLock);
 }
}
static BOOL sessionMenuDialogFocusObserve(void*owner,const WCHAR*displayed);
static BOOL sessionMenuFocusObserve(void*owner,const WCHAR*textId,const WCHAR*displayed){
 if(!textId)return sessionMenuDialogFocusObserve(owner,displayed);
 if(!sessionMenuFocusKey(textId)){sessionMenuFocusClear(0);return FALSE;}
 sessionMenuFocusSchedule(owner,displayed);return TRUE;
}
static BOOL sessionMenuDialogFocusObserve(void*owner,const WCHAR*displayed){
 // Match current-language localized labels; never use a translated constant
 // as speech. Keep this limited to the same two proven action labels.
 // MATCHING_033/034 are the alternative native Player Match labels; the
 // localization table independently confirms the same create/search actions.
 static const WCHAR*keys[]={(const WCHAR*)L"TEXT_000_UI_MAINMENU_044",(const WCHAR*)L"TEXT_000_UI_MAINMENU_045",(const WCHAR*)L"TEXT_000_UI_MATCHING_033",(const WCHAR*)L"TEXT_000_UI_MATCHING_034"};
 WCHAR localized[1536]={0};BOOL matched=FALSE;
 if(displayed&&displayed[0])for(int i=0;i<4;i++){
  localized[0]=0;if(resolveTextId(keys[i],localized,1536)&&localized[0]&&extendedEqual(localized,displayed)){matched=TRUE;break;}
 }
 if(!matched){sessionMenuFocusClear(0);return FALSE;}
 sessionMenuFocusSchedule(owner,displayed);return TRUE;
}
static BOOL sessionMenuFocusDrain(WCHAR*out,int cap){
 if(!out||cap<2)return FALSE;u64 now=GetTickCount64();if(now<g_globalNativeStopFenceUntil)return FALSE;
 BOOL emitted=FALSE;AcquireSRWLockExclusive(&g_sessionMenuFocusLock);
 if(g_sessionMenuFocusPending[0]&&now>=g_sessionMenuFocusDue){
  if(now-g_sessionMenuFocusDue<1500){copyW(out,(unsigned int)cap,g_sessionMenuFocusPending);emitted=TRUE;}
  g_sessionMenuFocusPending[0]=0;g_sessionMenuFocusOwner=0;
 }
 ReleaseSRWLockExclusive(&g_sessionMenuFocusLock);
 if(emitted){
  AcquireSRWLockExclusive(&g_speechLock);g_lastPrimarySpeechTick=now;g_hasPrimarySpeech=TRUE;ReleaseSRWLockExclusive(&g_speechLock);
  if(g_sessionMenuFocusEvents++<32)append("Player Match parent action emitted after native Stop fence.\r\n");
 }
 return emitted;
}
