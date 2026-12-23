#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTNATIVEFUNCTION_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTOBJECT_APTNATIVEFUNCTION_H

#include "common/base/e_standard_macros.h"
#include "target/external/apt/source/Apt/AptObject/AptObject.h"

class AptValue;

class AptNativeFunction : public AptObject
{
public:
    virtual ~AptNativeFunction() {}
    AptNativeFunction(AptValue* (*_pFunc)(AptValue*, int))
        : AptObject(AptVFT_NativeFunction, AptNativeHash::DEFAULT_SIZE)
    { pFunc = _pFunc; }

    AptValue* (*pFunc)(AptValue*, int);
};

#define APT_NATIVE_METHOD(pMethod, func, line)      \
    if (!pMethod)                                   \
    {                                               \
        pMethod = new AptNativeFunction(func);      \
        pMethod->setGCRoot(1);                      \
        pMethod->AddRef(APT_SOURCE_LOCATION(line)); \
    }                                               \
    return pMethod

#define APT_RELEASE_NATIVE(p, line)            \
    if (p)                                     \
    {                                          \
        p->Release(APT_SOURCE_LOCATION(line)); \
        p = NULL;                              \
    }

#endif
