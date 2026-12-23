#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptInteger* AptInteger::spFirstFree = NULL;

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
