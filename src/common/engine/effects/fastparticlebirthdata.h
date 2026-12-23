#ifndef COMMON_ENGINE_EFFECTS_FASTPARTICLEBIRTHDATA_H
#define COMMON_ENGINE_EFFECTS_FASTPARTICLEBIRTHDATA_H

#include <EABase/eabase.h>
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"

namespace Effects
{
    struct FastParticleParticleInitData
    {
        EVec3 Acceleration;
        float randomFirstFrameMultiplier;
        EVec4 RGBA_delta;
        EVec4 RGBAmin;
        EVec4 RGBAmax;
        EVec4 RGBA0;
        float offsetU;
        float offsetV;
        float rotationTime;
        float rotationDeceleration;
        float Drag;
        float MaxSize;
        float size_delta;
        float oneOverDrag;
        float animSpeedU;
        float animSpeedV;
        float AlphaInRate;
        float AlphaIn0;
        float nbFramesU;
        float nbFramesV;
        float oneOverNbFramesU;
        float oneOverNbFramesV;
    };
} // namespace Effects

#if defined(EA_PLATFORM_PS2)
struct FastParticleBirthDataPs2
{
    void InitTags(int emitterFlags2);

    uint64_t m_vifUnpack[2];
    Effects::FastParticleParticleInitData m_particleInit;
    uint64_t m_gifTag[2];
    uint64_t m_vifRun[2];
};

typedef FastParticleBirthDataPs2 FastParticleBirthData;
#elif defined(EA_PLATFORM_REVOLUTION)
struct FastParticleBirthDataNgc
{ Effects::FastParticleParticleInitData m_particleInit; };

typedef FastParticleBirthDataNgc FastParticleBirthData;
#endif

#endif
