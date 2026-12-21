#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUEVECTOR_INL
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTVALUE_APTVALUEVECTOR_INL

#include "target/external/apt/source/Apt/AptValue/AptValueVector.h"
#include "target/external/apt/include/apt/AptValue/AptValue.h"

inline void AptValueVector::PushValue(AptValue* pValue)
{
    if (mCurrentNum >= mCapacity)
    {
        pValue->ClearReleaseAtEnd();
        return;
    }
    mpValues[mCurrentNum++] = pValue;
}

inline AptValue* AptValueVector::PopValue() { return mpValues[--mCurrentNum]; }

inline int AptValueVector::GetNumValues() const { return mCurrentNum; }

inline int AptValueVector::IsVectorFull() const { return mCurrentNum >= mCapacity; }

#endif
