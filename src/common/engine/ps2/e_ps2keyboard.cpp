#include "common/engine/ps2/e_ps2keyboard.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2keyboardlayouts.h"
#include <eekernel.h>
#include <string.h>

static const unsigned int kKeyboardRpcId = 0x80000211;
static const unsigned int kKeyboardRpcRead = 1;
static const int kSendBufferSize = 32;
static const int kReceiveBufferSize = 128;
static const int kReadSize = 32;
static const int kBufferAlignment = 64;
static const unsigned int kBindRetryDelay = 0x10000;

static const int kModifierControl = (1 << 0) | (1 << 4);
static const int kModifierShift = (1 << 1) | (1 << 5);
static const int kModifierAlt = (1 << 2) | (1 << 6);
static const int kToggleNumLock = 1 << 0;
static const int kToggleCapsLock = 1 << 1;

EKeyboard* _pKeyboard = NULL;
EPs2Keyboard _ps2Keyboard;

#define SAME_CHARACTER(c) { c, c, c, c, c, c, c, c, c }
#define NUM_KEYS(keys) (sizeof(keys) / sizeof(keys[0]))

static EPs2Key s_keysEnglishUS[] = {
    { kKeyA, { 'a', 'A', 0x01, ' ', 0, 'A', 'a', ' ', 0 } },
    { kKeyB, { 'b', 'B', 0x02, ' ', 0, 'B', 'b', ' ', 0 } },
    { kKeyC, { 'c', 'C', 0x03, ' ', 0, 'C', 'c', ' ', 0 } },
    { kKeyD, { 'd', 'D', 0x04, ' ', 0, 'D', 'd', ' ', 0 } },
    { kKeyE, { 'e', 'E', 0x05, ' ', 0, 'E', 'e', ' ', 0 } },
    { kKeyF, { 'f', 'F', 0x06, ' ', 0, 'F', 'f', ' ', 0 } },
    { kKeyG, { 'g', 'G', 0x07, ' ', 0, 'G', 'g', ' ', 0 } },
    { kKeyH, { 'h', 'H', 0x08, ' ', 0, 'H', 'h', ' ', 0 } },
    { kKeyI, { 'i', 'I', 0x09, ' ', 0, 'I', 'i', ' ', 0 } },
    { kKeyJ, { 'j', 'J', 0x0A, ' ', 0, 'J', 'j', ' ', 0 } },
    { kKeyK, { 'k', 'K', 0x0B, ' ', 0, 'K', 'k', ' ', 0 } },
    { kKeyL, { 'l', 'L', 0x0C, ' ', 0, 'L', 'l', ' ', 0 } },
    { kKeyM, { 'm', 'M', 0x0D, ' ', 0, 'M', 'm', ' ', 0 } },
    { kKeyN, { 'n', 'N', 0x0E, ' ', 0, 'N', 'n', ' ', 0 } },
    { kKeyO, { 'o', 'O', 0x0F, ' ', 0, 'O', 'o', ' ', 0 } },
    { kKeyP, { 'p', 'P', 0x10, ' ', 0, 'P', 'p', ' ', 0 } },
    { kKeyQ, { 'q', 'Q', 0x11, ' ', 0, 'Q', 'q', ' ', 0 } },
    { kKeyR, { 'r', 'R', 0x12, ' ', 0, 'R', 'r', ' ', 0 } },
    { kKeyS, { 's', 'S', 0x13, ' ', 0, 'S', 's', ' ', 0 } },
    { kKeyT, { 't', 'T', 0x14, ' ', 0, 'T', 't', ' ', 0 } },
    { kKeyU, { 'u', 'U', 0x15, ' ', 0, 'U', 'u', ' ', 0 } },
    { kKeyV, { 'v', 'V', 0x16, ' ', 0, 'V', 'v', ' ', 0 } },
    { kKeyW, { 'w', 'W', 0x17, ' ', 0, 'W', 'w', ' ', 0 } },
    { kKeyX, { 'x', 'X', 0x18, ' ', 0, 'X', 'x', ' ', 0 } },
    { kKeyY, { 'y', 'Y', 0x19, ' ', 0, 'Y', 'y', ' ', 0 } },
    { kKeyZ, { 'z', 'Z', 0x1A, ' ', 0, 'Z', 'z', ' ', 0 } },
    { kKey1, { '1', '!', 0, ' ', 0, '1', '!', ' ', 0 } },
    { kKey2, { '2', '@', 0, ' ', 0, '2', '@', ' ', 0 } },
    { kKey3, { '3', '#', 0, ' ', 0, '3', '#', ' ', 0 } },
    { kKey4, { '4', '$', 0, ' ', 0, '4', '$', ' ', 0 } },
    { kKey5, { '5', '%', 0, ' ', 0, '5', '%', ' ', 0 } },
    { kKey6, { '6', '^', 0x1E, ' ', 0, '6', '^', ' ', 0 } },
    { kKey7, { '7', '&', 0, ' ', 0, '7', '&', ' ', 0 } },
    { kKey8, { '8', '*', 0, ' ', 0, '8', '*', ' ', 0 } },
    { kKey9, { '9', '(', 0, ' ', 0, '9', '(', ' ', 0 } },
    { kKey0, { '0', ')', 0, ' ', 0, '0', ')', ' ', 0 } },
    { kKeyEnter, SAME_CHARACTER('\r') },
    { kKeyEscape, SAME_CHARACTER(0x1B) },
    { kKeyBackspace, { '\b', '\b', kCharDelete, '\b', '\b', '\b', '\b', '\b', '\b' } },
    { kKeyTab, SAME_CHARACTER('\t') },
    { kKeySpace, { ' ', ' ', 0, ' ', ' ', ' ', ' ', ' ', ' ' } },
    { kKeyMinus, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
    { kKeyEquals, { '=', '+', 0, ' ', 0, '=', '+', ' ', 0 } },
    { kKeyLeftBracket, { '[', '{', 0x1B, ' ', 0, '[', '{', ' ', 0 } },
    { kKeyRightBracket, { ']', '}', 0x1D, ' ', 0, ']', '}', ' ', 0 } },
    { kKeyBackslash, { '\\', '|', 0x1C, ' ', 0, '\\', '|', ' ', 0 } },
    { kKeySemicolon, { ';', ':', 0, ' ', 0, ';', ':', ' ', 0 } },
    { kKeyApostrophe, { '\'', '"', 0, ' ', 0, '\'', '"', ' ', 0 } },
    { kKeyGrave, { '`', '~', 0, ' ', 0, '`', '~', ' ', 0 } },
    { kKeyComma, { ',', '<', 0, ' ', 0, ',', '<', ' ', 0 } },
    { kKeyPeriod, { '.', '>', 0, ' ', 0, '.', '>', ' ', 0 } },
    { kKeySlash, { '/', '?', 0, ' ', 0, '/', '?', ' ', 0 } },
    { kKeyCapsLock, SAME_CHARACTER(kCharCapsLock) },
    { kKeyF1, SAME_CHARACTER(kCharF1) },
    { kKeyF2, SAME_CHARACTER(kCharF2) },
    { kKeyF3, SAME_CHARACTER(kCharF3) },
    { kKeyF4, SAME_CHARACTER(kCharF4) },
    { kKeyF5, SAME_CHARACTER(kCharF5) },
    { kKeyF6, SAME_CHARACTER(kCharF6) },
    { kKeyF7, SAME_CHARACTER(kCharF7) },
    { kKeyF8, SAME_CHARACTER(kCharF8) },
    { kKeyF9, SAME_CHARACTER(kCharF9) },
    { kKeyF10, SAME_CHARACTER(kCharF10) },
    { kKeyF11, SAME_CHARACTER(kCharF11) },
    { kKeyF12, SAME_CHARACTER(kCharF12) },
    { kKeyPrintScreen, SAME_CHARACTER(kCharPrintScreen) },
    { kKeyScrollLock, SAME_CHARACTER(kCharScrollLock) },
    { kKeyPause, SAME_CHARACTER(kCharPause) },
    { kKeyInsert, SAME_CHARACTER(kCharInsert) },
    { kKeyHome, SAME_CHARACTER(kCharHome) },
    { kKeyPageUp, SAME_CHARACTER(kCharPageUp) },
    { kKeyDelete, SAME_CHARACTER(kCharDelete) },
    { kKeyEnd, SAME_CHARACTER(kCharEnd) },
    { kKeyPageDown, SAME_CHARACTER(kCharPageDown) },
    { kKeyRight, SAME_CHARACTER(kCharRight) },
    { kKeyLeft, SAME_CHARACTER(kCharLeft) },
    { kKeyDown, SAME_CHARACTER(kCharDown) },
    { kKeyUp, SAME_CHARACTER(kCharUp) },
    { kKeyNumLock, SAME_CHARACTER(kCharNumLock) },
    { kKeypadDivide, SAME_CHARACTER('/') },
    { kKeypadMultiply, SAME_CHARACTER('*') },
    { kKeypadMinus, SAME_CHARACTER('-') },
    { kKeypadPlus, SAME_CHARACTER('+') },
    { kKeypadEnter, SAME_CHARACTER('\r') },
    { kKeypad1, { kCharEnd, '1', kCharEnd, kCharEnd, kCharEnd, kCharEnd, kCharEnd, kCharEnd, kCharEnd } },
    { kKeypad2, { kCharDown, '2', kCharDown, kCharDown, kCharDown, kCharDown, kCharDown, kCharDown, kCharDown } },
    { kKeypad3,
      { kCharPageDown, '3', kCharPageDown, kCharPageDown, kCharPageDown, kCharPageDown, kCharPageDown, kCharPageDown,
        kCharPageDown } },
    { kKeypad4, { kCharLeft, '4', kCharLeft, kCharLeft, kCharLeft, kCharLeft, kCharLeft, kCharLeft, kCharLeft } },
    { kKeypad5, { 0, '5', 0, 0, 0, 0, 0, 0, 0 } },
    { kKeypad6,
      { kCharRight, '6', kCharRight, kCharRight, kCharRight, kCharRight, kCharRight, kCharRight, kCharRight } },
    { kKeypad7, { kCharHome, '7', kCharHome, kCharHome, kCharHome, kCharHome, kCharHome, kCharHome, kCharHome } },
    { kKeypad8, { kCharUp, '8', kCharUp, kCharUp, kCharUp, kCharUp, kCharUp, kCharUp, kCharUp } },
    { kKeypad9,
      { kCharPageUp, '9', kCharPageUp, kCharPageUp, kCharPageUp, kCharPageUp, kCharPageUp, kCharPageUp, kCharPageUp } },
    { kKeypad0,
      { kCharInsert, '0', kCharInsert, kCharInsert, kCharInsert, kCharInsert, kCharInsert, kCharInsert, kCharInsert } },
    { kKeypadPeriod,
      { kCharDelete, '.', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
    { kKeyMenu, SAME_CHARACTER(kCharMenu) },
};

static EPs2Key s_keysDanish[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKeyQ, { 'q', 'Q', 0x11, '@', 0, 'Q', 'q', '@', 0 } },
    { kKey2, { '2', '"', 0, '@', 0, '2', '"', '@', 0 } },
    { kKey3, { '3', '#', 0, 0xA3, 0, '3', '#', 0xA3, 0 } },
    { kKey4, { '4', 0xA4, 0, '$', 0, '4', 0xA4, '$', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '7', '/', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '8', '(', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, '9', ')', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '0', '=', '}', 0 } },
    { kKeyMinus, { '+', '?', 0, ' ', 0, '+', '?', ' ', 0 } },
    { kKeyEquals, { 0xB4, '`', 0, '|', 0, 0xB4, '`', '|', 0 } },
    { kKeyLeftBracket, { 0xE5, 0xC5, 0x1B, ' ', 0, 0xC5, 0xE5, ' ', 0 } },
    { kKeyRightBracket, { 0xA8, '^', 0x1D, '~', 0, 0xA8, '^', '~', 0 } },
    { kKeyBackslash, { '\'', '*', 0, ' ', 0, '\'', '*', ' ', 0 } },
    { kKeySemicolon, { 0xE6, 0xC6, 0, ' ', 0, 0xC6, 0xE6, ' ', 0 } },
    { kKeyApostrophe, { 0xF8, 0xD8, 0, ' ', 0, 0xD8, 0xF8, ' ', 0 } },
    { kKeyGrave, { 0xBD, 0xA7, 0, ' ', 0, 0xBD, 0xA7, ' ', 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysFrenchCanadian[] = {
    { kKeyC, { 'c', 'C', 0x03, 0xA2, 0, 'C', 'c', 0xA2, 0 } },
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKeyR, { 'r', 'R', 0x12, 0xB6, 0, 'R', 'r', 0xB6, 0 } },
    { kKeyS, { 's', 'S', 0x13, 0xDF, 0, 'S', 's', 0xDF, 0 } },
    { kKeyX, { 'x', 'X', 0x18, 0xBB, 0, 'X', 'x', 0xBB, 0 } },
    { kKeyZ, { 'z', 'Z', 0x1A, 0xAB, 0, 'Z', 'z', 0xAB, 0 } },
    { kKey1, { '1', '!', 0, 0xB9, 0, '1', '!', 0xB9, 0 } },
    { kKey2, { '2', '"', 0, 0xB2, 0, '2', '"', 0xB2, 0 } },
    { kKey3, { '3', '#', 0, 0xB3, 0, '3', '#', 0xB3, 0 } },
    { kKey4, { '4', '$', 0, 0xBC, 0, '4', '$', 0xBC, 0 } },
    { kKey5, { '5', '%', 0, 0xBD, 0, '5', '%', 0xBD, 0 } },
    { kKey6, { '6', '&', 0, 0xBE, 0, '6', '&', 0xBE, 0 } },
    { kKey7, { '7', '_', 0, 0xA3, 0, '7', '_', 0xA3, 0 } },
    { kKey8, { '8', '(', 0, '{', 0, '8', '(', '{', 0 } },
    { kKey9, { '9', ')', 0, '}', 0, '9', ')', '}', 0 } },
    { kKey0, { '0', '\'', 0, ' ', 0, '0', '\'', ' ', 0 } },
    { kKeyMinus, { '/', '?', 0x1C, '\\', 0, '/', '?', '\\', 0 } },
    { kKeyEquals, { 0xB0, '~', 0x1D, 0xE7, 0xC7, 0xB0, '~', 0xC7, 0xE7 } },
    { kKeyLeftBracket, { 0xA8, '^', 0, ' ', 0, 0xA8, '^', ' ', 0 } },
    { kKeyRightBracket, { '*', '|', 0, ' ', 0, '*', '|', ' ', 0 } },
    { kKeyBackslash, { '<', '>', 0, ' ', 0, '<', '>', ' ', 0 } },
    { kKeySemicolon, { '+', 0xB1, 0, ' ', 0, '+', 0xB1, ' ', 0 } },
    { kKeyApostrophe, { 0xB4, '`', 0, ' ', 0, 0xB4, '`', ' ', 0 } },
    { kKeyGrave, { '@', 0xA7, 0, 0xAC, 0, '@', 0xA7, 0xAC, 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, 0xB7, 0, '.', ':', 0xB7, 0 } },
    { kKeySlash, { '-', '=', 0x1F, ' ', 0, '-', '=', ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysFrench[] = {
    { kKeyA, { 'q', 'Q', 0x11, ' ', 0, 'Q', 'q', ' ', 0 } },
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { ',', '?', 0, ' ', 0, '?', ',', ' ', 0 } },
    { kKeyQ, { 'a', 'A', 0x01, ' ', 0, 'A', 'a', ' ', 0 } },
    { kKeyW, { 'z', 'Z', 0x1A, ' ', 0, 'Z', 'z', ' ', 0 } },
    { kKeyZ, { 'w', 'W', 0x17, ' ', 0, 'W', 'w', ' ', 0 } },
    { kKey1, { '&', '1', 0, ' ', 0, '1', '&', ' ', 0 } },
    { kKey2, { 0xE9, '2', 0, '~', 0, '2', 0xE9, '~', 0 } },
    { kKey3, { '"', '3', 0, '#', 0, '3', '"', '#', 0 } },
    { kKey4, { '\'', '4', 0, '{', 0, '4', '\'', '{', 0 } },
    { kKey5, { '(', '5', 0, '[', 0, '5', '(', '[', 0 } },
    { kKey6, { '-', '6', 0, '|', 0, '6', '-', '|', 0 } },
    { kKey7, { 0xE8, '7', 0, '`', 0, '7', 0xE8, '`', 0 } },
    { kKey8, { '_', '8', 0x1F, '\\', 0, '8', '_', '\\', 0 } },
    { kKey9, { 0xE7, '9', 0x1E, '^', 0, '9', 0xE7, '^', 0 } },
    { kKey0, { 0xE0, '0', 0, '@', 0, '0', 0xE0, '@', 0 } },
    { kKeyMinus, { ')', 0xB0, 0, ']', 0, 0xB0, ')', ']', 0 } },
    { kKeyEquals, { '=', '+', 0, '}', 0, '+', '=', '}', 0 } },
    { kKeyLeftBracket, { '^', 0xA8, 0x1B, ' ', 0, 0xA8, '^', ' ', 0 } },
    { kKeyRightBracket, { '$', 0xA3, 0x1D, 0xA4, 0, 0xA3, '$', 0xA4, 0 } },
    { kKeyBackslash, { '*', 0xB5, 0x1C, ' ', 0, 0xB5, '*', ' ', 0 } },
    { kKeySemicolon, { 'm', 'M', 0x0D, ' ', 0, 'M', 'm', ' ', 0 } },
    { kKeyApostrophe, { 0xF9, '%', 0, ' ', 0, '%', 0xF9, ' ', 0 } },
    { kKeyGrave, { 0xB2, '~', 0, 0xB4, 0, 0xB2, '~', 0xB4, 0 } },
    { kKeyComma, { ';', '.', 0, ' ', 0, '.', ';', ' ', 0 } },
    { kKeyPeriod, { ':', '/', 0, ' ', 0, '/', ':', ' ', 0 } },
    { kKeySlash, { '!', 0xA7, 0, ' ', 0, 0xA7, '!', ' ', 0 } },
};

static EPs2Key s_keysGerman[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKeyQ, { 'q', 'Q', 0x11, '@', 0, 'Q', 'q', '@', 0 } },
    { kKeyY, { 'z', 'Z', 0x1A, ' ', 0, 'Z', 'z', ' ', 0 } },
    { kKeyZ, { 'y', 'Y', 0x19, ' ', 0, 'Y', 'y', ' ', 0 } },
    { kKey1, { '1', '!', 0, ' ', 0, '!', '1', ' ', 0 } },
    { kKey2, { '2', '"', 0, 0xB2, 0, '"', '2', 0xB2, 0 } },
    { kKey3, { '3', 0xA7, 0, 0xB3, 0, 0xA7, '3', 0xB3, 0 } },
    { kKey4, { '4', '$', 0, ' ', 0, '$', '4', ' ', 0 } },
    { kKey5, { '5', '%', 0, ' ', 0, '%', '5', ' ', 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '&', '6', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '/', '7', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '(', '8', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, ')', '9', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '=', '0', '}', 0 } },
    { kKeyMinus, { 0xDF, '?', 0, '\\', 0, '?', 0xDF, '\\', 0 } },
    { kKeyEquals, { 0xB4, '`', 0, ' ', 0, 0xB4, '`', ' ', 0 } },
    { kKeyLeftBracket, { 0xFC, 0xDC, 0x1B, ' ', 0, 0xDC, 0xFC, ' ', 0 } },
    { kKeyRightBracket, { '+', '*', 0x1D, '~', 0, '*', '+', '~', 0 } },
    { kKeyBackslash, { '#', '\'', 0x1C, ' ', 0, '\'', '#', ' ', 0 } },
    { kKeySemicolon, { 0xF6, 0xD6, 0, ' ', 0, 0xD6, 0xF6, ' ', 0 } },
    { kKeyApostrophe, { 0xE4, 0xC4, 0, ' ', 0, 0xC4, 0xE4, ' ', 0 } },
    { kKeyGrave, { '^', 0xB0, 0, ' ', 0, '^', 0xB0, ' ', 0 } },
    { kKeyComma, { ',', ';', ',', ' ', 0, ';', ',', ' ', 0 } },
    { kKeyPeriod, { '.', ':', '.', ' ', 0, ':', '.', ' ', 0 } },
    { kKeySlash, { '-', '_', 0, ' ', 0, '-', '_', ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysIcelandic[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKeyQ, { 'q', 'Q', 0x11, '@', 0, 'Q', 'q', '@', 0 } },
    { kKey2, { '2', '"', 0, ' ', 0, '2', '"', ' ', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '7', '/', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '8', '(', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, '9', ')', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '0', '=', '}', 0 } },
    { kKeyMinus, { 0xF6, 0xD6, 0, '\\', 0, 0xD6, 0xF6, '\\', 0 } },
    { kKeyEquals, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
    { kKeyLeftBracket, { 0xF0, 0xD0, 0x1B, ' ', 0, 0xD0, 0xF0, ' ', 0 } },
    { kKeyRightBracket, { '\'', '?', 0x1D, '~', 0, '\'', '?', '~', 0 } },
    { kKeyBackslash, { '+', '*', 0, '`', 0, '+', '*', '`', 0 } },
    { kKeySemicolon, { 0xE6, 0xC6, 0, ' ', 0, 0xC6, 0xE6, ' ', 0 } },
    { kKeyApostrophe, { 0xB4, '\'', 0, '^', 0, 0xB4, '\'', '^', 0 } },
    { kKeyGrave, { 0xB0, 0xA8, 0x1C, 0xB0, 0, 0xB0, 0xA8, 0xB0, 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { 0xFE, 0xDE, 0x1F, ' ', 0, 0xDE, 0xFE, ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysItalian[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyQ, { 'q', 'Q', 0x11, '@', 0, 'Q', 'q', '@', 0 } },
    { kKey2, { '2', '"', 0, ' ', 0, '2', '"', ' ', 0 } },
    { kKey3, { '3', 0xA3, 0, '#', 0, '3', 0xA3, '#', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '7', '/', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '8', '(', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, '9', ')', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '0', '=', '}', 0 } },
    { kKeyMinus, { '\'', '?', 0x7F, '`', 0, '\'', '?', '`', 0 } },
    { kKeyEquals, { 0xEC, '^', 0x1E, ' ', 0, 0xEC, '^', ' ', 0 } },
    { kKeyLeftBracket, { 0xE8, 0xE9, 0x1B, '[', '{', 0xE8, 0xE9, '[', '{' } },
    { kKeyRightBracket, { '+', '*', 0x1D, ']', '}', '+', '*', ']', '}' } },
    { kKeyBackslash, { 0xF9, 0xA7, 0x1C, '`', 0, 0xF9, 0xA7, '`', 0 } },
    { kKeySemicolon, { 0xF2, 0xE7, 0, '@', 0, 0xF2, 0xE7, '@', 0 } },
    { kKeyApostrophe, { 0xE0, 0xB0, 0x07, '#', 0, 0xE0, 0xB0, '#', 0 } },
    { kKeyGrave, { '\\', '|', 0, '~', 0, '\\', '|', '~', 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
};

static EPs2Key s_keysJapanese[] = {
    { kKey2, { '2', '"', 0, ' ', 0, '2', '"', ' ', 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '\'', 0, ' ', 0, '7', '\'', ' ', 0 } },
    { kKey8, { '8', '(', 0, ' ', 0, '8', '(', ' ', 0 } },
    { kKey9, { '9', ')', 0, ' ', 0, '9', ')', ' ', 0 } },
    { kKey0, { '0', '_', 0, ' ', 0, '0', '_', ' ', 0 } },
    { kKeyMinus, { '-', '=', 0, ' ', 0, '-', '=', ' ', 0 } },
    { kKeyEquals, { '^', '~', 0x1E, ' ', 0, '^', '~', ' ', 0 } },
    { kKeyLeftBracket, { '@', '`', 0, ' ', 0, '@', '`', ' ', 0 } },
    { kKeyRightBracket, { '[', '{', 0x1B, ' ', 0, '[', '{', ' ', 0 } },
    { kKeyBackslash, { ']', '}', 0x1D, ' ', 0, ']', '}', ' ', 0 } },
    { kKeySemicolon, { ';', '+', 0, ' ', 0, ';', '+', ' ', 0 } },
    { kKeyApostrophe, { ':', '*', 0, ' ', 0, ':', '*', ' ', 0 } },
    { kKeyGrave, { ' ', 0, 0, ' ', 0, 0, 0, ' ', 0 } },
};

static EPs2Key s_keysNorwegian[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKey2, { '2', '"', 0, '@', 0, '2', '"', '@', 0 } },
    { kKey3, { '3', '#', 0, 0xA3, 0, '3', '#', 0xA3, 0 } },
    { kKey4, { '4', 0xA4, 0, '$', 0, '4', 0xA4, '$', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '7', '/', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '8', '(', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, '9', ')', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '0', '=', '}', 0 } },
    { kKeyMinus, { '+', '?', 0, ' ', 0, '+', '?', 0, 0 } },
    { kKeyEquals, { '\\', '`', 0, 0xB4, 0, '\\', '`', 0xB4, 0 } },
    { kKeyLeftBracket, { 0xE5, 0xC5, 0x1B, ' ', 0, 0xC5, 0xE5, ' ', 0 } },
    { kKeyRightBracket, { 0xA8, '^', 0x1D, '~', 0, 0xA8, '^', '~', 0 } },
    { kKeyBackslash, { '\'', '*', 0, ' ', 0, '\'', '*', ' ', 0 } },
    { kKeySemicolon, { 0xF8, 0xD8, 0, ' ', 0, 0xD8, 0xF8, ' ', 0 } },
    { kKeyApostrophe, { 0xE6, 0xC6, 0, ' ', 0, 0xC6, 0xE6, ' ', 0 } },
    { kKeyGrave, { '|', 0xA7, 0x1C, ' ', 0, '|', 0xA7, 0, 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysSpanish[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKey1, { '1', '!', 0, '|', 0, '1', '!', '|', 0 } },
    { kKey2, { '2', '"', 0, '@', 0, '2', '"', '@', 0 } },
    { kKey3, { '3', 0xB7, 0, '#', 0, '3', 0xB7, '#', 0 } },
    { kKey4, { '4', '$', 0, '~', 0, '4', '$', '~', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, 0xAC, 0, '6', '&', 0xAC, 0 } },
    { kKey7, { '7', '/', 0, ' ', 0, '7', '/', ' ', 0 } },
    { kKey8, { '8', '(', 0, ' ', 0, '8', '(', ' ', 0 } },
    { kKey9, { '9', ')', 0, ' ', 0, '9', ')', ' ', 0 } },
    { kKey0, { '0', '=', 0, ' ', 0, '0', '=', ' ', 0 } },
    { kKeyMinus, { '\'', '?', 0, ' ', 0, '\'', '?', ' ', 0 } },
    { kKeyEquals, { 0xA1, 0xBF, 0, ' ', 0, 0xA1, 0xBF, ' ', 0 } },
    { kKeyLeftBracket, { '`', '^', 0x1B, '[', 0, '`', '^', '[', 0 } },
    { kKeyRightBracket, { '+', '*', 0x1D, ']', 0, '+', '*', ']', 0 } },
    { kKeyBackslash, { 0xE7, 0xC7, 0x1C, '}', 0, 0xE7, 0xC7, '}', 0 } },
    { kKeySemicolon, { 0xF1, 0xD1, 0, ' ', 0, 0xD1, 0xF1, ' ', 0 } },
    { kKeyApostrophe, { 0xB4, 0xA8, 0, '{', 0, 0xB4, 0xA8, '{', 0 } },
    { kKeyGrave, { 0xBA, 0xAA, 0, '\\', 0, 0xBA, 0xAA, '\\', 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
};

static EPs2Key s_keysSwedish[] = {
    { kKeyE, { 'e', 'E', 0x05, 0x20AC, 0, 'E', 'e', 0x20AC, 0 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKey2, { '2', '"', 0, '@', 0, '2', '"', '@', 0 } },
    { kKey3, { '3', '#', 0, 0xA3, 0, '3', '#', 0xA3, 0 } },
    { kKey4, { '4', 0xA4, 0, '$', 0, '4', 0xA4, '$', 0 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '&', 0, ' ', 0, '6', '&', ' ', 0 } },
    { kKey7, { '7', '/', 0, '{', 0, '7', '/', '{', 0 } },
    { kKey8, { '8', '(', 0, '[', 0, '8', '(', '[', 0 } },
    { kKey9, { '9', ')', 0, ']', 0, '9', ')', ']', 0 } },
    { kKey0, { '0', '=', 0, '}', 0, '0', '=', '}', 0 } },
    { kKeyMinus, { '+', '?', 0, '\\', 0, '+', '?', '\\', 0 } },
    { kKeyEquals, { 0xB4, '`', 0, ' ', 0, 0xB4, '`', ' ', 0 } },
    { kKeyLeftBracket, { 0xE5, 0xC5, 0x1B, ' ', 0, 0xC5, 0xE5, ' ', 0 } },
    { kKeyRightBracket, { 0xA8, '^', 0x1D, '~', 0, 0xA8, '^', '~', 0 } },
    { kKeyBackslash, { '\'', '*', 0, ' ', 0, '\'', '*', ' ', 0 } },
    { kKeySemicolon, { 0xF6, 0xD6, 0, ' ', 0, 0xD6, 0xF6, ' ', 0 } },
    { kKeyApostrophe, { 0xE4, 0xC4, 0, ' ', 0, 0xC4, 0xE4, ' ', 0 } },
    { kKeyGrave, { 0xA7, 0xBD, 0x1C, ' ', 0, 0xA7, 0xBD, ' ', 0 } },
    { kKeyComma, { ',', ';', 0, ' ', 0, ',', ';', ' ', 0 } },
    { kKeyPeriod, { '.', ':', 0, ' ', 0, '.', ':', ' ', 0 } },
    { kKeySlash, { '-', '_', 0x1F, ' ', 0, '-', '_', ' ', 0 } },
    { kKeypadPeriod,
      { kCharDelete, ',', kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete, kCharDelete } },
};

static EPs2Key s_keysEnglishUK[] = {
    { kKeyA, { 'a', 'A', 0x01, 0xE1, 0xC1, 'A', 'a', 0xC1, 0xE1 } },
    { kKeyE, { 'e', 'E', 0x05, 0xE9, 0xC9, 'E', 'e', 0xC9, 0xE9 } },
    { kKeyI, { 'i', 'I', 0x09, 0xED, 0xCD, 'I', 'i', 0xCD, 0xED } },
    { kKeyO, { 'o', 'O', 0x0F, 0xF3, 0xD3, 'O', 'o', 0xD3, 0xF3 } },
    { kKeyU, { 'u', 'U', 0x15, 0xFA, 0xDA, 'U', 'u', 0xDA, 0xFA } },
    { kKey2, { '2', '"', 0, ' ', 0, '2', '"', ' ', 0 } },
    { kKey3, { '3', 0xA3, 0, ' ', 0, '3', 0xA3, ' ', 0 } },
    { kKey4, { '4', '$', 0, 0x20AC, 0, '4', '$', 0x20AC, 0 } },
    { kKeyBackslash, { '#', '~', 0x1C, ' ', 0, '#', '~', ' ', 0 } },
    { kKeyApostrophe, { '\'', '@', 0, ' ', 0, '\'', '@', ' ', 0 } },
    { kKeyGrave, { '`', 0xAC, 0, 0xA6, 0, '`', 0xAC, 0xA6, 0 } },
};

static EPs2Key s_keysEnglishInternational[] = {
    { kKeyA, { 'a', 'A', 0x01, 0xE1, 0xC1, 'A', 'a', 0xC1, 0xE1 } },
    { kKeyC, { 'c', 'C', 0x03, 0xA9, 0xA2, 'C', 'c', 0xA9, 0xA2 } },
    { kKeyD, { 'd', 'D', 0x04, 0xF0, 0xD0, 'D', 'd', 0xD0, 0xF0 } },
    { kKeyE, { 'e', 'E', 0x05, 0xE9, 0xC9, 'E', 'e', 0xC9, 0xE9 } },
    { kKeyI, { 'i', 'I', 0x09, 0xED, 0xCD, 'I', 'i', 0xCD, 0xED } },
    { kKeyL, { 'l', 'L', 0x0C, 0xF8, 0xD8, 'L', 'l', 0xD8, 0xF8 } },
    { kKeyM, { 'm', 'M', 0x0D, 0xB5, 0, 'M', 'm', 0xB5, 0 } },
    { kKeyN, { 'n', 'N', 0x0E, 0xF1, 0xD1, 'N', 'n', 0xD1, 0xF1 } },
    { kKeyO, { 'o', 'O', 0x0F, 0xF3, 0xD3, 'O', 'o', 0xD3, 0xF3 } },
    { kKeyP, { 'p', 'P', 0x10, 0xF6, 0xD6, 'P', 'p', 0xD6, 0xF6 } },
    { kKeyQ, { 'q', 'Q', 0x11, 0xE4, 0xC4, 'Q', 'q', 0xC4, 0xE4 } },
    { kKeyR, { 'r', 'R', 0x12, 0xAE, 0, 'R', 'r', 0xAE, 0 } },
    { kKeyS, { 's', 'S', 0x13, 0xDF, 0xA7, 'S', 's', 0xDF, 0xA7 } },
    { kKeyT, { 't', 'T', 0x14, 0xFE, 0xDE, 'T', 't', 0xDE, 0xFE } },
    { kKeyU, { 'u', 'U', 0x15, 0xFA, 0xDA, 'U', 'u', 0xDA, 0xFA } },
    { kKeyW, { 'w', 'W', 0x17, 0xE5, 0xC5, 'W', 'w', 0xC5, 0xE5 } },
    { kKeyY, { 'y', 'Y', 0x19, 0xFC, 0xDC, 'Y', 'y', 0xDC, 0xFC } },
    { kKeyZ, { 'z', 'Z', 0x1A, 0xE6, 0xC6, 'Z', 'z', 0xC6, 0xE6 } },
    { kKey1, { '1', '!', 0, 0xA1, 0xB9, '1', '!', 0xA1, 0xB9 } },
    { kKey2, { '2', '@', 0, 0xB2, 0xBA, '2', '@', 0xB2, 0xBA } },
    { kKey3, { '3', '#', 0, 0xB3, 0xAA, '3', '#', 0xB3, 0xAA } },
    { kKey4, { '4', '$', 0, 0xA4, 0xA3, '4', '$', 0xA4, 0xA3 } },
    { kKey5, { '5', '%', 0, 0x20AC, 0, '5', '%', 0x20AC, 0 } },
    { kKey6, { '6', '^', 0x1E, 0xBC, 0, '6', '^', 0xBC, 0 } },
    { kKey7, { '7', '&', 0, 0xBD, 0, '7', '&', 0xBD, 0 } },
    { kKey8, { '8', '*', 0, 0xBE, 0, '8', '*', 0xBE, 0 } },
    { kKey9, { '9', '(', 0, 0x2018, 0, '9', '(', 0x2018, 0 } },
    { kKey0, { '0', ')', 0, 0x2019, 0xB1, '0', ')', 0x2019, 0xB1 } },
    { kKeyMinus, { '-', '_', 0x1F, 0xA5, 0xAF, '-', '_', 0xA5, 0xAF } },
    { kKeyEquals, { '=', '+', 0, 0xD7, 0xF7, '=', '+', 0xD7, 0xF7 } },
    { kKeyLeftBracket, { '[', '{', 0x1B, 0xAB, 0, '[', '{', 0xAB, 0 } },
    { kKeyRightBracket, { ']', '}', 0x1D, 0xBB, 0, ']', '}', 0xBB, 0 } },
    { kKeyBackslash, { '\\', '|', 0x1C, 0xAC, 0xA6, '\\', '|', 0xAC, 0xA6 } },
    { kKeySemicolon, { ';', ':', 0, 0xB6, 0xB0, ';', ':', 0xB6, 0xB0 } },
    { kKeyApostrophe, { '\'', '"', 0, 0xB4, 0xA8, '\'', '"', 0xB4, 0xA8 } },
    { kKeyComma, { ',', '<', 0, 0xE7, 0xC7, ',', '<', 0xC7, 0xE7 } },
    { kKeyPeriod, { '.', '>', 0, 0xB7, 0xB8, '.', '>', 0xB7, 0xB8 } },
    { kKeySlash, { '/', '?', 0, 0xBF, 0, '/', '?', 0xBF, 0 } },
};

static EPs2KeyboardLayout s_keyboardLayouts[kNumLayouts] = {
    { NUM_KEYS(s_keysEnglishUS), s_keysEnglishUS },
    { NUM_KEYS(s_keysDanish), s_keysDanish },
    { NUM_KEYS(s_keysFrenchCanadian), s_keysFrenchCanadian },
    { NUM_KEYS(s_keysFrench), s_keysFrench },
    { NUM_KEYS(s_keysGerman), s_keysGerman },
    { NUM_KEYS(s_keysIcelandic), s_keysIcelandic },
    { NUM_KEYS(s_keysItalian), s_keysItalian },
    { NUM_KEYS(s_keysJapanese), s_keysJapanese },
    { NUM_KEYS(s_keysNorwegian), s_keysNorwegian },
    { NUM_KEYS(s_keysSpanish), s_keysSpanish },
    { NUM_KEYS(s_keysSwedish), s_keysSwedish },
    { NUM_KEYS(s_keysEnglishUK), s_keysEnglishUK },
    { NUM_KEYS(s_keysEnglishInternational), s_keysEnglishInternational },
};

#undef SAME_CHARACTER
#undef NUM_KEYS

EPs2Keyboard::EPs2Keyboard()
{
    m_bPresent = false;
    m_loadCount = 0;
    m_bLoaded = false;
    _pKeyboard = this;
}

void EPs2Keyboard::ReadFinished(void* pKeyboard) { iSignalSema(((EPs2Keyboard*)pKeyboard)->m_readSemaphore); }

void EPs2Keyboard::LoadKeyboard()
{
    if (m_loadCount == 0 && !m_bLoaded)
    {
        m_clock.Start();
        _ps2Engine.LoadModule("usbkeybd");

        m_pSendBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(kSendBufferSize, kBufferAlignment, 0, 0);
        m_pReceiveBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(kReceiveBufferSize, kBufferAlignment, 0, 0);
        m_pClient =
            (sceSifClientData*)MainHeap()->MallocAlignedWrapper(sizeof(sceSifClientData), kBufferAlignment, 0, 0);

        SemaParam param;
        param.initCount = 1;
        param.maxCount = 1;
        param.option = 0;
        m_readSemaphore = CreateSema(&param);

        while (true)
        {
            sceSifBindRpc(m_pClient, kKeyboardRpcId, 0);
            if (m_pClient->serve)
            {
                break;
            }
            volatile unsigned int delay = kBindRetryDelay;
            while (delay-- != 0) {}
        }

        m_bPresent = false;
        m_toggles = 0;
        m_modifiers = 0;
        m_unknown52 = 0;
        m_firstEvent = 0;
        m_numEvents = 0;
        m_unknown912 = 0;
        m_unknown916 = 0;
        m_unknown920 = 0;
        m_unknown928 = 0;
        m_unknown932 = 0;

        m_pKeyMap = (EPs2Key**)MainHeap()->MallocWrapper(kNumKeys * sizeof(EPs2Key*), 0);
        SetLayout(kLayoutEnglishUS);

        WaitSema(m_readSemaphore);
        sceSifCallRpc(m_pClient, kKeyboardRpcRead, SIF_RPCM_NOWAIT, m_pSendBuffer, kSendBufferSize, m_pReceiveBuffer,
                      kReadSize, ReadFinished, this);
        m_bLoaded = true;
    }
    m_loadCount++;
}

void EPs2Keyboard::UnloadKeyboard()
{
    if (m_loadCount == 0 || --m_loadCount != 0 || !m_bLoaded)
    {
        return;
    }

    m_eventMutex.Lock();
    WaitSema(m_readSemaphore);
    _ps2Engine.UnloadModule("usbkeybd");
    MainHeap()->Free(m_pSendBuffer);
    MainHeap()->Free(m_pReceiveBuffer);
    MainHeap()->Free(m_pClient);
    MainHeap()->Free(m_pKeyMap);
    DeleteSema(m_readSemaphore);
    m_bLoaded = false;
    m_eventMutex.Unlock();
}

unsigned short EPs2Keyboard::GetCharacter(int keyCode)
{
    EPs2Key* pKey = m_pKeyMap[keyCode];
    if (!pKey)
    {
        return 0;
    }

    int state;
    if (keyCode >= kKeypad1 && keyCode <= kKeypadPeriod)
    {
        if (m_toggles & kToggleNumLock)
        {
            state = kStateShift;
        }
        else
        {
            state = kStateNormal;
        }
    }
    else if (m_modifiers & kModifierControl)
    {
        state = kStateControl;
    }
    else if (m_toggles & kToggleCapsLock)
    {
        if (m_modifiers & kModifierAlt)
        {
            if (m_modifiers & kModifierShift)
            {
                state = kStateCapsLockAltShift;
            }
            else
            {
                state = kStateCapsLockAlt;
            }
        }
        else
        {
            if (m_modifiers & kModifierShift)
            {
                state = kStateCapsLockShift;
            }
            else
            {
                state = kStateCapsLock;
            }
        }
    }
    else if (m_modifiers & kModifierAlt)
    {
        if (m_modifiers & kModifierShift)
        {
            state = kStateAltShift;
        }
        else
        {
            state = kStateAlt;
        }
    }
    else
    {
        if (m_modifiers & kModifierShift)
        {
            state = kStateShift;
        }
        else
        {
            state = kStateNormal;
        }
    }
    return pKey->characters[state];
}

void EPs2Keyboard::UpdateKeyboard() {}

bool EPs2Keyboard::IsLoaded() { return m_bLoaded; }

bool EPs2Keyboard::IsKeyboardPresent() { return m_bPresent; }

int EPs2Keyboard::GetToggles() { return m_toggles; }

int EPs2Keyboard::GetModifiers() { return m_modifiers; }

bool EPs2Keyboard::ReadKeyboardEvent(EKeyboardEvent* pEvent)
{
    if (m_numEvents <= 0)
    {
        return false;
    }

    m_eventMutex.Lock();
    *pEvent = m_events[m_firstEvent];
    m_firstEvent++;
    if (m_firstEvent >= kMaxEvents)
    {
        m_firstEvent = 0;
    }
    m_numEvents--;
    m_eventMutex.Unlock();
    return true;
}

void EPs2Keyboard::SetLayout(int layout)
{
    memset(m_pKeyMap, 0, kNumKeys * sizeof(EPs2Key*));

    int numKeys = s_keyboardLayouts[kLayoutEnglishUS].numKeys;
    EPs2Key* pKey = s_keyboardLayouts[kLayoutEnglishUS].pKeys;
    for (int i = 0; i < numKeys; i++, pKey++)
    {
        m_pKeyMap[pKey->keyCode] = pKey;
    }

    if (layout != kLayoutEnglishUS)
    {
        int numLayoutKeys = s_keyboardLayouts[layout].numKeys;
        pKey = s_keyboardLayouts[layout].pKeys;
        for (int i = 0; i < numLayoutKeys; i++, pKey++)
        {
            m_pKeyMap[pKey->keyCode] = pKey;
        }
    }
}
