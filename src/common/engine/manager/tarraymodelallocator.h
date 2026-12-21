#ifndef COMMON_ENGINE_MANAGER_TARRAYMODELALLOCATOR_H
#define COMMON_ENGINE_MANAGER_TARRAYMODELALLOCATOR_H

#include "common/engine/manager/e_modelman.h"

class TArrayERModelAllocator
{
public:
    static void Free(void* p) { _modelman.Free(p); }
    static void* Alloc(unsigned long n) { return _modelman.Alloc(n, 8); }
    static void* AllocAligned(unsigned long n, unsigned long a) { return _modelman.Alloc(n, a); }
};

#endif
