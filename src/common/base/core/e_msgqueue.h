#ifndef COMMON_BASE_CORE_E_MSGQUEUE_H
#define COMMON_BASE_CORE_E_MSGQUEUE_H

#include "common/base/core/e_semaphore.h"

class EMsgQueue
{
public:
    EMsgQueue();
    EMsgQueue(int size);
    ~EMsgQueue();
    bool Create(int size);
    void Destroy();
    bool Send(unsigned int msg, bool bWait);
    bool Receive(unsigned int* pMsgOut, bool bWait);
    int Flush();
    int GetCount();
    int GetSize() { return m_size; }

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
