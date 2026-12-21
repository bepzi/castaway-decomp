#include "target/external/apt/include/apt/AptValue/AptFloat.h"
#include "target/external/apt/source/Apt/AptValue/AptFloat.inl"

AptFloat* AptFloat::spFirstFree;

void AptFloat::ClearPool()
{
    while (spFirstFree)
    {
        AptFloat* pNext = spFirstFree->mpNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
    }
}

void AptFloat::DeleteThis() { Destroy(); }

void AptFloat::ForceDelete() { Destroy(); }
