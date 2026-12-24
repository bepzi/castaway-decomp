#ifndef COMMON_ENGINE_PS2_E_PS2KEYBOARDLAYOUTS_H
#define COMMON_ENGINE_PS2_E_PS2KEYBOARDLAYOUTS_H

enum EPs2KeyCode
{
    kKeyA = 4,
    kKeyB,
    kKeyC,
    kKeyD,
    kKeyE,
    kKeyF,
    kKeyG,
    kKeyH,
    kKeyI,
    kKeyJ,
    kKeyK,
    kKeyL,
    kKeyM,
    kKeyN,
    kKeyO,
    kKeyP,
    kKeyQ,
    kKeyR,
    kKeyS,
    kKeyT,
    kKeyU,
    kKeyV,
    kKeyW,
    kKeyX,
    kKeyY,
    kKeyZ,
    kKey1,
    kKey2,
    kKey3,
    kKey4,
    kKey5,
    kKey6,
    kKey7,
    kKey8,
    kKey9,
    kKey0,
    kKeyEnter,
    kKeyEscape,
    kKeyBackspace,
    kKeyTab,
    kKeySpace,
    kKeyMinus,
    kKeyEquals,
    kKeyLeftBracket,
    kKeyRightBracket,
    kKeyBackslash,
    kKeySemicolon = 51,
    kKeyApostrophe,
    kKeyGrave,
    kKeyComma,
    kKeyPeriod,
    kKeySlash,
    kKeyCapsLock,
    kKeyF1,
    kKeyF2,
    kKeyF3,
    kKeyF4,
    kKeyF5,
    kKeyF6,
    kKeyF7,
    kKeyF8,
    kKeyF9,
    kKeyF10,
    kKeyF11,
    kKeyF12,
    kKeyPrintScreen,
    kKeyScrollLock,
    kKeyPause,
    kKeyInsert,
    kKeyHome,
    kKeyPageUp,
    kKeyDelete,
    kKeyEnd,
    kKeyPageDown,
    kKeyRight,
    kKeyLeft,
    kKeyDown,
    kKeyUp,
    kKeyNumLock,
    kKeypadDivide,
    kKeypadMultiply,
    kKeypadMinus,
    kKeypadPlus,
    kKeypadEnter,
    kKeypad1,
    kKeypad2,
    kKeypad3,
    kKeypad4,
    kKeypad5,
    kKeypad6,
    kKeypad7,
    kKeypad8,
    kKeypad9,
    kKeypad0,
    kKeypadPeriod,
    kKeyMenu = 101,
    kNumKeys
};

enum EPs2SpecialCharacter
{
    kCharNumLock = 0xE010,
    kCharScrollLock,
    kCharMenu,
    kCharPause,
    kCharCapsLock,
    kCharPageUp = 0xE021,
    kCharPageDown,
    kCharEnd,
    kCharHome,
    kCharLeft,
    kCharUp,
    kCharRight,
    kCharDown,
    kCharPrintScreen = 0xE02A,
    kCharInsert = 0xE02D,
    kCharDelete,
    kCharF1 = 0xE070,
    kCharF2,
    kCharF3,
    kCharF4,
    kCharF5,
    kCharF6,
    kCharF7,
    kCharF8,
    kCharF9,
    kCharF10,
    kCharF11,
    kCharF12
};

enum EPs2KeyState
{
    kStateNormal = 0,
    kStateShift,
    kStateControl,
    kStateAlt,
    kStateAltShift,
    kStateCapsLock,
    kStateCapsLockShift,
    kStateCapsLockAlt,
    kStateCapsLockAltShift,
    kNumKeyStates
};

struct EPs2Key
{
    int keyCode;
    unsigned short characters[kNumKeyStates];
};

struct EPs2KeyboardLayout
{
    int numKeys;
    EPs2Key* pKeys;
};

enum EPs2KeyboardLayoutType
{
    kLayoutEnglishUS = 0,
    kLayoutDanish,
    kLayoutFrenchCanadian,
    kLayoutFrench,
    kLayoutGerman,
    kLayoutIcelandic,
    kLayoutItalian,
    kLayoutJapanese,
    kLayoutNorwegian,
    kLayoutSpanish,
    kLayoutSwedish,
    kLayoutEnglishUK,
    kLayoutEnglishInternational,
    kNumLayouts
};

#endif
