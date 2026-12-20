#include "winmini_reader.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef int i32;
typedef long long i64;

static HMODULE g_self=0;
static u8* g_moduleBase=0;
static const WCHAR kLogName[]={'T','e','k','k','e','n','8','U','I','R','e','a','d','e','r','.','l','o','g',0};

// Exact user-supplied Tekken 8 Steam build 27234463 Polaris build.
static const u32 kExpectedPeTimestamp=0x6B180FFFU;
static const u32 kExpectedSizeOfImage=0x0A7B0000U;

// Exact generated event thunks recovered statically from the user-supplied
// Tekken 8 Steam build 27234463 Polaris-Win64-Shipping.exe.
static const u64 kOnCreateMenusRva=0x02C962A0ULL;
static const u64 kOnSelectMenusRva=0x02C96DD0ULL;
static const u64 kOnCreateBannerRva=0x02C961B0ULL;
static const u64 kOnCreateShortcutRva=0x02C96400ULL;
static const u64 kOnCreateTabRva=0x02C964C0ULL;
static const u64 kOnSelectBannerRva=0x02C96D20ULL;
static const u64 kOnSelectShortcutRva=0x02C96E80ULL;
static const u64 kOnSelectTabRva=0x02C96ED0ULL;

// Every direct native CALL to the exact Main Menu event thunks used here.
static const u64 kCreateCallRvas[3]={0x05F1159AULL,0x05F11624ULL,0x05F1164BULL};
static const u64 kSelectCallRva=0x05F206F1ULL;
static const u64 kCreateBannerCallRvas[4]={0x05F10895ULL,0x05F10A56ULL,0x05F10B3EULL,0x05F10C29ULL};
static const u64 kCreateShortcutCallRvas[7]={
    0x02EBDC55ULL,0x02EBDC6AULL,0x02EBDC7FULL,0x02EBDC94ULL,
    0x02EBDCA9ULL,0x02EBDCBEULL,0x02EBDCD3ULL
};
static const u64 kCreateTabCallRva=0x05F15363ULL;
static const u64 kSelectBannerCallRva=0x05F265AFULL;
static const u64 kSelectShortcutCallRva=0x05F27000ULL;
static const u64 kSelectTabCallRva=0x05F26FC7ULL;

static const u8 kCreateCallBytes[3][5]={
    {0xE8,0x01,0x4D,0xD8,0xFC},
    {0xE8,0x77,0x4C,0xD8,0xFC},
    {0xE8,0x50,0x4C,0xD8,0xFC}
};
static const u8 kSelectCallBytes[5]={0xE8,0xDA,0x66,0xD7,0xFC};
static const u8 kCreateBannerCallBytes[4][5]={
    {0xE8,0x16,0x59,0xD8,0xFC},{0xE8,0x55,0x57,0xD8,0xFC},
    {0xE8,0x6D,0x56,0xD8,0xFC},{0xE8,0x82,0x55,0xD8,0xFC}
};
static const u8 kCreateShortcutCallBytes[7][5]={
    {0xE8,0xA6,0x87,0xDD,0xFF},{0xE8,0x91,0x87,0xDD,0xFF},
    {0xE8,0x7C,0x87,0xDD,0xFF},{0xE8,0x67,0x87,0xDD,0xFF},
    {0xE8,0x52,0x87,0xDD,0xFF},{0xE8,0x3D,0x87,0xDD,0xFF},
    {0xE8,0x28,0x87,0xDD,0xFF}
};
static const u8 kCreateTabCallBytes[5]={0xE8,0x58,0x11,0xD8,0xFC};
static const u8 kSelectBannerCallBytes[5]={0xE8,0x6C,0x07,0xD7,0xFC};
static const u8 kSelectShortcutCallBytes[5]={0xE8,0x7B,0xFE,0xD6,0xFC};
static const u8 kSelectTabCallBytes[5]={0xE8,0x04,0xFF,0xD6,0xFC};

// Character Select - exact Tekken 8 Steam build 27234463 Polaris path.
// OnSetCurrentName(self, bool is_left, int32 id)
// The native caller reaches this exact wrapper only after fighter id changed.
static const u64 kOnSetCurrentNameRva=0x02C64940ULL;
static const u64 kCharacterNameCallRva=0x05E64780ULL;
static const u8 kCharacterNameCallBytes[5]={0xE8,0xBB,0x01,0xE0,0xFC};

// Exact native implementation behind Polaris GetFighterNameTextId.
// Registration name string RVA: 0x0783C7D0
// exec wrapper RVA: 0x02BBC8F0
// native target RVA: 0x02E3D9F0
// Native ABI: RCX=context/self, EDX=fighter id, R8=FString* result.
static const u64 kGetFighterNameTextIdNativeRva=0x02E3D9F0ULL;

// Character Select playable-roster capture, exact Polaris Steam build 27234463 path.
// The panel-construction loop loads the current fighter id from [RSI],
// calls SetupPanel, then advances RSI by 4 to the next fighter id.
// SetupPanel wrapper RVA: 0x02C656C0
// Exact CALL RVA:        0x05E41394
static const u64 kCharSetupPanelRva=0x02C656C0ULL;
static const u64 kCharSetupPanelCallRva=0x05E41394ULL;
static const u8 kCharSetupPanelCallBytes[5]={0xE8,0x27,0x43,0xE2,0xFC};

// Character Select confirmation events, exact direct CALLs from Polaris Steam build 27234463.
// Generated event FName initializers prove the wrapper identities:
//   OnSelected1P  -> wrapper RVA 0x02C64740
//   OnSelected2P  -> wrapper RVA 0x02C64790
static const u64 kOnSelected1PRva=0x02C64740ULL;
static const u64 kOnSelected2PRva=0x02C64790ULL;
static const u64 kSelected1PCallRva=0x05E7A2B2ULL;
static const u64 kSelected2PCallRva=0x05E7A2D3ULL;
static const u8 kSelected1PCallBytes[5]={0xE8,0x89,0xA4,0xDE,0xFC};
static const u8 kSelected2PCallBytes[5]={0xE8,0xB8,0xA4,0xDE,0xFC};


// Stage Select v1.8.4 - exact Tekken 8 Steam build 27234463 Polaris path.
// Native selection update:
//   CALL RVA 0x0600642E -> trampoline RVA 0x02EC30C0
//   trampoline -> generated _SetSelectedStageID wrapper RVA 0x02CBE7D0
// ABI at the exact callsite:
//   RCX = UPolarisUMGStageSelect object
//   EDX = selected stage_id
//   R8B = is_random (true when StagePanelInfo id == 0xFF)
// Native stage-name resolver proven in the same Polaris:
//   GetStageNameTextId native implementation RVA 0x02EB9710
static const u64 kStageSetCallRva=0x0600642EULL;
static const u64 kStageSetTrampolineRva=0x02EC30C0ULL;
static const u64 kStageSetWrapperRva=0x02CBE7D0ULL;
static const u64 kGetStageNameTextIdNativeRva=0x02EB9710ULL;
static const u64 kUnrealStringFreeRva=0x02F20A60ULL;
static const u8 kStageSetCallBytes[5]={0xE8,0x8D,0xCC,0xEB,0xFC};

// -------------------------------------------------------------------------
// Practice Menu v1.8.7 - exact Tekken 8 Steam build 27234463 Polaris event path.
//
// Generated UMG event bodies:
//   AddButton1Data  RVA 0x02CAA9E0
//   AddButton2Data  RVA 0x02CAAAA0
//   AddButton3Data  RVA 0x02CAABE0
//   AddButton4Data  RVA 0x02CAACC0
//   ClearButton1Data RVA 0x02CAAF20
//   ClearButton2Data RVA 0x02CAAF60
//   ClearButton3Data RVA 0x02CAAFA0
//   ClearButton4Data RVA 0x02CAAFE0
//   SetCursorButton1 RVA 0x02CAC140
//   SetCursorButton2 RVA 0x02CAC180
//   SetCursorButton3 RVA 0x02CAC1C0
//   SetCursorButton4 RVA 0x02CAC200
//   UpdateButton2Data RVA 0x02CAC9D0
//   UpdateButton2Rate RVA 0x02CACB10
//   UpdateButton4Data RVA 0x02CACB60
//   UpdateButton4Rate RVA 0x02CACCA0
//
// The event bodies prove cursor ABI = (self, int32 cursor_index).
// AddButton1/3 carry one FString; AddButton2/4 carry two FStrings.
// UpdateButton2Data / UpdateButton4Data carry row index plus two FStrings.
// UpdateButton2Rate / UpdateButton4Rate carry row index plus exact int32 rate.
// v1.8.19 closes every user-visible data/scalar event registered by
// UPolarisUMGPracticeMenu; animation/callback-only events remain technical.
// -------------------------------------------------------------------------
static const u64 kPracticeAdd1Rva=0x02CAA9E0ULL;
static const u64 kPracticeAdd2Rva=0x02CAAAA0ULL;
static const u64 kPracticeAdd3Rva=0x02CAABE0ULL;
static const u64 kPracticeAdd4Rva=0x02CAACC0ULL;
static const u64 kPracticeClear1Rva=0x02CAAF20ULL;
static const u64 kPracticeClear2Rva=0x02CAAF60ULL;
static const u64 kPracticeClear3Rva=0x02CAAFA0ULL;
static const u64 kPracticeClear4Rva=0x02CAAFE0ULL;
static const u64 kPracticeCursor1Rva=0x02CAC140ULL;
static const u64 kPracticeCursor2Rva=0x02CAC180ULL;
static const u64 kPracticeCursor3Rva=0x02CAC1C0ULL;
static const u64 kPracticeCursor4Rva=0x02CAC200ULL;
static const u64 kPracticeUpdate2Rva=0x02CAC9D0ULL;
static const u64 kPracticeUpdate2RateRva=0x02CACB10ULL;
static const u64 kPracticeUpdate4Rva=0x02CACB60ULL;
static const u64 kPracticeUpdate4RateRva=0x02CACCA0ULL;
// v1.8.49-preview: TAM-owned 0x05E6/0x05E7 caller members are split out of Practice.
static const u64 kPracticeAdd1CallRvas[2]={0x05E11B59ULL,0x05FC0040ULL};
static const u8 kPracticeAdd1CallBytes[2][5]={{0xE8,0x82,0x8E,0xE9,0xFC},{0xE8,0x9B,0xA9,0xCE,0xFC}};
static const u64 kPracticeAdd2CallRvas[2]={0x05E10DC0ULL,0x05FBEE20ULL};
static const u8 kPracticeAdd2CallBytes[2][5]={{0xE8,0xDB,0x9C,0xE9,0xFC},{0xE8,0x7B,0xBC,0xCE,0xFC}};
static const u64 kPracticeAdd3CallRvas[4]={0x05E15B56ULL,0x05E16256ULL,0x05FC52E6ULL,0x05FC5526ULL};
static const u8 kPracticeAdd3CallBytes[4][5]={{0xE8,0x85,0x50,0xE9,0xFC},{0xE8,0x85,0x49,0xE9,0xFC},{0xE8,0xF5,0x58,0xCE,0xFC},{0xE8,0xB5,0x56,0xCE,0xFC}};
static const u64 kPracticeAdd4CallRvas[2]={0x05FBE552ULL,0x05FC03FCULL};
static const u8 kPracticeAdd4CallBytes[2][5]={{0xE8,0x69,0xC7,0xCE,0xFC},{0xE8,0xBF,0xA8,0xCE,0xFC}};
// v1.8.47-preview ownership split: the 0x05E6... member belongs to Arcade Quest TAMTask/TAMTaskList.
static const u64 kPracticeClear1CallRvas[2]={0x05E119D9ULL,0x05FBFEC1ULL};
static const u8 kPracticeClear1CallBytes[2][5]={{0xE8,0x42,0x95,0xE9,0xFC},{0xE8,0x5A,0xB0,0xCE,0xFC}};
static const u64 kPracticeClear2CallRvas[2]={0x05E10B5FULL,0x05FBEBBFULL};
static const u8 kPracticeClear2CallBytes[2][5]={{0xE8,0xFC,0xA3,0xE9,0xFC},{0xE8,0x9C,0xC3,0xCE,0xFC}};
static const u64 kPracticeClear3CallRvas[8]={0x05E15A32ULL,0x05E15BD7ULL,0x05E16131ULL,0x05E162B9ULL,0x05FC51C2ULL,0x05FC5367ULL,0x05FC5401ULL,0x05FC5589ULL};
static const u8 kPracticeClear3CallBytes[8][5]={{0xE8,0x69,0x55,0xE9,0xFC},{0xE8,0xC4,0x53,0xE9,0xFC},{0xE8,0x6A,0x4E,0xE9,0xFC},{0xE8,0xE2,0x4C,0xE9,0xFC},{0xE8,0xD9,0x5D,0xCE,0xFC},{0xE8,0x34,0x5C,0xCE,0xFC},{0xE8,0x9A,0x5B,0xCE,0xFC},{0xE8,0x12,0x5A,0xCE,0xFC}};
// v1.8.50-preview ownership split: 0x05EB5F4B belongs to the Arcade Quest/TAM timer cluster.
static const u64 kPracticeClear4CallRvas[3]={0x05E11CBBULL,0x05FBE2EDULL,0x05FC019AULL};
static const u8 kPracticeClear4CallBytes[3][5]={{0xE8,0x20,0x93,0xE9,0xFC},{0xE8,0xEE,0xCC,0xCE,0xFC},{0xE8,0x41,0xAE,0xCE,0xFC}};
// v1.8.47-preview ownership split: the 0x05E6... member belongs to Arcade Quest TAMTask/TAMTaskList.
static const u64 kPracticeCursor1CallRvas[2]={0x05E11380ULL,0x05FBF3E0ULL};
static const u8 kPracticeCursor1CallBytes[2][5]={{0xE8,0xBB,0xAD,0xE9,0xFC},{0xE8,0x5B,0xCD,0xCE,0xFC}};
static const u64 kPracticeCursor2CallRvas[2]={0x05E0CDDDULL,0x05FBDD97ULL};
static const u8 kPracticeCursor2CallBytes[2][5]={{0xE8,0x9E,0xF3,0xE9,0xFC},{0xE8,0xE4,0xE3,0xCE,0xFC}};
static const u64 kPracticeCursor3CallRvas[2]={0x05E0D016ULL,0x05FBDE67ULL};
static const u8 kPracticeCursor3CallBytes[2][5]={{0xE8,0xA5,0xF1,0xE9,0xFC},{0xE8,0x54,0xE3,0xCE,0xFC}};
static const u64 kPracticeCursor4CallRvas[1]={0x05FBDD47ULL};
static const u8 kPracticeCursor4CallBytes[1][5]={{0xE8,0xB4,0xE4,0xCE,0xFC}};
static const u64 kPracticeUpdate2CallRvas[4]={0x05E111A1ULL,0x05E14AAAULL,0x05FBF201ULL,0x05FC391DULL};
static const u8 kPracticeUpdate2CallBytes[4][5]={{0xE8,0x2A,0xB8,0xE9,0xFC},{0xE8,0x21,0x7F,0xE9,0xFC},{0xE8,0xCA,0xD7,0xCE,0xFC},{0xE8,0xAE,0x90,0xCE,0xFC}};
static const u64 kPracticeUpdate2RateCallRvas[2]={0x05E14BAAULL,0x05FC3A20ULL};
static const u8 kPracticeUpdate2RateCallBytes[2][5]={{0xE8,0x61,0x7F,0xE9,0xFC},{0xE8,0xEB,0x90,0xCE,0xFC}};
static const u64 kPracticeUpdate4CallRvas[2]={0x05FBE931ULL,0x05FC360DULL};
static const u8 kPracticeUpdate4CallBytes[2][5]={{0xE8,0x2A,0xE2,0xCE,0xFC},{0xE8,0x4E,0x95,0xCE,0xFC}};
static const u64 kPracticeUpdate4RateCallRvas[1]={0x05FC3360ULL};
static const u8 kPracticeUpdate4RateCallBytes[1][5]={{0xE8,0x3B,0x99,0xCE,0xFC}};


// -------------------------------------------------------------------------
// Options v1.8.8 - exact Tekken 8 Steam build 27234463 Polaris event path.
//
// UMG event bodies:
//   AddOptionItem          RVA 0x02C9AB00
//   AddSubWindowItem       RVA 0x02C9ABC0
//   ClearSubWindowItem     RVA 0x02C9AC70
//   Select                 RVA 0x02C9B940
//   SelectSubWindowOption  RVA 0x02C9B9C0
//   SetValue               RVA 0x02C9C820
//   Setup                  RVA 0x02C9C990
//
// OptionItemDesc reflection offsets from Polaris:
//   +0x00 menu
//   +0x08 value_text  (FString)
//   +0x18 value       (FString)
//   +0x28 text_id_value
//
// Native selection code proves Select(self,index) receives the ordinal index
// into the same 0x58-byte record vector built in AddOptionItem order.
// SetValue(self,index,desc) receives the same ordinal index domain.
// -------------------------------------------------------------------------
static const u64 kOptionsAddItemRva=0x02C9AB00ULL;
static const u64 kOptionsAddSubRva=0x02C9ABC0ULL;
static const u64 kOptionsClearSubRva=0x02C9AC70ULL;
static const u64 kOptionsSelectRva=0x02C9B940ULL;
static const u64 kOptionsSelectSubRva=0x02C9B9C0ULL;
static const u64 kOptionsSetValueRva=0x02C9C820ULL;
static const u64 kOptionsSetupRva=0x02C9C990ULL;

static const u64 kOptionsAddItemCallRvas[3]={0x05DD5356ULL,0x05F12F91ULL,0x05F137DAULL};
static const u8 kOptionsAddItemCallBytes[3][5]={
    {0xE8,0xA5,0x57,0xEC,0xFC},{0xE8,0x6A,0x7B,0xD8,0xFC},{0xE8,0x21,0x73,0xD8,0xFC}
};
static const u64 kOptionsSelectCallRvas[5]={0x05DDF09FULL,0x05F11A56ULL,0x05F12B63ULL,0x05F203E8ULL,0x05F204D3ULL};
static const u8 kOptionsSelectCallBytes[5][5]={
    {0xE8,0x9C,0xC8,0xEB,0xFC},{0xE8,0xE5,0x9E,0xD8,0xFC},{0xE8,0xD8,0x8D,0xD8,0xFC},
    {0xE8,0x53,0xB5,0xD7,0xFC},{0xE8,0x68,0xB4,0xD7,0xFC}
};
static const u64 kOptionsSetValueCallRvas[1]={0x05F24A61ULL};
static const u8 kOptionsSetValueCallBytes[1][5]={{0xE8,0xBA,0x7D,0xD7,0xFC}};
static const u64 kOptionsSetupCallRvas[1]={0x05F250DDULL};
static const u8 kOptionsSetupCallBytes[1][5]={{0xE8,0xAE,0x78,0xD7,0xFC}};
static const u64 kOptionsAddSubCallRvas[1]={0x05F1398DULL};
static const u8 kOptionsAddSubCallBytes[1][5]={{0xE8,0x2E,0x72,0xD8,0xFC}};
static const u64 kOptionsClearSubCallRvas[1]={0x05F1392AULL};
static const u8 kOptionsClearSubCallBytes[1][5]={{0xE8,0x41,0x73,0xD8,0xFC}};
static const u64 kOptionsSelectSubCallRvas[1]={0x05F205BEULL};
static const u8 kOptionsSelectSubCallBytes[1][5]={{0xE8,0xFD,0xB3,0xD7,0xFC}};


// Options v1.8.9 stage 2 - exact child/subwindow events from Polaris Steam build 27234463.
// SetText belongs to the Options setting/detail widget and carries one FString.
// Open/Close/DecideSubWindowOption carry the exact current subwindow index.
// SetVersionInfo carries one FString.
static const u64 kOptionsSetTextRva=0x02C9C670ULL;
static const u64 kOptionsSetVersionInfoRva=0x02C9C8E0ULL;
static const u64 kOptionsOpenSubRva=0x02C9B680ULL;
static const u64 kOptionsCloseSubRva=0x02C9ACB0ULL;
static const u64 kOptionsDecideSubRva=0x02C9AEE0ULL;

static const u64 kOptionsSetTextCallRvas[1]={0x05F20F5BULL};
static const u8 kOptionsSetTextCallBytes[1][5]={{0xE8,0x10,0xB7,0xD7,0xFC}};
static const u64 kOptionsSetVersionInfoCallRvas[1]={0x05F251F2ULL};
static const u8 kOptionsSetVersionInfoCallBytes[1][5]={{0xE8,0xE9,0x76,0xD7,0xFC}};
static const u64 kOptionsOpenSubCallRvas[1]={0x05F1CED9ULL};
static const u8 kOptionsOpenSubCallBytes[1][5]={{0xE8,0xA2,0xE7,0xD7,0xFC}};
static const u64 kOptionsCloseSubCallRvas[1]={0x05F106B9ULL};
static const u8 kOptionsCloseSubCallBytes[1][5]={{0xE8,0xF2,0xA5,0xD8,0xFC}};
static const u64 kOptionsDecideSubCallRvas[1]={0x05F1188FULL};
static const u8 kOptionsDecideSubCallBytes[1][5]={{0xE8,0x4C,0x96,0xD8,0xFC}};


// Options v1.8.10 - exact accessibility subsection events.
//
// Alphabetical generated-event order and native callers prove:
//   SetAccessibilityCharacterMask   RVA 0x02C9BA00
//   SetAccessibilityColorFilter     RVA 0x02C9BA50
//   SetAccessibilityColorSupportType RVA 0x02C9BAA0
//   SetAccessibilityStageMask       RVA 0x02C9BAE0
//
// Native callers construct FString values from game data immediately before
// each event call. CharacterMask / ColorFilter / StageMask additionally pass
// an int32 state/index in R8D. ColorSupportType carries just the FString.
static const u64 kOptionsAccCharacterMaskRva=0x02C9BA00ULL;
static const u64 kOptionsAccColorFilterRva=0x02C9BA50ULL;
static const u64 kOptionsAccColorSupportTypeRva=0x02C9BAA0ULL;
static const u64 kOptionsAccStageMaskRva=0x02C9BAE0ULL;

static const u64 kOptionsAccCharacterMaskCallRvas[1]={0x05F207E3ULL};
static const u8 kOptionsAccCharacterMaskCallBytes[1][5]={{0xE8,0x18,0xB2,0xD7,0xFC}};
static const u64 kOptionsAccColorFilterCallRvas[1]={0x05F208B3ULL};
static const u8 kOptionsAccColorFilterCallBytes[1][5]={{0xE8,0x98,0xB1,0xD7,0xFC}};
static const u64 kOptionsAccColorSupportTypeCallRvas[1]={0x05F20952ULL};
static const u8 kOptionsAccColorSupportTypeCallBytes[1][5]={{0xE8,0x49,0xB1,0xD7,0xFC}};
static const u64 kOptionsAccStageMaskCallRvas[1]={0x05F20A1BULL};
static const u8 kOptionsAccStageMaskCallBytes[1][5]={{0xE8,0xC0,0xB0,0xD7,0xFC}};


// -------------------------------------------------------------------------
// Options v1.8.11 - Button Mapping subsection.
//
// Polaris reflection class names:
//   UPolarisUMGButtonMapping
//   UPolarisUMGButtonMappingMenu
// and game assets:
//   /Game/UI/Widget/Option/ButtonMapping/WBP_UI_OP_ButtonMapping_Menu
//   /Game/UI/Widget/Option/ButtonMapping/WBP_UI_OP_ButtonMapping
//
// Exact generated event wrappers used here:
//   SetMenu1IconAndLabel          RVA 0x02C60EE0
//   PlayMenu1AnimHover            RVA 0x02C60860
//   SetMenu2AccBtnLabelAndTexture RVA 0x02C60FA0
//   PlayMenu2AnimHover            RVA 0x02C60940
//   SetTitle                      RVA 0x02C61470
//
// Setters cache game-supplied FString labels. Hover events carry the exact
// highlighted ordinal index; speech happens only on hover, not while the
// whole Button Mapping screen is being constructed.
// -------------------------------------------------------------------------
static const u64 kBMSetMenu1LabelRva=0x02C60EE0ULL;
static const u64 kBMMenu1HoverRva=0x02C60860ULL;
static const u64 kBMSetMenu2LabelRva=0x02C60FA0ULL;
static const u64 kBMMenu2HoverRva=0x02C60940ULL;
static const u64 kBMSetTitleRva=0x02C61470ULL;

static const u64 kBMSetMenu1LabelCallRvas[1]={0x05E5552BULL};
static const u8 kBMSetMenu1LabelCallBytes[1][5]={{0xE8,0xB0,0xB9,0xE0,0xFC}};

static const u64 kBMMenu1HoverCallRvas[3]={0x05E53B80ULL,0x05E561C7ULL,0x05E59D01ULL};
static const u8 kBMMenu1HoverCallBytes[3][5]={
    {0xE8,0xDB,0xCC,0xE0,0xFC},
    {0xE8,0x94,0xA6,0xE0,0xFC},
    {0xE8,0x5A,0x6B,0xE0,0xFC}
};

static const u64 kBMSetMenu2LabelCallRvas[3]={0x05E5E35CULL,0x05E5E412ULL,0x05E5E442ULL};
static const u8 kBMSetMenu2LabelCallBytes[3][5]={
    {0xE8,0x3F,0x2C,0xE0,0xFC},
    {0xE8,0x89,0x2B,0xE0,0xFC},
    {0xE8,0x59,0x2B,0xE0,0xFC}
};

static const u64 kBMMenu2HoverCallRvas[2]={0x05E56497ULL,0x05E56831ULL};
static const u8 kBMMenu2HoverCallBytes[2][5]={
    {0xE8,0xA4,0xA4,0xE0,0xFC},
    {0xE8,0x0A,0xA1,0xE0,0xFC}
};

static const u64 kBMSetTitleCallRvas[1]={0x05E53A07ULL};
static const u8 kBMSetTitleCallBytes[1][5]={{0xE8,0x64,0xDA,0xE0,0xFC}};


// -------------------------------------------------------------------------
// Options v1.8.12 - Controller Setting subsection.
//
// Confirmed game asset:
//   /Game/UI/Widget/Option/ControllerSetting/WBP_UI_OP_CS_List
//
// FName initializers + generated wrappers prove this exact class-group API:
//   SetCurrentTab      RVA 0x02C697E0
//   SetCursorIndex     RVA 0x02C69860
//   SetNameText        RVA 0x02C69A00
//   SetSideText        RVA 0x02C69AC0
//   SetTabNameText     RVA 0x02C69B70
//
// Setters cache only game-supplied FString values.
// Speech occurs on SetCurrentTab / SetCursorIndex, not while labels are built.
// -------------------------------------------------------------------------
static const u64 kCSSetCurrentTabRva=0x02C697E0ULL;
static const u64 kCSSetCursorIndexRva=0x02C69860ULL;
static const u64 kCSSetNameTextRva=0x02C69A00ULL;
static const u64 kCSSetSideTextRva=0x02C69AC0ULL;
static const u64 kCSSetTabNameTextRva=0x02C69B70ULL;

static const u64 kCSSetCurrentTabCallRvas[1]={0x05E7247EULL};
static const u8 kCSSetCurrentTabCallBytes[1][5]={{0xE8,0x5D,0x73,0xDF,0xFC}};

static const u64 kCSSetCursorIndexCallRvas[1]={0x05E7B1E9ULL};
static const u8 kCSSetCursorIndexCallBytes[1][5]={{0xE8,0x72,0xE6,0xDE,0xFC}};

static const u64 kCSSetNameTextCallRvas[3]={0x05E7D2BAULL,0x05E7D757ULL,0x05E7D86DULL};
static const u8 kCSSetNameTextCallBytes[3][5]={
    {0xE8,0x41,0xC7,0xDE,0xFC},
    {0xE8,0xA4,0xC2,0xDE,0xFC},
    {0xE8,0x8E,0xC1,0xDE,0xFC}
};

static const u64 kCSSetSideTextCallRvas[1]={0x05E727F6ULL};
static const u8 kCSSetSideTextCallBytes[1][5]={{0xE8,0xC5,0x72,0xDF,0xFC}};

static const u64 kCSSetTabNameTextCallRvas[1]={0x05E72410ULL};
static const u8 kCSSetTabNameTextCallBytes[1][5]={{0xE8,0x5B,0x77,0xDF,0xFC}};


// -------------------------------------------------------------------------
// Options v1.8.13 - remaining direct text in UPolarisUMGOptionHUD.
//
// Class metadata in Polaris Steam build 27234463 confirms SetArea and SetLanguage belong
// to UPolarisUMGOptionHUD. Their generated wrappers both receive FString*
// in RDX. Native callers build those FStrings from game data immediately
// before the direct calls below, so no id/enum mapping is required.
// -------------------------------------------------------------------------
static const u64 kOptionsSetAreaRva=0x02C9BB30ULL;
static const u64 kOptionsSetLanguageRva=0x02C9C200ULL;
static const u64 kOptionsSetTitleRva=0x02C9C720ULL;

static const u64 kOptionsSetAreaCallRvas[1]={0x05F0EA64ULL};
static const u8 kOptionsSetAreaCallBytes[1][5]={0xE8,0xC7,0xD0,0xD8,0xFC};

static const u64 kOptionsSetLanguageCallRvas[1]={0x05F0EB4DULL};
static const u8 kOptionsSetLanguageCallBytes[1][5]={0xE8,0xAE,0xD6,0xD8,0xFC};

// v1.8.17: UPolarisUMGOptionHUD::SetTitle is another exact FString route.
// Generated wrapper copies RDX as FString; direct caller is unique to this
// OptionHUD FName instance, so no other SetTitle class is touched.
static const u64 kOptionsSetTitleCallRvas[1]={0x05F0E8E7ULL};
static const u8 kOptionsSetTitleCallBytes[1][5]={{0xE8,0x34,0xDE,0xD8,0xFC}};

// v1.8.17: UPolarisUMGOptionHUD::UpdateButton(self,int32,FString*).
// Wrapper stores EDX as button index and deep-copies R8 as FString before
// ProcessEvent. Both native callers construct the game text immediately before
// the direct call.
static const u64 kOptionsUpdateButtonRva=0x02C9CBC0ULL;
static const u64 kOptionsUpdateButtonCallRvas[2]={0x05F17EEDULL,0x05F17F2EULL};
static const u8 kOptionsUpdateButtonCallBytes[2][5]={
    {0xE8,0xCE,0x4C,0xD8,0xFC},{0xE8,0x8D,0x4C,0xD8,0xFC}
};

