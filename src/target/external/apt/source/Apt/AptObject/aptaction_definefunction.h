#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTACTION_DEFINEFUNCTION_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTACTION_DEFINEFUNCTION_H

#include "target/external/apt/source/Apt/AptObject/aptconstantpool.h"

struct AptAction_DefineFunction
{
    const char* szName;
    int nParams;
    char** aszParams;
    int nCodeSize;
    mutable AptConstantPool constantPool;
};

#endif
