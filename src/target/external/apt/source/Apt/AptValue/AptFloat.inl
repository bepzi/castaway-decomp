#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTFLOAT_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTFLOAT_INL

#include "target/external/apt/include/apt/AptValue/AptFloat.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"

inline AptFloat::AptFloat(float fValue) : AptValueNoGC(AptVFT_Float) { mfValue = fValue; }

inline AptFloat* AptFloat::Create(float fValue)
{
    AptFloat* pFloat = spFirstFree;
    if (pFloat)
    {
        spFirstFree = pFloat->mpNextFree;
        pFloat->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pFloat);
        pFloat->mfValue = fValue;
        return pFloat;
    }
    return new AptFloat(fValue);
}

inline void AptFloat::Destroy()
{
    mpNextFree = AptFloat::spFirstFree;
    AptFloat::spFirstFree = this;
}

inline float AptFloat::GetFloat() const { return mfValue; }

#endif
