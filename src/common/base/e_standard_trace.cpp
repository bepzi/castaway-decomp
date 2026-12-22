#include "common/base/e_standard_trace.h"
#include "common/base/core/e_array.h"
#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_memorystream.h"
#include "common/base/core/e_mutex.h"
#include "common/base/stdio/ea_printf.h"
#include <stdarg.h>

class ESingleLock
{
public:
    ESingleLock(ESyncObject* pObject) : m_pObject(pObject), m_bAcquired(false), m_bAutoUnlock(true)
    { m_bAcquired = m_pObject->Acquire(ESyncObject::kWaitForever); }
    ~ESingleLock()
    {
        if (m_bAutoUnlock && m_bAcquired)
        {
            m_bAcquired = !m_pObject->Release();
        }
    }

protected:
    ESyncObject* m_pObject;
    bool m_bAcquired;
    bool m_bAutoUnlock;
};

void EORDbgTrace(const char* pszFormat, ...)
{
    static char pszBuff[10240];
    static EMutex traceMutex;
    ESingleLock syncLock(&traceMutex);
    va_list vaArgPtr;
    int numChars = 0;

    if (pszFormat)
    {
        va_start(vaArgPtr, pszFormat);
        numChars = Vsprintf(pszBuff, pszFormat, vaArgPtr);
        va_end(vaArgPtr);
    }

    if (numChars <= 0)
    {
        return;
    }
    Printf("%s", pszBuff);
}
