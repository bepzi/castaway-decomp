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
    ERFlash* AddRef(unsigned int id, EFile* pSourceFile, int length)
    { return (ERFlash*)EResourceManager::AddRef(id, pSourceFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

#endif
