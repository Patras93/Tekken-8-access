// v1.8.29 TEKKEN FIGHT LOUNGE / COMMUNITY COMPLETION
// Static-only exact-event hooks verified against Polaris-Win64-Shipping.exe Steam build 27234463.
//
// New safe coverage in this layer:
// - Community Menu: exact FString button labels, current cursor, current-data strings,
//   exact command/help strings, and clear/reset events.
// - ELounge Info Dialog: exact FString command/move/editable-button text, coalesced into
//   one bounded utterance on frame/page presentation instead of spamming each redraw.
// - XID panel: exact SetVersionText + SetXID FStrings.
//
// Already covered and deliberately NOT patched again:
// - MatchDialog::SetText and other generic Online/Match text from ExtendedText.
// - Player Search list/cursor paths already owned by earlier menu/search channels.
//
// Intentionally silent:
// - LobbySelect control-only methods with no unique direct display FString.
// - PlayerProfileSimple refresh methods without a proven direct native CALL.
// - OnAddTypeButton / OnUpdateButton / OnUpdateCheckDialog scalar-only data.
// - textures, icons, player-profile opaque structs, and unlabeled scalar fields.
// No runtime UObject/FName/FProperty/widget scanning or signature discovery is used.

struct LoungeSite{u64 site,target;const u8*bytes;i32 hook;};

static const u8 kLoungeB00[5]={0xE8,0xB5,0xF0,0xCD,0xFC};
static const u8 kLoungeB01[5]={0xE8,0x32,0xF9,0xCD,0xFC};
static const u8 kLoungeB02[5]={0xE8,0xE4,0xBD,0xCC,0xFC};
static const u8 kLoungeB03[5]={0xE8,0x47,0xB3,0xCC,0xFC};
static const u8 kLoungeB04[5]={0xE8,0x4B,0xB1,0xCC,0xFC};
static const u8 kLoungeB05[5]={0xE8,0xE6,0xA3,0xCC,0xFC};
static const u8 kLoungeB06[5]={0xE8,0xFD,0xA0,0xCC,0xFC};
static const u8 kLoungeB07[5]={0xE8,0x44,0xAA,0xCC,0xFC};
static const u8 kLoungeB08[5]={0xE8,0x4A,0x8C,0xE0,0xFC};
static const u8 kLoungeB09[5]={0xE8,0x0A,0x8C,0xE0,0xFC};
static const u8 kLoungeB10[5]={0xE8,0xCD,0x8B,0xE0,0xFC};
static const u8 kLoungeB11[5]={0xE8,0x90,0x8B,0xE0,0xFC};
static const u8 kLoungeB12[5]={0xE8,0xB2,0x96,0xE0,0xFC};
static const u8 kLoungeB13[5]={0xE8,0x4C,0x96,0xE0,0xFC};
static const u8 kLoungeB14[5]={0xE8,0xE8,0x95,0xE0,0xFC};
static const u8 kLoungeB15[5]={0xE8,0x87,0x95,0xE0,0xFC};
static const u8 kLoungeB16[5]={0xE8,0x27,0x95,0xE0,0xFC};
static const u8 kLoungeB17[5]={0xE8,0xC7,0x94,0xE0,0xFC};
static const u8 kLoungeB18[5]={0xE8,0x67,0x94,0xE0,0xFC};
static const u8 kLoungeB19[5]={0xE8,0x07,0x94,0xE0,0xFC};
static const u8 kLoungeB20[5]={0xE8,0xA7,0x93,0xE0,0xFC};
static const u8 kLoungeB21[5]={0xE8,0x47,0x93,0xE0,0xFC};
static const u8 kLoungeB22[5]={0xE8,0xE1,0x92,0xE0,0xFC};
static const u8 kLoungeB23[5]={0xE8,0x72,0x92,0xE0,0xFC};
static const u8 kLoungeB24[5]={0xE8,0x00,0x92,0xE0,0xFC};
static const u8 kLoungeB25[5]={0xE8,0x8E,0x91,0xE0,0xFC};
static const u8 kLoungeB26[5]={0xE8,0x1C,0x91,0xE0,0xFC};
static const u8 kLoungeB27[5]={0xE8,0xAA,0x90,0xE0,0xFC};
static const u8 kLoungeB28[5]={0xE8,0x38,0x90,0xE0,0xFC};
static const u8 kLoungeB29[5]={0xE8,0xC6,0x8F,0xE0,0xFC};
static const u8 kLoungeB30[5]={0xE8,0x14,0x8F,0xE0,0xFC};
static const u8 kLoungeB31[5]={0xE8,0xA2,0x8E,0xE0,0xFC};
static const u8 kLoungeB32[5]={0xE8,0x30,0x8E,0xE0,0xFC};
static const u8 kLoungeB33[5]={0xE8,0xBE,0x8D,0xE0,0xFC};
static const u8 kLoungeB34[5]={0xE8,0x4C,0x8D,0xE0,0xFC};
static const u8 kLoungeB35[5]={0xE8,0xA4,0x90,0xE0,0xFC};
static const u8 kLoungeB36[5]={0xE8,0xDB,0x12,0xDF,0xFC};
static const u8 kLoungeB37[5]={0xE8,0xDF,0x56,0xDF,0xFC};
static const u8 kLoungeB38[5]={0xE8,0x6C,0xEA,0xDE,0xFC};
static const u8 kLoungeB39[5]={0xE8,0xA8,0x15,0xCA,0xFC};
static const u8 kLoungeB40[5]={0xE8,0x63,0x16,0xCA,0xFC};