// -------------------------------------------------------------------------
// Options v1.8.17 - restore the lost BNID button-label text route.
//
// Historical v1.8.13 BNID branch and the supplied Polaris Steam build 27234463 executable
// both prove UPolarisUMGLinkBNIDDialog::SetButtonTextId receives a real
// FString* in RDX. The later HUD-direct-text branch accidentally omitted this
// exact callsite while SetAnnounceText survived through the v1.8.15 global
// direct-text channel. Only the missing button-label call is restored here, so
// the SetAnnounceText callsite is never patched twice.
// -------------------------------------------------------------------------
static const u64 kBNIDSetButtonTextIdRva=0x02C97490ULL;
static const u64 kBNIDSetButtonTextIdCallRvas[1]={0x05F0251DULL};
static const u8 kBNIDSetButtonTextIdCallBytes[1][5]={{0xE8,0x6E,0x4F,0xD9,0xFC}};

// -------------------------------------------------------------------------
// Options v1.8.16 - remaining scalar/state fields proven by Polaris.
//
// These generated UPolarisUMGOptionHUD events carry scalar values directly;
// there is no text/id lookup and no runtime discovery:
//   SetDisconnectRate(self,int32)
//   SetIsReady(self,bool)
//   SetInvalidFlag(self,int32 index,bool invalid)
//
// SetConnection and SetPlatform are deliberately still excluded here: their
// wrappers receive UObject/texture pointers rather than text or a self-
// describing scalar. v1.8.16 does not invent labels for those objects.
// -------------------------------------------------------------------------
static const u64 kOptionsSetDisconnectRateRva=0x02C9BFF0ULL;
static const u64 kOptionsSetIsReadyRva=0x02C9C1C0ULL;
static const u64 kOptionsSetInvalidFlagRva=0x02C9C170ULL;

static const u64 kOptionsSetDisconnectRateCallRvas[1]={0x05F0EB75ULL};
static const u8 kOptionsSetDisconnectRateCallBytes[1][5]={{0xE8,0x76,0xD4,0xD8,0xFC}};
static const u64 kOptionsSetIsReadyCallRvas[1]={0x05F2338EULL};
static const u8 kOptionsSetIsReadyCallBytes[1][5]={{0xE8,0x2D,0x8E,0xD7,0xFC}};
static const u64 kOptionsSetInvalidFlagCallRvas[1]={0x05F2143BULL};
static const u8 kOptionsSetInvalidFlagCallBytes[1][5]={{0xE8,0x30,0xAD,0xD7,0xFC}};

// -------------------------------------------------------------------------
// Options v1.8.18 - PlayerID textual/data completion.
//
// Polaris Steam build 27234463 proves the PlayerID screen builds its visible values through
// exact native conversion calls before forwarding them to generated UMG events:
//   Platform ID : ANSI -> FString at 0x05F5A6C2, then SetPlatformID
//   Polaris ID  : ANSI -> FString at 0x05F5A75D, then SetPolarisID
//   Player Name : UTF-16 -> FString at 0x05F5A8AE, then SetPlayerName
//   Tekken Power: int32 -> FString at 0x05F5A964, then SetTekkenPowerText
// SetRankIcon follows those four fields and is used only as a safe end-of-row
// redraw signal; its UObject icon is deliberately NOT assigned a guessed name.
// UpdateTotalWinItemValue receives a real FString* directly in R8.
// -------------------------------------------------------------------------
static const u64 kPlayerIDAnsiToFStringRva=0x02EDF660ULL;
static const u64 kPlayerIDWideToFStringRva=0x02EDF7F0ULL;
static const u64 kPlayerIDIntToFStringRva=0x02EE1AE0ULL;
static const u64 kPlayerIDSetRankIconRva=0x02CA34A0ULL;
static const u64 kPlayerIDUpdateTotalWinRva=0x02CA4290ULL;

static const u64 kPlayerIDPlatformIdTextCallRvas[1]={0x05F5A6C2ULL};
static const u8 kPlayerIDPlatformIdTextCallBytes[1][5]={{0xE8,0x99,0x4F,0xF8,0xFC}};
static const u64 kPlayerIDPolarisIdTextCallRvas[1]={0x05F5A75DULL};
static const u8 kPlayerIDPolarisIdTextCallBytes[1][5]={{0xE8,0xFE,0x4E,0xF8,0xFC}};
static const u64 kPlayerIDPlayerNameTextCallRvas[1]={0x05F5A8AEULL};
static const u8 kPlayerIDPlayerNameTextCallBytes[1][5]={{0xE8,0x3D,0x4F,0xF8,0xFC}};
static const u64 kPlayerIDTekkenPowerTextCallRvas[1]={0x05F5A964ULL};
static const u8 kPlayerIDTekkenPowerTextCallBytes[1][5]={{0xE8,0x77,0x71,0xF8,0xFC}};
static const u64 kPlayerIDRankIconCallRvas[1]={0x05F5AA29ULL};
static const u8 kPlayerIDRankIconCallBytes[1][5]={{0xE8,0x72,0x8A,0xD4,0xFC}};
static const u64 kPlayerIDTotalWinCallRvas[1]={0x05F76508ULL};
static const u8 kPlayerIDTotalWinCallBytes[1][5]={{0xE8,0x83,0xDD,0xD2,0xFC}};

// -------------------------------------------------------------------------
// v1.8.14 - global Information Bar message text.
//
// Polaris Steam build 27234463 metadata proves UPolarisUMGInformationBar::OnSetMessage.
// Generated wrapper RVA 0x02C7CE70 has ABI:
//   OnSetMessage(self, int32 type, bool flagA, bool flagB, FString* message)
// The wrapper copies the fifth argument as an FString before ProcessEvent.
// Both direct native callers pass a game-owned FString at self+0x6A8.
// No message-id table or hand-written text is used.
// -------------------------------------------------------------------------
static const u64 kInformationBarOnSetMessageRva=0x02C7CE70ULL;
static const u64 kInformationBarOnSetMessageCallRvas[2]={0x05ED9F4AULL,0x05EEA495ULL};
static const u8 kInformationBarOnSetMessageCallBytes[2][5]={
    {0xE8,0x21,0x2F,0xDA,0xFC},
    {0xE8,0xD6,0x29,0xD9,0xFC}
};


// -------------------------------------------------------------------------
// v1.8.15 - dialog body, error/announcement text and selected item name.
//
// All wrappers/calls below are statically recovered from the exact supplied
// Polaris Steam build 27234463 executable. The text-bearing wrappers copy a real FString
// before ProcessEvent; no ids are translated here and no runtime discovery is
// used.
//
// Dialog group (same FName initializer block in Polaris):
//   OnPlayAnimIn   RVA 0x02CBDE70, ABI (self)
//   OnReset        RVA 0x02CBE070, ABI (self)
//   SetAgreeText   RVA 0x02CBE170, ABI (self,FString*)
//   SetBodyText    RVA 0x02CBE260, ABI (self,FString*)
//   SetDisagreeText RVA 0x02CBE350, ABI (self,FString*)
// v1.8.60 adds the two exact button-label strings proven by the preserved
// v1.8.15 static map. Body and labels are cached and spoken together only on
// OnPlayAnimIn, avoiding setup/redraw spam. OnSelectButton remains untouched
// because the preserved evidence does not prove which native index maps to
// Agree versus Disagree.
//
// Additional direct text:
//   SetErrorText        RVA 0x02C87210, ABI (self,FString*)
//   SetAnnounceText     RVA 0x02C973E0, ABI (self,FString*)
//   SetSelectedItemName RVA 0x02CA34E0, ABI (self,FString*,int32)
// -------------------------------------------------------------------------
static const u64 kDialogOnPlayAnimInRva=0x02CBDE70ULL;
static const u64 kDialogOnResetRva=0x02CBE070ULL;
static const u64 kDialogSetAgreeTextRva=0x02CBE170ULL;
static const u64 kDialogSetBodyTextRva=0x02CBE260ULL;
static const u64 kDialogSetDisagreeTextRva=0x02CBE350ULL;
static const u64 kErrorSetTextRva=0x02C87210ULL;
static const u64 kAnnounceSetTextRva=0x02C973E0ULL;
static const u64 kSelectedItemNameRva=0x02CA34E0ULL;

static const u64 kDialogOnPlayAnimInCallRvas[2]={0x05E8A4E8ULL,0x05E8E199ULL};
static const u8 kDialogOnPlayAnimInCallBytes[2][5]={
    {0xE8,0x83,0x39,0xE3,0xFC},{0xE8,0xD2,0xFC,0xE2,0xFC}
};
static const u64 kDialogOnResetCallRvas[2]={0x05E8A367ULL,0x05E8E121ULL};
static const u8 kDialogOnResetCallBytes[2][5]={
    {0xE8,0x04,0x3D,0xE3,0xFC},{0xE8,0x4A,0xFF,0xE2,0xFC}
};
static const u64 kDialogSetAgreeTextCallRvas[1]={0x05E93A15ULL};
static const u8 kDialogSetAgreeTextCallBytes[1][5]={{0xE8,0x56,0xA7,0xE2,0xFC}};
static const u64 kDialogSetBodyTextCallRvas[2]={0x05E8A4B6ULL,0x05E93AF2ULL};
static const u8 kDialogSetBodyTextCallBytes[2][5]={
    {0xE8,0xA5,0x3D,0xE3,0xFC},{0xE8,0x69,0xA7,0xE2,0xFC}
};
static const u64 kDialogSetDisagreeTextCallRvas[1]={0x05E93A85ULL};
static const u8 kDialogSetDisagreeTextCallBytes[1][5]={{0xE8,0xC6,0xA8,0xE2,0xFC}};
static const u64 kErrorSetTextCallRvas[1]={0x05ED83EFULL};
static const u8 kErrorSetTextCallBytes[1][5]={{0xE8,0x1C,0xEE,0xDA,0xFC}};
static const u64 kAnnounceSetTextCallRvas[1]={0x05F0197DULL};
static const u8 kAnnounceSetTextCallBytes[1][5]={{0xE8,0x5E,0x5A,0xD9,0xFC}};
static const u64 kSelectedItemNameCallRvas[10]={
    0x05F34B31ULL,0x05F4374BULL,0x05F437C7ULL,0x05F43800ULL,0x05F43887ULL,
    0x05F438C0ULL,0x05F43947ULL,0x05F43980ULL,0x05F43A02ULL,0x05F43A3BULL
};
static const u8 kSelectedItemNameCallBytes[10][5]={
    {0xE8,0xAA,0xE9,0xD6,0xFC},{0xE8,0x90,0xFD,0xD5,0xFC},
    {0xE8,0x14,0xFD,0xD5,0xFC},{0xE8,0xDB,0xFC,0xD5,0xFC},
    {0xE8,0x54,0xFC,0xD5,0xFC},{0xE8,0x1B,0xFC,0xD5,0xFC},
    {0xE8,0x94,0xFB,0xD5,0xFC},{0xE8,0x5B,0xFB,0xD5,0xFC},
    {0xE8,0xD9,0xFA,0xD5,0xFC},{0xE8,0xA0,0xFA,0xD5,0xFC}
};

// -------------------------------------------------------------------------
// Logging / tiny helpers
// -------------------------------------------------------------------------
typedef void (WINAPI *PFN_host_log)(const char*);
static PFN_host_log g_hostLog=0;

static void append(const char*s){
    if(g_hostLog)g_hostLog(s);
    writeSiblingLogAppend(g_self,kLogName,s);
}
static void logN(const char*pfx,DWORD v){
    char buf[192];unsigned int p=0;
    while(pfx&&*pfx&&p+1<sizeof(buf))buf[p++]=*pfx++;
    char num[16];u32toa10(v,num,16);
    for(unsigned int i=0;num[i]&&p+1<sizeof(buf);++i)buf[p++]=num[i];
    if(p+2<sizeof(buf)){buf[p++]='\r';buf[p++]='\n';}
    buf[p]=0;append(buf);
}
static void logSigned(const char*pfx,i32 v){
    char b[192];unsigned int p=0;
    while(pfx&&*pfx&&p+1<sizeof(b))b[p++]=*pfx++;
    if(v<0&&p+1<sizeof(b)){b[p++]='-';v=-v;}
    char n[16];u32toa10((DWORD)v,n,16);
    for(unsigned int i=0;n[i]&&p+1<sizeof(b);++i)b[p++]=n[i];
    if(p+2<sizeof(b)){b[p++]='\r';b[p++]='\n';}b[p]=0;append(b);
}
static void hex64(u64 v,char*out){
    static const char h[]="0123456789ABCDEF";out[0]='0';out[1]='x';
    for(int i=0;i<16;i++)out[2+i]=h[(v>>((15-i)*4))&15];out[18]=0;
}
static void logHex(const char*pfx,u64 v){
    char b[256];unsigned int p=0;
    while(pfx&&*pfx&&p+1<sizeof(b))b[p++]=*pfx++;
    char x[19];hex64(v,x);
    for(int i=0;x[i]&&p+1<sizeof(b);++i)b[p++]=x[i];
    if(p+2<sizeof(b)){b[p++]='\r';b[p++]='\n';}b[p]=0;append(b);
}
static u32 hashW(const WCHAR*s){
    u32 h=2166136261U;
    while(s&&*s){u16 c=*s++;h^=(u8)(c&255);h*=16777619U;h^=(u8)(c>>8);h*=16777619U;}
    return h?h:1;
}
static unsigned int copyW(WCHAR*d,unsigned int cap,const WCHAR*s){
    unsigned int n=0;if(!d||cap==0)return 0;
    while(s&&s[n]&&n+1<cap){d[n]=s[n];n++;}d[n]=0;return n;
}
template<class T> static BOOL rd(const void*p,T*out){
    if(!p||!out)return FALSE;
    __try{
        const volatile u8*src=(const volatile u8*)p;u8*dst=(u8*)out;
        for(unsigned int i=0;i<sizeof(T);++i)dst[i]=src[i];
        return TRUE;
    }__except(1){return FALSE;}
}
static BOOL copyWsafe(const WCHAR*src,int len,WCHAR*out,int cap){
    if(!src||!out||cap<2||len<0)return FALSE;
    if(len>=cap)len=cap-1;
    __try{for(int i=0;i<len;i++)out[i]=src[i];out[len]=0;return TRUE;}
    __except(1){out[0]=0;return FALSE;}
}
static BOOL startsWAscii(const WCHAR*s,const char*a){
    if(!s||!a)return FALSE;int i=0;
    while(a[i]){if(s[i]!=(u8)a[i])return FALSE;i++;}
    return TRUE;
}
static BOOL wideAscii(const WCHAR*s,char*out,int cap){
    if(!s||!out||cap<2)return FALSE;int i=0;
    while(s[i]&&i+1<cap){if(s[i]>0x7F){out[0]=0;return FALSE;}out[i]=(char)s[i];i++;}
    out[i]=0;return i>0;
}

// -------------------------------------------------------------------------
// Screen reader backend. NVDA/Tolk remain separate user-supplied libraries.
// -------------------------------------------------------------------------
typedef void (WINAPI *PFN_Tolk_Load)();
typedef const WCHAR* (WINAPI *PFN_Tolk_DetectScreenReader)();
typedef u8 (WINAPI *PFN_Tolk_Output)(const WCHAR*,u8);
typedef long (WINAPI *PFN_nvda_test)();
typedef long (WINAPI *PFN_nvda_speak)(const WCHAR*);
typedef long (WINAPI *PFN_nvda_cancel)();
typedef long (WINAPI *PFN_nvda_braille)(const WCHAR*);
struct UIReaderHostV162{DWORD size;PFN_nvda_test test;PFN_nvda_speak speak;PFN_host_log log;};
struct UIReaderHostV169{DWORD size;PFN_nvda_test test;PFN_nvda_speak speak;PFN_host_log log;PFN_nvda_cancel cancel;};

static HMODULE g_tolk=0,g_nvda=0;
static PFN_Tolk_Load g_tolkLoad=0;
static PFN_Tolk_DetectScreenReader g_tolkDetect=0;
static PFN_Tolk_Output g_tolkOutput=0;
static PFN_nvda_test g_nvdaTest=0;
static PFN_nvda_speak g_nvdaSpeak=0;
static PFN_nvda_cancel g_nvdaCancel=0;
static PFN_nvda_braille g_nvdaBraille=0;
static PFN_nvda_test g_hostTest=0;
static PFN_nvda_speak g_hostSpeak=0;
static PFN_nvda_cancel g_hostCancel=0;
static u32 g_lastOutputHash=0;

static HMODULE loadSibling(const WCHAR*name){
    WCHAR path[1024];if(!siblingPath(g_self,path,1024,name))return 0;
    return LoadLibraryW(path);
}
static BOOL initReader(){
    if(g_hostTest&&g_hostSpeak&&g_hostTest()==0){append("Screen reader backend: inherited NVDA callback.\r\n");return TRUE;}
    static const WCHAR n1[]={'n','v','d','a','6','4','.','d','l','l',0};
    static const WCHAR n2[]={'n','v','d','a','C','o','n','t','r','o','l','l','e','r','C','l','i','e','n','t','.','d','l','l',0};
    static const WCHAR n3[]={'n','v','d','a','C','o','n','t','r','o','l','l','e','r','C','l','i','e','n','t','6','4','.','d','l','l',0};
    g_nvda=loadSibling(n1);if(!g_nvda)g_nvda=loadSibling(n2);if(!g_nvda)g_nvda=loadSibling(n3);
    if(g_nvda){
        g_nvdaTest=(PFN_nvda_test)GetProcAddress(g_nvda,"nvdaController_testIfRunning");
        g_nvdaSpeak=(PFN_nvda_speak)GetProcAddress(g_nvda,"nvdaController_speakText");
        g_nvdaCancel=(PFN_nvda_cancel)GetProcAddress(g_nvda,"nvdaController_cancelSpeech");
        g_nvdaBraille=(PFN_nvda_braille)GetProcAddress(g_nvda,"nvdaController_brailleMessage");
        if(g_nvdaTest&&g_nvdaSpeak&&g_nvdaTest()==0){append("Screen reader backend: direct NVDA.\r\n");return TRUE;}
    }
    static const WCHAR tn[]={'T','o','l','k','.','d','l','l',0};
    g_tolk=loadSibling(tn);
    if(g_tolk){
        g_tolkLoad=(PFN_Tolk_Load)GetProcAddress(g_tolk,"Tolk_Load");
        g_tolkDetect=(PFN_Tolk_DetectScreenReader)GetProcAddress(g_tolk,"Tolk_DetectScreenReader");
        g_tolkOutput=(PFN_Tolk_Output)GetProcAddress(g_tolk,"Tolk_Output");
        if(g_tolkLoad&&g_tolkOutput){g_tolkLoad();if(!g_tolkDetect||g_tolkDetect()){append("Screen reader backend: Tolk fallback.\r\n");return TRUE;}}
    }
    append("ERROR: no active screen reader backend found.\r\n");return FALSE;
}
static void cancelReaderOutput(){
    BOOL cancelled=FALSE;
    if(g_hostTest&&g_hostCancel&&g_hostTest()==0){g_hostCancel();cancelled=TRUE;}
    if(!cancelled&&g_nvdaTest&&g_nvdaCancel&&g_nvdaTest()==0)g_nvdaCancel();
    // A later identical focused item must be allowed to speak after an explicit stop.
    g_lastOutputHash=0;
}
static BOOL outputReader(const WCHAR*t){
    if(!t||!*t)return FALSE;u32 h=hashW(t);if(h==g_lastOutputHash)return TRUE;
    BOOL ok=FALSE;
    if(g_hostTest&&g_hostSpeak&&g_hostTest()==0){
        // v1.8.69: SINGLE-DLL host now carries the NVDA cancel callback too.
        // Interrupt the previous phrase before speaking the newly focused content.
        if(g_hostCancel)g_hostCancel();
        if(g_hostSpeak(t)==0)ok=TRUE;
    }
    if(!ok&&g_nvdaTest&&g_nvdaSpeak&&g_nvdaTest()==0){
        if(g_nvdaCancel)g_nvdaCancel();
        if(g_nvdaSpeak(t)==0)ok=TRUE;
        if(g_nvdaBraille)g_nvdaBraille(t);
    }
    if(!ok&&g_tolkOutput)ok=g_tolkOutput(t,1)?TRUE:FALSE;
    if(ok)g_lastOutputHash=h;return ok;
}

// -------------------------------------------------------------------------
// Static localization table extracted from game localization data.
// It is compiled into dinput8.dll. This is a key lookup only; no runtime
// game-memory discovery/search is performed.
// -------------------------------------------------------------------------
#pragma pack(push,1)
struct DataHeader{char magic[8];u32 version,textCount,charCount,stageCount,textOff,charOff,stageOff,blobOff,blobSize,reserved;};
struct TextEntry{u32 keyOff,plOff,enOff;};
struct CharEntry{i32 rowIndex,codeNum;u32 plOff,enOff;};
#pragma pack(pop)
static const u8* g_data=0;static DWORD g_dataSize=0;static const DataHeader* g_hdr=0;

static const char* dataStr(u32 off){
    if(!g_hdr||off>=g_hdr->blobSize)return 0;u64 abs=(u64)g_hdr->blobOff+off;
    if(abs>=g_dataSize)return 0;return (const char*)(g_data+abs);
}
static int cmp8(const char*a,const char*b){while(*a&&*b&&*a==*b){a++;b++;}return (int)(u8)*a-(int)(u8)*b;}
static const char* lookupTextPl(const char*key){
    if(!g_hdr||!key||!*key)return 0;
    const TextEntry*e=(const TextEntry*)(g_data+g_hdr->textOff);i32 lo=0,hi=(i32)g_hdr->textCount-1;
    while(lo<=hi){i32 m=lo+((hi-lo)>>1);const char*k=dataStr(e[m].keyOff);if(!k)return 0;int c=cmp8(key,k);
        if(c==0){const char*v=dataStr(e[m].plOff);if(v&&*v)return v;return dataStr(e[m].enOff);}
        if(c<0)hi=m-1;else lo=m+1;
    }
    return 0;
}
static int utf8ToW(const char*s,WCHAR*out,int cap){
    if(!s||!out||cap<2)return 0;int n=0;
    while(*s&&n+1<cap){u32 cp;u8 c=(u8)*s++;
        if(c<0x80)cp=c;
        else if((c&0xE0)==0xC0){u8 c2=(u8)*s;if((c2&0xC0)!=0x80)continue;s++;cp=((c&31)<<6)|(c2&63);}
        else if((c&0xF0)==0xE0){u8 c2=(u8)s[0],c3=(u8)s[1];if((c2&0xC0)!=0x80||(c3&0xC0)!=0x80)continue;s+=2;cp=((c&15)<<12)|((c2&63)<<6)|(c3&63);}
        else if((c&0xF8)==0xF0){u8 c2=(u8)s[0],c3=(u8)s[1],c4=(u8)s[2];if((c2&0xC0)!=0x80||(c3&0xC0)!=0x80||(c4&0xC0)!=0x80)continue;s+=3;cp=((c&7)<<18)|((c2&63)<<12)|((c3&63)<<6)|(c4&63);}
        else continue;
        if(cp<=0xFFFF)out[n++]=(WCHAR)cp;
        else if(n+2<cap){cp-=0x10000;out[n++]=(WCHAR)(0xD800+(cp>>10));out[n++]=(WCHAR)(0xDC00+(cp&1023));}
    }out[n]=0;return n;
}
static BOOL loadEmbeddedLocalization(){
    const LPCWSTR resId=(LPCWSTR)(u64)101;
    const LPCWSTR rcData=(LPCWSTR)(u64)10; // RT_RCDATA
    HRSRC rs=FindResourceW(g_self,resId,rcData);if(!rs){append("ERROR: embedded localization resource missing.\r\n");return FALSE;}
    DWORD sz=SizeofResource(g_self,rs);HGLOBAL hg=LoadResource(g_self,rs);const u8*mem=(const u8*)LockResource(hg);
    if(!mem||sz<sizeof(DataHeader))return FALSE;
    const DataHeader*h=(const DataHeader*)mem;
    if(h->magic[0]!='T'||h->magic[1]!='8'||h->magic[2]!='A'||h->magic[3]!='0'||h->magic[4]!='7'||h->magic[5]!='D'||h->magic[6]!='A'||h->magic[7]!='T'||h->version!=1)return FALSE;
    if(h->blobOff>sz||h->blobSize>sz-h->blobOff||h->textOff>sz||h->charOff>sz)return FALSE;
    if((u64)h->textOff+(u64)h->textCount*sizeof(TextEntry)>sz)return FALSE;
    if((u64)h->charOff+(u64)h->charCount*sizeof(CharEntry)>sz)return FALSE;
    g_data=mem;g_dataSize=sz;g_hdr=h;logN("Localization keys loaded=",h->textCount);return TRUE;
}
static BOOL resolveTextId(const WCHAR*id,WCHAR*out,int cap){
    if(!id||!*id||!out||cap<2)return FALSE;out[0]=0;
    if(startsWAscii(id,"TEXT_")){
        char key[256];if(!wideAscii(id,key,256))return FALSE;
        const char*v=lookupTextPl(key);if(!v||!*v)return FALSE;
        return utf8ToW(v,out,cap)>0;
    }
    copyW(out,(unsigned int)cap,id);return out[0]!=0;
}


// -------------------------------------------------------------------------
// Exact Polaris event data, recovered statically from this EXE.
// OnCreateMenus(self,id,is_sub_menu,TArray<PolarisUMGMainMenuItemStruct>)
// MainMenuItemStruct stride 0x20:
//   +0x00 int32 item_id
//   +0x08 FString text_id  (Data +0x08, Num +0x10, Max +0x14)
//   +0x18 packed UI flags
// OnSelectMenus(self,id,item_padding,TArray<EPolarisUMGMainMenuItemState>)
// ItemState enum is exactly:
//   0 None, 1 Select, 2 Select_OtherTier, 3 Select_OtherPart,
//   4 Unselect, 5 Unselect_OtherTier, 6 Unselect_OtherPart.
// Native caller proves item_padding is cumulative count of preceding groups.
// Therefore current Main Menu index = item_padding + index(state == Select).
// -------------------------------------------------------------------------
#pragma pack(push,1)
struct TArrayRaw{void*data;i32 num;i32 max;};
struct FStringRaw{WCHAR*data;i32 num;i32 max;};
#pragma pack(pop)

static const int MAX_MENUS=64;
static const int MAX_ITEMS=128;
static const int MAX_TEXT_ID=192;
struct CachedItem{i32 itemId;WCHAR textId[MAX_TEXT_ID];};
struct CachedMenu{i32 valid;i32 id;i32 count;u8 isSub;CachedItem items[MAX_ITEMS];};
static CachedMenu g_menus[MAX_MENUS];
static u32 g_menuReplace=0;
static volatile u32 g_speechSeq=0;
static u32 g_speechConsumed=0;
// Incremented by the ABI-neutral native StopSpeaking relay.  Queue entries
// remember the generation in which they were produced, so a worker that sees
// Stop and a newer focus event together can discard only the pre-Stop text.
static volatile u32 g_globalNativeStopGeneration=0;
static u32 g_pendingSpeechStopGeneration=0;
static WCHAR g_speechSlots[8][1024];
static ExtendedLock g_speechLock={0};
static BOOL g_pendingSpeechIsHint=FALSE;
static u64 g_lastPrimarySpeechTick=0;
static BOOL g_hasPrimarySpeech=FALSE;
static u32 g_createEvents=0,g_selectEvents=0,g_speechEvents=0;

static BOOL copyFStringAt(const u8*base,u64 off,WCHAR*out,int cap){
    FStringRaw f;if(!rd(base+off,&f)||!f.data||f.num<=0||f.num>4096)return FALSE;
    int n=f.num;if(n>=cap)n=cap-1;
    if(!copyWsafe(f.data,n,out,cap))return FALSE;
    while(n>0&&out[n-1]==0)n--;out[n]=0;return n>0;
}
static CachedMenu* menuForCreate(i32 id){
    for(int i=0;i<MAX_MENUS;i++)if(g_menus[i].valid&&g_menus[i].id==id)return &g_menus[i];
    for(int i=0;i<MAX_MENUS;i++)if(!g_menus[i].valid)return &g_menus[i];
    CachedMenu*m=&g_menus[g_menuReplace%MAX_MENUS];g_menuReplace++;return m;
}
static CachedMenu* menuForSelect(i32 id){
    for(int i=0;i<MAX_MENUS;i++)if(g_menus[i].valid&&g_menus[i].id==id)return &g_menus[i];
    return 0;
}
static void queueSpeechKind(const WCHAR*t,BOOL hint){
    if(!t||!*t)return;
    u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_speechLock);
    // Help text must not erase the focused item/value, in either callback order.
    BOOL primaryPending=g_speechSeq!=g_speechConsumed&&!g_pendingSpeechIsHint;
    BOOL recentPrimary=g_hasPrimarySpeech&&now-g_lastPrimarySpeechTick<200;
    if(hint&&(primaryPending||recentPrimary)){
        ReleaseSRWLockExclusive(&g_speechLock);return;
    }
    u32 next=g_speechSeq+1;
    copyW(g_speechSlots[next&7U],1024,t);
    g_pendingSpeechStopGeneration=g_globalNativeStopGeneration;
    g_pendingSpeechIsHint=hint;
    if(!hint){g_lastPrimarySpeechTick=now;g_hasPrimarySpeech=TRUE;}
    g_speechSeq=next;
    ReleaseSRWLockExclusive(&g_speechLock);
}
static void queueSpeech(const WCHAR*t){queueSpeechKind(t,FALSE);}
static void queueHintSpeech(const WCHAR*t){queueSpeechKind(t,TRUE);}
static BOOL takeSpeech(WCHAR*out,int cap){
    AcquireSRWLockExclusive(&g_speechLock);
    BOOL ready=g_speechSeq!=g_speechConsumed;
    if(ready){copyW(out,cap,g_speechSlots[g_speechSeq&7U]);g_speechConsumed=g_speechSeq;}
    ReleaseSRWLockExclusive(&g_speechLock);
    return ready;
}

// Original generated thunks in Polaris.
typedef void (*PFN_OnCreateMenus)(void*,i32,u8,const TArrayRaw*);
typedef void (*PFN_OnSelectMenus)(void*,i32,i32,const TArrayRaw*);
static PFN_OnCreateMenus g_origCreate=0;
static PFN_OnSelectMenus g_origSelect=0;

