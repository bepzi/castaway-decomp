#ifndef COMMON_BASE_CORE_E_STRING2_H
#define COMMON_BASE_CORE_E_STRING2_H

#include "common/base/core/e_string.h"


class EString2
{
public:
    static int StrLenC16(const unsigned short* pChar);

protected:
    unsigned short* m_p;
};

#endif
