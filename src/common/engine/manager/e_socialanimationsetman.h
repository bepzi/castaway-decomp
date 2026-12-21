#ifndef COMMON_ENGINE_MANAGER_E_SOCIALANIMATIONSETMAN_H
#define COMMON_ENGINE_MANAGER_E_SOCIALANIMATIONSETMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EResource;

class ESocialAnimationSetManager : public EResourceManager
{
public:
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return false; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

#endif
