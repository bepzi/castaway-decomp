#ifndef COMMON_ENGINE_EFFECTS_FASTPARTICLEEMITTERINITDATA_H
#define COMMON_ENGINE_EFFECTS_FASTPARTICLEEMITTERINITDATA_H

#include "common/base/core/e_vec3.h"

namespace Effects
{
    enum EmitterFlag
    {
        kEmitterFlagRandomInitialAngle = 1 << 0,
        kEmitterFlagRandomRotationSpeed = 1 << 1,
        kEmitterFlagRandomInitialSize = 1 << 2,
        kEmitterFlagRandomVelocity = 1 << 3,
        kEmitterFlagRadiusSqrt = 1 << 4,
        kEmitterFlagRandomRadius = 1 << 5,
        kEmitterFlagDieOnLastFrame = 1 << 6,
        kEmitterFlagBlendAdditive = 1 << 7,
        kEmitterFlagBlendSubtractive = 1 << 8,
        kEmitterFlagUseSystemSize = 1 << 9,
        kEmitterFlagSystemSizeEllipsoid = 1 << 10,
        kEmitterFlagSystemSizeFilled = 1 << 11,
        kEmitterFlagUnknown12 = 1 << 12,
        kEmitterFlagNoEffectTranslation = 1 << 13,
        kEmitterFlagOrientToVelocity = 1 << 14,
        kEmitterFlagNoParentOrientation = 1 << 15,
        kEmitterFlagSystemSizeHollow = 1 << 16,
        kEmitterFlagSequential = 1 << 17,
        kEmitterFlagRandomBurstPeriod = 1 << 18,
        kEmitterFlagNoParentTransform = 1 << 19,
        kEmitterFlagPreRoll = 1 << 20,
        kEmitterFlagRandomAlphaDelta = 1 << 21,
        kEmitterFlagRotationSpeedOneWay = 1 << 22,
        kEmitterFlagTerrainColor = 1 << 23,
        kEmitterFlagRandomColor = 1 << 24,
        kEmitterFlagLimitedInitialAngle = 1 << 26,
        kEmitterFlagRandomGrey = 1 << 27,
        kEmitterFlagRandomUVAnimOffset = 1 << 29,
        kEmitterFlagWorldSpace = 1 << 30
    };

    enum EmitterFlag2
    {
        kEmitterFlag2NoZTest = 1 << 0,
        kEmitterFlag2Ring = 1 << 1,
        kEmitterFlag2ZeroStartTime = 1 << 2,
        kEmitterFlag2StencilTest = 1 << 3,
        kEmitterFlag2Unknown4 = 1 << 4,
        kEmitterFlag2Unknown5 = 1 << 5,
        kEmitterFlag2RandomDispersionAngle = 1 << 6,
        kEmitterFlag2SequentialArcAngle = 1 << 13,
        kEmitterFlag2SequentialDispersionAngle = 1 << 14,
        kEmitterFlag2Unknown15 = 1 << 15,
        kEmitterFlag2Unknown17 = 1 << 17,
        kEmitterFlag2DrawWorldAligned = 1 << 19,
        kEmitterFlag2DrawEmitterAligned = 1 << 20,
        kEmitterFlag2Unknown21 = 1 << 21,
        kEmitterFlag2ZWrite = 1 << 28,
        kEmitterFlag2InheritEmitterVelocity = 1 << 30,
        kEmitterFlag2RotateEmitter = 1 << 31
    };

    struct FastParticleEmitterInitData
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
        float m_hardLifetime;
        signed short m_burstParticleCount;
        signed short m_burstParticleCountRange;
        float m_RandomAlphaRange;
        float m_initialAngle;
        float m_arcAngle;
        EVec3 m_offsetPosition;
        float m_angleLimit;
        EVec3 m_colorMixerBase;
        float m_burstPeriodRange;
        EVec3 m_colorMixerRange;
        unsigned int m_seed;
        float m_uvanimPeriod;
        float m_uvanimOOPeriod;
        float m_radiusSpeed;
        float m_radiusDrag;
        float m_useEmitterVelocity;
        signed char m_iUVMirroring;
        unsigned char m_uiAlphaTestValue;
        signed short m_pad1;
        unsigned int m_textureID;
        float m_delayBeforeStart;
        float m_nudgeTowardsCamera;
        float m_morePadding[3];
    };
    struct FastParticleEmitterDescription
    {
        const char* m_textureName;
        int m_flags;
        int m_flags2;
        float m_systemLifetime;
        float m_burstPeriod;
        int m_minBurstParticleCount;
        int m_maxBurstParticleCount;
        int m_particleReservoir;
        int m_maxParticles;
        float m_minVelocity;
        float m_maxVelocity;
        float m_minRadius;
        float m_maxRadius;
        float m_minDispersionAngle;
        float m_maxDispersionAngle;
        float m_arcAngle;
        EVec3 m_minPosition;
        EVec3 m_maxPosition;
        EVec3 m_minColorMixer;
        EVec3 m_maxColorMixer;
        float m_particleLifetime;
        float m_startSize;
        float m_endSize;
        EVec3 m_startColor;
        EVec3 m_endColor;
        float m_startAlpha;
        float m_endAlpha;
        float m_fadeInTime;
        EVec3 m_acceleration;
        float m_drag;
        int m_nbFramesU;
        int m_nbFramesV;
        float m_framesPerSecond;
    };
} // namespace Effects

#endif
