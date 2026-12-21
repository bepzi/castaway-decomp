#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTREGISTER_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTREGISTER_H

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptRegister : public AptValueNoGC
{
public:
    virtual ~AptRegister() {}
    AptRegister(int _nVal) : AptValueNoGC(AptVFT_Register) { nVal = _nVal; }

    int nVal;
};

#endif
