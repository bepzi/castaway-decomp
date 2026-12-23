#ifndef COMMON_BASE_CORE_E_MUTEX_H
#define COMMON_BASE_CORE_E_MUTEX_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsemaphore.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2semaphore.h"
#endif
#include "common/base/core/e_syncobject.h"

class EMutex : public ESyncObject
{
public:
    virtual ~EMutex();
    virtual bool Acquire(unsigned int timeout);
    virtual bool Release();
    virtual bool Acquire(const char*, int, unsigned int timeout);
    virtual bool Release(const char*, int);
    EMutex();

protected:
    ESemaphore m_sema;
};

class EThreadMutex : public EMutex
{
public:
    virtual ~EThreadMutex() {}
    virtual bool Acquire(unsigned int);
    virtual bool Release();
    EThreadMutex();

private:
    EMutex m_waitMutex;
    int m_threadID;
    int m_count;
};

#endif