static const LoungeSite kLoungeSites[]={
    {0x05F88F36ULL,0x02C67FF0ULL,kLoungeB00,0}, // Community AddButtonData
    {0x05F88B19ULL,0x02C68450ULL,kLoungeB01,1}, // Community ClearButtonData
    {0x05F9DA37ULL,0x02C69820ULL,kLoungeB02,2}, // Community SetCursorIndex
    {0x05F9E364ULL,0x02C696B0ULL,kLoungeB03,3}, // Community SetCurrentData A
    {0x05F9E560ULL,0x02C696B0ULL,kLoungeB04,3}, // Community SetCurrentData B
    {0x05F9DF05ULL,0x02C682F0ULL,kLoungeB05,4}, // Community AddCommandData A
    {0x05F9E1EEULL,0x02C682F0ULL,kLoungeB06,4}, // Community AddCommandData B
    {0x05F9DA47ULL,0x02C68490ULL,kLoungeB07,5}, // Community ClearCommandData
    {0x05E643C1ULL,0x02C6D010ULL,kLoungeB08,6}, // ELounge OnAddCommandButton 1
    {0x05E64401ULL,0x02C6D010ULL,kLoungeB09,6}, // ELounge OnAddCommandButton 2
    {0x05E6443EULL,0x02C6D010ULL,kLoungeB10,6}, // ELounge OnAddCommandButton 3
    {0x05E6447BULL,0x02C6D010ULL,kLoungeB11,6}, // ELounge OnAddCommandButton 4
    {0x05E63A09ULL,0x02C6D0C0ULL,kLoungeB12,7}, // ELounge OnAddEditableButton 1
    {0x05E63A6FULL,0x02C6D0C0ULL,kLoungeB13,7}, // ELounge OnAddEditableButton 2
    {0x05E63AD3ULL,0x02C6D0C0ULL,kLoungeB14,7}, // ELounge OnAddEditableButton 3
    {0x05E63B34ULL,0x02C6D0C0ULL,kLoungeB15,7}, // ELounge OnAddEditableButton 4
    {0x05E63B94ULL,0x02C6D0C0ULL,kLoungeB16,7}, // ELounge OnAddEditableButton 5
    {0x05E63BF4ULL,0x02C6D0C0ULL,kLoungeB17,7}, // ELounge OnAddEditableButton 6
    {0x05E63C54ULL,0x02C6D0C0ULL,kLoungeB18,7}, // ELounge OnAddEditableButton 7
    {0x05E63CB4ULL,0x02C6D0C0ULL,kLoungeB19,7}, // ELounge OnAddEditableButton 8
    {0x05E63D14ULL,0x02C6D0C0ULL,kLoungeB20,7}, // ELounge OnAddEditableButton 9
    {0x05E63D74ULL,0x02C6D0C0ULL,kLoungeB21,7}, // ELounge OnAddEditableButton 10
    {0x05E63DDAULL,0x02C6D0C0ULL,kLoungeB22,7}, // ELounge OnAddEditableButton 11
    {0x05E63E49ULL,0x02C6D0C0ULL,kLoungeB23,7}, // ELounge OnAddEditableButton 12
    {0x05E63EBBULL,0x02C6D0C0ULL,kLoungeB24,7}, // ELounge OnAddEditableButton 13
    {0x05E63F2DULL,0x02C6D0C0ULL,kLoungeB25,7}, // ELounge OnAddEditableButton 14
    {0x05E63F9FULL,0x02C6D0C0ULL,kLoungeB26,7}, // ELounge OnAddEditableButton 15
    {0x05E64011ULL,0x02C6D0C0ULL,kLoungeB27,7}, // ELounge OnAddEditableButton 16
    {0x05E64083ULL,0x02C6D0C0ULL,kLoungeB28,7}, // ELounge OnAddEditableButton 17
    {0x05E640F5ULL,0x02C6D0C0ULL,kLoungeB29,7}, // ELounge OnAddEditableButton 18
    {0x05E641A7ULL,0x02C6D0C0ULL,kLoungeB30,7}, // ELounge OnAddEditableButton 19
    {0x05E64219ULL,0x02C6D0C0ULL,kLoungeB31,7}, // ELounge OnAddEditableButton 20
    {0x05E6428BULL,0x02C6D0C0ULL,kLoungeB32,7}, // ELounge OnAddEditableButton 21
    {0x05E642FDULL,0x02C6D0C0ULL,kLoungeB33,7}, // ELounge OnAddEditableButton 22
    {0x05E6436FULL,0x02C6D0C0ULL,kLoungeB34,7}, // ELounge OnAddEditableButton 23
    {0x05E64147ULL,0x02C6D1F0ULL,kLoungeB35,8}, // ELounge OnAddMoveButton
    {0x05E7C010ULL,0x02C6D2F0ULL,kLoungeB36,9}, // ELounge OnClearButtons
    {0x05E7824CULL,0x02C6D930ULL,kLoungeB37,10}, // ELounge OnPlayFrameInAnimation
    {0x05E7F20FULL,0x02C6DC80ULL,kLoungeB38,11}, // ELounge OnUpdatePage
    {0x0602F5B3ULL,0x02CD0B60ULL,kLoungeB39,12}, // XID SetXID
    {0x0602F2A8ULL,0x02CD0910ULL,kLoungeB40,13}, // XID SetVersionText
};

