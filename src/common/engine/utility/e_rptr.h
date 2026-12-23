#ifndef COMMON_ENGINE_UTILITY_E_RPTR_H
#define COMMON_ENGINE_UTILITY_E_RPTR_H

#include "common/base/e_standard_macros.h"

template <class T>
class TRPtr
{
public:
    TRPtr() { m_p = 0; }
    ~TRPtr() { Release(); }

    TRPtr& operator=(T* p)
    {
        Release();
        m_p = p;
        return *this;
    }

    T* operator->() const { return m_p; }
    T* Ptr() const { return m_p; }
    operator bool() { return m_p != 0; }

    void Release()
    {
        if (m_p)
        {
            m_p->DelRef();
            m_p = NULL;
        }
    }

protected:
    T* m_p;
};

#endif
