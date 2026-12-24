#ifndef COMMON_BASE_CORE_E_MUTEX_H
#define COMMON_BASE_CORE_E_MUTEX_H

#include "common/base/core/e_semaphore.h"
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
    bool Lock() { return Acquire(kWaitForever); }
    bool Unlock() { return Release(); }
    bool TryLock() { return Acquire(0); }
    bool TryLock(const char* szFile, int line) { return Acquire(szFile, line, 0); }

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
