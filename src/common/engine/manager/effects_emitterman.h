#ifndef COMMON_ENGINE_MANAGER_EFFECTS_EMITTERMAN_H
#define COMMON_ENGINE_MANAGER_EFFECTS_EMITTERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;

class EffectsEmitterManager : public EResourceManager
{
public:
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EffectsEmitterManager g_effectsEmitterMan;

#endif