static void onCreateMenusTap(void*self,i32 id,u8 isSub,const TArrayRaw*items){
    if(items){
        TArrayRaw a;if(rd(items,&a)&&a.data&&a.num>=0&&a.num<=4096){
            CachedMenu*m=menuForCreate(id);m->valid=0;m->id=id;m->isSub=isSub?1:0;m->count=0;
            int n=a.num;if(n>MAX_ITEMS)n=MAX_ITEMS;
            for(int i=0;i<n;i++){
                const u8*raw=(const u8*)a.data+(u64)i*0x20ULL;
                i32 itemId=0;WCHAR tid[MAX_TEXT_ID];tid[0]=0;
                if(!rd(raw,&itemId))continue;
                if(!copyFStringAt(raw,0x08,tid,MAX_TEXT_ID))continue;
                int d=m->count;m->items[d].itemId=itemId;copyW(m->items[d].textId,MAX_TEXT_ID,tid);m->count=d+1;
            }
            m->valid=1;g_createEvents++;
            if(g_createEvents<=12){logSigned("OnCreateMenus id=",id);logN("OnCreateMenus cached items=",(DWORD)m->count);}
        }
    }
    PFN_OnCreateMenus f=g_origCreate;if(f)f(self,id,isSub,items);
}
static BOOL sessionMenuFocusKey(const WCHAR*key);
static BOOL sessionMenuFocusObserve(void*owner,const WCHAR*key,const WCHAR*actualText);
static void sessionMenuFocusClear(void*owner);
static void onSelectMenusTap(void*self,i32 id,i32 itemPadding,const TArrayRaw*states){
    WCHAR spoken[1024];spoken[0]=0;WCHAR selectedKey[MAX_TEXT_ID]={0};
    int selectedLocal=-1;
    if(states){
        TArrayRaw a;if(rd(states,&a)&&a.data&&a.num>0&&a.num<=4096){
            // The caller builds this exact byte array. State 1 is the current tier;
            // states 2/3 explicitly mean OtherTier/OtherPart and are not announced.
            __try{
                const u8*s=(const u8*)a.data;
                for(i32 i=0;i<a.num;i++)if(s[i]==1){selectedLocal=i;break;}
            }__except(1){selectedLocal=-1;}
        }
    }

    if(selectedLocal>=0){
        g_selectEvents++;
        i64 global=(i64)itemPadding+(i64)selectedLocal;
        CachedMenu*m=menuForSelect(id);
        // Creation and state arrays are group-local. Keep this correction
        // limited to the two session actions; padding remains untouched for native UI.
        if(m&&selectedLocal<m->count&&sessionMenuFocusKey(m->items[selectedLocal].textId))global=selectedLocal;
        if(m&&global>=0&&global<m->count){
            const WCHAR*tid=m->items[(int)global].textId;
            copyW(selectedKey,MAX_TEXT_ID,tid);
            if(resolveTextId(tid,spoken,1024)){
                g_speechEvents++;
                if(g_speechEvents<=64){logSigned("OnSelectMenus id=",id);logSigned("Selected global index=",(i32)global);logN("Main menu selection text captured: ",g_speechEvents);}
            }else if(g_selectEvents<=12){
                append("OnSelectMenus: exact text_id was not present in localization table.\r\n");
            }
        }else if(g_selectEvents<=12){
            logSigned("OnSelectMenus id without cached/indexed item=",id);
            logSigned("Selected local index=",selectedLocal);
            logSigned("item_padding=",itemPadding);
        }
    }

    PFN_OnSelectMenus f=g_origSelect;if(f)f(self,id,itemPadding,states);
    if(selectedLocal>=0){
        if(!sessionMenuFocusObserve(self,selectedKey,spoken)&&spoken[0])queueSpeech(spoken);
    }
}

// -------------------------------------------------------------------------
// Additional Main Menu parts proven by Polaris metadata and generated thunks.
// No runtime object/name/property discovery is used.
//
// OnCreateBannerButton(self,id,texture,FString text)
// OnSelectBannerButton(self,is_active,id,from_index,to_index)
//
// OnCreateShortcutButton(self,id,type,FString name,is_selectable)
// OnSelectShortcutButton(self,is_active,id)
//
// OnCreateTabButton(self,id,FString name,is_event_icon)
// OnSelectTabButton(self,id)
// -------------------------------------------------------------------------
struct NamedEntry{i32 valid;i32 id;WCHAR text[MAX_TEXT_ID];};
static NamedEntry g_bannerNames[64];
static NamedEntry g_shortcutNames[64];
static NamedEntry g_tabNames[64];

static NamedEntry* namedSlot(NamedEntry*arr,int cap,i32 id){
    for(int i=0;i<cap;i++)if(arr[i].valid&&arr[i].id==id)return &arr[i];
    for(int i=0;i<cap;i++)if(!arr[i].valid){arr[i].id=id;arr[i].valid=1;arr[i].text[0]=0;return &arr[i];}
    int n=(id<0?-id:id)%cap;arr[n].id=id;arr[n].valid=1;arr[n].text[0]=0;return &arr[n];
}
static const WCHAR* namedText(NamedEntry*arr,int cap,i32 id){
    for(int i=0;i<cap;i++)if(arr[i].valid&&arr[i].id==id&&arr[i].text[0])return arr[i].text;
    return 0;
}
static void cacheNamedFString(NamedEntry*arr,int cap,i32 id,const FStringRaw*name){
    if(!name)return;WCHAR raw[MAX_TEXT_ID];raw[0]=0;
    if(!copyFStringAt((const u8*)name,0,raw,MAX_TEXT_ID))return;
    NamedEntry*e=namedSlot(arr,cap,id);copyW(e->text,MAX_TEXT_ID,raw);
}
static void speakNamed(NamedEntry*arr,int cap,i32 id){
    const WCHAR*raw=namedText(arr,cap,id);if(!raw)return;
    WCHAR spoken[1024];spoken[0]=0;
    if(resolveTextId(raw,spoken,1024))queueSpeech(spoken);
}

typedef void (*PFN_OnCreateBanner)(void*,i32,void*,const FStringRaw*);
typedef void (*PFN_OnCreateShortcut)(void*,i32,u8,const FStringRaw*,u8);
typedef void (*PFN_OnCreateTab)(void*,i32,const FStringRaw*,u8,u8);
typedef void (*PFN_OnSelectBanner)(void*,u8,i32,i32,i32);
typedef void (*PFN_OnSelectShortcut)(void*,u8,i32);
typedef void (*PFN_OnSelectTab)(void*,i32);

static PFN_OnCreateBanner g_origCreateBanner=0;
static PFN_OnCreateShortcut g_origCreateShortcut=0;
static PFN_OnCreateTab g_origCreateTab=0;
static PFN_OnSelectBanner g_origSelectBanner=0;
static PFN_OnSelectShortcut g_origSelectShortcut=0;
static PFN_OnSelectTab g_origSelectTab=0;

static void onCreateBannerTap(void*self,i32 id,void*texture,const FStringRaw*text){
    cacheNamedFString(g_bannerNames,64,id,text);
    PFN_OnCreateBanner f=g_origCreateBanner;if(f)f(self,id,texture,text);
}
static void onCreateShortcutTap(void*self,i32 id,u8 type,const FStringRaw*name,u8 isSelectable){
    if(isSelectable)cacheNamedFString(g_shortcutNames,64,id,name);
    PFN_OnCreateShortcut f=g_origCreateShortcut;if(f)f(self,id,type,name,isSelectable);
}
static void onCreateTabTap(void*self,i32 id,const FStringRaw*name,u8 isEventIcon,u8 additionalFlag){
    cacheNamedFString(g_tabNames,64,id,name);
    PFN_OnCreateTab f=g_origCreateTab;if(f)f(self,id,name,isEventIcon,additionalFlag);
}
static void onSelectBannerTap(void*self,u8 isActive,i32 id,i32 fromIndex,i32 toIndex){
    if(isActive)speakNamed(g_bannerNames,64,id);
    PFN_OnSelectBanner f=g_origSelectBanner;if(f)f(self,isActive,id,fromIndex,toIndex);
}
static void onSelectShortcutTap(void*self,u8 isActive,i32 id){
    if(isActive)speakNamed(g_shortcutNames,64,id);
    PFN_OnSelectShortcut f=g_origSelectShortcut;if(f)f(self,isActive,id);
}
static void onSelectTabTap(void*self,i32 id){
    speakNamed(g_tabNames,64,id);
    PFN_OnSelectTab f=g_origSelectTab;if(f)f(self,id);
}

// -------------------------------------------------------------------------
// Character Select v1.8.2 - one exact, statically verified event path.
//
// Polaris metadata proves:
//   OnSetCurrentName parameters: is_left (bool), id (int32)
//
// Polaris code proves:
//   direct CALL at RVA 0x05E64780 -> wrapper RVA 0x02C64940
//   RVA 0x05E2029B: movzx r14d, dl
//   RVA 0x05E20306: test r14b, r14b / jne forced-refresh path
//
// When R14B == 0 the caller performs the normal fighter-id change check.
// When R14B != 0 it bypasses that check and force-refreshes panel names.
// The latter can occur during/after confirmation and must not become a new
// NVDA highlight announcement.
//
// We still call the original game event in both cases. Only speech is gated.
// No side/player prefixes and no raw ids are announced.
// -------------------------------------------------------------------------
typedef void (*PFN_OnSetCurrentName)(void*,u8,i32);
typedef void (*PFN_OnSelectedSide)(void*,i32,i32);
typedef void (*PFN_GetFighterNameTextIdNative)(void*,i32,FStringRaw*);
typedef void (*PFN_UnrealStringFree)(void*);
static PFN_OnSetCurrentName g_origSetCurrentName=0;
static PFN_OnSelectedSide g_origSelected1P=0;
static PFN_OnSelectedSide g_origSelected2P=0;
static PFN_GetFighterNameTextIdNative g_getFighterNameTextId=0;
static PFN_UnrealStringFree g_unrealStringFree=0;
static u32 g_characterNameEvents=0;

// Exact panel-builder capture. This is not a scan: the single verified
// SetupPanel caller writes only fighter IDs that Polaris is actually using
// to construct Character Select slots.
static volatile u8 g_charSelectRosterSeen[256]={0};
static volatile u8 g_charSelectRosterStarted=0;

static BOOL isCharacterSelectRosterId(i32 id){
    if(!g_charSelectRosterStarted)return TRUE; // allow startup before panel construction
    if(id<0||id>255)return FALSE;
    return g_charSelectRosterSeen[(u32)id]!=0;
}

// Guard armed only by exact OnSelected1P / OnSelected2P events.
// side: 0 = left/P1, 1 = right/P2.
// The guard is short-lived and consumes only the first opposite-side name
// update, which is the automatic panel initialization seen after confirm.
static volatile i32 g_postConfirmGuardTicks=0;
static volatile i32 g_postConfirmSide=-1;

static void armPostConfirmGuard(i32 side){
    g_postConfirmSide=side;
    g_postConfirmGuardTicks=50; // 50 * 15 ms = 750 ms maximum lifetime.
}

static void onSelected1PTap(void*self,i32 a,i32 b){
    armPostConfirmGuard(0);
    PFN_OnSelectedSide f=g_origSelected1P;if(f)f(self,a,b);
}
static void onSelected2PTap(void*self,i32 a,i32 b){
    armPostConfirmGuard(1);
    PFN_OnSelectedSide f=g_origSelected2P;if(f)f(self,a,b);
}

static BOOL characterNameFromPolaris(void*self,i32 id,WCHAR*out,int cap){
    if(!g_getFighterNameTextId||!out||cap<2)return FALSE;
    out[0]=0;
    FStringRaw f;f.data=0;f.num=0;f.max=0;
    __try{g_getFighterNameTextId(self,id,&f);}__except(1){
        f.data=0;f.num=0;f.max=0;return FALSE;
    }
    if(!f.data||f.num<=0||f.num>4096){
        if(f.data&&g_unrealStringFree){__try{g_unrealStringFree(f.data);}__except(1){}}
        return FALSE;
    }
    WCHAR key[256];key[0]=0;
    int n=f.num;if(n>=256)n=255;
    BOOL copied=copyWsafe(f.data,n,key,256);
    if(f.data&&g_unrealStringFree){__try{g_unrealStringFree(f.data);}__except(1){}}
    if(!copied)return FALSE;
    while(n>0&&key[n-1]==0)n--;key[n]=0;
    if(!key[0])return FALSE;
    return resolveTextId(key,out,cap);
}

static void onSetCurrentNameTap(void*self,u8 isLeft,i32 id){
    PFN_OnSetCurrentName f=g_origSetCurrentName;
    if(f)f(self,isLeft,id);

    i32 side=isLeft?0:1;
    i32 ticks=g_postConfirmGuardTicks;
    i32 confirmed=g_postConfirmSide;
    if(ticks>0 && confirmed>=0 && side!=confirmed){
        // Consume exactly one automatic opposite-side initialization.
        g_postConfirmGuardTicks=0;
        g_postConfirmSide=-1;
        append("Character Select: suppressed automatic opposite-side name after confirm.\r\n");
        return;
    }

    // v1.8.5: the localization table is broader than the playable roster.
    // Speak a fighter on Character Select only if Polaris itself created a
    // real selection panel for that fighter id.
    if(!isCharacterSelectRosterId(id)){
        if(g_characterNameEvents<20)logSigned("Character Select non-roster fighter id suppressed=",id);
        return;
    }

    WCHAR name[256];name[0]=0;
    if(characterNameFromPolaris(self,id,name,256)){
        queueSpeech(name);
        g_characterNameEvents++;
        if(g_characterNameEvents<=12)logSigned("Character Select native fighter id=",id);
    }else if(g_characterNameEvents<12){
        logSigned("Character Select native name unresolved for fighter id=",id);
    }
}

// -------------------------------------------------------------------------
// Stage Select v1.8.4 - first screen step: highlighted stage name only.
//
// No runtime discovery is used. The exact selection CALL supplies stage_id
// and is_random. GetStageNameTextId is the exact native game function used
// by Polaris to turn that stage_id into the game's own localization key.
// -------------------------------------------------------------------------
typedef void (*PFN_SetSelectedStageID)(void*,i32,u8);
typedef FStringRaw* (*PFN_GetStageNameTextIdNative)(void*,FStringRaw*,i32);
static PFN_SetSelectedStageID g_origSetSelectedStageID=0;
static PFN_GetStageNameTextIdNative g_getStageNameTextId=0;
static u32 g_stageNameEvents=0;

static BOOL stageNameFromPolaris(void*self,i32 stageId,WCHAR*out,int cap){
    if(!g_getStageNameTextId||!out||cap<2)return FALSE;out[0]=0;
    FStringRaw f;f.data=0;f.num=0;f.max=0;
    FStringRaw*r=0;
    __try{r=g_getStageNameTextId(self,&f,stageId);}__except(1){r=0;}
    if(!r||!f.data||f.num<=0||f.num>4096){
        if(f.data&&g_unrealStringFree){__try{g_unrealStringFree(f.data);}__except(1){}}
        return FALSE;
    }
    WCHAR key[256];key[0]=0;
    int n=f.num;if(n>=256)n=255;
    BOOL copied=copyWsafe(f.data,n,key,256);
    if(f.data&&g_unrealStringFree){__try{g_unrealStringFree(f.data);}__except(1){}}
    if(!copied)return FALSE;
    while(n>0&&key[n-1]==0)n--;key[n]=0;
    if(!key[0])return FALSE;
    return resolveTextId(key,out,cap);
}

static void onSetSelectedStageIDTap(void*self,i32 stageId,u8 isRandom){
    PFN_SetSelectedStageID f=g_origSetSelectedStageID;
    if(f)f(self,stageId,isRandom);

    WCHAR spoken[512];spoken[0]=0;
    if(isRandom){
        static const WCHAR randomKey[]={'T','E','X','T','_','0','0','0','_','U','I','_','S','T','A','G','E','_','0','1','7',0};
        if(resolveTextId(randomKey,spoken,512))queueSpeech(spoken);
    }else if(stageNameFromPolaris(self,stageId,spoken,512)){
        queueSpeech(spoken);
    }else{
        if(g_stageNameEvents<12)logSigned("Stage Select unresolved stage id=",stageId);
    }
    g_stageNameEvents++;
    if(g_stageNameEvents<=12)logSigned("Stage Select stage id=",stageId);
}


// -------------------------------------------------------------------------
// Practice Menu v1.8.7 cache.
//
// Cache identity is the exact UMG self pointer passed by Polaris. Up to eight
// live Practice Menu widgets are retained. Each of the four button layers
// stores only the FString values supplied by AddButton*Data.
// -------------------------------------------------------------------------
static const int PRACTICE_CONTEXTS=8;
static const int PRACTICE_LAYERS=4;
static const int PRACTICE_ROWS=128;
static const int PRACTICE_TEXT=256;

struct PracticeRow{
    WCHAR text[PRACTICE_TEXT];
    WCHAR value[PRACTICE_TEXT];
    i32 rate;
    u8 hasRate;
};
struct PracticeLayer{
    i32 count;
    i32 cursor;
    PracticeRow rows[PRACTICE_ROWS];
};
struct PracticeContext{
    void*self;
    u32 stamp;
    PracticeLayer layer[PRACTICE_LAYERS];
};
static PracticeContext g_practice[PRACTICE_CONTEXTS];
static u32 g_practiceStamp=0;
static u32 g_practiceSpeechEvents=0;

static PracticeContext* practiceContext(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<PRACTICE_CONTEXTS;i++){
        if(g_practice[i].self==self){
            g_practice[i].stamp=++g_practiceStamp;
            return &g_practice[i];
        }
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<PRACTICE_CONTEXTS;i++)if(!g_practice[i].self){slot=i;break;}
    if(slot<0){
        u32 best=0xFFFFFFFFU;
        for(int i=0;i<PRACTICE_CONTEXTS;i++)if(g_practice[i].stamp<best){best=g_practice[i].stamp;slot=i;}
    }
    PracticeContext*c=&g_practice[slot];
    __try{
        c->self=self;c->stamp=++g_practiceStamp;
        for(int l=0;l<PRACTICE_LAYERS;l++){
            c->layer[l].count=0;c->layer[l].cursor=-1;
            for(int r=0;r<PRACTICE_ROWS;r++){c->layer[l].rows[r].text[0]=0;c->layer[l].rows[r].value[0]=0;c->layer[l].rows[r].rate=0;c->layer[l].rows[r].hasRate=0;}
        }
    }__except(1){return 0;}
    return c;
}
static void practiceCopyFString(const FStringRaw*f,WCHAR*out,int cap){
    if(!out||cap<2){return;}out[0]=0;
    if(!f)return;
    copyFStringAt((const u8*)f,0,out,cap);
}
static void practiceClear(void*self,int layer){
    if(layer<0||layer>=PRACTICE_LAYERS)return;
    PracticeContext*c=practiceContext(self,TRUE);if(!c)return;
    c->layer[layer].count=0;c->layer[layer].cursor=-1;
    for(int r=0;r<PRACTICE_ROWS;r++){c->layer[layer].rows[r].text[0]=0;c->layer[layer].rows[r].value[0]=0;c->layer[layer].rows[r].rate=0;c->layer[layer].rows[r].hasRate=0;}
}
static void practiceAdd(void*self,int layer,const FStringRaw*text,const FStringRaw*value){
    if(layer<0||layer>=PRACTICE_LAYERS)return;
    PracticeContext*c=practiceContext(self,TRUE);if(!c)return;
    PracticeLayer&l=c->layer[layer];
    if(l.count<0||l.count>=PRACTICE_ROWS)return;
    PracticeRow&r=l.rows[l.count++];
    r.rate=0;r.hasRate=0;
    practiceCopyFString(text,r.text,PRACTICE_TEXT);
    practiceCopyFString(value,r.value,PRACTICE_TEXT);
}
static void practiceUpdate(void*self,int layer,i32 index,const FStringRaw*text,const FStringRaw*value){
    if(layer<0||layer>=PRACTICE_LAYERS||index<0||index>=PRACTICE_ROWS)return;
    PracticeContext*c=practiceContext(self,TRUE);if(!c)return;
    PracticeLayer&l=c->layer[layer];
    if(index>=l.count)l.count=index+1;
    PracticeRow&r=l.rows[index];
    if(text)practiceCopyFString(text,r.text,PRACTICE_TEXT);
    if(value)practiceCopyFString(value,r.value,PRACTICE_TEXT);
}
static void practiceUpdateRate(void*self,int layer,i32 index,i32 rate){
    if(layer<0||layer>=PRACTICE_LAYERS||index<0||index>=PRACTICE_ROWS)return;
    PracticeContext*c=practiceContext(self,TRUE);if(!c)return;
    PracticeLayer&l=c->layer[layer];
    if(index>=l.count)l.count=index+1;
    l.rows[index].rate=rate;l.rows[index].hasRate=1;
}
static void practiceIntText(i32 value,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;
    unsigned int mag;int p=0;
    if(value<0){out[p++]='-';mag=(unsigned int)(-(value+1))+1U;}else mag=(unsigned int)value;
    WCHAR tmp[16];int n=0;do{tmp[n++]=(WCHAR)('0'+(mag%10U));mag/=10U;}while(mag&&n<15);
    while(n>0&&p+1<cap)out[p++]=tmp[--n];out[p]=0;
}
static unsigned int appendW(WCHAR*out,unsigned int cap,unsigned int pos,const WCHAR*s){
    if(!out||cap==0)return pos;
    while(s&&*s&&pos+1<cap)out[pos++]=*s++;
    out[pos]=0;return pos;
}
static int practiceCmpW(const WCHAR*a,const WCHAR*b){while(a&&b&&*a&&*a==*b){a++;b++;}return (int)(a?*a:0)-(int)(b?*b:0);}
static BOOL practiceResolved(const WCHAR*raw,WCHAR*out,int cap){
    if(!raw||!*raw||!out||cap<2)return FALSE;
    if(resolveTextId(raw,out,cap))return TRUE;
    copyW(out,(unsigned int)cap,raw);
    return out[0]!=0;
}
static void practiceSpeak(void*self,int layer,i32 index){
    if(layer<0||layer>=PRACTICE_LAYERS||index<0)return;
    PracticeContext*c=practiceContext(self,FALSE);if(!c)return;
    PracticeLayer&l=c->layer[layer];l.cursor=index;
    if(index>=l.count||index>=PRACTICE_ROWS)return;
    PracticeRow&r=l.rows[index];

    WCHAR title[512];WCHAR value[512];WCHAR speech[1024];
    title[0]=0;value[0]=0;speech[0]=0;
    practiceResolved(r.text,title,512);
    practiceResolved(r.value,value,512);
    if(!title[0]&&!value[0])return;

    unsigned int p=0;
    if(title[0])p=appendW(speech,1024,p,title);
    if(value[0]){
        if(title[0]&&practiceCmpW(title,value)!=0){
            static const WCHAR sep[]={',',' ',0};
            p=appendW(speech,1024,p,sep);
        }
        if(!title[0]||practiceCmpW(title,value)!=0)p=appendW(speech,1024,p,value);
    }
    if(r.hasRate){
        WCHAR rateText[32];practiceIntText(r.rate,rateText,32);
        if(rateText[0]&&(!value[0]||practiceCmpW(value,rateText)!=0)){
            if(p){static const WCHAR sep[]={',',' ',0};p=appendW(speech,1024,p,sep);}
            p=appendW(speech,1024,p,rateText);
        }
    }
    if(speech[0]){
        queueSpeech(speech);
        g_practiceSpeechEvents++;
        if(g_practiceSpeechEvents<=24){
            logSigned("Practice layer=",layer+1);
            logSigned("Practice cursor index=",index);
        }
    }
}

// Exact original event-body signatures proven from the generated wrappers.
typedef void (*PFN_PracticeAdd1)(void*,const FStringRaw*,u8);
typedef void (*PFN_PracticeAdd2)(void*,const FStringRaw*,const FStringRaw*,i32,i32,u8,u8);
typedef void (*PFN_PracticeAdd3)(void*,const FStringRaw*,i32,u8,u8);
typedef void (*PFN_PracticeAdd4)(void*,const FStringRaw*,const FStringRaw*,i32,i32,u8,u8);
typedef void (*PFN_PracticeClear)(void*);
typedef void (*PFN_PracticeCursor)(void*,i32);
typedef void (*PFN_PracticeUpdateData)(void*,i32,const FStringRaw*,const FStringRaw*,i32,i32,u8,u8,u8);
typedef void (*PFN_PracticeUpdateRate)(void*,i32,i32);

static PFN_PracticeAdd1 g_practiceOrigAdd1=0;
static PFN_PracticeAdd2 g_practiceOrigAdd2=0;
static PFN_PracticeAdd3 g_practiceOrigAdd3=0;
static PFN_PracticeAdd4 g_practiceOrigAdd4=0;
static PFN_PracticeClear g_practiceOrigClear1=0,g_practiceOrigClear2=0,g_practiceOrigClear3=0,g_practiceOrigClear4=0;
static PFN_PracticeCursor g_practiceOrigCursor1=0,g_practiceOrigCursor2=0,g_practiceOrigCursor3=0,g_practiceOrigCursor4=0;
static PFN_PracticeUpdateData g_practiceOrigUpdate2=0,g_practiceOrigUpdate4=0;
static PFN_PracticeUpdateRate g_practiceOrigUpdate2Rate=0,g_practiceOrigUpdate4Rate=0;

static void practiceAdd1Tap(void*self,const FStringRaw*t,u8 a){
    practiceAdd(self,0,t,0);
    PFN_PracticeAdd1 f=g_practiceOrigAdd1;if(f)f(self,t,a);
}
static void practiceAdd2Tap(void*self,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 c,u8 d){
    practiceAdd(self,1,t,v);
    PFN_PracticeAdd2 f=g_practiceOrigAdd2;if(f)f(self,t,v,a,b,c,d);
}
static void practiceAdd3Tap(void*self,const FStringRaw*t,i32 a,u8 b,u8 c){
    practiceAdd(self,2,t,0);
    PFN_PracticeAdd3 f=g_practiceOrigAdd3;if(f)f(self,t,a,b,c);
}
static void practiceAdd4Tap(void*self,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 c,u8 d){
    practiceAdd(self,3,t,v);
    PFN_PracticeAdd4 f=g_practiceOrigAdd4;if(f)f(self,t,v,a,b,c,d);
}

static void practiceClear1Tap(void*self){practiceClear(self,0);PFN_PracticeClear f=g_practiceOrigClear1;if(f)f(self);}
static void practiceClear2Tap(void*self){practiceClear(self,1);PFN_PracticeClear f=g_practiceOrigClear2;if(f)f(self);}
static void practiceClear3Tap(void*self){practiceClear(self,2);PFN_PracticeClear f=g_practiceOrigClear3;if(f)f(self);}
static void practiceClear4Tap(void*self){practiceClear(self,3);PFN_PracticeClear f=g_practiceOrigClear4;if(f)f(self);}

static void practiceCursor1Tap(void*self,i32 i){practiceSpeak(self,0,i);PFN_PracticeCursor f=g_practiceOrigCursor1;if(f)f(self,i);}
static void practiceCursor2Tap(void*self,i32 i){practiceSpeak(self,1,i);PFN_PracticeCursor f=g_practiceOrigCursor2;if(f)f(self,i);}
static void practiceCursor3Tap(void*self,i32 i){practiceSpeak(self,2,i);PFN_PracticeCursor f=g_practiceOrigCursor3;if(f)f(self,i);}
static void practiceCursor4Tap(void*self,i32 i){practiceSpeak(self,3,i);PFN_PracticeCursor f=g_practiceOrigCursor4;if(f)f(self,i);}

static void practiceUpdate2Tap(void*self,i32 i,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 c,u8 d,u8 e){
    practiceUpdate(self,1,i,t,v);
    PracticeContext*ctx=practiceContext(self,FALSE);
    if(ctx&&ctx->layer[1].cursor==i)practiceSpeak(self,1,i);
    PFN_PracticeUpdateData f=g_practiceOrigUpdate2;if(f)f(self,i,t,v,a,b,c,d,e);
}
static void practiceUpdate2RateTap(void*self,i32 i,i32 rate){
    practiceUpdateRate(self,1,i,rate);
    PracticeContext*ctx=practiceContext(self,FALSE);
    if(ctx&&ctx->layer[1].cursor==i)practiceSpeak(self,1,i);
    PFN_PracticeUpdateRate f=g_practiceOrigUpdate2Rate;if(f)f(self,i,rate);
}
static void practiceUpdate4Tap(void*self,i32 i,const FStringRaw*t,const FStringRaw*v,i32 a,i32 b,u8 c,u8 d,u8 e){
    practiceUpdate(self,3,i,t,v);
    PracticeContext*ctx=practiceContext(self,FALSE);
    if(ctx&&ctx->layer[3].cursor==i)practiceSpeak(self,3,i);
    PFN_PracticeUpdateData f=g_practiceOrigUpdate4;if(f)f(self,i,t,v,a,b,c,d,e);
}
static void practiceUpdate4RateTap(void*self,i32 i,i32 rate){
    practiceUpdateRate(self,3,i,rate);
    PracticeContext*ctx=practiceContext(self,FALSE);
    if(ctx&&ctx->layer[3].cursor==i)practiceSpeak(self,3,i);
    PFN_PracticeUpdateRate f=g_practiceOrigUpdate4Rate;if(f)f(self,i,rate);
}



// -------------------------------------------------------------------------
// Options v1.8.8 cache.
//
// No widget/object scan is performed. Lists are populated only by the exact
// AddOptionItem/AddSubWindowItem arguments supplied by Polaris.
// -------------------------------------------------------------------------
static const int OPTIONS_CONTEXTS=8;
static const int OPTIONS_ROWS=128;
static const int OPTIONS_SUB_ROWS=64;
static const int OPTIONS_TEXT=256;

