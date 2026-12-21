#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTCONSTANTTABLE_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTCONSTANTTABLE_H


#include "target/external/apt/source/Apt/AptValue/AptValue_enums.h"

struct AptConstantTable
{
    AptVirtualFunctionTable_Indices eType;

    union
    {
        char* szString;
        float fFloat;
        int nInteger;
        int nRegister;
        int bBoolean;
        unsigned int nLookup;
    };
};

#endif
