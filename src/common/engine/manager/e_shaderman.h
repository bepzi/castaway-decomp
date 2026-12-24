#ifndef COMMON_ENGINE_MANAGER_E_SHADERMAN_H
#define COMMON_ENGINE_MANAGER_E_SHADERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERShader;
class EResource;
class EShaderManager;
class ESocialAnimationSetManager;

class EShaderManager : public EResourceManager
{
public:
    ERShader* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERShader*)EResourceManager::AddRef(id, pFile, length); }
    ERShader* AddRef(const char* name, EFile* pFile, int length)
    { return (ERShader*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

extern EShaderManager _shaderman;
extern ESocialAnimationSetManager g_socialanimationsetman;

#endif