struct OptionsRow{
    WCHAR label[OPTIONS_TEXT];
    WCHAR value[OPTIONS_TEXT];
    u8 invalid;
};
struct OptionsContext{
    void*self;
    u32 stamp;
    i32 count;
    i32 cursor;
    i32 subCount;
    i32 subCursor;
    i32 disconnectRate;
    i32 readyState;
    OptionsRow rows[OPTIONS_ROWS];
    WCHAR subRows[OPTIONS_SUB_ROWS][OPTIONS_TEXT];
};
static OptionsContext g_options[OPTIONS_CONTEXTS];
static u32 g_optionsStamp=0;
static u32 g_optionsSpeechEvents=0;
// Keep focused settings separate from incidental text/value callbacks. The
// worker publishes this copied payload only after the native Stop fence.
static ExtendedLock g_optionsFocusLock={0};
static const WCHAR g_optionsFocusEmpty[]={0};
static WCHAR g_optionsFocusPending[1024]={0};
static void* g_optionsFocusOwner=0;
static BOOL g_optionsFocusSub=FALSE;
static u64 g_optionsFocusDue=0;
static u32 g_optionsFocusDrainEvents=0;
static void optionsFocusClear(void*self,BOOL subOnly){
    AcquireSRWLockExclusive(&g_optionsFocusLock);
    if(g_optionsFocusOwner==self&&(!subOnly||g_optionsFocusSub)){
        g_optionsFocusPending[0]=0;g_optionsFocusOwner=0;
    }
    ReleaseSRWLockExclusive(&g_optionsFocusLock);
}
static void optionsFocusSchedule(void*self,BOOL sub,const WCHAR*text){
    AcquireSRWLockExclusive(&g_optionsFocusLock);
    copyW(g_optionsFocusPending,1024,text);
    g_optionsFocusOwner=self;g_optionsFocusSub=sub;
    g_optionsFocusDue=GetTickCount64()+60;
    ReleaseSRWLockExclusive(&g_optionsFocusLock);
    if(text&&*text){
        AcquireSRWLockExclusive(&g_speechLock);
        g_lastPrimarySpeechTick=GetTickCount64();g_hasPrimarySpeech=TRUE;
        ReleaseSRWLockExclusive(&g_speechLock);
    }
}
static BOOL optionsFocusDrain(WCHAR*out,int cap){
    if(!out||cap<2)return FALSE;
    BOOL emitted=FALSE;
    u64 now=GetTickCount64();
    AcquireSRWLockExclusive(&g_optionsFocusLock);
    if(g_optionsFocusPending[0]&&now>=g_optionsFocusDue){
        if(now-g_optionsFocusDue<1500){
            copyW(out,(unsigned int)cap,g_optionsFocusPending);
            emitted=TRUE;
            if(g_optionsFocusDrainEvents++<32){
                append("Options focused row emitted after native Stop fence.\r\n");
                logN("Options focused payload hash=",hashW(g_optionsFocusPending));
            }
        }
        g_optionsFocusPending[0]=0;g_optionsFocusOwner=0;
    }
    ReleaseSRWLockExclusive(&g_optionsFocusLock);
    if(emitted){
        AcquireSRWLockExclusive(&g_speechLock);
        g_lastPrimarySpeechTick=now;g_hasPrimarySpeech=TRUE;
        ReleaseSRWLockExclusive(&g_speechLock);
    }
    return emitted;
}

static OptionsContext* optionsContext(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<OPTIONS_CONTEXTS;i++){
        if(g_options[i].self==self){
            g_options[i].stamp=++g_optionsStamp;
            return &g_options[i];
        }
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<OPTIONS_CONTEXTS;i++)if(!g_options[i].self){slot=i;break;}
    if(slot<0){
        u32 best=0xFFFFFFFFU;
        for(int i=0;i<OPTIONS_CONTEXTS;i++)if(g_options[i].stamp<best){best=g_options[i].stamp;slot=i;}
    }
    OptionsContext*c=&g_options[slot];
    c->self=self;c->stamp=++g_optionsStamp;c->count=0;c->cursor=-1;c->subCount=0;c->subCursor=-1;
    c->disconnectRate=-2147483647;c->readyState=-1;
    for(int i=0;i<OPTIONS_ROWS;i++){c->rows[i].label[0]=0;c->rows[i].value[0]=0;c->rows[i].invalid=0;}
    for(int i=0;i<OPTIONS_SUB_ROWS;i++)c->subRows[i][0]=0;
    return c;
}
static void optionsReset(void*self){
    optionsFocusClear(self,FALSE);
    OptionsContext*c=optionsContext(self,TRUE);if(!c)return;
    c->count=0;c->cursor=-1;c->subCount=0;c->subCursor=-1;
    c->disconnectRate=-2147483647;c->readyState=-1;
    for(int i=0;i<OPTIONS_ROWS;i++){c->rows[i].label[0]=0;c->rows[i].value[0]=0;c->rows[i].invalid=0;}
    for(int i=0;i<OPTIONS_SUB_ROWS;i++)c->subRows[i][0]=0;
}
static void optionsCopyDesc(const u8*desc,OptionsRow&row){
    u8 oldInvalid=row.invalid;
    row.label[0]=0;row.value[0]=0;row.invalid=oldInvalid;
    if(!desc)return;
    copyFStringAt(desc,0x08,row.label,OPTIONS_TEXT); // reflected value_text
    copyFStringAt(desc,0x18,row.value,OPTIONS_TEXT); // reflected value
}
static BOOL optionsResolve(const WCHAR*raw,WCHAR*out,int cap){
    if(!raw||!*raw||!out||cap<2)return FALSE;
    if(resolveTextId(raw,out,cap))return TRUE;
    copyW(out,(unsigned int)cap,raw);
    return out[0]!=0;
}
static int optionsCmpW(const WCHAR*a,const WCHAR*b){
    while(a&&b&&*a&&*a==*b){a++;b++;}
    return (int)(a?*a:0)-(int)(b?*b:0);
}
static unsigned int optionsAppendW(WCHAR*out,unsigned int cap,unsigned int pos,const WCHAR*src){
    while(src&&*src&&pos+1<cap)out[pos++]=*src++;
    out[pos]=0;return pos;
}
static void optionsSpeakRow(void*self,i32 index){
    if(index<0||index>=OPTIONS_ROWS){optionsFocusClear(self,FALSE);return;}
    OptionsContext*c=optionsContext(self,TRUE);if(!c)return;
    c->cursor=index;
    if(index>=c->count){optionsFocusSchedule(self,FALSE,g_optionsFocusEmpty);return;}
    WCHAR label[512];WCHAR value[512];WCHAR speech[1024];
    label[0]=0;value[0]=0;speech[0]=0;
    optionsResolve(c->rows[index].label,label,512);
    optionsResolve(c->rows[index].value,value,512);
    if(!label[0]&&!value[0]){optionsFocusSchedule(self,FALSE,g_optionsFocusEmpty);return;}
    unsigned int p=0;
    if(label[0])p=optionsAppendW(speech,1024,p,label);
    if(value[0]&&(!label[0]||optionsCmpW(label,value)!=0)){
        if(label[0]){static const WCHAR sep[]={',',' ',0};p=optionsAppendW(speech,1024,p,sep);}
        p=optionsAppendW(speech,1024,p,value);
    }
    if(c->rows[index].invalid){
        static const WCHAR invalidText[]={'I','n','v','a','l','i','d',0};
        if(p){static const WCHAR sep[]={',',' ',0};p=optionsAppendW(speech,1024,p,sep);}
        p=optionsAppendW(speech,1024,p,invalidText);
    }
    if(speech[0]){
        optionsFocusSchedule(self,FALSE,speech);
        g_optionsSpeechEvents++;
        if(g_optionsSpeechEvents<=32){
            logSigned("Options cursor index=",index);
            unsigned int labelLen=0,valueLen=0;
            while(label[labelLen])labelLen++;
            while(value[valueLen])valueLen++;
            logN("Options label length=",labelLen);
            logN("Options value length=",valueLen);
            logN("Options scheduled payload hash=",hashW(speech));
        }
    }
}
static void optionsAddRow(void*self,const u8*desc,i32 itemNum){
    OptionsContext*c=optionsContext(self,TRUE);if(!c||c->count<0||c->count>=OPTIONS_ROWS)return;
    // Native Polaris appends the matching 0x58-byte record immediately after
    // AddOptionItem; therefore this append order is the exact Select index order.
    optionsCopyDesc(desc,c->rows[c->count]);
    if(g_optionsSpeechEvents<8)logSigned("Options AddOptionItem item_num=",itemNum);
    c->count++;
}
static void optionsUpdateRow(void*self,i32 index,const u8*desc){
    OptionsContext*c=optionsContext(self,TRUE);if(!c||index<0||index>=OPTIONS_ROWS)return;
    if(index>=c->count)c->count=index+1;
    // SetValue builds a fresh descriptor with value_text (+8) empty.
    // Preserve the label populated by AddOptionItem; replace only the value.
    WCHAR label[OPTIONS_TEXT];label[0]=0;
    if(desc&&copyFStringAt(desc,0x08,label,OPTIONS_TEXT)&&label[0])
        copyW(c->rows[index].label,OPTIONS_TEXT,label);
    c->rows[index].value[0]=0;
    if(desc)copyFStringAt(desc,0x18,c->rows[index].value,OPTIONS_TEXT);
    static u32 updateLogs=0;
    if(updateLogs++<128){
        logSigned("Options value update index=",index);
        logSigned("Options value update cursor=",c->cursor);
        logN("Options value text present=",c->rows[index].value[0]?1:0);
    }
}
static void optionsClearSub(void*self){
    optionsFocusClear(self,TRUE);
    OptionsContext*c=optionsContext(self,TRUE);if(!c)return;
    c->subCount=0;c->subCursor=-1;
    for(int i=0;i<OPTIONS_SUB_ROWS;i++)c->subRows[i][0]=0;
}
static void optionsAddSub(void*self,const FStringRaw*text){
    OptionsContext*c=optionsContext(self,TRUE);if(!c||c->subCount<0||c->subCount>=OPTIONS_SUB_ROWS)return;
    WCHAR*out=c->subRows[c->subCount];out[0]=0;
    if(text)copyFStringAt((const u8*)text,0,out,OPTIONS_TEXT);
    c->subCount++;
}
static void optionsSpeakSub(void*self,i32 index){
    if(index<0||index>=OPTIONS_SUB_ROWS){optionsFocusClear(self,TRUE);return;}
    OptionsContext*c=optionsContext(self,TRUE);if(!c)return;
    c->subCursor=index;
    if(index>=c->subCount){optionsFocusSchedule(self,TRUE,g_optionsFocusEmpty);return;}
    WCHAR speech[512];speech[0]=0;
    optionsResolve(c->subRows[index],speech,512);
    optionsFocusSchedule(self,TRUE,speech);
}

// Exact generated-event ABIs from Polaris.
typedef void (*PFN_OptionsSetup)(void*,u8);
typedef void (*PFN_OptionsAddItem)(void*,const u8*,i32);
typedef void (*PFN_OptionsSelect)(void*,i32);
typedef void (*PFN_OptionsSetValue)(void*,i32,const u8*);
typedef void (*PFN_OptionsAddSub)(void*,const FStringRaw*);
typedef void (*PFN_OptionsClearSub)(void*);
typedef void (*PFN_OptionsSelectSub)(void*,i32);

static PFN_OptionsSetup g_optionsOrigSetup=0;
static PFN_OptionsAddItem g_optionsOrigAddItem=0;
static PFN_OptionsSelect g_optionsOrigSelect=0;
static PFN_OptionsSetValue g_optionsOrigSetValue=0;
static PFN_OptionsAddSub g_optionsOrigAddSub=0;
static PFN_OptionsClearSub g_optionsOrigClearSub=0;
static PFN_OptionsSelectSub g_optionsOrigSelectSub=0;

static void optionsSetupTap(void*self,u8 flag){
    optionsReset(self);
    PFN_OptionsSetup f=g_optionsOrigSetup;if(f)f(self,flag);
}
static void optionsAddItemTap(void*self,const u8*desc,i32 itemNum){
    OptionsContext*c=optionsContext(self,TRUE);
    i32 addedIndex=c?c->count:-1;
    optionsAddRow(self,desc,itemNum);
    PFN_OptionsAddItem f=g_optionsOrigAddItem;if(f)f(self,desc,itemNum);
    c=optionsContext(self,FALSE);
    if(c&&c->cursor==addedIndex)optionsSpeakRow(self,addedIndex);
}
static void optionsSelectTap(void*self,i32 index){
    PFN_OptionsSelect f=g_optionsOrigSelect;if(f)f(self,index);
    // Native Select can emit StopSpeaking synchronously. Publish the focused
    // row after it returns, in the current stop generation.
    optionsSpeakRow(self,index);
}
static void optionsSetValueTap(void*self,i32 index,const u8*desc){
    optionsUpdateRow(self,index,desc);
    PFN_OptionsSetValue f=g_optionsOrigSetValue;if(f)f(self,index,desc);
    OptionsContext*c=optionsContext(self,FALSE);
    if(c&&c->cursor==index)optionsSpeakRow(self,index);
}
static void optionsAddSubTap(void*self,const FStringRaw*text){
    OptionsContext*c=optionsContext(self,TRUE);
    i32 addedIndex=c?c->subCount:-1;
    optionsAddSub(self,text);
    PFN_OptionsAddSub f=g_optionsOrigAddSub;if(f)f(self,text);
    c=optionsContext(self,FALSE);
    if(c&&c->subCursor==addedIndex)optionsSpeakSub(self,addedIndex);
}
static void optionsClearSubTap(void*self){
    optionsClearSub(self);
    PFN_OptionsClearSub f=g_optionsOrigClearSub;if(f)f(self);
}
static void optionsSelectSubTap(void*self,i32 index){
    PFN_OptionsSelectSub f=g_optionsOrigSelectSub;if(f)f(self,index);
    optionsSpeakSub(self,index);
}


// v1.8.9: exact Options child-widget text.
static void optionsSpeakCopiedText(const WCHAR*raw,const char*logTag){
    WCHAR speech[512];speech[0]=0;
    if(!optionsResolve(raw,speech,512)||!speech[0])return;
    queueSpeech(speech);
    if(g_optionsSpeechEvents<32&&logTag)append(logTag);
}
static void optionsSpeakDirectText(const FStringRaw*text,const char*logTag){
    if(!text)return;
    WCHAR raw[OPTIONS_TEXT];WCHAR speech[512];
    raw[0]=0;speech[0]=0;
    if(!copyFStringAt((const u8*)text,0,raw,OPTIONS_TEXT))return;
    if(!optionsResolve(raw,speech,512)||!speech[0])return;
    queueSpeech(speech);
    if(g_optionsSpeechEvents<32&&logTag)append(logTag);
}

typedef void (*PFN_OptionsText)(void*,const FStringRaw*);
typedef void (*PFN_OptionsSubIndex)(void*,i32);

static PFN_OptionsText g_optionsOrigSetText=0;
static PFN_OptionsText g_optionsOrigSetVersionInfo=0;
static PFN_OptionsSubIndex g_optionsOrigOpenSub=0;
static PFN_OptionsSubIndex g_optionsOrigCloseSub=0;
static PFN_OptionsSubIndex g_optionsOrigDecideSub=0;

static void optionsSetTextTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsText f=g_optionsOrigSetText;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options SetText speech.\r\n");
}
static void optionsSetVersionInfoTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsText f=g_optionsOrigSetVersionInfo;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options SetVersionInfo speech.\r\n");
}
static void optionsOpenSubTap(void*self,i32 index){
    PFN_OptionsSubIndex f=g_optionsOrigOpenSub;if(f)f(self,index);
    // Polaris passes the current ordinal directly in EDX.
    // AddSubWindowItem has already populated the sub-list for this widget.
    optionsSpeakSub(self,index);
}
static void optionsCloseSubTap(void*self,i32 index){
    PFN_OptionsSubIndex f=g_optionsOrigCloseSub;if(f)f(self,index);
    optionsClearSub(self);
}
static void optionsDecideSubTap(void*self,i32 index){
    // Reuse the same game-provided sub-list text; no hand-written labels.
    PFN_OptionsSubIndex f=g_optionsOrigDecideSub;if(f)f(self,index);
    optionsSpeakSub(self,index);
}


// v1.8.10 exact Options Accessibility subsection.
//
// These callbacks do not translate numeric ids. Polaris has already converted
// the underlying state into an FString before these event calls.
typedef void (*PFN_OptionsAccTextState)(void*,const FStringRaw*,i32);

static PFN_OptionsAccTextState g_optionsOrigAccCharacterMask=0;
static PFN_OptionsAccTextState g_optionsOrigAccColorFilter=0;
static PFN_OptionsText g_optionsOrigAccColorSupportType=0;
static PFN_OptionsAccTextState g_optionsOrigAccStageMask=0;

static void optionsAccCharacterMaskTap(void*self,const FStringRaw*text,i32 state){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsAccTextState f=g_optionsOrigAccCharacterMask;if(f)f(self,text,state);
    optionsSpeakCopiedText(copiedText,"Options Accessibility Character Mask speech.\r\n");
}
static void optionsAccColorFilterTap(void*self,const FStringRaw*text,i32 state){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsAccTextState f=g_optionsOrigAccColorFilter;if(f)f(self,text,state);
    optionsSpeakCopiedText(copiedText,"Options Accessibility Color Filter speech.\r\n");
}
static void optionsAccColorSupportTypeTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsText f=g_optionsOrigAccColorSupportType;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options Accessibility Color Support Type speech.\r\n");
}
static void optionsAccStageMaskTap(void*self,const FStringRaw*text,i32 state){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsAccTextState f=g_optionsOrigAccStageMask;if(f)f(self,text,state);
    optionsSpeakCopiedText(copiedText,"Options Accessibility Stage Mask speech.\r\n");
}


// -------------------------------------------------------------------------
// Options v1.8.11 - Button Mapping speech.
//
// This cache is populated only by exact UMG event arguments. There is no
// runtime widget discovery. The screen is single-instance during normal use;
// labels are indexed by the exact ordinal used by Polaris hover events.
// -------------------------------------------------------------------------
static const int BM_MENU1_ROWS=16;
static const int BM_MENU2_ROWS=32;
static WCHAR g_bmMenu1Labels[BM_MENU1_ROWS][OPTIONS_TEXT];
static WCHAR g_bmMenu2Labels[BM_MENU2_ROWS][OPTIONS_TEXT];
static u32 g_bmSpeechEvents=0;

static void bmCacheLabel(WCHAR rows[][OPTIONS_TEXT],int count,i32 index,const FStringRaw*text){
    if(index<0||index>=count||!text)return;
    rows[index][0]=0;
    copyFStringAt((const u8*)text,0,rows[index],OPTIONS_TEXT);
}
static void bmSpeakLabel(WCHAR rows[][OPTIONS_TEXT],int count,i32 index,const char*logTag){
    if(index<0||index>=count||!rows[index][0])return;
    WCHAR speech[512];speech[0]=0;
    if(!optionsResolve(rows[index],speech,512)||!speech[0])return;
    queueSpeech(speech);
    g_bmSpeechEvents++;
    if(g_bmSpeechEvents<=32){
        logSigned(logTag,index);
    }
}

// Exact generated wrapper ABIs:
//
// SetMenu1IconAndLabel(self, int32 index, UObject* icon, FString* label, bool)
// Wrapper copies the FString from R9.
//
// SetMenu2AccBtnLabelAndTexture(self, int32 index, FString* label, UObject* texture)
// Wrapper copies the FString from R8.
//
// PlayMenu1AnimHover/PlayMenu2AnimHover(self, int32 index)
//
// SetTitle(self, FString* text)
typedef void (*PFN_BMSetMenu1)(void*,i32,void*,const FStringRaw*,u8);
typedef void (*PFN_BMHover)(void*,i32);
typedef void (*PFN_BMSetMenu2)(void*,i32,const FStringRaw*,void*);
typedef void (*PFN_BMTitle)(void*,const FStringRaw*);

static PFN_BMSetMenu1 g_bmOrigSetMenu1=0;
static PFN_BMHover g_bmOrigMenu1Hover=0;
static PFN_BMSetMenu2 g_bmOrigSetMenu2=0;
static PFN_BMHover g_bmOrigMenu2Hover=0;
static PFN_BMTitle g_bmOrigSetTitle=0;

static void bmSetMenu1Tap(void*self,i32 index,void*icon,const FStringRaw*label,u8 flag){
    bmCacheLabel(g_bmMenu1Labels,BM_MENU1_ROWS,index,label);
    PFN_BMSetMenu1 f=g_bmOrigSetMenu1;if(f)f(self,index,icon,label,flag);
}
static void bmMenu1HoverTap(void*self,i32 index){
    PFN_BMHover f=g_bmOrigMenu1Hover;if(f)f(self,index);
    bmSpeakLabel(g_bmMenu1Labels,BM_MENU1_ROWS,index,"Button Mapping menu1 hover index=");
}
static void bmSetMenu2Tap(void*self,i32 index,const FStringRaw*label,void*texture){
    bmCacheLabel(g_bmMenu2Labels,BM_MENU2_ROWS,index,label);
    PFN_BMSetMenu2 f=g_bmOrigSetMenu2;if(f)f(self,index,label,texture);
}
static void bmMenu2HoverTap(void*self,i32 index){
    PFN_BMHover f=g_bmOrigMenu2Hover;if(f)f(self,index);
    bmSpeakLabel(g_bmMenu2Labels,BM_MENU2_ROWS,index,"Button Mapping menu2 hover index=");
}
static void bmSetTitleTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_BMTitle f=g_bmOrigSetTitle;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Button Mapping title speech.\r\n");
}


// -------------------------------------------------------------------------
// Options v1.8.12 - Controller Setting speech.
//
// All strings come from exact Polaris event arguments. No hard-coded labels.
// -------------------------------------------------------------------------
static const int CS_CONTEXTS=8;
static const int CS_TABS=16;
static const int CS_ROWS=64;

struct CSContext{
    void*self;
    u32 stamp;
    WCHAR tabs[CS_TABS][OPTIONS_TEXT];
    WCHAR rows[CS_ROWS][OPTIONS_TEXT];
    WCHAR side[OPTIONS_TEXT];
};
static CSContext g_cs[CS_CONTEXTS];
static u32 g_csStamp=0;
static u32 g_csSpeechEvents=0;

static CSContext* csContext(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<CS_CONTEXTS;i++){
        if(g_cs[i].self==self){g_cs[i].stamp=++g_csStamp;return &g_cs[i];}
    }
    if(!create)return 0;
    int slot=-1;
    for(int i=0;i<CS_CONTEXTS;i++)if(!g_cs[i].self){slot=i;break;}
    if(slot<0){
        u32 best=0xFFFFFFFFU;
        for(int i=0;i<CS_CONTEXTS;i++)if(g_cs[i].stamp<best){best=g_cs[i].stamp;slot=i;}
    }
    CSContext*c=&g_cs[slot];
    c->self=self;c->stamp=++g_csStamp;c->side[0]=0;
    for(int i=0;i<CS_TABS;i++)c->tabs[i][0]=0;
    for(int i=0;i<CS_ROWS;i++)c->rows[i][0]=0;
    return c;
}
static void csCache(WCHAR*dst,const FStringRaw*text){
    if(!dst)return;dst[0]=0;
    if(text)copyFStringAt((const u8*)text,0,dst,OPTIONS_TEXT);
}
static void csSpeakRaw(const WCHAR*raw,const char*tag,i32 index){
    if(!raw||!*raw)return;
    WCHAR speech[512];speech[0]=0;
    if(!optionsResolve(raw,speech,512)||!speech[0])return;
    queueSpeech(speech);
    g_csSpeechEvents++;
    if(g_csSpeechEvents<=32&&tag)logSigned(tag,index);
}
static void csSpeakTab(void*self,i32 index){
    CSContext*c=csContext(self,FALSE);
    if(!c||index<0||index>=CS_TABS)return;
    csSpeakRaw(c->tabs[index],"Controller Setting tab index=",index);
}
static void csSpeakRow(void*self,i32 index){
    CSContext*c=csContext(self,FALSE);
    if(!c||index<0||index>=CS_ROWS)return;
    csSpeakRaw(c->rows[index],"Controller Setting cursor index=",index);
}

// Generated wrapper ABIs:
// SetCurrentTab(self,int32)
// SetCursorIndex(self,int32)
// SetNameText(self,int32,FString*,bool)
// SetSideText(self,FString*)
// SetTabNameText(self,int32,FString*,bool)
typedef void (*PFN_CSIndex)(void*,i32);
typedef void (*PFN_CSIndexedText)(void*,i32,const FStringRaw*,u8);
typedef void (*PFN_CSText)(void*,const FStringRaw*);

static PFN_CSIndex g_csOrigSetCurrentTab=0;
static PFN_CSIndex g_csOrigSetCursorIndex=0;
static PFN_CSIndexedText g_csOrigSetNameText=0;
static PFN_CSText g_csOrigSetSideText=0;
static PFN_CSIndexedText g_csOrigSetTabNameText=0;

static void csSetCurrentTabTap(void*self,i32 index){
    PFN_CSIndex f=g_csOrigSetCurrentTab;if(f)f(self,index);
    csSpeakTab(self,index);
}
static void csSetCursorIndexTap(void*self,i32 index){
    PFN_CSIndex f=g_csOrigSetCursorIndex;if(f)f(self,index);
    csSpeakRow(self,index);
}
static void csSetNameTextTap(void*self,i32 index,const FStringRaw*text,u8 flag){
    CSContext*c=csContext(self,TRUE);
    if(c&&index>=0&&index<CS_ROWS)csCache(c->rows[index],text);
    PFN_CSIndexedText f=g_csOrigSetNameText;if(f)f(self,index,text,flag);
}
static void csSetSideTextTap(void*self,const FStringRaw*text){
    CSContext*c=csContext(self,TRUE);
    if(c)csCache(c->side,text);
    PFN_CSText f=g_csOrigSetSideText;if(f)f(self,text);
}
static void csSetTabNameTextTap(void*self,i32 index,const FStringRaw*text,u8 flag){
    CSContext*c=csContext(self,TRUE);
    if(c&&index>=0&&index<CS_TABS)csCache(c->tabs[index],text);
    PFN_CSIndexedText f=g_csOrigSetTabNameText;if(f)f(self,index,text,flag);
}


// v1.8.13 exact UPolarisUMGOptionHUD direct-text fields.
typedef void (*PFN_OptionsHUDText)(void*,const FStringRaw*);
static PFN_OptionsHUDText g_optionsOrigSetArea=0;
static PFN_OptionsHUDText g_optionsOrigSetLanguage=0;
static PFN_OptionsHUDText g_optionsOrigSetTitle=0;

static void optionsSetAreaTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsHUDText f=g_optionsOrigSetArea;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options SetArea speech.\r\n");
}
static void optionsSetLanguageTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsHUDText f=g_optionsOrigSetLanguage;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options SetLanguage speech.\r\n");
}
static void optionsSetTitleTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsHUDText f=g_optionsOrigSetTitle;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options SetTitle speech.\r\n");
}

typedef void (*PFN_OptionsHUDIndexedText)(void*,i32,const FStringRaw*);
static PFN_OptionsHUDIndexedText g_optionsOrigUpdateButton=0;
static void optionsUpdateButtonTap(void*self,i32 index,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_OptionsHUDIndexedText f=g_optionsOrigUpdateButton;if(f)f(self,index,text);
    optionsSpeakCopiedText(copiedText,"Options UpdateButton speech.\r\n");
}

// v1.8.17 restored Options / Bandai Namco ID button label.
typedef void (*PFN_BNIDText)(void*,const FStringRaw*);
static PFN_BNIDText g_bnidOrigButtonText=0;
static void bnidButtonTextTap(void*self,const FStringRaw*text){
    WCHAR copiedText[OPTIONS_TEXT];copiedText[0]=0;
    if(text)copyFStringAt((const u8*)text,0,copiedText,OPTIONS_TEXT);
    PFN_BNIDText f=g_bnidOrigButtonText;if(f)f(self,text);
    optionsSpeakCopiedText(copiedText,"Options BNID button text speech.\r\n");
}

// v1.8.16 exact scalar/state fields from UPolarisUMGOptionHUD.
typedef void (*PFN_OptionsHUDInt)(void*,i32);
typedef void (*PFN_OptionsHUDBool)(void*,u8);
typedef void (*PFN_OptionsHUDInvalid)(void*,i32,u8);
static PFN_OptionsHUDInt g_optionsOrigSetDisconnectRate=0;
static PFN_OptionsHUDBool g_optionsOrigSetIsReady=0;
static PFN_OptionsHUDInvalid g_optionsOrigSetInvalidFlag=0;

static unsigned int optionsAppendUInt(WCHAR*out,unsigned int cap,unsigned int p,unsigned int v){
    WCHAR tmp[16];unsigned int n=0;
    do{tmp[n++]=(WCHAR)('0'+(v%10));v/=10;}while(v&&n<15);
    while(n&&p+1<cap)out[p++]=tmp[--n];
    out[p]=0;return p;
}
static void optionsSetDisconnectRateTap(void*self,i32 rate){
    OptionsContext*c=optionsContext(self,TRUE);
    BOOL changed=c&&c->disconnectRate!=rate;
    if(c)c->disconnectRate=rate;
    PFN_OptionsHUDInt f=g_optionsOrigSetDisconnectRate;if(f)f(self,rate);
    if(changed){
        WCHAR speech[64];unsigned int p=0;speech[0]=0;
        static const WCHAR label[]={'D','i','s','c','o','n','n','e','c','t',' ','r','a','t','e',' ',0};
        p=optionsAppendW(speech,64,p,label);
        if(rate<0){if(p+1<64)speech[p++]='-';speech[p]=0;p=optionsAppendUInt(speech,64,p,(unsigned int)(-(rate+1))+1U);}
        else p=optionsAppendUInt(speech,64,p,(unsigned int)rate);
        queueSpeech(speech);
    }
}
static void optionsSetIsReadyTap(void*self,u8 ready){
    OptionsContext*c=optionsContext(self,TRUE);i32 state=ready?1:0;
    BOOL changed=c&&c->readyState!=state;if(c)c->readyState=state;
    PFN_OptionsHUDBool f=g_optionsOrigSetIsReady;if(f)f(self,ready);
    if(changed){
        static const WCHAR yes[]={'R','e','a','d','y',0};
        static const WCHAR no[]={'N','o','t',' ','r','e','a','d','y',0};
        queueSpeech(ready?yes:no);
    }
}
static void optionsSetInvalidFlagTap(void*self,i32 index,u8 invalid){
    OptionsContext*c=optionsContext(self,TRUE);u8 old=0;BOOL known=FALSE;
    if(c&&index>=0&&index<OPTIONS_ROWS){old=c->rows[index].invalid;known=TRUE;c->rows[index].invalid=invalid?1:0;}
    PFN_OptionsHUDInvalid f=g_optionsOrigSetInvalidFlag;if(f)f(self,index,invalid);
    if(known&&old!=(invalid?1:0)&&c->cursor==index)optionsSpeakRow(self,index);
}

// v1.8.18 PlayerID: cache exact game-produced strings and announce them as one
// stable batch after the screen has populated all four textual fields.  No
// synthetic field labels are added; the user hears only the game values.
typedef FStringRaw* (*PFN_PlayerIDAnsiToFString)(FStringRaw*,const char*);
typedef FStringRaw* (*PFN_PlayerIDWideToFString)(FStringRaw*,const WCHAR*);
typedef void (*PFN_PlayerIDIntToFString)(FStringRaw*,i32);
typedef void (*PFN_PlayerIDRankIcon)(void*,void*);
typedef void (*PFN_PlayerIDTotalWin)(void*,i32,const FStringRaw*);

