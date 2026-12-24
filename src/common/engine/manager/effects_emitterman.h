#ifndef COMMON_ENGINE_MANAGER_EFFECTS_EMITTERMAN_H
#define COMMON_ENGINE_MANAGER_EFFECTS_EMITTERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;
class REffectsEmitter;

class EffectsEmitterManager : public EResourceManager
{
public:
    REffectsEmitter* AddRef(unsigned int id, EFile* pFile, int length)
    { return (REffectsEmitter*)EResourceManager::AddRef(id, pFile, length); }
    REffectsEmitter* AddRef(const char* name, EFile* pFile, int length)
    { return (REffectsEmitter*)EResourceManager::AddRef(name, pFile, length); }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EffectsEmitterManager g_effectsEmitterMan;

#endif
