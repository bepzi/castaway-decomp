#ifndef COMMON_ENGINE_MANAGER_E_MODELMAN_H
#define COMMON_ENGINE_MANAGER_E_MODELMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EModelManager;
class ERModel;
class EResource;

class EModelManager : public EResourceManager
{
public:
    ERModel* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERModel*)EResourceManager::AddRef(id, pFile, length); }
    ERModel* AddRef(const char* name, EFile* pFile, int length)
    { return (ERModel*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

extern EModelManager _modelman;

#endif
