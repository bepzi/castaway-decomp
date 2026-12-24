#ifndef COMMON_ENGINE_MANAGER_E_AMBIENTSCOREMAN_H
#define COMMON_ENGINE_MANAGER_E_AMBIENTSCOREMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERAmbientScore;
class EResource;

class EAmbientScoreManager : public EResourceManager
{
public:
    ERAmbientScore* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERAmbientScore*)EResourceManager::AddRef(id, pFile, length); }
    ERAmbientScore* AddRef(const char* name, EFile* pFile, int length)
    { return (ERAmbientScore*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EAmbientScoreManager g_ambientscoreman;

#endif
