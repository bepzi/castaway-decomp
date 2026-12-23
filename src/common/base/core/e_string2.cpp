#include "common/base/core/e_string2.h"
#include "common/base/core/e_string.h"

unsigned short _estring2Error[8] = { '<', 'e', 'r', 'r', 'o', 'r', '>' };

int EString2::StrLenC16(const unsigned short* pChar)
{
    if (!pChar)
    {
        return 0;
    }
    int count = 0;
    while (*pChar)
    {
        count++;
        pChar++;
    }
    return count;
}
