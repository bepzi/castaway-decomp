#include "target/external/apt/source/Apt/AptValue/AptValueVector.h"
#include "target/external/apt/source/Apt/AptValue/AptValueVector.inl"

AptValueVector::AptValueVector(int nCapacity)
{
    mCapacity = nCapacity;
    mCurrentNum = 0;
    mpValues = (AptValue**)gpNonGCPoolManager->Allocate(nCapacity * sizeof(AptValue*));
}

AptValueVector::~AptValueVector() { gpNonGCPoolManager->Deallocate(mpValues, mCapacity * sizeof(AptValue*)); }

void AptValueVector::ReleaseValues()
{
    while (mCurrentNum)
    {
        AptValue* pValue = PopValue();
        unsigned int uRefCount = pValue->getRefCount();
        if (uRefCount)
        {
            pValue->ClearReleaseAtEnd();
        }
        else
        {
            pValue->ForceDelete();
        }
    }
}
