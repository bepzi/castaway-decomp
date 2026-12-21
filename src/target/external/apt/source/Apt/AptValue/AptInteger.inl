#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTINTEGER_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTINTEGER_INL

#include "target/external/apt/include/apt/AptValue/AptInteger.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"

inline AptInteger::AptInteger(int nValue) : AptValueNoGC(AptVFT_Integer) { mnValue = nValue; }

inline AptInteger* AptInteger::Create(int nValue)
{
    AptInteger* pValue = spFirstFree;
    if (pValue)
    {
        spFirstFree = pValue->mpNextFree;
        pValue->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pValue);
        pValue->mnValue = nValue;
        return pValue;
    }
    return new AptInteger(nValue);
}

inline void AptInteger::Destroy()
{
    mpNextFree = AptInteger::spFirstFree;
    AptInteger::spFirstFree = this;
}

inline int AptInteger::GetInt() const { return mnValue; }

#endif
