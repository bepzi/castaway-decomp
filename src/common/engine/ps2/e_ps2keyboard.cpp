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

EKeyboard* _pKeyboard = NULL;
EPs2Keyboard _ps2Keyboard;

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

void EPs2Keyboard::UpdateKeyboard() {}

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
