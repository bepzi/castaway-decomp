#ifndef COMMON_ENGINE_MANAGER_E_TEXTUREMAN_H
#define COMMON_ENGINE_MANAGER_E_TEXTUREMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERTexture;
class EResource;
class ETextureManager;

class ETextureManager : public EResourceManager
{
public:
    ERTexture* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERTexture*)EResourceManager::AddRef(id, pFile, length); }
    ERTexture* AddRef(const char* name, EFile* pFile, int length)
    { return (ERTexture*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

extern ETextureManager _textureman;

#endif
