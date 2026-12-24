#ifndef COMMON_ENGINE_MANAGER_E_FLASHMAN_H
#define COMMON_ENGINE_MANAGER_E_FLASHMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERFlash;
class EResource;

class EFlashManager : public EResourceManager
{
public:
    ERFlash* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERFlash*)EResourceManager::AddRef(id, pFile, length); }
    ERFlash* AddRef(const char* name, EFile* pFile, int length)
    { return (ERFlash*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

#endif
