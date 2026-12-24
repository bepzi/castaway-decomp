#ifndef COMMON_ENGINE_RESOURCE_REFFECTS_SEQUENCER_H
#define COMMON_ENGINE_RESOURCE_REFFECTS_SEQUENCER_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/effects_sequencerman.h"

class EFile;
class ETypeInfo;

class REffectsSequencer : public EResource
{
public:
    E_DECLARE_INSTANCE_TYPE(REffectsSequencer, EResource);
    virtual ~REffectsSequencer();
    virtual void Refresh(EFile* pFile);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    REffectsSequencer();
    void Deallocate();
    void Load(EFile* binaryFile);
};

#endif
