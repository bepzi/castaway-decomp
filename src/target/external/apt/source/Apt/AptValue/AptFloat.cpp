#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptFloat* AptFloat::spFirstFree = NULL;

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
