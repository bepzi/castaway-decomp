#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTBOOLEAN_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTBOOLEAN_INL

#include "target/external/apt/include/apt/AptValue/AptBoolean.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"

inline AptBoolean::AptBoolean(bool bValue) : AptValueNoGC(AptVFT_Boolean) { mbValue = bValue; }

inline AptBoolean* AptBoolean::Create(bool bValue)
{
    AptBoolean* pValue = spFirstFree;
    if (pValue)
    {
        spFirstFree = pValue->mpNextFree;
        pValue->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pValue);
        pValue->mbValue = bValue;
        return pValue;
    }
    return new AptBoolean(bValue);
}

inline void AptBoolean::Destroy()
{
    mpNextFree = AptBoolean::spFirstFree;
    AptBoolean::spFirstFree = this;
}

inline bool AptBoolean::GetBool() const { return mbValue; }

#endif
