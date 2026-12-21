#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTGC_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTGC_H

#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/include/apt/AptValue/AptValue.h"
#include "target/external/apt/source/Apt/string/StringPool.inl"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"
#include "target/external/apt/include/apt/AptValueGCAllocator.h"

class AptValue;


class AptGC
{
public:
    static void Initialize();
    static void sReferenceRegistrationCb(const AptValue*, AptValue* pToRef, const char*);
    static void CleanUnreachable();
    static void CleanAll();
};

#endif