static WCHAR g_loungeButtons[128][512];
static i32 g_loungeButtonCount=0;
static i32 g_loungeLastCursor=-1;
static i32 g_loungePendingCursor=-1;
static u32 g_loungeCursorSpeechGeneration=0;
static void* g_loungeButtonOwner=0;
static i32 g_loungeCommandSeq=0;
static WCHAR g_loungeInfoParts[64][512];
static i32 g_loungeInfoCount=0;
static void* g_loungeInfoOwner=0;
static WCHAR g_loungeInfoLast[8192];

static BOOL loungeEq(const WCHAR*a,const WCHAR*b){if(!a||!b)return FALSE;while(*a&&*b&&*a==*b){++a;++b;}return *a==*b;}
static BOOL loungeResolveF(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR raw[512];raw[0]=0;if(out&&cap>0)out[0]=0;
    return f&&out&&cap>1&&copyFStringAt((const u8*)f,0,raw,512)&&optionsResolve(raw,out,cap);
}
// The exact native button FString is the only label source.
static void loungeClearButtons(){
    g_loungeButtonCount=0;g_loungeLastCursor=-1;g_loungePendingCursor=-1;g_loungeCursorSpeechGeneration=-1;
    for(int i=0;i<128;i++)g_loungeButtons[i][0]=0;
}
static void loungeInfoClear(){
    g_loungeInfoCount=0;for(int i=0;i<64;i++)g_loungeInfoParts[i][0]=0;
}
static void loungeInfoOwner(void*self){
    if(g_loungeInfoOwner==self)return;loungeInfoClear();g_loungeInfoLast[0]=0;g_loungeInfoOwner=self;
}
static void loungeInfoAddF(const FStringRaw*f){
    WCHAR text[512];text[0]=0;if(!loungeResolveF(f,text,512)||!text[0])return;
    for(int i=0;i<g_loungeInfoCount;i++)if(loungeEq(g_loungeInfoParts[i],text))return;
    if(g_loungeInfoCount>=64){append("WARNING: Lounge info text list reached bounded capacity.\r\n");return;}
    copyW(g_loungeInfoParts[g_loungeInfoCount++],512,text);
}
static void loungeInfoSpeak(){
    WCHAR out[8192];out[0]=0;
    for(int i=0;i<g_loungeInfoCount;i++)if(!extendedAppend(out,8192,g_loungeInfoParts[i])){append("WARNING: Lounge info speech buffer exceeded bounded capacity.\r\n");break;}
    if(!out[0]||loungeEq(out,g_loungeInfoLast))return;
    copyW(g_loungeInfoLast,8192,out);queueSpeech(out);
}

