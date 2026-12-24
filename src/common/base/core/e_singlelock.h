#ifndef COMMON_BASE_CORE_E_SINGLELOCK_H
#define COMMON_BASE_CORE_E_SINGLELOCK_H

#include "common/base/core/e_syncobject.h"

class ESingleLock
{
public:
    ESingleLock(ESyncObject* pObject) : m_pObject(pObject), m_bAcquired(false), m_bAutoUnlock(true)
    { Acquire(ESyncObject::kWaitForever); }
    ~ESingleLock()
    {
        if (m_bAutoUnlock)
        {
            Release();
        }
    }

    bool Acquire(unsigned int timeout);
    bool Release();
    bool TryAcquire();

protected:
    ESyncObject* m_pObject;
    bool m_bAcquired;
    bool m_bAutoUnlock;
};

class EScopedLock
{
public:
    EScopedLock(ESyncObject* pObject) : m_pObject(pObject) { m_pObject->Acquire(ESyncObject::kWaitForever); }
    ~EScopedLock() { m_pObject->Release(); }

protected:
    ESyncObject* m_pObject;
};

#endif
