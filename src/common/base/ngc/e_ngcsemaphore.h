#ifndef COMMON_BASE_NGC_E_NGCSEMAPHORE_H
#define COMMON_BASE_NGC_E_NGCSEMAPHORE_H

#include <revolution/OS/OSSemaphore.h>
#include "common/base/core/e_syncobject.h"
#include <revolution/OS.h>

class ESemaphore : public ESyncObject
{
public:
    virtual ~ESemaphore();
    virtual bool Acquire(unsigned int timeout);
    virtual bool Release();
    ESemaphore();
    bool Create(int maxCount, int initialCount);
    void Destroy();

    friend class ESleep;

protected:
    int m_id;
    int m_maxCount;
    OSSemaphore m_osSemaphore;
};

#endif