typedef void(*PFN_LoungeAddButton)(void*,const FStringRaw*,u8);
typedef void(*PFN_LoungeVoid)(void*);
typedef void(*PFN_LoungeInt)(void*,i32);
typedef void(*PFN_LoungeCurrent)(void*,const FStringRaw*,const FStringRaw*,i32);
typedef void(*PFN_LoungeText)(void*,const FStringRaw*);
typedef void(*PFN_LoungeInfoOne)(void*,i32,i32,const FStringRaw*);
typedef void(*PFN_LoungeInfoTwo)(void*,i32,i32,const FStringRaw*,const FStringRaw*);

static PFN_LoungeAddButton g_loungeAddButtonOrig=0;
static PFN_LoungeVoid g_loungeClearButtonOrig=0;
static PFN_LoungeInt g_loungeCursorOrig=0;
static PFN_LoungeCurrent g_loungeCurrentOrig=0;
static PFN_LoungeText g_loungeAddCommandOrig=0;
static PFN_LoungeVoid g_loungeClearCommandOrig=0;
static PFN_LoungeInfoOne g_loungeInfoCommandOrig=0;
static PFN_LoungeInfoTwo g_loungeInfoEditableOrig=0;
static PFN_LoungeInfoOne g_loungeInfoMoveOrig=0;
static PFN_LoungeVoid g_loungeInfoClearOrig=0;
static PFN_LoungeVoid g_loungeInfoFrameOrig=0;
static PFN_LoungeInt g_loungeInfoPageOrig=0;
static PFN_LoungeText g_loungeXidOrig=0;
static PFN_LoungeText g_loungeVersionOrig=0;

