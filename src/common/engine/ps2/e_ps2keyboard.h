#ifndef COMMON_ENGINE_PS2_E_PS2KEYBOARD_H
#define COMMON_ENGINE_PS2_E_PS2KEYBOARD_H

#include "common/base/core/e_mutex.h"
#include "common/engine/utility/e_clock.h"
#include "common/engine/utility/e_keyboard.h"
#include <sifrpc.h>

struct EPs2Key;

class EPs2Keyboard : public EKeyboard
{
public:
    static const int kMaxEvents = 32;

    EPs2Keyboard();
    virtual void LoadKeyboard();
    virtual void UnloadKeyboard();
    virtual void UpdateKeyboard();
    virtual bool IsKeyboardPresent();
    virtual int GetToggles();
    virtual int GetModifiers();
    virtual bool ReadKeyboardEvent(EKeyboardEvent* pEvent);
    virtual void SetLayout(int layout);
    virtual ~EPs2Keyboard() {}
    bool IsLoaded();
    unsigned short GetCharacter(int keyCode);

protected:
    static void ReadFinished(void* pKeyboard);

    unsigned char* m_pSendBuffer;
    unsigned char* m_pReceiveBuffer;
    int m_readSemaphore;
    sceSifClientData* m_pClient;
    volatile bool m_bPresent;
    int m_toggles;
    int m_modifiers;
    int m_unknown36[4];
    int m_unknown52;
    EKeyboardEvent m_events[kMaxEvents];
    int m_firstEvent;
    int m_numEvents;
    EMutex m_eventMutex;
    int m_unknown856[14];
    int m_unknown912;
    int m_unknown916;
    int m_unknown920;
    volatile bool m_bLoaded;
    int m_unknown928;
    int m_unknown932;
    EClock m_clock;
    EPs2Key** m_pKeyMap;
    int m_loadCount;
};

extern EPs2Keyboard _ps2Keyboard;

#endif
