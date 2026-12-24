#ifndef COMMON_BASE_PS2_E_PS2SEMAPHORE_H
#define COMMON_BASE_PS2_E_PS2SEMAPHORE_H

#include "common/base/core/e_syncobject.h"

class ESemaphore : public ESyncObject
{
public:
    virtual ~ESemaphore();
    virtual bool Acquire(unsigned int timeout);
    virtual bool Release();
    ESemaphore();
    ESemaphore(int maxCount, int initialCount);
    bool Create(int maxCount, int initialCount);
    void Destroy();
    void Trace();
    int GetCount();
    int GetMaxCount();

    // For interrupt handlers.
    void InterruptRelease();
    int InterruptGetCount();
    int InterruptGetMaxCount();

protected:
    int m_id;
    int m_maxCount;
    volatile int m_numWaiting;
    volatile int m_count;
};

#endif