static void loungeSpeakSelected(){
    const i32 index=g_loungePendingCursor;
    if(index<0||index>=g_loungeButtonCount||index>=128||!g_loungeButtons[index][0])return;
    const u32 generation=g_globalNativeStopGeneration;
    if(g_loungeLastCursor==index&&g_loungeCursorSpeechGeneration==generation)return;
    g_loungeLastCursor=index;g_loungeCursorSpeechGeneration=generation;
    queueSpeech(g_loungeButtons[index]);
}
static void loungeAddButtonTap(void*self,const FStringRaw*text,u8 flag){
    append("DIAG Community.AddButtonData fired.\r\n");
    if(g_loungeButtonOwner!=self){loungeClearButtons();g_loungeButtonOwner=self;}
    if(g_loungeButtonCount<128){
        const i32 slot=g_loungeButtonCount;
        WCHAR resolved[512];resolved[0]=0;
        if(loungeResolveF(text,resolved,512)&&resolved[0])copyW(g_loungeButtons[slot],512,resolved);
        else g_loungeButtons[slot][0]=0;
        g_loungeButtonCount++;
    }
    if(g_loungeAddButtonOrig)g_loungeAddButtonOrig(self,text,flag);
    loungeSpeakSelected();
}
static void loungeClearButtonTap(void*self){
    append("DIAG Community.ClearButtonData fired.\r\n");
    loungeClearButtons();g_loungeButtonOwner=self;if(g_loungeClearButtonOrig)g_loungeClearButtonOrig(self);
}
static void loungeCursorTap(void*self,i32 index){
    append("DIAG Community.SetCursorIndex fired.\r\n");
    logSigned("DIAG Community cursor index=",index);
    if(g_loungeButtonOwner!=self){loungeClearButtons();g_loungeButtonOwner=self;}
    g_loungePendingCursor=(index>=0&&index<128)?index:-1;
    if(g_loungeCursorOrig)g_loungeCursorOrig(self,index);
    loungeSpeakSelected();
}
static void loungeCurrentTap(void*self,const FStringRaw*a,const FStringRaw*b,i32 value){
    WCHAR left[512],right[512];left[0]=right[0]=0;
    loungeResolveF(a,left,512);loungeResolveF(b,right,512);
    if(g_loungeCurrentOrig)g_loungeCurrentOrig(self,a,b,value);
    i32 n=(i32)wlen16(left)+1,m=(i32)wlen16(right)+1;
    FStringRaw ownedA={left,n,n},ownedB={right,m,m};
    extendedCapture(600,self,&ownedA,&ownedB);
}
static void loungeAddCommandTap(void*self,const FStringRaw*text){
    WCHAR snapshot[512];snapshot[0]=0;loungeResolveF(text,snapshot,512);
    if(g_loungeAddCommandOrig)g_loungeAddCommandOrig(self,text);
    i32 n=(i32)wlen16(snapshot)+1;FStringRaw owned={snapshot,n,n};
    int ch=610+(g_loungeCommandSeq++&7);extendedCapture(ch,self,&owned,0);
}
static void loungeClearCommandTap(void*self){
    append("DIAG Community.ClearCommandData fired.\r\n");
    g_loungeCommandSeq=0;if(g_loungeClearCommandOrig)g_loungeClearCommandOrig(self);
}
static void loungeInfoCommandTap(void*self,i32 a,i32 b,const FStringRaw*text){
    if(g_loungeInfoCommandOrig)g_loungeInfoCommandOrig(self,a,b,text);loungeInfoOwner(self);loungeInfoAddF(text);
}
static void loungeInfoEditableTap(void*self,i32 a,i32 b,const FStringRaw*text1,const FStringRaw*text2){
    if(g_loungeInfoEditableOrig)g_loungeInfoEditableOrig(self,a,b,text1,text2);loungeInfoOwner(self);loungeInfoAddF(text1);loungeInfoAddF(text2);
}
static void loungeInfoMoveTap(void*self,i32 a,i32 b,const FStringRaw*text){
    if(g_loungeInfoMoveOrig)g_loungeInfoMoveOrig(self,a,b,text);loungeInfoOwner(self);loungeInfoAddF(text);
}
static void loungeInfoClearTap(void*self){
    loungeInfoClear();g_loungeInfoOwner=self;if(g_loungeInfoClearOrig)g_loungeInfoClearOrig(self);
}
static void loungeInfoFrameTap(void*self){
    if(g_loungeInfoFrameOrig)g_loungeInfoFrameOrig(self);if(g_loungeInfoOwner==self)loungeInfoSpeak();
}
static void loungeInfoPageTap(void*self,i32 page){
    if(g_loungeInfoPageOrig)g_loungeInfoPageOrig(self,page);if(g_loungeInfoOwner==self)loungeInfoSpeak();
}
static void loungeXidTap(void*self,const FStringRaw*text){
    if(g_loungeXidOrig)g_loungeXidOrig(self,text);extendedCapture(680,self,text,0);
}
static void loungeVersionTap(void*self,const FStringRaw*text){
    if(g_loungeVersionOrig)g_loungeVersionOrig(self,text);extendedCapture(681,self,text,0);
}

