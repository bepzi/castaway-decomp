#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTSTRING_INL
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APTVALUE_APTSTRING_INL

#include "target/external/apt/include/apt/AptValue/AptString.h"
#include "target/external/apt/source/Apt/AptValue/AptValue.inl"
#include "target/external/apt/source/Apt/string/StringPool.inl"

inline AptString* AptString::Create()
{
    AptString* pString = StringPool::spFirstFree;
    if (pString)
    {
        StringPool::spFirstFree = pString->mpNext;
        pString->SetReleaseAtEnd();
        gpValuesToRelease->PushValue(pString);
        if (!pString->str.IsEmpty())
        {
            pString->str.ReserveSize(0);
        }
        return pString;
    }
    return new AptString;
}

inline void AptString::Destroy()
{
    mpNext = StringPool::spFirstFree;
    StringPool::spFirstFree = this;
    if (str.IsEnoughSize(kMaxPooledSize))
    {
        str.Clear();
    }
}

#endif
