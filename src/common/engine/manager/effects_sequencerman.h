#ifndef COMMON_ENGINE_MANAGER_EFFECTS_SEQUENCERMAN_H
#define COMMON_ENGINE_MANAGER_EFFECTS_SEQUENCERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;
class REffectsSequencer;

class EffectsSequencerManager : public EResourceManager
{
public:
    REffectsSequencer* AddRef(unsigned int id, EFile* pFile, int length)
    { return (REffectsSequencer*)EResourceManager::AddRef(id, pFile, length); }
    REffectsSequencer* AddRef(const char* name, EFile* pFile, int length)
    { return (REffectsSequencer*)EResourceManager::AddRef(name, pFile, length); }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EffectsSequencerManager g_effectsSequencerMan;

#endif