static BOOL installLoungeCompletion(){
    if(!g_moduleBase)return FALSE;
    const int count=(int)(sizeof(kLoungeSites)/sizeof(kLoungeSites[0]));if(count!=41)return FALSE;
    for(int i=0;i<count;i++){
        const LoungeSite&s=kLoungeSites[i];
        if(!verifyCall(g_moduleBase+s.site,s.bytes,g_moduleBase+s.target)){
            logHex("ERROR: Fight Lounge exact CALL mismatch at RVA ",s.site);return FALSE;
        }
    }
    u8*relay=allocRelayPageNear(g_moduleBase+kLoungeSites[0].site);
    if(!relay){append("ERROR: Fight Lounge relay allocation failed.\r\n");return FALSE;}
    const void*taps[14]={
        (const void*)&loungeAddButtonTap,(const void*)&loungeClearButtonTap,(const void*)&loungeCursorTap,
        (const void*)&loungeCurrentTap,(const void*)&loungeAddCommandTap,(const void*)&loungeClearCommandTap,
        (const void*)&loungeInfoCommandTap,(const void*)&loungeInfoEditableTap,(const void*)&loungeInfoMoveTap,
        (const void*)&loungeInfoClearTap,(const void*)&loungeInfoFrameTap,(const void*)&loungeInfoPageTap,
        (const void*)&loungeXidTap,(const void*)&loungeVersionTap
    };
    for(int i=0;i<14;i++)emitAbsJump(relay+i*0x20,taps[i]);
    for(int i=0;i<count;i++)if(!rel32Fits(g_moduleBase+kLoungeSites[i].site+5,relay+kLoungeSites[i].hook*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Fight Lounge relay outside rel32 range.\r\n");return FALSE;
    }
    if(!FlushInstructionCache(GetCurrentProcess(),relay,14*0x20)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Fight Lounge relay instruction-cache flush failed.\r\n");return FALSE;
    }
    DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){
        VirtualFree(relay,0,MEM_RELEASE);append("ERROR: Fight Lounge relay protection failed.\r\n");return FALSE;
    }

    g_loungeAddButtonOrig=(PFN_LoungeAddButton)(g_moduleBase+0x02C67FF0ULL);
    g_loungeClearButtonOrig=(PFN_LoungeVoid)(g_moduleBase+0x02C68450ULL);
    g_loungeCursorOrig=(PFN_LoungeInt)(g_moduleBase+0x02C69820ULL);
    g_loungeCurrentOrig=(PFN_LoungeCurrent)(g_moduleBase+0x02C696B0ULL);
    g_loungeAddCommandOrig=(PFN_LoungeText)(g_moduleBase+0x02C682F0ULL);
    g_loungeClearCommandOrig=(PFN_LoungeVoid)(g_moduleBase+0x02C68490ULL);
    g_loungeInfoCommandOrig=(PFN_LoungeInfoOne)(g_moduleBase+0x02C6D010ULL);
    g_loungeInfoEditableOrig=(PFN_LoungeInfoTwo)(g_moduleBase+0x02C6D0C0ULL);
    g_loungeInfoMoveOrig=(PFN_LoungeInfoOne)(g_moduleBase+0x02C6D1F0ULL);
    g_loungeInfoClearOrig=(PFN_LoungeVoid)(g_moduleBase+0x02C6D2F0ULL);
    g_loungeInfoFrameOrig=(PFN_LoungeVoid)(g_moduleBase+0x02C6D930ULL);
    g_loungeInfoPageOrig=(PFN_LoungeInt)(g_moduleBase+0x02C6DC80ULL);
    g_loungeXidOrig=(PFN_LoungeText)(g_moduleBase+0x02CD0B60ULL);
    g_loungeVersionOrig=(PFN_LoungeText)(g_moduleBase+0x02CD0910ULL);

    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+kLoungeSites[i].site,relay+kLoungeSites[i].hook*0x20)){
        BOOL restored=TRUE;for(int j=0;j<i;j++)if(!patchCall(g_moduleBase+kLoungeSites[j].site,g_moduleBase+kLoungeSites[j].target))restored=FALSE;
        append(restored?"ERROR: Fight Lounge completion install rolled back.\r\n":"ERROR: Fight Lounge rollback incomplete; restart game.\r\n");return FALSE;
    }
    append("Tekken Fight Lounge / Community completion installed: 41 exact direct CALL sites.\r\n");
    append("Lounge: Community menu labels/cursor/current-data/commands, ELounge info text and XID/version text are covered.\r\n");
    append("Lounge lobby control-only, visual, scalar-only and opaque profile fields remain intentionally silent.\r\n");
    return TRUE;
}


