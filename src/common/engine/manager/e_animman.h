#ifndef COMMON_ENGINE_MANAGER_E_ANIMMAN_H
#define COMMON_ENGINE_MANAGER_E_ANIMMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EAmbientScoreManager;
class EAnimManager;
class EFile;
class ERAnim;
class EResource;
class EffectsAttachmentManager;

class EAnimManager : public EResourceManager
{
public:
    ERAnim* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERAnim*)EResourceManager::AddRef(id, pFile, length); }
    ERAnim* AddRef(const char* name, EFile* pFile, int length)
    { return (ERAnim*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EAnimManager _animman;

#endif
