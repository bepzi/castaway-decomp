#include "common/base/e_standard_trace.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_singlelock.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/stdio/ea_vprintf.h"
#if defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif

static const int kMaxTraceLineLength = 80;

bool _enable_trace_log;
bool _sif_initialized;

void EORDbgTrace(const char* pszFormat, ...)
{
    static char pszBuff[10240];
    static EMutex traceMutex;
    ESingleLock syncLock(&traceMutex);
    int numChars = 0;
    DECLARE_VA_LIST(vaArgPtr);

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

#if defined(EA_PLATFORM_PS2)
    char* psz = pszBuff;

    while (numChars > kMaxTraceLineLength)
    {
        char c = psz[kMaxTraceLineLength];
        psz[kMaxTraceLineLength] = 0;
        scePrintf("%s\n", psz);
        numChars -= kMaxTraceLineLength;
        psz[kMaxTraceLineLength] = c;
        psz += kMaxTraceLineLength;
    }

    scePrintf("%s", psz);
#else
    Printf("%s", pszBuff);
#endif
}
