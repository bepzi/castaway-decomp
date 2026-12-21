#include "target/external/apt/include/apt/AptValue/AptBoolean.h"
#include "target/external/apt/source/Apt/AptValue/AptBoolean.inl"

AptBoolean* AptBoolean::spFirstFree;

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