static PFN_PlayerIDAnsiToFString g_playerIdOrigAnsiToFString=0;
static PFN_PlayerIDWideToFString g_playerIdOrigWideToFString=0;
static PFN_PlayerIDIntToFString g_playerIdOrigIntToFString=0;
static PFN_PlayerIDRankIcon g_playerIdOrigRankIcon=0;
static PFN_PlayerIDTotalWin g_playerIdOrigTotalWin=0;

static WCHAR g_playerIdPlatformId[OPTIONS_TEXT];
static WCHAR g_playerIdPolarisId[OPTIONS_TEXT];
static WCHAR g_playerIdPlayerName[OPTIONS_TEXT];
static WCHAR g_playerIdTekkenPower[OPTIONS_TEXT];
static WCHAR g_playerIdLastSummary[1024];

static void playerIdClearText(){
    g_playerIdPlatformId[0]=0;g_playerIdPolarisId[0]=0;g_playerIdPlayerName[0]=0;
    g_playerIdTekkenPower[0]=0;g_playerIdLastSummary[0]=0;
}
static void playerIdCache(const FStringRaw*text,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;if(text)copyFStringAt((const u8*)text,0,out,cap);
}
static unsigned int playerIdAppendResolved(WCHAR*out,unsigned int cap,unsigned int p,const WCHAR*raw){
    WCHAR resolved[512];resolved[0]=0;
    if(!raw||!*raw||!optionsResolve(raw,resolved,512)||!resolved[0])return p;
    if(p){static const WCHAR sep[]={',',' ',0};p=optionsAppendW(out,cap,p,sep);}
    return optionsAppendW(out,cap,p,resolved);
}
static void playerIdSpeakSummary(){
    WCHAR speech[1024];speech[0]=0;unsigned int p=0;
    p=playerIdAppendResolved(speech,1024,p,g_playerIdPlatformId);
    p=playerIdAppendResolved(speech,1024,p,g_playerIdPolarisId);
    p=playerIdAppendResolved(speech,1024,p,g_playerIdPlayerName);
    p=playerIdAppendResolved(speech,1024,p,g_playerIdTekkenPower);
    if(!speech[0])return;
    if(optionsCmpW(speech,g_playerIdLastSummary)==0)return;
    copyW(g_playerIdLastSummary,1024,speech);queueSpeech(speech);
    append("Options PlayerID exact text summary speech.\r\n");
}
static FStringRaw* playerIdPlatformIdTextTap(FStringRaw*out,const char*src){
    playerIdClearText();
    PFN_PlayerIDAnsiToFString f=g_playerIdOrigAnsiToFString;FStringRaw*r=f?f(out,src):out;
    playerIdCache(out,g_playerIdPlatformId,OPTIONS_TEXT);return r;
}
static FStringRaw* playerIdPolarisIdTextTap(FStringRaw*out,const char*src){
    PFN_PlayerIDAnsiToFString f=g_playerIdOrigAnsiToFString;FStringRaw*r=f?f(out,src):out;
    playerIdCache(out,g_playerIdPolarisId,OPTIONS_TEXT);return r;
}
static FStringRaw* playerIdPlayerNameTextTap(FStringRaw*out,const WCHAR*src){
    PFN_PlayerIDWideToFString f=g_playerIdOrigWideToFString;FStringRaw*r=f?f(out,src):out;
    playerIdCache(out,g_playerIdPlayerName,OPTIONS_TEXT);return r;
}
static void playerIdTekkenPowerTextTap(FStringRaw*out,i32 value){
    PFN_PlayerIDIntToFString f=g_playerIdOrigIntToFString;if(f)f(out,value);
    playerIdCache(out,g_playerIdTekkenPower,OPTIONS_TEXT);
}
static void playerIdRankIconTap(void*self,void*icon){
    PFN_PlayerIDRankIcon f=g_playerIdOrigRankIcon;if(f)f(self,icon);
    // Rank icon itself is visual-only in this EXE path.  Use the exact redraw
    // point only to deliver already-cached textual PlayerID values.
    playerIdSpeakSummary();
}
static void playerIdTotalWinTap(void*self,i32 index,const FStringRaw*text){
    PFN_PlayerIDTotalWin f=g_playerIdOrigTotalWin;if(f)f(self,index,text);
    optionsSpeakDirectText(text,"Options PlayerID total wins speech.\r\n");
}

// v1.8.14 exact global Information Bar text.
typedef void (*PFN_InformationBarOnSetMessage)(void*,i32,u8,u8,const FStringRaw*);
static PFN_InformationBarOnSetMessage g_informationBarOrigOnSetMessage=0;

static void informationBarOnSetMessageTap(void*self,i32 type,u8 flagA,u8 flagB,const FStringRaw*message){
    PFN_InformationBarOnSetMessage f=g_informationBarOrigOnSetMessage;
    if(f)f(self,type,flagA,flagB,message);
    // Speak only the exact game message; no "Information Bar" prefix.
    WCHAR raw[OPTIONS_TEXT],speech[512];raw[0]=speech[0]=0;
    if(message&&copyFStringAt((const u8*)message,0,raw,OPTIONS_TEXT)&&optionsResolve(raw,speech,512))
        queueHintSpeech(speech);
}


// v1.8.15 dialog/body and additional direct-text channels.
static const int DIALOG_CONTEXTS=4;
struct DialogTextContext{void*self;WCHAR body[OPTIONS_TEXT];WCHAR agree[OPTIONS_TEXT];WCHAR disagree[OPTIONS_TEXT];u32 stamp;};
static DialogTextContext g_dialogText[DIALOG_CONTEXTS];
static u32 g_dialogStamp=0;

static DialogTextContext* dialogTextContext(void*self,BOOL create){
    if(!self)return 0;
    for(int i=0;i<DIALOG_CONTEXTS;i++)if(g_dialogText[i].self==self){g_dialogText[i].stamp=++g_dialogStamp;return &g_dialogText[i];}
    if(!create)return 0;
    int pick=0;
    for(int i=0;i<DIALOG_CONTEXTS;i++)if(!g_dialogText[i].self){pick=i;break;}else if(g_dialogText[i].stamp<g_dialogText[pick].stamp)pick=i;
    g_dialogText[pick].self=self;g_dialogText[pick].body[0]=0;g_dialogText[pick].agree[0]=0;g_dialogText[pick].disagree[0]=0;g_dialogText[pick].stamp=++g_dialogStamp;
    return &g_dialogText[pick];
}
static void speakCachedRaw(const WCHAR*raw,const char*tag){
    if(!raw||!*raw)return;WCHAR speech[512];speech[0]=0;
    if(!optionsResolve(raw,speech,512)||!speech[0])return;
    queueSpeech(speech);if(tag)append(tag);
}

typedef void (*PFN_DialogSimple)(void*);
typedef void (*PFN_DirectFString)(void*,const FStringRaw*);
typedef void (*PFN_SelectedItemName)(void*,const FStringRaw*,i32);
static PFN_DialogSimple g_dialogOrigPlayAnimIn=0;
static PFN_DialogSimple g_dialogOrigReset=0;
static PFN_DirectFString g_dialogOrigSetAgree=0;
static PFN_DirectFString g_dialogOrigSetBody=0;
static PFN_DirectFString g_dialogOrigSetDisagree=0;
static PFN_DirectFString g_errorOrigSetText=0;
static PFN_DirectFString g_announceOrigSetText=0;
static PFN_SelectedItemName g_selectedItemOrigSetName=0;

static void dialogSetAgreeTextTap(void*self,const FStringRaw*text){
    DialogTextContext*c=dialogTextContext(self,TRUE);
    if(c){c->agree[0]=0;if(text)copyFStringAt((const u8*)text,0,c->agree,OPTIONS_TEXT);}
    PFN_DirectFString f=g_dialogOrigSetAgree;if(f)f(self,text);
}
static void dialogSetBodyTextTap(void*self,const FStringRaw*text){
    DialogTextContext*c=dialogTextContext(self,TRUE);
    if(c){c->body[0]=0;if(text)copyFStringAt((const u8*)text,0,c->body,OPTIONS_TEXT);}
    PFN_DirectFString f=g_dialogOrigSetBody;if(f)f(self,text);
}
static void dialogSetDisagreeTextTap(void*self,const FStringRaw*text){
    DialogTextContext*c=dialogTextContext(self,TRUE);
    if(c){c->disagree[0]=0;if(text)copyFStringAt((const u8*)text,0,c->disagree,OPTIONS_TEXT);}
    PFN_DirectFString f=g_dialogOrigSetDisagree;if(f)f(self,text);
}
static void dialogOnResetTap(void*self){
    DialogTextContext*c=dialogTextContext(self,FALSE);if(c){c->body[0]=0;c->agree[0]=0;c->disagree[0]=0;}
    PFN_DialogSimple f=g_dialogOrigReset;if(f)f(self);
}
static unsigned int dialogAppendResolved(WCHAR*out,unsigned int cap,unsigned int p,const WCHAR*raw){
    WCHAR resolved[512];resolved[0]=0;
    if(!raw||!*raw||!optionsResolve(raw,resolved,512)||!resolved[0])return p;
    if(p){static const WCHAR sep[]={'.',' ',0};p=optionsAppendW(out,cap,p,sep);}
    return optionsAppendW(out,cap,p,resolved);
}
static void dialogOnPlayAnimInTap(void*self){
    PFN_DialogSimple f=g_dialogOrigPlayAnimIn;if(f)f(self);
    DialogTextContext*c=dialogTextContext(self,FALSE);if(!c)return;
    WCHAR speech[1536];speech[0]=0;unsigned int p=0;
    p=dialogAppendResolved(speech,1536,p,c->body);
    p=dialogAppendResolved(speech,1536,p,c->agree);
    p=dialogAppendResolved(speech,1536,p,c->disagree);
    if(speech[0]){queueSpeech(speech);append("Dialog body/button-label speech.\r\n");}
}
static void errorSetTextTap(void*self,const FStringRaw*text){
    PFN_DirectFString f=g_errorOrigSetText;if(f)f(self,text);
    optionsSpeakDirectText(text,"Error text speech.\r\n");
}
static void announceSetTextTap(void*self,const FStringRaw*text){
    PFN_DirectFString f=g_announceOrigSetText;if(f)f(self,text);
    optionsSpeakDirectText(text,"Announce text speech.\r\n");
}
static void selectedItemNameTap(void*self,const FStringRaw*text,i32 meta){
    PFN_SelectedItemName f=g_selectedItemOrigSetName;if(f)f(self,text,meta);
    optionsSpeakDirectText(text,"Selected item name speech.\r\n");
}

// -------------------------------------------------------------------------
// v1.8.20 outer Player Information layer.
// OnInitPlayerInformation carries one exact FString plus one opaque object.
// OnSetPlayerInformation carries exact FStrings in R9 and the eighth argument;
// the remaining fields are scalar/object/array data without a proven text label.
// SetPreviewTekkenPower carries the exact int32 Tekken Power value.
// SetPreviewTopStats is index + opaque 8-byte stat payload: no guessed label.
// Registered SetPlayStatsChart/SetTopStats have no recovered generated-wrapper
// native CALL in this executable route and are not patched.
// -------------------------------------------------------------------------
static const u64 kPIOnInitRva=0x02C96810ULL;
static const u64 kPIOnSetRva=0x02C9B490ULL;
static const u64 kPIPreviewPowerRva=0x02CA3410ULL;
static const u64 kPIOnInitCalls[1]={0x05F1519CULL};
static const u8 kPIOnInitBytes[1][5]={{0xE8,0x6F,0x16,0xD8,0xFC}};
static const u64 kPIOnSetCalls[1]={0x05F22761ULL};
static const u8 kPIOnSetBytes[1][5]={{0xE8,0x2A,0x8D,0xD7,0xFC}};
static const u64 kPIPreviewPowerCalls[1]={0x05F3BFAFULL};
static const u8 kPIPreviewPowerBytes[1][5]={{0xE8,0x5C,0x74,0xD6,0xFC}};

typedef void (*PFN_PIOnInit)(void*,const FStringRaw*,void*);
typedef void (*PFN_PIOnSet)(void*,i32,void*,const FStringRaw*,void*,i32,i32,const FStringRaw*,const TArrayRaw*,i32);
typedef void (*PFN_PIPreviewPower)(void*,i32);
static PFN_PIOnInit g_piOrigOnInit=0;static PFN_PIOnSet g_piOrigOnSet=0;static PFN_PIPreviewPower g_piOrigPreviewPower=0;
static void piAppendFString(const FStringRaw*f,WCHAR*out,int cap);
static void piSpeak(const WCHAR*s);
static void piIntText(i32 v,WCHAR*out,int cap){
    if(!out||cap<2)return;out[0]=0;unsigned int p=0;unsigned int x=(v<0)?(unsigned int)(-(i64)v):(unsigned int)v;
    if(v<0&&p+1<(unsigned)cap)out[p++]=L'-';WCHAR tmp[16];int n=0;do{tmp[n++]=(WCHAR)(L'0'+(x%10));x/=10;}while(x&&n<15);
    while(n>0&&p+1<(unsigned)cap)out[p++]=tmp[--n];out[p]=0;
}
static void piOnInitTap(void*self,const FStringRaw*text,void*opaque){WCHAR s[1024];s[0]=0;piAppendFString(text,s,1024);PFN_PIOnInit f=g_piOrigOnInit;if(f)f(self,text,opaque);piSpeak(s);}
static void piOnSetTap(void*self,i32 a,void*b,const FStringRaw*text1,void*c,i32 d,i32 e,const FStringRaw*text2,const TArrayRaw*farr,i32 g){WCHAR s[1024];s[0]=0;piAppendFString(text1,s,1024);piAppendFString(text2,s,1024);PFN_PIOnSet f=g_piOrigOnSet;if(f)f(self,a,b,text1,c,d,e,text2,farr,g);piSpeak(s);}
static void piPreviewPowerTap(void*self,i32 value){PFN_PIPreviewPower f=g_piOrigPreviewPower;if(f)f(self,value);WCHAR s[32];piIntText(value,s,32);piSpeak(s);}

// -------------------------------------------------------------------------
// v1.8.20 Player Information / Play Data completion.
//
// Static proof source: the exact supported Polaris-Win64-Shipping.exe only.
// These are generated UPolarisUMGPlayData event wrappers and their direct
// native CALL sites.  No UObject/FName/FProperty/runtime widget scanning is
// used.  Only fields whose ABI is proven to be FString/TArray<FString-like>
// are spoken.  Texture/object fields and unlabeled chart scalars stay silent.
//
// Proven record layouts copied by the generated wrappers:
//   PlayDataTblItemStruct stride 0x30: FString +0x00, FString +0x10.
//   CharaWinRate item stride 0x48: FString +0x08,+0x18,+0x28,+0x38.
//   Stage item stride 0x20: FString +0x00, int32 +0x10, opaque +0x18.
//   CharaRank2 item stride 0x68: FString +0x00 is deep-copied; remaining
//       shared/visual fields are not assigned guessed meanings.
//   PlayStatsEvaluate item stride 0x18: FString +0x00, two unlabeled int32.
//   Tab list: FString stride 0x10.
// -------------------------------------------------------------------------
static const u64 kPIBattleOnlineRva=0x02CA1720ULL;
static const u64 kPICharaOfflineRva=0x02CA1830ULL;
static const u64 kPICharaOnlineRva=0x02CA18F0ULL;
static const u64 kPICharaRank2Rva=0x02CA1A20ULL;
static const u64 kPICharaWinRateRva=0x02CA1C00ULL;
static const u64 kPIOthersRva=0x02CA1D90ULL;
static const u64 kPIPlayRecordDetailedRva=0x02CA1F10ULL;
static const u64 kPIPlayStatsEvaluateRva=0x02CA21A0ULL;
static const u64 kPIPlayStatsWinRva=0x02CA2380ULL;
static const u64 kPIStageWinRva=0x02CA2420ULL;
static const u64 kPICreateTabRva=0x02CA25D0ULL;
static const u64 kPISelectCharaRva=0x02CA28C0ULL;
static const u64 kPISelectWinRateRva=0x02CA2910ULL;
static const u64 kPISelectPageRva=0x02CA2960ULL;
static const u64 kPISelectTabRva=0x02CA29A0ULL;

static const u64 kPIBattleOnlineCalls[1]={0x05F56AB3ULL};
static const u8 kPIBattleOnlineBytes[1][5]={{0xE8,0x68,0xAC,0xD4,0xFC}};
static const u64 kPICharaOfflineCalls[1]={0x05F5744AULL};
static const u8 kPICharaOfflineBytes[1][5]={{0xE8,0xE1,0xA3,0xD4,0xFC}};
static const u64 kPICharaOnlineCalls[1]={0x05F584D0ULL};
static const u8 kPICharaOnlineBytes[1][5]={{0xE8,0x1B,0x94,0xD4,0xFC}};
static const u64 kPICharaRank2Calls[1]={0x05F58D2CULL};
static const u8 kPICharaRank2Bytes[1][5]={{0xE8,0xEF,0x8C,0xD4,0xFC}};
static const u64 kPICharaWinRateCalls[1]={0x05F59AC4ULL};
static const u8 kPICharaWinRateBytes[1][5]={{0xE8,0x37,0x81,0xD4,0xFC}};
static const u64 kPIOthersCalls[1]={0x05F5A511ULL};
static const u8 kPIOthersBytes[1][5]={{0xE8,0x7A,0x78,0xD4,0xFC}};
static const u64 kPIPlayRecordDetailedCalls[1]={0x05F5BA7CULL};
static const u8 kPIPlayRecordDetailedBytes[1][5]={{0xE8,0x8F,0x64,0xD4,0xFC}};
static const u64 kPIPlayStatsEvaluateCalls[1]={0x05F5BF4BULL};
static const u8 kPIPlayStatsEvaluateBytes[1][5]={{0xE8,0x50,0x62,0xD4,0xFC}};
static const u64 kPIPlayStatsWinCalls[1]={0x05F5D0D1ULL};
static const u8 kPIPlayStatsWinBytes[1][5]={{0xE8,0xAA,0x52,0xD4,0xFC}};
static const u64 kPIStageWinCalls[1]={0x05F5D42EULL};
static const u8 kPIStageWinBytes[1][5]={{0xE8,0xED,0x4F,0xD4,0xFC}};
static const u64 kPICreateTabCalls[1]={0x05F54131ULL};
static const u8 kPICreateTabBytes[1][5]={{0xE8,0x9A,0xE4,0xD4,0xFC}};
static const u64 kPISelectCharaCalls[1]={0x05F5508FULL};
static const u8 kPISelectCharaBytes[1][5]={{0xE8,0x2C,0xD8,0xD4,0xFC}};
static const u64 kPISelectWinRateCalls[1]={0x05F70868ULL};
static const u8 kPISelectWinRateBytes[1][5]={{0xE8,0xA3,0x20,0xD3,0xFC}};
static const u64 kPISelectTabCalls[1]={0x05F766FBULL};
static const u8 kPISelectTabBytes[1][5]={{0xE8,0xA0,0xC2,0xD2,0xFC}};
static const u64 kPISelectPageCalls[1]={0x05F76713ULL};
static const u8 kPISelectPageBytes[1][5]={{0xE8,0x48,0xC2,0xD2,0xFC}};

static const int PI_MAX_ROWS=128;
static const int PI_TEXT=512;
static WCHAR g_piCharaRows[PI_MAX_ROWS][PI_TEXT];static int g_piCharaCount=0;
static WCHAR g_piWinRateRows[PI_MAX_ROWS][PI_TEXT];static int g_piWinRateCount=0;
static WCHAR g_piTabs[32][PI_TEXT];static int g_piTabCount=0;
static int g_piLastTab=-1,g_piLastChara=-1,g_piLastWinRate=-1;

static void piAppendPart(WCHAR*out,int cap,const WCHAR*part){
    if(!out||cap<2||!part||!*part)return;
    int n=0;while(n<cap-1&&out[n])n++;
    if(n&&n<cap-2){out[n++]=L'.';out[n++]=L' ';}
    for(int i=0;part[i]&&n<cap-1;i++)out[n++]=part[i];out[n]=0;
}
static BOOL piReadArray(const TArrayRaw*a,TArrayRaw*out,int maxCount=4096){
    if(!a||!out||!rd(a,out)||out->num<0||out->num>maxCount)return FALSE;
    return out->num==0||out->data!=0;
}
static void piAppendFString(const FStringRaw*f,WCHAR*out,int cap){
    WCHAR x[PI_TEXT];x[0]=0;if(f&&copyFStringAt((const u8*)f,0,x,PI_TEXT))piAppendPart(out,cap,x);
}
static void piAppendRows30(const TArrayRaw*a,WCHAR*out,int cap,WCHAR cache[][PI_TEXT],int*cacheCount){
    TArrayRaw ar;if(!piReadArray(a,&ar))return;int n=ar.num;if(n>PI_MAX_ROWS)n=PI_MAX_ROWS;
    if(cacheCount)*cacheCount=n;
    for(int i=0;i<n;i++){
        const u8*r=(const u8*)ar.data+(u64)i*0x30ULL;WCHAR row[PI_TEXT];row[0]=0;WCHAR x[PI_TEXT];x[0]=0;
        if(copyFStringAt(r,0x00,x,PI_TEXT))piAppendPart(row,PI_TEXT,x);x[0]=0;
        if(copyFStringAt(r,0x10,x,PI_TEXT))piAppendPart(row,PI_TEXT,x);
        if(row[0])piAppendPart(out,cap,row);
        if(cache&&cacheCount){cache[i][0]=0;if(row[0])copyW(cache[i],PI_TEXT,row);}
    }
}
static void piCacheRank68(const TArrayRaw*a,WCHAR*out,int cap){
    TArrayRaw ar;if(!piReadArray(a,&ar))return;int n=ar.num;if(n>PI_MAX_ROWS)n=PI_MAX_ROWS;g_piCharaCount=n;
    for(int i=0;i<n;i++){
        const u8*r=(const u8*)ar.data+(u64)i*0x68ULL;WCHAR x[PI_TEXT];x[0]=0;g_piCharaRows[i][0]=0;
        if(copyFStringAt(r,0x00,x,PI_TEXT)){piAppendPart(out,cap,x);copyW(g_piCharaRows[i],PI_TEXT,x);}
    }
}
static void piCacheWinRate48(const TArrayRaw*a,WCHAR*out,int cap){
    TArrayRaw ar;if(!piReadArray(a,&ar))return;int n=ar.num;if(n>PI_MAX_ROWS)n=PI_MAX_ROWS;g_piWinRateCount=n;
    for(int i=0;i<n;i++){
        const u8*r=(const u8*)ar.data+(u64)i*0x48ULL;WCHAR row[PI_TEXT];row[0]=0;WCHAR x[PI_TEXT];g_piWinRateRows[i][0]=0;
        const u64 offs[4]={0x08,0x18,0x28,0x38};for(int j=0;j<4;j++){x[0]=0;if(copyFStringAt(r,offs[j],x,PI_TEXT))piAppendPart(row,PI_TEXT,x);}
        if(row[0]){piAppendPart(out,cap,row);copyW(g_piWinRateRows[i],PI_TEXT,row);}
    }
}
static void piAppendEval18(const TArrayRaw*a,WCHAR*out,int cap){
    TArrayRaw ar;if(!piReadArray(a,&ar))return;int n=ar.num;if(n>PI_MAX_ROWS)n=PI_MAX_ROWS;
    for(int i=0;i<n;i++){const u8*r=(const u8*)ar.data+(u64)i*0x18ULL;WCHAR x[PI_TEXT];x[0]=0;if(copyFStringAt(r,0,x,PI_TEXT))piAppendPart(out,cap,x);}
}
static void piAppendStage20(const TArrayRaw*a,WCHAR*out,int cap){
    TArrayRaw ar;if(!piReadArray(a,&ar))return;int n=ar.num;if(n>PI_MAX_ROWS)n=PI_MAX_ROWS;
    for(int i=0;i<n;i++){const u8*r=(const u8*)ar.data+(u64)i*0x20ULL;WCHAR x[PI_TEXT];x[0]=0;if(copyFStringAt(r,0,x,PI_TEXT))piAppendPart(out,cap,x);}
}
static void piSpeak(const WCHAR*s){if(s&&*s)queueSpeech(s);}

typedef void (*PFN_PIBattleOnline)(void*,const TArrayRaw*,const FStringRaw*);
typedef void (*PFN_PICharaOffline)(void*,const TArrayRaw*,void*,void*);
typedef void (*PFN_PICharaOnline)(void*,const TArrayRaw*,void*,void*,const FStringRaw*);
typedef void (*PFN_PICharaRank2)(void*,const TArrayRaw*,u8,i32,const FStringRaw*);
typedef void (*PFN_PICharaWinRate)(void*,const void*,const TArrayRaw*);
typedef void (*PFN_PIOthers)(void*,const TArrayRaw*,const TArrayRaw*,const FStringRaw*);
typedef void (*PFN_PIPlayRecordDetailed)(void*,const FStringRaw*,const TArrayRaw*,const FStringRaw*,const TArrayRaw*);
typedef void (*PFN_PIPlayStatsEvaluate)(void*,u8,const FStringRaw*,i32,const TArrayRaw*);
typedef void (*PFN_PIPlayStatsWin)(void*,const TArrayRaw*);
typedef void (*PFN_PIStageWin)(void*,const TArrayRaw*,const FStringRaw*);
typedef void (*PFN_PICreateTab)(void*,const TArrayRaw*);
typedef void (*PFN_PISelectChara)(void*,i32,u8,u8);
typedef void (*PFN_PISelectWinRate)(void*,i32,u8);
typedef void (*PFN_PISelectPage)(void*,u8);
typedef void (*PFN_PISelectTab)(void*,i32);
static PFN_PIBattleOnline g_piOrigBattleOnline=0;static PFN_PICharaOffline g_piOrigCharaOffline=0;
static PFN_PICharaOnline g_piOrigCharaOnline=0;static PFN_PICharaRank2 g_piOrigCharaRank2=0;
static PFN_PICharaWinRate g_piOrigWinRate=0;static PFN_PIOthers g_piOrigOthers=0;
static PFN_PIPlayRecordDetailed g_piOrigRecord=0;static PFN_PIPlayStatsEvaluate g_piOrigEvaluate=0;
static PFN_PIPlayStatsWin g_piOrigStats=0;static PFN_PIStageWin g_piOrigStage=0;static PFN_PICreateTab g_piOrigCreateTab=0;
static PFN_PISelectChara g_piOrigSelectChara=0;static PFN_PISelectWinRate g_piOrigSelectWinRate=0;
static PFN_PISelectTab g_piOrigSelectTab=0;

static void piBattleOnlineTap(void*self,const TArrayRaw*rows,const FStringRaw*text){WCHAR s[1024];s[0]=0;piAppendRows30(rows,s,1024,0,0);piAppendFString(text,s,1024);PFN_PIBattleOnline f=g_piOrigBattleOnline;if(f)f(self,rows,text);piSpeak(s);}
static void piCharaOfflineTap(void*self,const TArrayRaw*rows,void*a,void*b){WCHAR s[1024];s[0]=0;piAppendRows30(rows,s,1024,g_piCharaRows,&g_piCharaCount);g_piLastChara=-1;PFN_PICharaOffline f=g_piOrigCharaOffline;if(f)f(self,rows,a,b);piSpeak(s);}
static void piCharaOnlineTap(void*self,const TArrayRaw*rows,void*a,void*b,const FStringRaw*text){WCHAR s[1024];s[0]=0;piAppendRows30(rows,s,1024,g_piCharaRows,&g_piCharaCount);piAppendFString(text,s,1024);g_piLastChara=-1;PFN_PICharaOnline f=g_piOrigCharaOnline;if(f)f(self,rows,a,b,text);piSpeak(s);}
static void piCharaRank2Tap(void*self,const TArrayRaw*rows,u8 flag,i32 value,const FStringRaw*text){WCHAR s[1024];s[0]=0;piCacheRank68(rows,s,1024);piAppendFString(text,s,1024);g_piLastChara=-1;PFN_PICharaRank2 f=g_piOrigCharaRank2;if(f)f(self,rows,flag,value,text);piSpeak(s);}
static void piCharaWinRateTap(void*self,const void*target,const TArrayRaw*items){WCHAR s[1024];s[0]=0;piCacheWinRate48(items,s,1024);g_piLastWinRate=-1;PFN_PICharaWinRate f=g_piOrigWinRate;if(f)f(self,target,items);piSpeak(s);}
static void piOthersTap(void*self,const TArrayRaw*a,const TArrayRaw*b,const FStringRaw*text){WCHAR s[1024];s[0]=0;piAppendRows30(a,s,1024,0,0);piAppendRows30(b,s,1024,0,0);piAppendFString(text,s,1024);PFN_PIOthers f=g_piOrigOthers;if(f)f(self,a,b,text);piSpeak(s);}
static void piPlayRecordTap(void*self,const FStringRaw*a,const TArrayRaw*b,const FStringRaw*c,const TArrayRaw*d){WCHAR s[1024];s[0]=0;piAppendFString(a,s,1024);piAppendRows30(b,s,1024,0,0);piAppendFString(c,s,1024);piAppendRows30(d,s,1024,0,0);PFN_PIPlayRecordDetailed f=g_piOrigRecord;if(f)f(self,a,b,c,d);piSpeak(s);}
static void piEvaluateTap(void*self,u8 flag,const FStringRaw*text,i32 value,const TArrayRaw*items){WCHAR s[1024];s[0]=0;piAppendFString(text,s,1024);piAppendEval18(items,s,1024);PFN_PIPlayStatsEvaluate f=g_piOrigEvaluate;if(f)f(self,flag,text,value,items);piSpeak(s);}
static void piStatsTap(void*self,const TArrayRaw*rows){WCHAR s[1024];s[0]=0;piAppendRows30(rows,s,1024,0,0);PFN_PIPlayStatsWin f=g_piOrigStats;if(f)f(self,rows);piSpeak(s);}
static void piStageTap(void*self,const TArrayRaw*rows,const FStringRaw*text){WCHAR s[1024];s[0]=0;piAppendStage20(rows,s,1024);piAppendFString(text,s,1024);PFN_PIStageWin f=g_piOrigStage;if(f)f(self,rows,text);piSpeak(s);}
static void piCreateTabTap(void*self,const TArrayRaw*tabs){g_piTabCount=0;g_piLastTab=-1;WCHAR s[1024];s[0]=0;TArrayRaw ar;if(piReadArray(tabs,&ar)){int n=ar.num;if(n>32)n=32;g_piTabCount=n;for(int i=0;i<n;i++){const u8*r=(const u8*)ar.data+(u64)i*0x10ULL;WCHAR x[PI_TEXT];x[0]=0;g_piTabs[i][0]=0;if(copyFStringAt(r,0,x,PI_TEXT)){copyW(g_piTabs[i],PI_TEXT,x);piAppendPart(s,1024,x);}}}PFN_PICreateTab f=g_piOrigCreateTab;if(f)f(self,tabs);piSpeak(s);}
static void piSelectCharaTap(void*self,i32 index,u8 a,u8 b){PFN_PISelectChara f=g_piOrigSelectChara;if(f)f(self,index,a,b);if(index>=0&&index<g_piCharaCount&&index!=g_piLastChara){g_piLastChara=index;piSpeak(g_piCharaRows[index]);}}
static void piSelectWinRateTap(void*self,i32 index,u8 flag){PFN_PISelectWinRate f=g_piOrigSelectWinRate;if(f)f(self,index,flag);if(index>=0&&index<g_piWinRateCount&&index!=g_piLastWinRate){g_piLastWinRate=index;piSpeak(g_piWinRateRows[index]);}}
static void piSelectTabTap(void*self,i32 index){PFN_PISelectTab f=g_piOrigSelectTab;if(f)f(self,index);if(index>=0&&index<g_piTabCount&&index!=g_piLastTab){g_piLastTab=index;piSpeak(g_piTabs[index]);}}

