#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/reffects_emitter.h"

#include "common/engine/manager/effects_emitterman.h"

EffectsEmitterManager g_effectsEmitterMan;

EResource* EffectsEmitterManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    REffectsEmitter* pRes = new REffectsEmitter;
    pRes->SetResId(id);
    pRes->Load(pFile);
    return pRes;
}
