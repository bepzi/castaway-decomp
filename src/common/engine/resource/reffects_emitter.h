#ifndef COMMON_ENGINE_RESOURCE_REFFECTS_EMITTER_H
#define COMMON_ENGINE_RESOURCE_REFFECTS_EMITTER_H

#include <new>
#include "common/base/core/e_typeinfo.h"

#include "common/engine/resource/e_resource.h"

class EFile;
class ERTexture;
class ETypeInfo;
namespace Effects
{
    struct FastParticleEmitterInitData;
}
namespace Effects
{
    class FastParticleEmitter;
}
struct FastParticleBirthDataNgc;
struct FastParticleEmitterInitDataV1;

class REffectsEmitter : public EResource
{
public:
    enum ResourceFlag
    {
        kResourceFlagRefreshed = 1 << 0,
        kResourceFlagOwnsInitData = 1 << 1,
    };

public:
    E_DECLARE_RESOURCE_TYPE(REffectsEmitter, EResource);
    virtual ~REffectsEmitter();
    virtual void Refresh(EFile* pFile);
    virtual void DelRefSubResources();
    virtual void AddRefSubResources();
    virtual bool TryIncrementSubResources();
    REffectsEmitter();
    void Deallocate();
    void OldLoad(EFile* binaryFile);
    void Load(EFile* binaryFile);

    friend class Effects::FastParticleEmitter;

private:
    Effects::FastParticleEmitterInitData* m_pEmitterInitData;
    FastParticleBirthDataNgc* m_pParticleBirthData;
    ERTexture* m_pTexture;
    unsigned int m_resourceFlags;
};

void CopyV1EmitterInitData(Effects::FastParticleEmitterInitData* pDest, FastParticleEmitterInitDataV1* pSrc);

#endif
