#ifndef COMMON_ENGINE_MANAGER_PARTICLEMAN_H
#define COMMON_ENGINE_MANAGER_PARTICLEMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;
class ParticleManager;

class ParticleManager : public EResourceManager
{
public:
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern ParticleManager _particleman;

#endif
