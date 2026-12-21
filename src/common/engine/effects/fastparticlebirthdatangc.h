#ifndef COMMON_ENGINE_EFFECTS_FASTPARTICLEBIRTHDATANGC_H
#define COMMON_ENGINE_EFFECTS_FASTPARTICLEBIRTHDATANGC_H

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
struct FastParticleBirthDataNgc
{ Effects::FastParticleParticleInitData m_particleInit; };

#endif
