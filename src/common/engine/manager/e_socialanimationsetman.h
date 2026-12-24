#ifndef COMMON_ENGINE_MANAGER_E_SOCIALANIMATIONSETMAN_H
#define COMMON_ENGINE_MANAGER_E_SOCIALANIMATIONSETMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EResource;
class ERSocialAnimationSet;

class ESocialAnimationSetManager : public EResourceManager
{
public:
    ERSocialAnimationSet* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERSocialAnimationSet*)EResourceManager::AddRef(id, pFile, length); }
    ERSocialAnimationSet* AddRef(const char* name, EFile* pFile, int length)
    { return (ERSocialAnimationSet*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return false; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

#endif
