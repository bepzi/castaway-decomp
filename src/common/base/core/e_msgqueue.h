#ifndef COMMON_BASE_CORE_E_MSGQUEUE_H
#define COMMON_BASE_CORE_E_MSGQUEUE_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsemaphore.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2semaphore.h"
#endif

class EMsgQueue
{
public:
    EMsgQueue();
    ~EMsgQueue();
    bool Create(int size);
    void Destroy();
    bool Send(unsigned int msg, bool bWait);
    bool Receive(unsigned int* pMsgOut, bool bWait);
    int GetCount();

protected:
    ESemaphore m_inSema;
    ESemaphore m_outSema;
    int m_cIn;
    int m_cOut;
    int m_size;
    unsigned int* m_pMsgs;
    bool m_autoAllocated;
    unsigned int m_totalSent;
    unsigned int m_maxSent;
};

#endif
