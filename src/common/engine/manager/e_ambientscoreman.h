#ifndef COMMON_ENGINE_MANAGER_E_AMBIENTSCOREMAN_H
#define COMMON_ENGINE_MANAGER_E_AMBIENTSCOREMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rambientscore.h"

class EAHeap;
class EFile;
class EResource;

class EAmbientScoreManager : public EResourceManager
{
public:
    ERAmbientScore* AddRef(const char* name, EFile* pFile, int n)
    { return (ERAmbientScore*)EResourceManager::AddRef(name, pFile, n); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EAmbientScoreManager g_ambientscoreman;

#endif
