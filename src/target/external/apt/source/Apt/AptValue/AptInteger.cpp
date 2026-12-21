#include "target/external/apt/include/apt/AptValue/AptInteger.h"
#include "target/external/apt/source/Apt/AptValue/AptInteger.inl"

AptInteger* AptInteger::spFirstFree;

void AptInteger::ClearPool()
{
    while (spFirstFree)
    {
        AptInteger* pNext = spFirstFree->mpNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
    }
}

void AptInteger::DeleteThis() { Destroy(); }

void AptInteger::ForceDelete() { Destroy(); }
