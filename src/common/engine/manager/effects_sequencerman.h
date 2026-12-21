#ifndef COMMON_ENGINE_MANAGER_EFFECTS_SEQUENCERMAN_H
#define COMMON_ENGINE_MANAGER_EFFECTS_SEQUENCERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;

class EffectsSequencerManager : public EResourceManager
{
public:
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EffectsSequencerManager g_effectsSequencerMan;

#endif
