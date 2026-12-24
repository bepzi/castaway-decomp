#include "common/base/stdio/ea_printf.h"
#include "common/base/stdio/ea_vprintf.h"

static const int kMaxDebugTextLength = 512;

class EDebugPrint
{
public:
    ~EDebugPrint();
    void Print(int x, int y, const char* szFormat, ...);
};

EDebugPrint _debugprint;

void EDebugPrint::Print(int x, int y, const char* szFormat, ...)
{
    char szText[kMaxDebugTextLength];
    DECLARE_VA_LIST(vaArgPtr);
    va_start(vaArgPtr, szFormat);
    Vsprintf(szText, szFormat, vaArgPtr);
    va_end(vaArgPtr);
    Printf(szText);
}

EDebugPrint::~EDebugPrint() {}
