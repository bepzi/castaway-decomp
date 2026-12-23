#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

AptBoolean* AptBoolean::spFirstFree = NULL;

void AptBoolean::ClearPool()
{
    while (spFirstFree)
    {
        AptBoolean* pNext = spFirstFree->mpNextFree;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
    }
}

void AptBoolean::DeleteThis() { Destroy(); }

void AptBoolean::ForceDelete() { Destroy(); }