// -------------------------------------------------------------------------
// Exact CALL replacements only. No function scanning, signature scanning,
// UObject walking or reflection discovery is used.
// -------------------------------------------------------------------------
static BOOL rel32Fits(const u8*fromNext,const u8*to){
    i64 d=(i64)(u64)to-(i64)(u64)fromNext;
    return d>=(-2147483647LL-1LL)&&d<=2147483647LL;
}
static u8* allocRelayPageNear(u8*site){
    if(!site||!g_moduleBase)return 0;const u64 gran=0x10000ULL,maxDist=0x70000000ULL;
    u64 imageEnd=((u64)g_moduleBase+(u64)kExpectedSizeOfImage+(gran-1))&~(gran-1);
    for(u64 d=0;d<=maxDist;d+=gran){u64 cand=imageEnd+d;if(cand<imageEnd||!rel32Fits(site+5,(u8*)cand))break;
        u8*p=(u8*)VirtualAlloc((LPVOID)cand,0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);if(p)return p;}
    u64 imageBase=((u64)g_moduleBase)&~(gran-1);
    for(u64 d=gran;d<=maxDist&&imageBase>d;d+=gran){u64 cand=imageBase-d;if(!rel32Fits(site+5,(u8*)cand))break;
        u8*p=(u8*)VirtualAlloc((LPVOID)cand,0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);if(p)return p;}
    return 0;
}
static void emitAbsJump(u8*p,const void*fn){
    p[0]=0x48;p[1]=0xB8;u64 v=(u64)fn;for(int i=0;i<8;i++)p[2+i]=(u8)((v>>(i*8))&0xFF);p[10]=0xFF;p[11]=0xE0;
}

// Character Select callsite-preserving relay.
//
// The native caller keeps the force-refresh flag in R14B at RVA 0x05E64780.
// x64 ABI makes R14 nonvolatile, so the value is intact when our replacement
// CALL enters this relay.
//
//   45 84 F6          test r14b,r14b
//   75 0C             jne  forced
//   48 B8 <tap>       mov  rax,onSetCurrentNameTap
//   FF E0             jmp  rax
// forced:
//   48 B8 <original>  mov  rax,OnSetCurrentName
//   FF E0             jmp  rax
//
// A tail JMP preserves the original CALL's return address. Therefore both
// branches return to Polaris exactly as the untouched CALL would.
static void emitCharacterNameRelay(u8*p,const void*tap,const void*original){
    p[0]=0x45;p[1]=0x84;p[2]=0xF6;       // test r14b,r14b
    p[3]=0x75;p[4]=0x0C;                 // jne +12 -> original jump

    p[5]=0x48;p[6]=0xB8;
    u64 a=(u64)tap;
    for(int i=0;i<8;i++)p[7+i]=(u8)((a>>(i*8))&0xFF);
    p[15]=0xFF;p[16]=0xE0;

    p[17]=0x48;p[18]=0xB8;
    u64 b=(u64)original;
    for(int i=0;i<8;i++)p[19+i]=(u8)((b>>(i*8))&0xFF);
    p[27]=0xFF;p[28]=0xE0;
}

// Exact Character Select roster relay for CALL RVA 0x05E41394.
//
// At this one Polaris callsite:
//   RSI -> current int32 fighter id from the panel-builder list.
//   EDX = zero-based panel index.
//   RCX/R8/R9 + stack carry the original SetupPanel arguments.
//
// The relay does not call C/C++ and therefore does not disturb the original
// argument registers. It only records [RSI] into a 256-byte seen table,
// marks roster capture as started, and tail-jumps to the original SetupPanel.
//
// Incoming RAX/R10/R11 are volatile under the Windows x64 ABI.
static void emitCharRosterRelay(u8*p,const void*seen,const void*started,const void*original){
    unsigned int n=0;

    // mov eax,[rsi]
    p[n++]=0x8B;p[n++]=0x06;
    // cmp eax,0xFF
    p[n++]=0x3D;p[n++]=0xFF;p[n++]=0x00;p[n++]=0x00;p[n++]=0x00;
    // ja skip_record (patched below)
    p[n++]=0x77;unsigned int jaDisp=n++;

    // mov r10, seen
    p[n++]=0x49;p[n++]=0xBA;u64 a=(u64)seen;
    for(int i=0;i<8;i++)p[n++]=(u8)((a>>(i*8))&0xFF);
    // mov byte ptr [r10+rax],1
    p[n++]=0x41;p[n++]=0xC6;p[n++]=0x04;p[n++]=0x02;p[n++]=0x01;

    unsigned int skipRecord=n;
    p[jaDisp]=(u8)(skipRecord-(jaDisp+1));

    // mov r11, started
    p[n++]=0x49;p[n++]=0xBB;u64 b=(u64)started;
    for(int i=0;i<8;i++)p[n++]=(u8)((b>>(i*8))&0xFF);
    // mov byte ptr [r11],1
    p[n++]=0x41;p[n++]=0xC6;p[n++]=0x03;p[n++]=0x01;

    // mov rax, original ; jmp rax
    p[n++]=0x48;p[n++]=0xB8;u64 c=(u64)original;
    for(int i=0;i<8;i++)p[n++]=(u8)((c>>(i*8))&0xFF);
    p[n++]=0xFF;p[n++]=0xE0;
}

static BOOL verifyCall(u8*site,const u8 expected[5],u8*target){
    for(int i=0;i<5;i++){u8 v=0;if(!rd(site+i,&v)||v!=expected[i])return FALSE;}
    i32 disp=0;if(!rd(site+1,&disp))return FALSE;return site+5+(i64)disp==target;
}
static BOOL patchCall(u8*site,u8*dest){
    if(!rel32Fits(site+5,dest))return FALSE;i32 disp=(i32)((i64)(u64)dest-(i64)(u64)(site+5));
    u8 patch[5]={0xE8,0,0,0,0};for(int i=0;i<4;i++)patch[1+i]=(u8)(((u32)disp>>(i*8))&0xFF);
    DWORD old=0;if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old))return FALSE;
    for(int i=0;i<5;i++)site[i]=patch[i];FlushInstructionCache(GetCurrentProcess(),site,5);DWORD ignored=0;VirtualProtect(site,5,old,&ignored);return TRUE;
}

static BOOL verifyPracticeCallGroup(const u64*rvas,const u8(*bytes)[5],int count,u8*target,const char*error){
    for(int i=0;i<count;i++){
        u8*site=g_moduleBase+rvas[i];
        if(!verifyCall(site,bytes[i],target)){append(error);return FALSE;}
    }
    return TRUE;
}
static BOOL patchPracticeCallGroup(const u64*rvas,int count,u8*relay){
    for(int i=0;i<count;i++)if(!patchCall(g_moduleBase+rvas[i],relay))return FALSE;
    return TRUE;
}

static BOOL installPolarisInformationBarEvents(){
    if(!g_moduleBase)return FALSE;

    u8*target=g_moduleBase+kInformationBarOnSetMessageRva;
    if(!verifyPracticeCallGroup(kInformationBarOnSetMessageCallRvas,kInformationBarOnSetMessageCallBytes,2,target,
        "ERROR: Information Bar OnSetMessage CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kInformationBarOnSetMessageCallRvas[0]);
    if(!relay){append("ERROR: Information Bar relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&informationBarOnSetMessageTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x20);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    for(int i=0;i<2;i++){
        if(!rel32Fits(g_moduleBase+kInformationBarOnSetMessageCallRvas[i]+5,relay)){
            append("ERROR: Information Bar relay outside rel32 range.\r\n");return FALSE;
        }
    }

    g_informationBarOrigOnSetMessage=(PFN_InformationBarOnSetMessage)target;
    if(!patchPracticeCallGroup(kInformationBarOnSetMessageCallRvas,2,relay))return FALSE;

    append("Global Information Bar exact FString message channel installed.\r\n");
    append("Information Bar runtime scanning/discovery: DISABLED.\r\n");
    return TRUE;
}


static BOOL installPolarisV1815DirectTextEvents(){
    if(!g_moduleBase)return FALSE;
    u8*tAnim=g_moduleBase+kDialogOnPlayAnimInRva;
    u8*tReset=g_moduleBase+kDialogOnResetRva;
    u8*tAgree=g_moduleBase+kDialogSetAgreeTextRva;
    u8*tBody=g_moduleBase+kDialogSetBodyTextRva;
    u8*tDisagree=g_moduleBase+kDialogSetDisagreeTextRva;
    u8*tError=g_moduleBase+kErrorSetTextRva;
    u8*tAnnounce=g_moduleBase+kAnnounceSetTextRva;
    u8*tSelected=g_moduleBase+kSelectedItemNameRva;

    if(!verifyPracticeCallGroup(kDialogOnPlayAnimInCallRvas,kDialogOnPlayAnimInCallBytes,2,tAnim,"ERROR: Dialog OnPlayAnimIn CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kDialogOnResetCallRvas,kDialogOnResetCallBytes,2,tReset,"ERROR: Dialog OnReset CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kDialogSetAgreeTextCallRvas,kDialogSetAgreeTextCallBytes,1,tAgree,"ERROR: Dialog SetAgreeText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kDialogSetBodyTextCallRvas,kDialogSetBodyTextCallBytes,2,tBody,"ERROR: Dialog SetBodyText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kDialogSetDisagreeTextCallRvas,kDialogSetDisagreeTextCallBytes,1,tDisagree,"ERROR: Dialog SetDisagreeText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kErrorSetTextCallRvas,kErrorSetTextCallBytes,1,tError,"ERROR: SetErrorText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kAnnounceSetTextCallRvas,kAnnounceSetTextCallBytes,1,tAnnounce,"ERROR: SetAnnounceText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kSelectedItemNameCallRvas,kSelectedItemNameCallBytes,10,tSelected,"ERROR: SetSelectedItemName CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kDialogOnPlayAnimInCallRvas[0]);
    if(!relay){append("ERROR: v1.8.15 relay allocation failed.\r\n");return FALSE;}
    u8*rAnim=relay+0x000;u8*rReset=relay+0x020;u8*rAgree=relay+0x040;u8*rBody=relay+0x060;
    u8*rDisagree=relay+0x080;u8*rError=relay+0x0A0;u8*rAnnounce=relay+0x0C0;u8*rSelected=relay+0x0E0;
    emitAbsJump(rAnim,(const void*)&dialogOnPlayAnimInTap);
    emitAbsJump(rReset,(const void*)&dialogOnResetTap);
    emitAbsJump(rAgree,(const void*)&dialogSetAgreeTextTap);
    emitAbsJump(rBody,(const void*)&dialogSetBodyTextTap);
    emitAbsJump(rDisagree,(const void*)&dialogSetDisagreeTextTap);
    emitAbsJump(rError,(const void*)&errorSetTextTap);
    emitAbsJump(rAnnounce,(const void*)&announceSetTextTap);
    emitAbsJump(rSelected,(const void*)&selectedItemNameTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x100);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    const u64*groups[8]={kDialogOnPlayAnimInCallRvas,kDialogOnResetCallRvas,kDialogSetAgreeTextCallRvas,kDialogSetBodyTextCallRvas,kDialogSetDisagreeTextCallRvas,kErrorSetTextCallRvas,kAnnounceSetTextCallRvas,kSelectedItemNameCallRvas};
    const int counts[8]={2,2,1,2,1,1,1,10};u8*rels[8]={rAnim,rReset,rAgree,rBody,rDisagree,rError,rAnnounce,rSelected};
    for(int g=0;g<8;g++)for(int i=0;i<counts[g];i++)if(!rel32Fits(g_moduleBase+groups[g][i]+5,rels[g])){append("ERROR: v1.8.15/v1.8.60 relay outside rel32 range.\r\n");return FALSE;}

    g_dialogOrigPlayAnimIn=(PFN_DialogSimple)tAnim;
    g_dialogOrigReset=(PFN_DialogSimple)tReset;
    g_dialogOrigSetAgree=(PFN_DirectFString)tAgree;
    g_dialogOrigSetBody=(PFN_DirectFString)tBody;
    g_dialogOrigSetDisagree=(PFN_DirectFString)tDisagree;
    g_errorOrigSetText=(PFN_DirectFString)tError;
    g_announceOrigSetText=(PFN_DirectFString)tAnnounce;
    g_selectedItemOrigSetName=(PFN_SelectedItemName)tSelected;

    if(!patchPracticeCallGroup(kDialogOnPlayAnimInCallRvas,2,rAnim))return FALSE;
    if(!patchPracticeCallGroup(kDialogOnResetCallRvas,2,rReset))return FALSE;
    if(!patchPracticeCallGroup(kDialogSetAgreeTextCallRvas,1,rAgree))return FALSE;
    if(!patchPracticeCallGroup(kDialogSetBodyTextCallRvas,2,rBody))return FALSE;
    if(!patchPracticeCallGroup(kDialogSetDisagreeTextCallRvas,1,rDisagree))return FALSE;
    if(!patchPracticeCallGroup(kErrorSetTextCallRvas,1,rError))return FALSE;
    if(!patchPracticeCallGroup(kAnnounceSetTextCallRvas,1,rAnnounce))return FALSE;
    if(!patchPracticeCallGroup(kSelectedItemNameCallRvas,10,rSelected))return FALSE;

    append("v1.8.15/v1.8.60 dialog/error/announce/selected-item exact FString channels installed.\r\n");
    append("Dialog exact Agree/Disagree button labels are included on show; button index-to-label mapping remains intentionally unguessed.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsHUDDirectTextEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tArea=g_moduleBase+kOptionsSetAreaRva;
    u8*tLanguage=g_moduleBase+kOptionsSetLanguageRva;
    u8*tTitle=g_moduleBase+kOptionsSetTitleRva;
    u8*tButton=g_moduleBase+kOptionsUpdateButtonRva;

    // Exact class-specific verification. No patch is applied if either
    // Polaris direct CALL differs from the supplied Steam build 27234463 executable.
    if(!verifyPracticeCallGroup(kOptionsSetAreaCallRvas,kOptionsSetAreaCallBytes,1,tArea,
        "ERROR: Options SetArea CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetLanguageCallRvas,kOptionsSetLanguageCallBytes,1,tLanguage,
        "ERROR: Options SetLanguage CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetTitleCallRvas,kOptionsSetTitleCallBytes,1,tTitle,
        "ERROR: Options SetTitle CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsUpdateButtonCallRvas,kOptionsUpdateButtonCallBytes,2,tButton,
        "ERROR: Options UpdateButton CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kOptionsSetAreaCallRvas[0]);
    if(!relay){append("ERROR: Options HUD direct-text relay allocation failed.\r\n");return FALSE;}

    u8*rArea=relay+0x000;
    u8*rLanguage=relay+0x020;
    u8*rTitle=relay+0x040;
    u8*rButton=relay+0x060;
    emitAbsJump(rArea,(const void*)&optionsSetAreaTap);
    emitAbsJump(rLanguage,(const void*)&optionsSetLanguageTap);
    emitAbsJump(rTitle,(const void*)&optionsSetTitleTap);
    emitAbsJump(rButton,(const void*)&optionsUpdateButtonTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x80);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(g_moduleBase+kOptionsSetAreaCallRvas[0]+5,rArea) ||
       !rel32Fits(g_moduleBase+kOptionsSetLanguageCallRvas[0]+5,rLanguage) ||
       !rel32Fits(g_moduleBase+kOptionsSetTitleCallRvas[0]+5,rTitle) ||
       !rel32Fits(g_moduleBase+kOptionsUpdateButtonCallRvas[0]+5,rButton) ||
       !rel32Fits(g_moduleBase+kOptionsUpdateButtonCallRvas[1]+5,rButton)){
        append("ERROR: Options HUD direct-text relay outside rel32 range.\r\n");
        return FALSE;
    }

    g_optionsOrigSetArea=(PFN_OptionsHUDText)tArea;
    g_optionsOrigSetLanguage=(PFN_OptionsHUDText)tLanguage;
    g_optionsOrigSetTitle=(PFN_OptionsHUDText)tTitle;
    g_optionsOrigUpdateButton=(PFN_OptionsHUDIndexedText)tButton;

    if(!patchPracticeCallGroup(kOptionsSetAreaCallRvas,1,rArea))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetLanguageCallRvas,1,rLanguage))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetTitleCallRvas,1,rTitle))return FALSE;
    if(!patchPracticeCallGroup(kOptionsUpdateButtonCallRvas,2,rButton))return FALSE;

    append("Options UPolarisUMGOptionHUD SetArea/SetLanguage/SetTitle/UpdateButton text channel installed.\r\n");
    append("Options HUD direct-text runtime scanning/discovery: DISABLED.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsHUDStateEvents(){
    if(!g_moduleBase)return FALSE;
    u8*tRate=g_moduleBase+kOptionsSetDisconnectRateRva;
    u8*tReady=g_moduleBase+kOptionsSetIsReadyRva;
    u8*tInvalid=g_moduleBase+kOptionsSetInvalidFlagRva;

    if(!verifyPracticeCallGroup(kOptionsSetDisconnectRateCallRvas,kOptionsSetDisconnectRateCallBytes,1,tRate,
        "ERROR: Options SetDisconnectRate CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetIsReadyCallRvas,kOptionsSetIsReadyCallBytes,1,tReady,
        "ERROR: Options SetIsReady CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetInvalidFlagCallRvas,kOptionsSetInvalidFlagCallBytes,1,tInvalid,
        "ERROR: Options SetInvalidFlag CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kOptionsSetDisconnectRateCallRvas[0]);
    if(!relay){append("ERROR: Options HUD state relay allocation failed.\r\n");return FALSE;}
    u8*rRate=relay+0x000;u8*rReady=relay+0x020;u8*rInvalid=relay+0x040;
    emitAbsJump(rRate,(const void*)&optionsSetDisconnectRateTap);
    emitAbsJump(rReady,(const void*)&optionsSetIsReadyTap);
    emitAbsJump(rInvalid,(const void*)&optionsSetInvalidFlagTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x60);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(g_moduleBase+kOptionsSetDisconnectRateCallRvas[0]+5,rRate) ||
       !rel32Fits(g_moduleBase+kOptionsSetIsReadyCallRvas[0]+5,rReady) ||
       !rel32Fits(g_moduleBase+kOptionsSetInvalidFlagCallRvas[0]+5,rInvalid)){
        append("ERROR: Options HUD state relay outside rel32 range.\r\n");return FALSE;
    }
    g_optionsOrigSetDisconnectRate=(PFN_OptionsHUDInt)tRate;
    g_optionsOrigSetIsReady=(PFN_OptionsHUDBool)tReady;
    g_optionsOrigSetInvalidFlag=(PFN_OptionsHUDInvalid)tInvalid;

    if(!patchPracticeCallGroup(kOptionsSetDisconnectRateCallRvas,1,rRate))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetIsReadyCallRvas,1,rReady))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetInvalidFlagCallRvas,1,rInvalid))return FALSE;

    append("Options HUD SetDisconnectRate/SetIsReady/SetInvalidFlag exact state channel installed.\r\n");
    append("SetConnection/SetPlatform remain intentionally unlabelled: Polaris passes object/texture pointers, not text.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsBNIDButtonTextEvent(){
    if(!g_moduleBase)return FALSE;
    u8*target=g_moduleBase+kBNIDSetButtonTextIdRva;

    if(!verifyPracticeCallGroup(kBNIDSetButtonTextIdCallRvas,kBNIDSetButtonTextIdCallBytes,1,target,
        "ERROR: Options BNID SetButtonTextId CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kBNIDSetButtonTextIdCallRvas[0]);
    if(!relay){append("ERROR: Options BNID button-text relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&bnidButtonTextTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x20);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(g_moduleBase+kBNIDSetButtonTextIdCallRvas[0]+5,relay)){
        append("ERROR: Options BNID button-text relay outside rel32 range.\r\n");return FALSE;
    }

    g_bnidOrigButtonText=(PFN_BNIDText)target;
    if(!patchPracticeCallGroup(kBNIDSetButtonTextIdCallRvas,1,relay))return FALSE;

    append("Options BNID exact SetButtonTextId FString channel restored.\r\n");
    append("BNID SetAnnounceText remains owned by the existing v1.8.15 exact callsite; no duplicate patch.\r\n");
    append("BNID QR-code image remains visual-only and unhooked.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsPlayerIDEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tAnsi=g_moduleBase+kPlayerIDAnsiToFStringRva;
    u8*tWide=g_moduleBase+kPlayerIDWideToFStringRva;
    u8*tInt=g_moduleBase+kPlayerIDIntToFStringRva;
    u8*tRank=g_moduleBase+kPlayerIDSetRankIconRva;
    u8*tWins=g_moduleBase+kPlayerIDUpdateTotalWinRva;

    if(!verifyPracticeCallGroup(kPlayerIDPlatformIdTextCallRvas,kPlayerIDPlatformIdTextCallBytes,1,tAnsi,
        "ERROR: PlayerID Platform ID ANSI->FString CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPlayerIDPolarisIdTextCallRvas,kPlayerIDPolarisIdTextCallBytes,1,tAnsi,
        "ERROR: PlayerID Polaris ID ANSI->FString CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPlayerIDPlayerNameTextCallRvas,kPlayerIDPlayerNameTextCallBytes,1,tWide,
        "ERROR: PlayerID Player Name UTF16->FString CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPlayerIDTekkenPowerTextCallRvas,kPlayerIDTekkenPowerTextCallBytes,1,tInt,
        "ERROR: PlayerID Tekken Power int->FString CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPlayerIDRankIconCallRvas,kPlayerIDRankIconCallBytes,1,tRank,
        "ERROR: PlayerID SetRankIcon CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPlayerIDTotalWinCallRvas,kPlayerIDTotalWinCallBytes,1,tWins,
        "ERROR: PlayerID UpdateTotalWinItemValue CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kPlayerIDPlatformIdTextCallRvas[0]);
    if(!relay){append("ERROR: PlayerID relay allocation failed.\r\n");return FALSE;}
    u8*rPlatform=relay+0x00;u8*rPolaris=relay+0x20;u8*rName=relay+0x40;
    u8*rPower=relay+0x60;u8*rRank=relay+0x80;u8*rWins=relay+0xA0;
    emitAbsJump(rPlatform,(const void*)&playerIdPlatformIdTextTap);
    emitAbsJump(rPolaris,(const void*)&playerIdPolarisIdTextTap);
    emitAbsJump(rName,(const void*)&playerIdPlayerNameTextTap);
    emitAbsJump(rPower,(const void*)&playerIdTekkenPowerTextTap);
    emitAbsJump(rRank,(const void*)&playerIdRankIconTap);
    emitAbsJump(rWins,(const void*)&playerIdTotalWinTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0xC0);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(g_moduleBase+kPlayerIDPlatformIdTextCallRvas[0]+5,rPlatform)||
       !rel32Fits(g_moduleBase+kPlayerIDPolarisIdTextCallRvas[0]+5,rPolaris)||
       !rel32Fits(g_moduleBase+kPlayerIDPlayerNameTextCallRvas[0]+5,rName)||
       !rel32Fits(g_moduleBase+kPlayerIDTekkenPowerTextCallRvas[0]+5,rPower)||
       !rel32Fits(g_moduleBase+kPlayerIDRankIconCallRvas[0]+5,rRank)||
       !rel32Fits(g_moduleBase+kPlayerIDTotalWinCallRvas[0]+5,rWins)){
        append("ERROR: PlayerID relay outside rel32 range.\r\n");return FALSE;
    }

    g_playerIdOrigAnsiToFString=(PFN_PlayerIDAnsiToFString)tAnsi;
    g_playerIdOrigWideToFString=(PFN_PlayerIDWideToFString)tWide;
    g_playerIdOrigIntToFString=(PFN_PlayerIDIntToFString)tInt;
    g_playerIdOrigRankIcon=(PFN_PlayerIDRankIcon)tRank;
    g_playerIdOrigTotalWin=(PFN_PlayerIDTotalWin)tWins;
    playerIdClearText();

    if(!patchPracticeCallGroup(kPlayerIDPlatformIdTextCallRvas,1,rPlatform))return FALSE;
    if(!patchPracticeCallGroup(kPlayerIDPolarisIdTextCallRvas,1,rPolaris))return FALSE;
    if(!patchPracticeCallGroup(kPlayerIDPlayerNameTextCallRvas,1,rName))return FALSE;
    if(!patchPracticeCallGroup(kPlayerIDTekkenPowerTextCallRvas,1,rPower))return FALSE;
    if(!patchPracticeCallGroup(kPlayerIDRankIconCallRvas,1,rRank))return FALSE;
    if(!patchPracticeCallGroup(kPlayerIDTotalWinCallRvas,1,rWins))return FALSE;

    append("Options PlayerID exact textual/data channel installed.\r\n");
    append("PlayerID SetRankIcon is used only as a redraw trigger; rank icon semantics are not guessed.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsControllerSettingEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tCurrentTab=g_moduleBase+kCSSetCurrentTabRva;
    u8*tCursor=g_moduleBase+kCSSetCursorIndexRva;
    u8*tName=g_moduleBase+kCSSetNameTextRva;
    u8*tSide=g_moduleBase+kCSSetSideTextRva;
    u8*tTabName=g_moduleBase+kCSSetTabNameTextRva;

    // Verify every selected Controller Setting CALL before patching anything.
    if(!verifyPracticeCallGroup(kCSSetCurrentTabCallRvas,kCSSetCurrentTabCallBytes,1,tCurrentTab,
        "ERROR: Controller Setting SetCurrentTab CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kCSSetCursorIndexCallRvas,kCSSetCursorIndexCallBytes,1,tCursor,
        "ERROR: Controller Setting SetCursorIndex CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kCSSetNameTextCallRvas,kCSSetNameTextCallBytes,3,tName,
        "ERROR: Controller Setting SetNameText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kCSSetSideTextCallRvas,kCSSetSideTextCallBytes,1,tSide,
        "ERROR: Controller Setting SetSideText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kCSSetTabNameTextCallRvas,kCSSetTabNameTextCallBytes,1,tTabName,
        "ERROR: Controller Setting SetTabNameText CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kCSSetCurrentTabCallRvas[0]);
    if(!relay){append("ERROR: Controller Setting relay allocation failed.\r\n");return FALSE;}

    u8*rCurrentTab=relay+0x000;
    u8*rCursor=relay+0x020;
    u8*rName=relay+0x040;
    u8*rSide=relay+0x060;
    u8*rTabName=relay+0x080;

    emitAbsJump(rCurrentTab,(const void*)&csSetCurrentTabTap);
    emitAbsJump(rCursor,(const void*)&csSetCursorIndexTap);
    emitAbsJump(rName,(const void*)&csSetNameTextTap);
    emitAbsJump(rSide,(const void*)&csSetSideTextTap);
    emitAbsJump(rTabName,(const void*)&csSetTabNameTextTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0xA0);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    const u64*groups[5]={
        kCSSetCurrentTabCallRvas,kCSSetCursorIndexCallRvas,kCSSetNameTextCallRvas,
        kCSSetSideTextCallRvas,kCSSetTabNameTextCallRvas
    };
    const int counts[5]={1,1,3,1,1};
    u8*relays[5]={rCurrentTab,rCursor,rName,rSide,rTabName};
    for(int g=0;g<5;g++){
        for(int i=0;i<counts[g];i++){
            if(!rel32Fits(g_moduleBase+groups[g][i]+5,relays[g])){
                append("ERROR: Controller Setting relay outside rel32 range.\r\n");
                return FALSE;
            }
        }
    }

    g_csOrigSetCurrentTab=(PFN_CSIndex)tCurrentTab;
    g_csOrigSetCursorIndex=(PFN_CSIndex)tCursor;
    g_csOrigSetNameText=(PFN_CSIndexedText)tName;
    g_csOrigSetSideText=(PFN_CSText)tSide;
    g_csOrigSetTabNameText=(PFN_CSIndexedText)tTabName;

    if(!patchPracticeCallGroup(kCSSetCurrentTabCallRvas,1,rCurrentTab))return FALSE;
    if(!patchPracticeCallGroup(kCSSetCursorIndexCallRvas,1,rCursor))return FALSE;
    if(!patchPracticeCallGroup(kCSSetNameTextCallRvas,3,rName))return FALSE;
    if(!patchPracticeCallGroup(kCSSetSideTextCallRvas,1,rSide))return FALSE;
    if(!patchPracticeCallGroup(kCSSetTabNameTextCallRvas,1,rTabName))return FALSE;

    append("Options Controller Setting exact tab/row label + cursor channel installed.\r\n");
    append("Controller Setting runtime scanning/discovery: DISABLED.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsButtonMappingEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tSetMenu1=g_moduleBase+kBMSetMenu1LabelRva;
    u8*tMenu1Hover=g_moduleBase+kBMMenu1HoverRva;
    u8*tSetMenu2=g_moduleBase+kBMSetMenu2LabelRva;
    u8*tMenu2Hover=g_moduleBase+kBMMenu2HoverRva;
    u8*tTitle=g_moduleBase+kBMSetTitleRva;

    // Class-specific exact verification. Do not patch a single Button Mapping
    // site unless every selected direct CALL still matches Polaris Steam build 27234463.
    if(!verifyPracticeCallGroup(kBMSetMenu1LabelCallRvas,kBMSetMenu1LabelCallBytes,1,tSetMenu1,
        "ERROR: Button Mapping SetMenu1IconAndLabel CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kBMMenu1HoverCallRvas,kBMMenu1HoverCallBytes,3,tMenu1Hover,
        "ERROR: Button Mapping PlayMenu1AnimHover CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kBMSetMenu2LabelCallRvas,kBMSetMenu2LabelCallBytes,3,tSetMenu2,
        "ERROR: Button Mapping SetMenu2AccBtnLabelAndTexture CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kBMMenu2HoverCallRvas,kBMMenu2HoverCallBytes,2,tMenu2Hover,
        "ERROR: Button Mapping PlayMenu2AnimHover CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kBMSetTitleCallRvas,kBMSetTitleCallBytes,1,tTitle,
        "ERROR: Button Mapping SetTitle CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kBMSetMenu1LabelCallRvas[0]);
    if(!relay){append("ERROR: Button Mapping relay allocation failed.\r\n");return FALSE;}

    u8*rSetMenu1=relay+0x000;
    u8*rMenu1Hover=relay+0x020;
    u8*rSetMenu2=relay+0x040;
    u8*rMenu2Hover=relay+0x060;
    u8*rTitle=relay+0x080;

    emitAbsJump(rSetMenu1,(const void*)&bmSetMenu1Tap);
    emitAbsJump(rMenu1Hover,(const void*)&bmMenu1HoverTap);
    emitAbsJump(rSetMenu2,(const void*)&bmSetMenu2Tap);
    emitAbsJump(rMenu2Hover,(const void*)&bmMenu2HoverTap);
    emitAbsJump(rTitle,(const void*)&bmSetTitleTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0xA0);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    // Verify rel32 reachability for every selected direct CALL.
    const u64*groups[5]={
        kBMSetMenu1LabelCallRvas,kBMMenu1HoverCallRvas,kBMSetMenu2LabelCallRvas,
        kBMMenu2HoverCallRvas,kBMSetTitleCallRvas
    };
    const int counts[5]={1,3,3,2,1};
    u8*relays[5]={rSetMenu1,rMenu1Hover,rSetMenu2,rMenu2Hover,rTitle};
    for(int g=0;g<5;g++){
        for(int i=0;i<counts[g];i++){
            if(!rel32Fits(g_moduleBase+groups[g][i]+5,relays[g])){
                append("ERROR: Button Mapping relay outside rel32 range.\r\n");
                return FALSE;
            }
        }
    }

    g_bmOrigSetMenu1=(PFN_BMSetMenu1)tSetMenu1;
    g_bmOrigMenu1Hover=(PFN_BMHover)tMenu1Hover;
    g_bmOrigSetMenu2=(PFN_BMSetMenu2)tSetMenu2;
    g_bmOrigMenu2Hover=(PFN_BMHover)tMenu2Hover;
    g_bmOrigSetTitle=(PFN_BMTitle)tTitle;

    if(!patchPracticeCallGroup(kBMSetMenu1LabelCallRvas,1,rSetMenu1))return FALSE;
    if(!patchPracticeCallGroup(kBMMenu1HoverCallRvas,3,rMenu1Hover))return FALSE;
    if(!patchPracticeCallGroup(kBMSetMenu2LabelCallRvas,3,rSetMenu2))return FALSE;
    if(!patchPracticeCallGroup(kBMMenu2HoverCallRvas,2,rMenu2Hover))return FALSE;
    if(!patchPracticeCallGroup(kBMSetTitleCallRvas,1,rTitle))return FALSE;

    append("Options Button Mapping exact label/hover/title channel installed.\r\n");
    append("Button Mapping runtime scanning/discovery: DISABLED.\r\n");
    return TRUE;
}

static BOOL installPolarisOptionsEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tSetup=g_moduleBase+kOptionsSetupRva;
    u8*tAddItem=g_moduleBase+kOptionsAddItemRva;
    u8*tSelect=g_moduleBase+kOptionsSelectRva;
    u8*tSetValue=g_moduleBase+kOptionsSetValueRva;
    u8*tAddSub=g_moduleBase+kOptionsAddSubRva;
    u8*tClearSub=g_moduleBase+kOptionsClearSubRva;
    u8*tSelectSub=g_moduleBase+kOptionsSelectSubRva;
    u8*tSetText=g_moduleBase+kOptionsSetTextRva;
    u8*tSetVersionInfo=g_moduleBase+kOptionsSetVersionInfoRva;
    u8*tOpenSub=g_moduleBase+kOptionsOpenSubRva;
    u8*tCloseSub=g_moduleBase+kOptionsCloseSubRva;
    u8*tDecideSub=g_moduleBase+kOptionsDecideSubRva;
    u8*tAccCharacterMask=g_moduleBase+kOptionsAccCharacterMaskRva;
    u8*tAccColorFilter=g_moduleBase+kOptionsAccColorFilterRva;
    u8*tAccColorSupportType=g_moduleBase+kOptionsAccColorSupportTypeRva;
    u8*tAccStageMask=g_moduleBase+kOptionsAccStageMaskRva;

    // Validate all direct Polaris CALLs first; patch nothing on a mismatch.
    if(!verifyPracticeCallGroup(kOptionsSetupCallRvas,kOptionsSetupCallBytes,1,tSetup,"ERROR: Options Setup CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAddItemCallRvas,kOptionsAddItemCallBytes,3,tAddItem,"ERROR: Options AddOptionItem CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSelectCallRvas,kOptionsSelectCallBytes,5,tSelect,"ERROR: Options Select CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetValueCallRvas,kOptionsSetValueCallBytes,1,tSetValue,"ERROR: Options SetValue CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAddSubCallRvas,kOptionsAddSubCallBytes,1,tAddSub,"ERROR: Options AddSubWindowItem CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsClearSubCallRvas,kOptionsClearSubCallBytes,1,tClearSub,"ERROR: Options ClearSubWindowItem CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSelectSubCallRvas,kOptionsSelectSubCallBytes,1,tSelectSub,"ERROR: Options SelectSubWindowOption CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetTextCallRvas,kOptionsSetTextCallBytes,1,tSetText,"ERROR: Options SetText CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsSetVersionInfoCallRvas,kOptionsSetVersionInfoCallBytes,1,tSetVersionInfo,"ERROR: Options SetVersionInfo CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsOpenSubCallRvas,kOptionsOpenSubCallBytes,1,tOpenSub,"ERROR: Options OpenSubWindow CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsCloseSubCallRvas,kOptionsCloseSubCallBytes,1,tCloseSub,"ERROR: Options CloseSubWindow CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsDecideSubCallRvas,kOptionsDecideSubCallBytes,1,tDecideSub,"ERROR: Options DecideSubWindowOption CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAccCharacterMaskCallRvas,kOptionsAccCharacterMaskCallBytes,1,tAccCharacterMask,"ERROR: Options SetAccessibilityCharacterMask CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAccColorFilterCallRvas,kOptionsAccColorFilterCallBytes,1,tAccColorFilter,"ERROR: Options SetAccessibilityColorFilter CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAccColorSupportTypeCallRvas,kOptionsAccColorSupportTypeCallBytes,1,tAccColorSupportType,"ERROR: Options SetAccessibilityColorSupportType CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kOptionsAccStageMaskCallRvas,kOptionsAccStageMaskCallBytes,1,tAccStageMask,"ERROR: Options SetAccessibilityStageMask CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kOptionsSelectCallRvas[0]);
    if(!relay){append("ERROR: Options relay allocation failed.\r\n");return FALSE;}

    u8*rSetup=relay+0x000;
    u8*rAddItem=relay+0x020;
    u8*rSelect=relay+0x040;
    u8*rSetValue=relay+0x060;
    u8*rAddSub=relay+0x080;
    u8*rClearSub=relay+0x0A0;
    u8*rSelectSub=relay+0x0C0;
    u8*rSetText=relay+0x0E0;
    u8*rSetVersionInfo=relay+0x100;
    u8*rOpenSub=relay+0x120;
    u8*rCloseSub=relay+0x140;
    u8*rDecideSub=relay+0x160;
    u8*rAccCharacterMask=relay+0x180;
    u8*rAccColorFilter=relay+0x1A0;
    u8*rAccColorSupportType=relay+0x1C0;
    u8*rAccStageMask=relay+0x1E0;

    emitAbsJump(rSetup,(const void*)&optionsSetupTap);
    emitAbsJump(rAddItem,(const void*)&optionsAddItemTap);
    emitAbsJump(rSelect,(const void*)&optionsSelectTap);
    emitAbsJump(rSetValue,(const void*)&optionsSetValueTap);
    emitAbsJump(rAddSub,(const void*)&optionsAddSubTap);
    emitAbsJump(rClearSub,(const void*)&optionsClearSubTap);
    emitAbsJump(rSelectSub,(const void*)&optionsSelectSubTap);
    emitAbsJump(rSetText,(const void*)&optionsSetTextTap);
    emitAbsJump(rSetVersionInfo,(const void*)&optionsSetVersionInfoTap);
    emitAbsJump(rOpenSub,(const void*)&optionsOpenSubTap);
    emitAbsJump(rCloseSub,(const void*)&optionsCloseSubTap);
    emitAbsJump(rDecideSub,(const void*)&optionsDecideSubTap);
    emitAbsJump(rAccCharacterMask,(const void*)&optionsAccCharacterMaskTap);
    emitAbsJump(rAccColorFilter,(const void*)&optionsAccColorFilterTap);
    emitAbsJump(rAccColorSupportType,(const void*)&optionsAccColorSupportTypeTap);
    emitAbsJump(rAccStageMask,(const void*)&optionsAccStageMaskTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x200);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    g_optionsOrigSetup=(PFN_OptionsSetup)tSetup;
    g_optionsOrigAddItem=(PFN_OptionsAddItem)tAddItem;
    g_optionsOrigSelect=(PFN_OptionsSelect)tSelect;
    g_optionsOrigSetValue=(PFN_OptionsSetValue)tSetValue;
    g_optionsOrigAddSub=(PFN_OptionsAddSub)tAddSub;
    g_optionsOrigClearSub=(PFN_OptionsClearSub)tClearSub;
    g_optionsOrigSelectSub=(PFN_OptionsSelectSub)tSelectSub;
    g_optionsOrigSetText=(PFN_OptionsText)tSetText;
    g_optionsOrigSetVersionInfo=(PFN_OptionsText)tSetVersionInfo;
    g_optionsOrigOpenSub=(PFN_OptionsSubIndex)tOpenSub;
    g_optionsOrigCloseSub=(PFN_OptionsSubIndex)tCloseSub;
    g_optionsOrigDecideSub=(PFN_OptionsSubIndex)tDecideSub;
    g_optionsOrigAccCharacterMask=(PFN_OptionsAccTextState)tAccCharacterMask;
    g_optionsOrigAccColorFilter=(PFN_OptionsAccTextState)tAccColorFilter;
    g_optionsOrigAccColorSupportType=(PFN_OptionsText)tAccColorSupportType;
    g_optionsOrigAccStageMask=(PFN_OptionsAccTextState)tAccStageMask;

    if(!patchPracticeCallGroup(kOptionsSetupCallRvas,1,rSetup))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAddItemCallRvas,3,rAddItem))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSelectCallRvas,5,rSelect))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetValueCallRvas,1,rSetValue))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAddSubCallRvas,1,rAddSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsClearSubCallRvas,1,rClearSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSelectSubCallRvas,1,rSelectSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetTextCallRvas,1,rSetText))return FALSE;
    if(!patchPracticeCallGroup(kOptionsSetVersionInfoCallRvas,1,rSetVersionInfo))return FALSE;
    if(!patchPracticeCallGroup(kOptionsOpenSubCallRvas,1,rOpenSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsCloseSubCallRvas,1,rCloseSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsDecideSubCallRvas,1,rDecideSub))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAccCharacterMaskCallRvas,1,rAccCharacterMask))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAccColorFilterCallRvas,1,rAccColorFilter))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAccColorSupportTypeCallRvas,1,rAccColorSupportType))return FALSE;
    if(!patchPracticeCallGroup(kOptionsAccStageMaskCallRvas,1,rAccStageMask))return FALSE;

    append("Options exact Setup/Add/Select/SetValue/SubWindow/Text/Accessibility channel installed.\r\n");
    append("Options coverage: label + value + dynamic text + subwindow lifecycle + accessibility subsection.\r\n");
    append("Options runtime search/scanning: DISABLED.\r\n");
    return TRUE;
}

