#ifndef COMMON_ENGINE_RESOURCE_FASTPARTICLEEMITTERINITDATAV1_H
#define COMMON_ENGINE_RESOURCE_FASTPARTICLEEMITTERINITDATAV1_H

#include "common/base/core/e_vec3.h"

struct FastParticleEmitterInitDataV1
{
    float m_particleLifetime;
    float m_rotationSpeed;
    float m_initialSize;
    float m_initialSizeRange;
    float m_burstPeriod;
    float m_systemLifetime;
    float m_minVelocity;
    float m_diffVelocity;
    float m_minRadius;
    float m_diffRadius;
    float m_minDispersionAngle;
    float m_diffDispersionAngle;
    float m_yaw;
    float m_pitch;
    float m_roll;
    float m_yawRotationSpeed;
    float m_pitchRotationSpeed;
    signed short m_particleReservoir;
    signed short m_maxParticles;
    int m_flags;
    int m_flags2;
    EVec3 m_systemSize;
    signed short m_soundNum;
    signed short m_GlowWidth;
    float m_hardLifetime;
    signed short m_burstParticleCount;
    signed short m_burstParticleCountRange;
    float m_RandomAlphaRange;
    float m_initialAngle;
    EVec3 m_offsetPosition;
    float m_arcAngle;
    EVec3 m_colorMixerBase;
    float m_angleLimit;
    EVec3 m_colorMixerRange;
    float m_burstPeriodRange;
    unsigned int m_seed;
    float m_useEmitterVelocity;
    signed char m_particleType;
    signed char m_particleBounce;
    signed char m_particleFriction;
    signed char m_rotationAxis;
    unsigned char m_particleFlags;
    signed char m_iUVMirroring;
    unsigned char m_uiAlphaTestValue;
    signed char m_glowKind;
    float m_uvanimPeriod;
    float m_uvanimOOPeriod;
    float m_radiusSpeed;
    float m_radiusDrag;
    unsigned int m_textureID;
    float m_pad[3];
    EVec3 m_glowRGB;
    float m_glowAlpha;
    float m_lod_end;
    float m_lod_fade;
    float m_useme_1;
    float m_useme_2;
};

#endif
