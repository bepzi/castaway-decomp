#ifndef COMMON_BASE_CORE_E_AUTOMUTEX_H
#define COMMON_BASE_CORE_E_AUTOMUTEX_H

#include "common/base/core/e_mutex.h"

class EMutex;

class EAutoMutex
{
public:
    EAutoMutex(EMutex& mutex) : m_mutex(mutex) { m_mutex.Acquire(ESyncObject::kWaitForever); }

    ~EAutoMutex() { m_mutex.Release(); }

private:
    EMutex& m_mutex;
};

#endif