static BOOL installPolarisPracticeMenuEvents(){
    if(!g_moduleBase)return FALSE;

    u8*tAdd1=g_moduleBase+kPracticeAdd1Rva;
    u8*tAdd2=g_moduleBase+kPracticeAdd2Rva;
    u8*tAdd3=g_moduleBase+kPracticeAdd3Rva;
    u8*tAdd4=g_moduleBase+kPracticeAdd4Rva;
    u8*tClear1=g_moduleBase+kPracticeClear1Rva;
    u8*tClear2=g_moduleBase+kPracticeClear2Rva;
    u8*tClear3=g_moduleBase+kPracticeClear3Rva;
    u8*tClear4=g_moduleBase+kPracticeClear4Rva;
    u8*tCursor1=g_moduleBase+kPracticeCursor1Rva;
    u8*tCursor2=g_moduleBase+kPracticeCursor2Rva;
    u8*tCursor3=g_moduleBase+kPracticeCursor3Rva;
    u8*tCursor4=g_moduleBase+kPracticeCursor4Rva;
    u8*tUpdate2=g_moduleBase+kPracticeUpdate2Rva;
    u8*tUpdate2Rate=g_moduleBase+kPracticeUpdate2RateRva;
    u8*tUpdate4=g_moduleBase+kPracticeUpdate4Rva;
    u8*tUpdate4Rate=g_moduleBase+kPracticeUpdate4RateRva;

    // Verify every exact Polaris CALL before modifying any Practice byte.
    if(!verifyPracticeCallGroup(kPracticeAdd1CallRvas,kPracticeAdd1CallBytes,2,tAdd1,"ERROR: Practice AddButton1Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeAdd2CallRvas,kPracticeAdd2CallBytes,2,tAdd2,"ERROR: Practice AddButton2Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeAdd3CallRvas,kPracticeAdd3CallBytes,4,tAdd3,"ERROR: Practice AddButton3Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeAdd4CallRvas,kPracticeAdd4CallBytes,2,tAdd4,"ERROR: Practice AddButton4Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeClear1CallRvas,kPracticeClear1CallBytes,2,tClear1,"ERROR: Practice ClearButton1Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeClear2CallRvas,kPracticeClear2CallBytes,2,tClear2,"ERROR: Practice ClearButton2Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeClear3CallRvas,kPracticeClear3CallBytes,8,tClear3,"ERROR: Practice ClearButton3Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeClear4CallRvas,kPracticeClear4CallBytes,3,tClear4,"ERROR: Practice ClearButton4Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeCursor1CallRvas,kPracticeCursor1CallBytes,2,tCursor1,"ERROR: Practice SetCursorButton1 CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeCursor2CallRvas,kPracticeCursor2CallBytes,2,tCursor2,"ERROR: Practice SetCursorButton2 CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeCursor3CallRvas,kPracticeCursor3CallBytes,2,tCursor3,"ERROR: Practice SetCursorButton3 CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeCursor4CallRvas,kPracticeCursor4CallBytes,1,tCursor4,"ERROR: Practice SetCursorButton4 CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeUpdate2CallRvas,kPracticeUpdate2CallBytes,4,tUpdate2,"ERROR: Practice UpdateButton2Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeUpdate2RateCallRvas,kPracticeUpdate2RateCallBytes,2,tUpdate2Rate,"ERROR: Practice UpdateButton2Rate CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeUpdate4CallRvas,kPracticeUpdate4CallBytes,2,tUpdate4,"ERROR: Practice UpdateButton4Data CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPracticeUpdate4RateCallRvas,kPracticeUpdate4RateCallBytes,1,tUpdate4Rate,"ERROR: Practice UpdateButton4Rate CALL mismatch.\r\n"))return FALSE;

    u8*relay=allocRelayPageNear(g_moduleBase+kPracticeCursor1CallRvas[0]);
    if(!relay){append("ERROR: Practice relay page allocation failed.\r\n");return FALSE;}

    u8*rAdd1=relay+0x000;
    u8*rAdd2=relay+0x020;
    u8*rAdd3=relay+0x040;
    u8*rAdd4=relay+0x060;
    u8*rClear1=relay+0x080;
    u8*rClear2=relay+0x0A0;
    u8*rClear3=relay+0x0C0;
    u8*rClear4=relay+0x0E0;
    u8*rCursor1=relay+0x100;
    u8*rCursor2=relay+0x120;
    u8*rCursor3=relay+0x140;
    u8*rCursor4=relay+0x160;
    u8*rUpdate2=relay+0x180;
    u8*rUpdate2Rate=relay+0x1A0;
    u8*rUpdate4=relay+0x1C0;
    u8*rUpdate4Rate=relay+0x1E0;

    emitAbsJump(rAdd1,(const void*)&practiceAdd1Tap);
    emitAbsJump(rAdd2,(const void*)&practiceAdd2Tap);
    emitAbsJump(rAdd3,(const void*)&practiceAdd3Tap);
    emitAbsJump(rAdd4,(const void*)&practiceAdd4Tap);
    emitAbsJump(rClear1,(const void*)&practiceClear1Tap);
    emitAbsJump(rClear2,(const void*)&practiceClear2Tap);
    emitAbsJump(rClear3,(const void*)&practiceClear3Tap);
    emitAbsJump(rClear4,(const void*)&practiceClear4Tap);
    emitAbsJump(rCursor1,(const void*)&practiceCursor1Tap);
    emitAbsJump(rCursor2,(const void*)&practiceCursor2Tap);
    emitAbsJump(rCursor3,(const void*)&practiceCursor3Tap);
    emitAbsJump(rCursor4,(const void*)&practiceCursor4Tap);
    emitAbsJump(rUpdate2,(const void*)&practiceUpdate2Tap);
    emitAbsJump(rUpdate2Rate,(const void*)&practiceUpdate2RateTap);
    emitAbsJump(rUpdate4,(const void*)&practiceUpdate4Tap);
    emitAbsJump(rUpdate4Rate,(const void*)&practiceUpdate4RateTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x220);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    // All Practice callsites are in the same Polaris code region; still verify rel32.
    const u8*relays[16]={rAdd1,rAdd2,rAdd3,rAdd4,rClear1,rClear2,rClear3,rClear4,rCursor1,rCursor2,rCursor3,rCursor4,rUpdate2,rUpdate2Rate,rUpdate4,rUpdate4Rate};
    const u64 firstSites[16]={
        kPracticeAdd1CallRvas[0],kPracticeAdd2CallRvas[0],kPracticeAdd3CallRvas[0],kPracticeAdd4CallRvas[0],
        kPracticeClear1CallRvas[0],kPracticeClear2CallRvas[0],kPracticeClear3CallRvas[0],kPracticeClear4CallRvas[0],
        kPracticeCursor1CallRvas[0],kPracticeCursor2CallRvas[0],kPracticeCursor3CallRvas[0],kPracticeCursor4CallRvas[0],
        kPracticeUpdate2CallRvas[0],kPracticeUpdate2RateCallRvas[0],kPracticeUpdate4CallRvas[0],kPracticeUpdate4RateCallRvas[0]
    };
    for(int i=0;i<16;i++)if(!rel32Fits(g_moduleBase+firstSites[i]+5,(u8*)relays[i])){
        append("ERROR: Practice relay outside rel32 range.\r\n");return FALSE;
    }

    g_practiceOrigAdd1=(PFN_PracticeAdd1)tAdd1;
    g_practiceOrigAdd2=(PFN_PracticeAdd2)tAdd2;
    g_practiceOrigAdd3=(PFN_PracticeAdd3)tAdd3;
    g_practiceOrigAdd4=(PFN_PracticeAdd4)tAdd4;
    g_practiceOrigClear1=(PFN_PracticeClear)tClear1;
    g_practiceOrigClear2=(PFN_PracticeClear)tClear2;
    g_practiceOrigClear3=(PFN_PracticeClear)tClear3;
    g_practiceOrigClear4=(PFN_PracticeClear)tClear4;
    g_practiceOrigCursor1=(PFN_PracticeCursor)tCursor1;
    g_practiceOrigCursor2=(PFN_PracticeCursor)tCursor2;
    g_practiceOrigCursor3=(PFN_PracticeCursor)tCursor3;
    g_practiceOrigCursor4=(PFN_PracticeCursor)tCursor4;
    g_practiceOrigUpdate2=(PFN_PracticeUpdateData)tUpdate2;
    g_practiceOrigUpdate2Rate=(PFN_PracticeUpdateRate)tUpdate2Rate;
    g_practiceOrigUpdate4=(PFN_PracticeUpdateData)tUpdate4;
    g_practiceOrigUpdate4Rate=(PFN_PracticeUpdateRate)tUpdate4Rate;

    if(!patchPracticeCallGroup(kPracticeAdd1CallRvas,2,rAdd1))return FALSE;
    if(!patchPracticeCallGroup(kPracticeAdd2CallRvas,2,rAdd2))return FALSE;
    if(!patchPracticeCallGroup(kPracticeAdd3CallRvas,4,rAdd3))return FALSE;
    if(!patchPracticeCallGroup(kPracticeAdd4CallRvas,2,rAdd4))return FALSE;
    if(!patchPracticeCallGroup(kPracticeClear1CallRvas,2,rClear1))return FALSE;
    if(!patchPracticeCallGroup(kPracticeClear2CallRvas,2,rClear2))return FALSE;
    if(!patchPracticeCallGroup(kPracticeClear3CallRvas,8,rClear3))return FALSE;
    if(!patchPracticeCallGroup(kPracticeClear4CallRvas,3,rClear4))return FALSE;
    if(!patchPracticeCallGroup(kPracticeCursor1CallRvas,2,rCursor1))return FALSE;
    if(!patchPracticeCallGroup(kPracticeCursor2CallRvas,2,rCursor2))return FALSE;
    if(!patchPracticeCallGroup(kPracticeCursor3CallRvas,2,rCursor3))return FALSE;
    if(!patchPracticeCallGroup(kPracticeCursor4CallRvas,1,rCursor4))return FALSE;
    if(!patchPracticeCallGroup(kPracticeUpdate2CallRvas,4,rUpdate2))return FALSE;
    if(!patchPracticeCallGroup(kPracticeUpdate2RateCallRvas,2,rUpdate2Rate))return FALSE;
    if(!patchPracticeCallGroup(kPracticeUpdate4CallRvas,2,rUpdate4))return FALSE;
    if(!patchPracticeCallGroup(kPracticeUpdate4RateCallRvas,1,rUpdate4Rate))return FALSE;

    append("Practice Menu exact Add/Clear/Cursor/Data/Rate event channel installed.\r\n");
    append("Practice Menu coverage: four layers + dynamic Button2/Button4 text/value/rate updates.\r\n");
    append("Practice runtime search/scanning: DISABLED.\r\n");
    return TRUE;
}

static BOOL installPolarisStageSelectNameEvent(){
    if(!g_moduleBase)return FALSE;
    u8*site=g_moduleBase+kStageSetCallRva;
    u8*target=g_moduleBase+kStageSetTrampolineRva;
    if(!verifyCall(site,kStageSetCallBytes,target)){
        append("ERROR: Stage Select _SetSelectedStageID callsite mismatch; Stage Select patch not applied.\r\n");
        return FALSE;
    }

    u8*relay=allocRelayPageNear(site);
    if(!relay){append("ERROR: Stage Select relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay,(const void*)&onSetSelectedStageIDTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x20);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);
    if(!rel32Fits(site+5,relay)){
        append("ERROR: Stage Select relay outside rel32 range.\r\n");return FALSE;
    }

    g_origSetSelectedStageID=(PFN_SetSelectedStageID)target;
    g_getStageNameTextId=(PFN_GetStageNameTextIdNative)(g_moduleBase+kGetStageNameTextIdNativeRva);
    g_unrealStringFree=(PFN_UnrealStringFree)(g_moduleBase+kUnrealStringFreeRva);
    if(!patchCall(site,relay)){
        append("ERROR: Stage Select exact CALL patch failed.\r\n");return FALSE;
    }
    append("Stage Select exact _SetSelectedStageID channel installed.\r\n");
    append("Stage Select coverage: highlighted stage name only.\r\n");
    return TRUE;
}

static BOOL installPolarisCharacterSelectRosterCapture(){
    if(!g_moduleBase)return FALSE;
    u8*site=g_moduleBase+kCharSetupPanelCallRva;
    u8*target=g_moduleBase+kCharSetupPanelRva;

    if(!verifyCall(site,kCharSetupPanelCallBytes,target)){
        append("ERROR: Character Select SetupPanel roster callsite mismatch; roster gate not applied.\r\n");
        return FALSE;
    }

    u8*relay=allocRelayPageNear(site);
    if(!relay){
        append("ERROR: Character Select roster relay allocation failed.\r\n");
        return FALSE;
    }

    emitCharRosterRelay(
        relay,
        (const void*)g_charSelectRosterSeen,
        (const void*)&g_charSelectRosterStarted,
        (const void*)target
    );
    FlushInstructionCache(GetCurrentProcess(),relay,0x60);
    DWORD oldRelay=0;
    VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(site+5,relay)){
        append("ERROR: Character Select roster relay outside rel32 range.\r\n");
        return FALSE;
    }

    if(!patchCall(site,relay)){
        append("ERROR: Character Select SetupPanel roster CALL patch failed.\r\n");
        return FALSE;
    }

    append("Character Select exact playable-panel roster capture installed.\r\n");
    return TRUE;
}

static BOOL installPolarisCharacterSelectConfirmEvents(){
    if(!g_moduleBase)return FALSE;
    u8*site1=g_moduleBase+kSelected1PCallRva;
    u8*site2=g_moduleBase+kSelected2PCallRva;
    u8*target1=g_moduleBase+kOnSelected1PRva;
    u8*target2=g_moduleBase+kOnSelected2PRva;

    if(!verifyCall(site1,kSelected1PCallBytes,target1)){
        append("ERROR: Character Select OnSelected1P callsite mismatch; confirm filter not applied.\r\n");
        return FALSE;
    }
    if(!verifyCall(site2,kSelected2PCallBytes,target2)){
        append("ERROR: Character Select OnSelected2P callsite mismatch; confirm filter not applied.\r\n");
        return FALSE;
    }

    u8*relay=allocRelayPageNear(site1);
    if(!relay){append("ERROR: Character Select confirm relay allocation failed.\r\n");return FALSE;}
    u8*relay1=relay+0x00;
    u8*relay2=relay+0x20;
    emitAbsJump(relay1,(const void*)&onSelected1PTap);
    emitAbsJump(relay2,(const void*)&onSelected2PTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x40);
    DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(site1+5,relay1)||!rel32Fits(site2+5,relay2)){
        append("ERROR: Character Select confirm relay outside rel32 range.\r\n");return FALSE;
    }
    g_origSelected1P=(PFN_OnSelectedSide)target1;
    g_origSelected2P=(PFN_OnSelectedSide)target2;
    if(!patchCall(site1,relay1)||!patchCall(site2,relay2)){
        append("ERROR: Character Select confirm CALL patch failed.\r\n");return FALSE;
    }
    append("Character Select exact OnSelected1P/OnSelected2P confirmation guard installed.\r\n");
    return TRUE;
}

static BOOL installPolarisCharacterSelectNameEvent(){
    if(!g_moduleBase)return FALSE;
    u8*site=g_moduleBase+kCharacterNameCallRva;
    u8*target=g_moduleBase+kOnSetCurrentNameRva;

    if(!verifyCall(site,kCharacterNameCallBytes,target)){
        append("ERROR: Character Select OnSetCurrentName callsite mismatch; Character Select patch not applied.\r\n");
        return FALSE;
    }

    u8*relay=allocRelayPageNear(site);
    if(!relay){
        append("ERROR: Character Select relay allocation failed.\r\n");
        return FALSE;
    }
    // Exact game functions used by Character Select speech.
    g_origSetCurrentName=(PFN_OnSetCurrentName)target;
    g_getFighterNameTextId=(PFN_GetFighterNameTextIdNative)(g_moduleBase+kGetFighterNameTextIdNativeRva);
    g_unrealStringFree=(PFN_UnrealStringFree)(g_moduleBase+kUnrealStringFreeRva);

    // Exact Polaris behavior:
    // R14B==0 -> real highlight-change path -> original + NVDA.
    // R14B!=0 -> forced panel refresh -> original only, no NVDA.
    emitCharacterNameRelay(relay,(const void*)&onSetCurrentNameTap,(const void*)target);
    FlushInstructionCache(GetCurrentProcess(),relay,0x20);
    DWORD oldRelay=0;
    VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    if(!rel32Fits(site+5,relay)){
        append("ERROR: Character Select relay is outside rel32 range.\r\n");
        return FALSE;
    }

    if(!patchCall(site,relay)){
        append("ERROR: Character Select exact CALL patch failed.\r\n");
        return FALSE;
    }

    append("Character Select exact OnSetCurrentName channel installed; forced refresh speech filtered.\r\n");
    append("Character Select coverage: highlighted fighter name only.\r\n");
    return TRUE;
}

static BOOL installPolarisMenuEvents(){
    if(!g_moduleBase)return FALSE;

    u8*createTarget=g_moduleBase+kOnCreateMenusRva;
    u8*selectTarget=g_moduleBase+kOnSelectMenusRva;
    u8*createBannerTarget=g_moduleBase+kOnCreateBannerRva;
    u8*createShortcutTarget=g_moduleBase+kOnCreateShortcutRva;
    u8*createTabTarget=g_moduleBase+kOnCreateTabRva;
    u8*selectBannerTarget=g_moduleBase+kOnSelectBannerRva;
    u8*selectShortcutTarget=g_moduleBase+kOnSelectShortcutRva;
    u8*selectTabTarget=g_moduleBase+kOnSelectTabRva;

    u8*createSites[3];for(int i=0;i<3;i++)createSites[i]=g_moduleBase+kCreateCallRvas[i];
    u8*createBannerSites[4];for(int i=0;i<4;i++)createBannerSites[i]=g_moduleBase+kCreateBannerCallRvas[i];
    u8*createShortcutSites[7];for(int i=0;i<7;i++)createShortcutSites[i]=g_moduleBase+kCreateShortcutCallRvas[i];

    u8*selectSite=g_moduleBase+kSelectCallRva;
    u8*createTabSite=g_moduleBase+kCreateTabCallRva;
    u8*selectBannerSite=g_moduleBase+kSelectBannerCallRva;
    u8*selectShortcutSite=g_moduleBase+kSelectShortcutCallRva;
    u8*selectTabSite=g_moduleBase+kSelectTabCallRva;

    // Validate every exact CALL and its exact destination before changing one byte.
    for(int i=0;i<3;i++)if(!verifyCall(createSites[i],kCreateCallBytes[i],createTarget)){append("ERROR: OnCreateMenus callsite mismatch; no patch applied.\r\n");return FALSE;}
    if(!verifyCall(selectSite,kSelectCallBytes,selectTarget)){append("ERROR: OnSelectMenus callsite mismatch; no patch applied.\r\n");return FALSE;}
    for(int i=0;i<4;i++)if(!verifyCall(createBannerSites[i],kCreateBannerCallBytes[i],createBannerTarget)){append("ERROR: OnCreateBannerButton callsite mismatch; no patch applied.\r\n");return FALSE;}
    for(int i=0;i<7;i++)if(!verifyCall(createShortcutSites[i],kCreateShortcutCallBytes[i],createShortcutTarget)){append("ERROR: OnCreateShortcutButton callsite mismatch; no patch applied.\r\n");return FALSE;}
    if(!verifyCall(createTabSite,kCreateTabCallBytes,createTabTarget)){append("ERROR: OnCreateTabButton callsite mismatch; no patch applied.\r\n");return FALSE;}
    if(!verifyCall(selectBannerSite,kSelectBannerCallBytes,selectBannerTarget)){append("ERROR: OnSelectBannerButton callsite mismatch; no patch applied.\r\n");return FALSE;}
    if(!verifyCall(selectShortcutSite,kSelectShortcutCallBytes,selectShortcutTarget)){append("ERROR: OnSelectShortcutButton callsite mismatch; no patch applied.\r\n");return FALSE;}
    if(!verifyCall(selectTabSite,kSelectTabCallBytes,selectTabTarget)){append("ERROR: OnSelectTabButton callsite mismatch; no patch applied.\r\n");return FALSE;}

    u8*relay=allocRelayPageNear(createSites[0]);if(!relay){append("ERROR: near relay allocation failed.\r\n");return FALSE;}
    u8*createRelay=relay+0x00;
    u8*selectRelay=relay+0x20;
    u8*createBannerRelay=relay+0x40;
    u8*createShortcutRelay=relay+0x60;
    u8*createTabRelay=relay+0x80;
    u8*selectBannerRelay=relay+0xA0;
    u8*selectShortcutRelay=relay+0xC0;
    u8*selectTabRelay=relay+0xE0;

    emitAbsJump(createRelay,(const void*)&onCreateMenusTap);
    emitAbsJump(selectRelay,(const void*)&onSelectMenusTap);
    emitAbsJump(createBannerRelay,(const void*)&onCreateBannerTap);
    emitAbsJump(createShortcutRelay,(const void*)&onCreateShortcutTap);
    emitAbsJump(createTabRelay,(const void*)&onCreateTabTap);
    emitAbsJump(selectBannerRelay,(const void*)&onSelectBannerTap);
    emitAbsJump(selectShortcutRelay,(const void*)&onSelectShortcutTap);
    emitAbsJump(selectTabRelay,(const void*)&onSelectTabTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x100);DWORD oldRelay=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&oldRelay);

    // Ensure every site can reach its relay.
    for(int i=0;i<3;i++)if(!rel32Fits(createSites[i]+5,createRelay))return FALSE;
    if(!rel32Fits(selectSite+5,selectRelay))return FALSE;
    for(int i=0;i<4;i++)if(!rel32Fits(createBannerSites[i]+5,createBannerRelay))return FALSE;
    for(int i=0;i<7;i++)if(!rel32Fits(createShortcutSites[i]+5,createShortcutRelay))return FALSE;
    if(!rel32Fits(createTabSite+5,createTabRelay))return FALSE;
    if(!rel32Fits(selectBannerSite+5,selectBannerRelay))return FALSE;
    if(!rel32Fits(selectShortcutSite+5,selectShortcutRelay))return FALSE;
    if(!rel32Fits(selectTabSite+5,selectTabRelay))return FALSE;

    // Originals are exact generated thunks from the same verified Polaris build.
    g_origCreate=(PFN_OnCreateMenus)createTarget;
    g_origSelect=(PFN_OnSelectMenus)selectTarget;
    g_origCreateBanner=(PFN_OnCreateBanner)createBannerTarget;
    g_origCreateShortcut=(PFN_OnCreateShortcut)createShortcutTarget;
    g_origCreateTab=(PFN_OnCreateTab)createTabTarget;
    g_origSelectBanner=(PFN_OnSelectBanner)selectBannerTarget;
    g_origSelectShortcut=(PFN_OnSelectShortcut)selectShortcutTarget;
    g_origSelectTab=(PFN_OnSelectTab)selectTabTarget;

    // Patch only after all validations and range checks have passed.
    for(int i=0;i<3;i++)if(!patchCall(createSites[i],createRelay))return FALSE;
    if(!patchCall(selectSite,selectRelay))return FALSE;
    for(int i=0;i<4;i++)if(!patchCall(createBannerSites[i],createBannerRelay))return FALSE;
    for(int i=0;i<7;i++)if(!patchCall(createShortcutSites[i],createShortcutRelay))return FALSE;
    if(!patchCall(createTabSite,createTabRelay))return FALSE;
    if(!patchCall(selectBannerSite,selectBannerRelay))return FALSE;
    if(!patchCall(selectShortcutSite,selectShortcutRelay))return FALSE;
    if(!patchCall(selectTabSite,selectTabRelay))return FALSE;

    append("Polaris Main Menu exact-event channel installed.\r\n");
    append("Covered: menu rows + banners + shortcuts + tabs.\r\n");
    append("Runtime object/name/property scanning: DISABLED.\r\n");
    return TRUE;
}
static BOOL installPolarisPlayerInformationHeaderEvents(){
    if(!g_moduleBase)return FALSE;
    u8*tInit=g_moduleBase+kPIOnInitRva,*tSet=g_moduleBase+kPIOnSetRva,*tPower=g_moduleBase+kPIPreviewPowerRva;
    if(!verifyPracticeCallGroup(kPIOnInitCalls,kPIOnInitBytes,1,tInit,"ERROR: Player Information OnInit CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIOnSetCalls,kPIOnSetBytes,1,tSet,"ERROR: Player Information OnSet CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIPreviewPowerCalls,kPIPreviewPowerBytes,1,tPower,"ERROR: Player Information PreviewTekkenPower CALL mismatch.\r\n"))return FALSE;
    u8*relay=allocRelayPageNear(g_moduleBase+kPIOnInitCalls[0]);if(!relay){append("ERROR: Player Information header relay allocation failed.\r\n");return FALSE;}
    emitAbsJump(relay+0x00,(const void*)&piOnInitTap);emitAbsJump(relay+0x20,(const void*)&piOnSetTap);emitAbsJump(relay+0x40,(const void*)&piPreviewPowerTap);
    FlushInstructionCache(GetCurrentProcess(),relay,0x60);DWORD old=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old);
    const u64 sites[3]={kPIOnInitCalls[0],kPIOnSetCalls[0],kPIPreviewPowerCalls[0]};
    for(int i=0;i<3;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x20)){append("ERROR: Player Information header relay out of range.\r\n");return FALSE;}
    g_piOrigOnInit=(PFN_PIOnInit)tInit;g_piOrigOnSet=(PFN_PIOnSet)tSet;g_piOrigPreviewPower=(PFN_PIPreviewPower)tPower;
    for(int i=0;i<3;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x20))return FALSE;
    append("Player Information outer exact-text/Tekken-Power channel installed.\r\n");return TRUE;
}

