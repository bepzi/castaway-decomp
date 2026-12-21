#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTEXTOBJECT_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTEXTOBJECT_H

#include "target/external/apt/include/apt/AptValue/AptValue.h"

class AptNativeHash;

class AptExtObject : public AptValueGC
{
public:
    unsigned int GetSize() const { return mnObjectSize; }

private:
    AptNativeHash* mpNativeHash;
    unsigned int mnObjectSize;

    static unsigned int gnLastEXTObjectAllocSize;
};

#endif
