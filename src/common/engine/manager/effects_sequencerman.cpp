#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/reffects_sequencer.h"

#include "common/engine/manager/effects_sequencerman.h"

EffectsSequencerManager g_effectsSequencerMan;

EResource* EffectsSequencerManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    REffectsSequencer* pRes = new REffectsSequencer;
    pRes->SetResId(id);
    pRes->Load(pFile);
    return pRes;
}