static BOOL installPolarisPlayerInformationEvents(){
    if(!g_moduleBase)return FALSE;
    u8*tBattle=g_moduleBase+kPIBattleOnlineRva;
    u8*tOffline=g_moduleBase+kPICharaOfflineRva,*tOnline=g_moduleBase+kPICharaOnlineRva,*tRank=g_moduleBase+kPICharaRank2Rva;
    u8*tRate=g_moduleBase+kPICharaWinRateRva,*tOthers=g_moduleBase+kPIOthersRva,*tRecord=g_moduleBase+kPIPlayRecordDetailedRva;
    u8*tEval=g_moduleBase+kPIPlayStatsEvaluateRva,*tStats=g_moduleBase+kPIPlayStatsWinRva,*tStage=g_moduleBase+kPIStageWinRva;
    u8*tTabs=g_moduleBase+kPICreateTabRva,*tSelChara=g_moduleBase+kPISelectCharaRva,*tSelRate=g_moduleBase+kPISelectWinRateRva;
    u8*tSelTab=g_moduleBase+kPISelectTabRva;
    if(!verifyPracticeCallGroup(kPIBattleOnlineCalls,kPIBattleOnlineBytes,1,tBattle,"ERROR: Player Information BattleOnline CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPICharaOfflineCalls,kPICharaOfflineBytes,1,tOffline,"ERROR: Player Information CharaOffline CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPICharaOnlineCalls,kPICharaOnlineBytes,1,tOnline,"ERROR: Player Information CharaOnline CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPICharaRank2Calls,kPICharaRank2Bytes,1,tRank,"ERROR: Player Information CharaRank2 CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPICharaWinRateCalls,kPICharaWinRateBytes,1,tRate,"ERROR: Player Information CharaWinRate CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIOthersCalls,kPIOthersBytes,1,tOthers,"ERROR: Player Information Others CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIPlayRecordDetailedCalls,kPIPlayRecordDetailedBytes,1,tRecord,"ERROR: Player Information PlayRecord CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIPlayStatsEvaluateCalls,kPIPlayStatsEvaluateBytes,1,tEval,"ERROR: Player Information StatsEvaluate CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIPlayStatsWinCalls,kPIPlayStatsWinBytes,1,tStats,"ERROR: Player Information Stats CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPIStageWinCalls,kPIStageWinBytes,1,tStage,"ERROR: Player Information Stage CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPICreateTabCalls,kPICreateTabBytes,1,tTabs,"ERROR: Player Information CreateTab CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPISelectCharaCalls,kPISelectCharaBytes,1,tSelChara,"ERROR: Player Information SelectChara CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPISelectWinRateCalls,kPISelectWinRateBytes,1,tSelRate,"ERROR: Player Information SelectWinRate CALL mismatch.\r\n"))return FALSE;
    if(!verifyPracticeCallGroup(kPISelectTabCalls,kPISelectTabBytes,1,tSelTab,"ERROR: Player Information SelectTab CALL mismatch.\r\n"))return FALSE;
    u8*relay=allocRelayPageNear(g_moduleBase+kPICreateTabCalls[0]);if(!relay){append("ERROR: Player Information relay allocation failed.\r\n");return FALSE;}
    const void*taps[14]={(const void*)&piBattleOnlineTap,(const void*)&piCharaOfflineTap,(const void*)&piCharaOnlineTap,(const void*)&piCharaRank2Tap,(const void*)&piCharaWinRateTap,(const void*)&piOthersTap,(const void*)&piPlayRecordTap,(const void*)&piEvaluateTap,(const void*)&piStatsTap,(const void*)&piStageTap,(const void*)&piCreateTabTap,(const void*)&piSelectCharaTap,(const void*)&piSelectWinRateTap,(const void*)&piSelectTabTap};
    for(int i=0;i<14;i++)emitAbsJump(relay+i*0x20,taps[i]);FlushInstructionCache(GetCurrentProcess(),relay,0x1C0);DWORD old=0;VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old);
    const u64 sites[14]={kPIBattleOnlineCalls[0],kPICharaOfflineCalls[0],kPICharaOnlineCalls[0],kPICharaRank2Calls[0],kPICharaWinRateCalls[0],kPIOthersCalls[0],kPIPlayRecordDetailedCalls[0],kPIPlayStatsEvaluateCalls[0],kPIPlayStatsWinCalls[0],kPIStageWinCalls[0],kPICreateTabCalls[0],kPISelectCharaCalls[0],kPISelectWinRateCalls[0],kPISelectTabCalls[0]};
    for(int i=0;i<14;i++)if(!rel32Fits(g_moduleBase+sites[i]+5,relay+i*0x20)){append("ERROR: Player Information relay out of range.\r\n");return FALSE;}
    g_piOrigBattleOnline=(PFN_PIBattleOnline)tBattle;g_piOrigCharaOffline=(PFN_PICharaOffline)tOffline;g_piOrigCharaOnline=(PFN_PICharaOnline)tOnline;g_piOrigCharaRank2=(PFN_PICharaRank2)tRank;g_piOrigWinRate=(PFN_PICharaWinRate)tRate;g_piOrigOthers=(PFN_PIOthers)tOthers;g_piOrigRecord=(PFN_PIPlayRecordDetailed)tRecord;g_piOrigEvaluate=(PFN_PIPlayStatsEvaluate)tEval;g_piOrigStats=(PFN_PIPlayStatsWin)tStats;g_piOrigStage=(PFN_PIStageWin)tStage;g_piOrigCreateTab=(PFN_PICreateTab)tTabs;g_piOrigSelectChara=(PFN_PISelectChara)tSelChara;g_piOrigSelectWinRate=(PFN_PISelectWinRate)tSelRate;g_piOrigSelectTab=(PFN_PISelectTab)tSelTab;
    for(int i=0;i<14;i++)if(!patchCall(g_moduleBase+sites[i],relay+i*0x20))return FALSE;
    append("Player Information / Play Data exact-text channel installed.\r\n");
    append("Player Information: tabs, battle, character, win-rate, record, stats/evaluate and stage text covered.\r\n");
    append("Player Information chart-only int32 data and texture/object fields intentionally remain silent.\r\n");
    return TRUE;
}

#include "ArcadeQuestCompletion.h"
#include "ArcadeQuestTaskCompletion.h"
#include "ArcadeQuestDetail.h"
#include "ArcadeQuestPanel3Completion.h"
#include "ArcadeQuestTimerCompletion.h"
#include "ArcadeQuestCommandListCompletion.h"
#include "CommandListCompletion.h"
#include "CommandListHeadingCompletion.h"
#include "MainMenuNewsCompletion.h"
#include "GlobalNativeSpeechCompletion.h"
#include "GlobalActionTextCompletion.h"
#include "ComboChallengeCompletion.h"
#include "ComboChallengeExactStepCompletion.h"
#include "CommandListHelpCompletion.h"
#include "PracticeCombatEventCompletion.h"
#include "StoryChapterCompletion.h"
#include "StoryChapterStartCompletion.h"
#include "TaskCompletionNotice.h"
#include "StoryMessageNoticeCompletion.h"
#include "StoryMoviePlayerSubtitleCompletion.h"
#include "StorySteQteCompletion.h"
#include "StoryPostBattleCompletion.h"
#include "StoryFlowAuditCompletion.h"
#include "StoryTournamentCompletion.h"
#include "ExtendedText.h"
#include "ValueDialog.h"
#include "OnlineCompletion.h"
#include "OnlineStructuredTextCompletion.h"
#include "ReplayCompletion.h"
#include "GalleryCompletion.h"
#include "JukeboxCompletion.h"
#include "StoreCompletion.h"
#include "OfflineCompletion.h"
#include "LoungeCompletion.h"
#include "RankingsCompletion.h"
#include "BattleResultCompletion.h"
#include "BattleHudCompletion.h"
#include "BattleRoundEventCompletion.h"
#include "CustomizationCompletion.h"
#include "CustomizationExactTextCompletion.h"
#include "PhotoModeCompletion.h"
#include "TekkenBallCompletion.h"
#include "GhostBattleCompletion.h"
#include "DownloadedGhostCompletion.h"
#include "GhostDownloadLibraryCompletion.h"
#include "GhostDownloadFocusCompletion.h"
#include "LoungeJoinRows.h"
#include "LobbyRegionCompletion.h"
#include "SessionSearchCompletion.h"
#include "LobbySalonCompletion.h"
#include "LoungeJoinTabs.h"
#include "SessionMenuFocusCompletion.h"
#include "ProfileActionCompletion.h"
#include "ProfileGhostListCompletion.h"
#include "NativeTextBlockReader.h"
#include "CommunitySearchCompletion.h"
#include "RoomChatHistoryCompletion.h"
#include "NextOpponentCompletion.h"
#include "PauseMenuCompletion.h"
#include "LobbyPauseTabsCompletion.h"
#include "LobbyHelpCompletion.h"
#include "LobbyPauseRowsCompletion.h"
#include "CustomizationFocus.h"

static void processSpeech(){
    // The game's own native StopSpeaking event is a stronger signal than any
    // pending accessibility utterance. Consume it before draining text queues.
    if(globalNativeStopDrain())return;
    WCHAR local[8192];local[0]=0;
    BOOL legacyReady=takeSpeech(local,8192);
    extendedDrain(local,8192,legacyReady);
    storyChapterStartDrain(local,8192);
    storySTEQteDrain(local,8192);
    arcadeQuestTaskDrain(local,8192);
    arcadeQuestCommandListDrain(local,8192);
    commandListCompletionDrain(local,8192);
    commandListHeadingDrain(local,8192);
    comboChallengeCompletionDrain(local,8192);
    commandListHelpCompletionDrain(local,8192);
    practiceCombatEventDrain(local,8192);
    // v1.8.72: after native StopSpeaking, consume stale per-module payloads
    // for a short fence instead of allowing them to restart speech one cycle later.
    if(globalNativeStopFenceDrain(local,8192,legacyReady))return;
    customizationExactTextCompletionDrain(local,8192);
    customizationTextCompletionDrain(local,8192);
    downloadedGhostDrain(local,8192);
    nextOpponentDrain(local,8192);
    lobbyRegionDrain(local,8192);
    lobbySalonDrain(local,8192);
    sessionSearchDrain(local,8192);
    loungeJoinTabsDrain(local,8192);
    loungeJoinRowsDrain(local,8192);
    // These screen-entry channels deliberately settle past the native Stop
    // fence, so opening Downloaded Ghosts cannot erase their first speech.
    ghostBattleDrain(local,8192);
    offlineGhostInfoDrain(local,8192);
    const BOOL optionsFocused=optionsFocusDrain(local,8192);
    sessionMenuFocusDrain(local,8192);
    rankDrain(local,8192);
    pauseMenuDrain(local,8192);
    // A tab switch can also select its first item in the same frame.
    // Wait for both short settle timers so NVDA does not cancel the title.
    lobbyPauseSelectionDrain(local,8192);
    roomChatDrain(local,8192);
    communitySearchDrain(local,8192);
    if(local[0])globalNativeNoteSpecificSpeech(local);
    globalNativeSpeakDrain(local,8192);
    if(local[0]){
        const BOOL duplicate=hashW(local)==g_lastOutputHash;
        const BOOL delivered=outputReader(local);
        static u32 optionsOutputEvents=0;
        if(optionsFocused&&optionsOutputEvents++<32){logN("Options focused reader delivery=",delivered?1:0);logN("Options focused reader duplicate=",duplicate?1:0);}
    }
}

// -------------------------------------------------------------------------
// Exact build gate + worker
// -------------------------------------------------------------------------
static BOOL verifyBuild(){
    u8*base=(u8*)GetModuleHandleW(0);if(!base)return FALSE;i32 pe=0;if(!rd(base+0x3C,&pe)||pe<=0||pe>0x1000)return FALSE;
    u32 sig=0,ts=0,sz=0;if(!rd(base+pe,&sig)||sig!=0x00004550)return FALSE;if(!rd(base+pe+8,&ts)||!rd(base+pe+0x50,&sz))return FALSE;
    g_moduleBase=base;logHex("Main module base=",(u64)base);logHex("PE timestamp=",(u64)ts);logHex("SizeOfImage=",(u64)sz);
    if(ts!=kExpectedPeTimestamp||sz!=kExpectedSizeOfImage){append("ERROR: unsupported Polaris build; exact event callsites will not be patched.\r\n");return FALSE;}return TRUE;
}
static DWORD WINAPI readerThread(LPVOID){
    append("UIReader v1.8.106-preview Downloaded Ghost unique hook ownership, corrected native record ABI and settled speech.\r\n");
    if(!verifyBuild())return 10;
    if(!loadEmbeddedLocalization()){append("ERROR: localization data unavailable; event channel not installed.\r\n");return 11;}
    if(!installPolarisMenuEvents())return 12;
    if(!installMainMenuNewsCompletion())append("WARNING: Main Menu News exact-text channel unavailable; existing Main Menu remains active.\r\n");
    if(!installGlobalNativeSpeechCompletion())append("WARNING: Global native Speak fallback unavailable; all existing exact screen channels remain active.\r\n");
    if(!installGlobalActionTextCompletion())append("WARNING: Global Cancel/Confirm/Skip action text unavailable; existing channels remain active.\r\n");
    if(!installPolarisCharacterSelectConfirmEvents()){
        append("WARNING: Character Select confirmation guard unavailable; Main Menu remains active.\r\n");
    }
    if(!installPolarisCharacterSelectRosterCapture()){
        append("WARNING: Character Select playable-roster gate unavailable; name channel remains conservative.\r\n");
    }
    if(!installPolarisCharacterSelectNameEvent()){
        append("WARNING: Character Select channel unavailable; Main Menu remains active.\r\n");
    }
    if(!installPolarisStageSelectNameEvent()){
        append("WARNING: Stage Select channel unavailable; previous screens remain active.\r\n");
    }
    if(!installPolarisPracticeMenuEvents()){
        append("WARNING: Practice Menu channel unavailable; Main/Character/Stage remain active.\r\n");
    }
    if(!installPolarisOptionsEvents()){
        append("WARNING: Options channel unavailable; previous working screens remain active.\r\n");
    }
    if(!installPolarisOptionsHUDDirectTextEvents()){
        append("WARNING: Options HUD Area/Language/Title/Button channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisOptionsHUDStateEvents()){
        append("WARNING: Options HUD state channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisOptionsButtonMappingEvents()){
        append("WARNING: Options Button Mapping channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisOptionsControllerSettingEvents()){
        append("WARNING: Options Controller Setting channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisOptionsPlayerIDEvents()){
        append("WARNING: Options PlayerID channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisOptionsBNIDButtonTextEvent()){
        append("WARNING: Options BNID button-label channel unavailable; existing Options remain active.\r\n");
    }
    if(!installPolarisPlayerInformationHeaderEvents()){
        append("WARNING: Player Information outer channel unavailable; Play Data route will still be attempted.\r\n");
    }
    if(!installPolarisPlayerInformationEvents()){
        append("WARNING: Player Information channel unavailable; completed Main/Character/Stage/Practice/Options remain active.\r\n");
    }
    if(!installPolarisInformationBarEvents()){
        append("WARNING: Information Bar channel unavailable; all earlier UI channels remain active.\r\n");
    }
    if(!installPolarisV1815DirectTextEvents()){
        append("WARNING: v1.8.15 dialog/error/announce/selected-item channel unavailable; earlier UI channels remain active.\r\n");
    }
    if(!installExtendedText())append("WARNING: extended text unavailable; earlier channels remain active.\r\n");
    if(!installValueDialog())append("WARNING: SelectValueDialog channel unavailable.\r\n");
    if(!installOnlineCompletion())append("WARNING: Online completion channel unavailable; existing Online text/value channels remain active.\r\n");
    if(!installOnlineStructuredTextCompletion())append("WARNING: Online structured host/session/player/profile text unavailable; existing Online channels remain active.\r\n");
    if(!installReplayCompletion())append("WARNING: Replay completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installGalleryCompletion())append("WARNING: Gallery completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installJukeboxCompletion())append("WARNING: Jukebox exact series/BGM text unavailable; earlier completed screens remain active.\r\n");
    if(!installStoreCompletion())append("WARNING: Store completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installOfflineCompletion())append("WARNING: Offline / Single Player completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installLoungeCompletion())append("WARNING: Tekken Fight Lounge / Community completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installArcadeQuestCompletion())append("WARNING: Arcade Quest / TAMTalk completion unavailable; Main Menu and Fight Lounge remain active.\r\n");
    if(!installArcadeQuestTaskCompletion())append("WARNING: Arcade Quest TAMTask/TAMTaskList completion unavailable; TAMTalk and earlier screens remain active.\r\n");
    if(!installArcadeQuestDetail())append("WARNING: Arcade Quest detail channel unavailable.\r\n");
    if(!installArcadeQuestPanel3Completion())append("WARNING: Arcade Quest TAM third-panel channel unavailable; earlier Arcade Quest channels remain active.\r\n");
    if(!installArcadeQuestTimerCompletion())append("WARNING: Arcade Quest TAM timed-task timer channel unavailable; earlier Arcade Quest channels remain active.\r\n");
    if(!installArcadeQuestCommandListCompletion())append("WARNING: Arcade Quest TAM command-list text channel unavailable; earlier Arcade Quest channels remain active.\r\n");
    if(!installCommandListCompletion())append("WARNING: Command List / Move List current-detail channel unavailable; earlier completed screens remain active.\r\n");
    if(!installCommandListHeadingCompletion())append("WARNING: Command List heading channel unavailable; v1.8.54 current-move reading remains active.\r\n");
    if(!installComboChallengeCompletion())append("WARNING: Combo Challenge exact-text channel unavailable; Command List and earlier screens remain active.\r\n");
    if(!installComboChallengeExactStepCompletion())append("WARNING: Combo Challenge exact indexed current step unavailable; existing challenge text remains active.\r\n");
    if(!installCommandListHelpCompletion())append("WARNING: Command List Help / Tips exact-text channel unavailable; Combo Challenge and earlier screens remain active.\r\n");
    if(!installPracticeCombatEventCompletion())append("WARNING: Practice Combat Event feedback unavailable; Practice menus and Command List remain active.\r\n");
    if(!installTaskNotice())append("WARNING: Task completion notice unavailable.\r\n");
    if(!installRankingsCompletion())append("WARNING: Rankings / Leaderboards completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installBattleResultCompletion())append("WARNING: Battle Result / Post-Fight completion channel unavailable; earlier completed screens remain active.\r\n");
    if(!installBattleHudCompletion())append("WARNING: Battle HUD version-info exact-text channel unavailable; earlier battle/online channels remain active.\r\n");
    if(!installBattleRoundEventCompletion())append("WARNING: Battle Round/KO/Time Up/Heat/Rage events unavailable; existing battle channels remain active.\r\n");
    if(!installCustomizationTextCompletion())append("WARNING: Character Customization text completion unavailable; existing item-comment/caution channels remain active.\r\n");
    if(!installCustomizationExactTextCompletion())append("WARNING: Character Customization Menu2/Menu3 exact names unavailable; earlier customization channels remain active.\r\n");
    if(!installPhotoModeCompletion())append("WARNING: Photo Mode completion unavailable; earlier completed screens remain active.\r\n");
    if(!installTekkenBallCompletion())append("WARNING: Tekken Ball completion unavailable; earlier completed screens remain active.\r\n");
    if(!installGhostBattleCompletion())append("WARNING: Ghost Battle completion unavailable; existing Ghost player-info text remains active.\r\n");
    if(!installDownloadedGhostCompletion())append("WARNING: Downloaded Ghost list completion unavailable; other Ghost channels remain active.\r\n");
    if(!installGhostDownloadLibraryCompletion())append("WARNING: Ghost Download Blueprint library trace unavailable.\r\n");
    if(!installProfileActionCompletion())append("WARNING: Player profile dialog actions unavailable.\r\n");
    if(!installSessionSearchCompletion())append("WARNING: Session search selected-result text unavailable.\r\n");
    if(!installLoungeJoinTabs())append("WARNING: Friends/rivals/followers lounge labels unavailable.\r\n");
    if(!installProfileGhostListCompletion())append("WARNING: Player profile ghost name/character channel unavailable.\r\n");
    if(!installGhostDownloadFocusCompletion())append("WARNING: Ghost Download selected-row focus unavailable.\r\n");
    if(!installStoryChapterCompletion())append("WARNING: Story Chapter Select completion unavailable; existing Story exact-text channels remain active.\r\n");
    if(!installStoryMessageNoticeCompletion())append("WARNING: Story Message/Notice completion unavailable; previous Story channels remain active.\r\n");
    if(!installPauseMenuCompletion())append("WARNING: Pause menu reader could not initialize.\r\n");
    if(!installLobbyPauseTabsCompletion())append("WARNING: Lobby pause tabs reader could not initialize.\r\n");
    if(!installLobbyPauseRowsCompletion())append("WARNING: Lobby shortcut and map reader could not initialize.\r\n");
    if(!installNativeTextBlockReader())append("WARNING: Native displayed-text reader unavailable.\r\n");
    if(!installLobbyHelpCompletion())append("WARNING: Lobby help unavailable.\r\n");
    if(!installCommunitySearchCompletion())append("WARNING: Community player search reader could not initialize.\r\n");
    if(!installRoomChatHistoryCompletion())append("WARNING: Room chat history reader could not initialize.\r\n");
    if(!installStoryMoviePlayerSubtitleCompletion())append("WARNING: Story MoviePlayer subtitle completion unavailable; previous Story channels remain active.\r\n");
    if(!installStorySTEQteCompletion())append("WARNING: Story STE/QTE completion unavailable; previous Story channels remain active.\r\n");
    if(!installStoryPostBattleCompletion())append("WARNING: Story Post-Battle completion unavailable; previous Story channels remain active.\r\n");
    if(!installStoryFlowAuditCompletion())append("WARNING: Story flow-audit Pre-Battle/HUD completion unavailable; previous Story channels remain active.\r\n");
    if(!installStoryTournamentCompletion())append("WARNING: Story Tournament completion unavailable; existing tournament exact-text routes remain active.\r\n");
    initReader();
    for(;;){
        __try{
            if(g_postConfirmGuardTicks>0){
                g_postConfirmGuardTicks--;
                if(g_postConfirmGuardTicks==0)g_postConfirmSide=-1;
            }
            processSpeech();
        }__except(1){append("SEH: speech consumer skipped one cycle.\r\n");}
        Sleep(15);
    }
}

extern "C" void WINAPI Tekken8UIReader_SetModule(HMODULE self){g_self=self;}
extern "C" DWORD WINAPI Tekken8UIReader_GetVersion(LPVOID){return 18106U;}
extern "C" DWORD WINAPI Tekken8UIReader_Start(LPVOID hostPtr){
    UIReaderHostV169*host=(UIReaderHostV169*)hostPtr;
    if(host&&host->size>=sizeof(UIReaderHostV162)){
        g_hostTest=host->test;g_hostSpeak=host->speak;g_hostLog=host->log;
        if(host->size>=sizeof(UIReaderHostV169))g_hostCancel=host->cancel;
    }
    append("Tekken8UIReader v1.8.106-preview configured: battle round events and exact indexed Combo Challenge step plus all v1.8.76 channels. In-game verification pending.\r\n");return 0;
}
extern "C" DWORD WINAPI Tekken8UIReader_Run(LPVOID){
    __try{return readerThread(0);}__except(1){append("SEH: exact-event reader stopped after a guarded exception.\r\n");return 99;}
}
