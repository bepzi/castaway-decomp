#include "common/engine/effects/fastparticleemitter.h"
#include <EABase/eabase.h>
#include <float.h>
#include "common/base/core/fastallocpool.h"
#include "common/base/e_standard_heap.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/effects/fastparticleemitterinitdata.h"
#include "common/engine/effects/fastparticlebirthdatangc.h"
#include "common/engine/effects/effectsfunctions.h"
#include "common/engine/effects/effectsmath.h"
#include "common/engine/resource/reffects_emitter.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/effects/effectsvisitor.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_math.h"
#include "common/base/e_standard_macros.h"

namespace Effects
{
    struct FastParticleQuad
    {
        EVec4 m_topLeft;
        EVec4 m_bottomLeft;
        EVec4 m_topRight;
        EVec4 m_bottomRight;
        EVec2 m_texCoordArray[4];
        unsigned int m_colorArray[4];
        EVec4 m_texCoords;
        unsigned int m_quadIndex;

        FastParticleQuad()
        {
            m_topRight.w = 1.0f;
            m_topLeft.w = 1.0f;
            m_bottomRight.w = 1.0f;
            m_bottomLeft.w = 1.0f;
        }
    };
} // namespace Effects
namespace Effects
{
    static unsigned char* gFastParticlePoolBuffer;
}
namespace Effects
{
    FastAllocPool* gFastParticlePacketsPool;
}
namespace Effects
{
    static int gsNumberFastParticlePacketsInPool;
}
EVec4 Effects::FastParticleEmitter::s_vertArray[s_renderBufferSize];
EVec2 Effects::FastParticleEmitter::s_texCoordArray[s_renderBufferSize];
unsigned int Effects::FastParticleEmitter::s_colorArray[s_renderBufferSize];
int Effects::FastParticleEmitter::s_renderBufferIndex;
namespace Effects
{
    static EVec4 maxClamp(255.0f);
}

static const float kAngleUninitialized = 1024.0f;
static const int kFastParticlePacketsInPool = 1424;

static const int kUVAnimOffsetMask = 0xFFF;

static const int kABGR1555ChannelMask = 0x1F;
static const int kABGR1555GreenShift = 5;
static const int kABGR1555BlueShift = 10;
static const int kABGR1555MirrorUVShift = 15;
static const unsigned int kABGR1555White = 0x4210;
static const int kABGR1555One = 16;

static const int kRotationSteps = 1024;
static const int kRotationStepsPerQuarter = kRotationSteps / 4;

void Effects::FastParticleEmitter::InitModule()
{
    InitParticlePool();
    for (int i = 0; i < s_renderBufferSize; i++)
    {
        s_vertArray[i].w = 1.0f;
    }
}

Effects::FastParticleEmitter::FastParticleEmitter()
{
    m_nbPackets = 0;
    m_pEmitterInitData = NULL;
    m_pParticleBirthData = NULL;
    m_pTexture = NULL;
    m_particlesUsedInPackets = 0;
    m_firstUsedParticleInPackets = 0;
    m_arrayOfPackets = NULL;
    m_pBinaryResource = NULL;
    m_pEmitterShader = NULL;
    m_nudgeTowardsCamera = 0.0f;
}

Effects::FastParticleEmitter::FastParticleEmitter(const Effects::Effect::ClientParams& params) : Effect(params)
{
    m_nbPackets = 0;
    m_pEmitterInitData = NULL;
    m_pParticleBirthData = NULL;
    m_pTexture = NULL;
    m_particlesUsedInPackets = 0;
    m_firstUsedParticleInPackets = 0;
    m_arrayOfPackets = NULL;
    m_pBinaryResource = NULL;
    m_pEmitterShader = NULL;
    m_nudgeTowardsCamera = 0.0f;
}

Effects::FastParticleEmitter::~FastParticleEmitter()
{
    if (m_pEmitterInitData && !m_pBinaryResource)
    {
        if (m_pEmitterInitData->m_textureID)
        {
            _textureman.DelRef(m_pEmitterInitData->m_textureID, EResourceManager::ENABLE_CACHING);
        }
        MainHeap()->Free(m_pEmitterInitData);
        m_pEmitterInitData = NULL;
    }

    FreeParticlePackets();
    if (m_pParticleBirthData && !m_pBinaryResource)
    {
        MainHeap()->Free(m_pParticleBirthData);
        m_pParticleBirthData = NULL;
    }

    if (m_pBinaryResource)
    {
        m_pBinaryResource->DelRef();
    }
    if (m_pEmitterShader)
    {
        _pGfx->Destroy(m_pEmitterShader);
    }
}

void Effects::FastParticleEmitter::FreeParticlePackets()
{
    if (m_arrayOfPackets)
    {
        for (int i = 0; i < m_nbPackets; i++)
        {
            gFastParticlePacketsPool->Free(m_arrayOfPackets[i]);
        }
        MainHeap()->Free(m_arrayOfPackets);
        m_arrayOfPackets = NULL;
    }

    m_nbPackets = 0;
    m_particlesUsedInPackets = 0;
    m_firstUsedParticleInPackets = 0;
}

bool Effects::FastParticleEmitter::SharedInitPart2()
{
    if (m_pEmitterInitData->m_flags & kEmitterFlagNoParentOrientation)
    {
        m_effectFlags &= ~kEffectFlagUseParentOrientation;
    }
    if (m_pEmitterInitData->m_flags & kEmitterFlagNoEffectTranslation)
    {
        m_effectFlags &= ~kEffectFlagUseEffectTranslation;
    }
    if (m_pEmitterInitData->m_flags & kEmitterFlagNoParentTransform)
    {
        m_effectFlags |= kEffectFlagNoParentTransform;
    }

    m_yaw = m_pEmitterInitData->m_yaw;
    m_pitch = m_pEmitterInitData->m_pitch;
    m_burstPeriod = m_pEmitterInitData->m_burstPeriod;
    m_maxParticles = m_pEmitterInitData->m_maxParticles;
    m_burstParticleCountScale = 1.0f;
    m_currRadius = m_pEmitterInitData->m_minRadius;
    m_currRadiusSpeed = m_pEmitterInitData->m_radiusSpeed;
    m_nudgeTowardsCamera = m_pEmitterInitData->m_nudgeTowardsCamera;

    if (m_effectFlags & kEffectFlagNoEmission)
    {
        m_burstPeriod = 1.0f;
        m_runtimeFlags |= kRuntimeFlagEmissionStopped;
    }

    bool bPersistent = true;
    if (m_burstPeriod < 0.0f && m_pEmitterInitData->m_particleLifetime > 0.0f)
    {
        bPersistent = false;
        m_burstPeriod = 0.0f;
        m_runtimeFlags |= kRuntimeFlagOneShot;
    }
    else if (m_pEmitterInitData->m_particleReservoir > 0)
    {
        bPersistent = false;
    }
    else if (m_pEmitterInitData->m_systemLifetime > 0.0f)
    {
        bPersistent = false;
    }
    if (bPersistent)
    {
        m_effectFlags |= kEffectFlagPersistent;
    }

    m_systemLifetimeTimer = 0.0f;
    RotateEmitter(0.0f);
    m_effectToWorld.d[3][0] += m_pEmitterInitData->m_offsetPosition.x;
    m_effectToWorld.d[3][1] += m_pEmitterInitData->m_offsetPosition.y;
    m_effectToWorld.d[3][2] += m_pEmitterInitData->m_offsetPosition.z;
    ComputeCombinedMatrix();

    m_previousPos.x = m_combinedMatrix.d[3][0];
    m_previousPos.y = m_combinedMatrix.d[3][1];
    m_previousPos.z = m_combinedMatrix.d[3][2];
    m_previousPos.w = m_combinedMatrix.d[3][3];

    m_lastDt = 0.0f;
    m_particlesCreated = 0;
    m_particlesKilled = 0;
    m_timeToNextBurst = 0.0f;
    m_emitterScale = 0.0f;
    m_emitterScaleSpeed = 0.5f;

    m_terrainColor.x = 1.0f;
    m_terrainColor.y = 1.0f;
    m_terrainColor.z = 1.0f;
    m_terrainColor.w = 1.0f;
    m_terrainColorSphere.w = m_currRadius;

    FreeParticlePackets();
    int packetCount = (m_pEmitterInitData->m_maxParticles + FastParticlePacket::kNumParticles - 1) /
                      FastParticlePacket::kNumParticles;
    m_arrayOfPackets = (FastParticlePacket**)MainHeap()->MallocWrapper(packetCount * sizeof(*m_arrayOfPackets), 0);
    if (!gFastParticlePacketsPool)
    {
        return false;
    }

    bool allocResult = AllocateParticlePackets(packetCount);
    if (!allocResult)
    {
        return allocResult;
    }

    if ((m_pEmitterInitData->m_flags & kEmitterFlagPreRoll) && !(m_effectFlags & kEffectFlagNoEmission))
    {
        PreRollParticles();
    }

    EShaderDef sd;
    if (m_pTexture)
    {
        sd.rp[0].pTexture = m_pTexture->m_pTexture;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagBlendAdditive)
    {
        sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST);
    }
    else if (m_pEmitterInitData->m_flags & kEmitterFlagBlendSubtractive)
    {
        sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_SRC, E_BLENDALPHA_SRC, E_BLEND_ZERO);
    }
    else
    {
        sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
    }

    if (m_pEmitterInitData->m_uiAlphaTestValue)
    {
        m_pEmitterInitData->m_uiAlphaTestValue = 5;
    }
    else
    {
        m_pEmitterInitData->m_uiAlphaTestValue = 1;
    }
    sd.rp[0].alphaTestThreshold = m_pEmitterInitData->m_uiAlphaTestValue / 255.0f;
    sd.rp[0].combine = E_COMBINE_MODULATE;
    sd.rp[0].textureGen = E_TEXGEN_UV0;
    sd.rp[0].rasterModes |= E_RASTER_ALPHABLEND;
    sd.geometryModes = 0;

    sd.rp[0].passFlags = E_PASS_ALPHATEST;
    if (!(m_pEmitterInitData->m_flags2 & kEmitterFlag2NoZTest))
    {
        sd.rp[0].passFlags |= E_PASS_ZTEST;
    }
    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2ZWrite)
    {
        sd.rp[0].passFlags |= E_PASS_ZWRITE;
    }

    if (!m_pEmitterShader)
    {
        m_pEmitterShader = _pGfx->CreateShader(sd);
    }
    else
    {
        m_pEmitterShader->Create(sd);
    }

    return true;
}

bool Effects::FastParticleEmitter::PreRollParticles()
{
    int nbAddedParticles = 0;
    int iNumBursts;
    float T = 0.0f;
    bool bInfiniteParticleLifetime = true;
    EVec3 ambientColor(1.0f, 1.0f, 1.0f);

    m_firstUsedParticleInPackets = 0;
    m_particlesUsedInPackets = 0;
    ComputeCombinedMatrix();

    if (m_pEmitterInitData->m_delayBeforeStart > 0.0f)
    {
        iNumBursts = 0;
    }
    else if (m_burstPeriod <= 0.0f)
    {
        iNumBursts = 1;
    }
    else if (m_pEmitterInitData->m_particleLifetime <= 0.0f)
    {
        if (m_pEmitterInitData->m_particleReservoir <= 0)
        {
            iNumBursts = 0;
        }
        else
        {
            int burstParticleCount =
                (m_burstParticleCountScale *
                 (m_pEmitterInitData->m_burstParticleCount + m_pEmitterInitData->m_burstParticleCountRange * Rand2f()));
            iNumBursts = (m_pEmitterInitData->m_particleReservoir + burstParticleCount - 1) / burstParticleCount;
        }
    }
    else
    {
        T = m_pEmitterInitData->m_particleLifetime;
        iNumBursts = 1000;
        bInfiniteParticleLifetime = false;
    }

    while (iNumBursts > 0 && (m_pEmitterInitData->m_particleLifetime <= 0.0f || T > 0.001f))
    {
        float DT = UpdateBurst(m_particlesUsedInPackets, T, &nbAddedParticles, ambientColor);
        m_timeToNextBurst = 0.0f;
        if (DT <= 0.0f)
        {
            break;
        }

        if (!bInfiniteParticleLifetime)
        {
            T -= DT;
        }
        iNumBursts--;
    }

    m_lastDt = 0.0f;
    m_timeToNextBurst = 0.0f;
    return iNumBursts != 0;
}

bool Effects::FastParticleEmitter::AllocateParticlePackets(int n)
{
    for (int i = 0; i < n; i++)
    {
        m_arrayOfPackets[i] = (FastParticlePacket*)gFastParticlePacketsPool->Alloc();
        if (!m_arrayOfPackets[i])
        {
            n = i;
            break;
        }
    }
    if (n == 0)
    {
        m_maxParticles = 0;
        m_nbPackets = 0;
        return false;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagUnknown12)
    {
        for (int i = 0; i < n; i++)
        {
            FastParticlePacket* p = m_arrayOfPackets[i];
            for (int j = 0; j < FastParticlePacket::kNumParticles; j++)
            {
                p->state[j].Angle0 = kAngleUninitialized;
            }
        }
    }

    m_nbPackets = n;
    m_maxParticles = n * FastParticlePacket::kNumParticles;
    return true;
}

bool Effects::FastParticleEmitter::Init(REffectsEmitter& resourceData)
{
    m_pBinaryResource = &resourceData;
    resourceData.AddRef();
    m_effectToWorld.Id();
    m_combinedMatrix.Id();
    m_runtimeFlags = 0;
    m_alphaScale = 1.0f;
    ComputeCombinedMatrix();

    m_pEmitterInitData = resourceData.m_pEmitterInitData;
    if (!m_pEmitterInitData)
    {
        return false;
    }

    m_pTexture = resourceData.m_pTexture;
    m_pParticleBirthData = resourceData.m_pParticleBirthData;
    if (!m_pParticleBirthData)
    {
        return false;
    }

    bool result = SharedInitPart2();
    return result;
}

float Effects::FastParticleEmitter::UpdateBurst(int currentCount, float T, int* nbAddedParticles, EVec3& ambientColor)
{
    float actualBurstPeriod;
    *nbAddedParticles = 0;
    if (m_burstPeriod < 0.0f && (m_runtimeFlags & kRuntimeFlagEmitted))
    {
        return 0.0f;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagRandomBurstPeriod)
    {
        actualBurstPeriod = m_burstPeriod * (m_pEmitterInitData->m_burstPeriodRange + Rand2f());
    }
    else
    {
        actualBurstPeriod = m_burstPeriod;
    }

    int burstParticleCount = (m_burstParticleCountScale * (m_pEmitterInitData->m_burstParticleCount +
                                                           m_pEmitterInitData->m_burstParticleCountRange * Rand2f()));
    int nbFreeParticles = m_pEmitterInitData->m_maxParticles - currentCount;
    m_timeToNextBurst += actualBurstPeriod;
    if (burstParticleCount > nbFreeParticles)
    {
        burstParticleCount = nbFreeParticles;
    }

    if (burstParticleCount != 0 &&
        (m_pEmitterInitData->m_particleReservoir < 0 || m_particlesCreated < m_pEmitterInitData->m_particleReservoir))
    {
        if (!(m_runtimeFlags & kRuntimeFlagEmissionStopped))
        {
            *nbAddedParticles = AddBurst(burstParticleCount, T, ambientColor);
        }
    }
    else
    {
        return 0.0f;
    }

    return actualBurstPeriod;
}

static inline void LerpC(EVec4& c, const EVec4& a, const EVec4& b, float t)
{
    c.x = a.x + t * (b.x - a.x);
    c.y = a.y + t * (b.y - a.y);
    c.z = a.z + t * (b.z - a.z);
    c.w = a.w + t * (b.w - a.w);
}

static inline float Bits01(unsigned int bits)
{
    union
    {
        unsigned int i;
        float f;
    } u;
    u.i = (bits & Effects::kFloatMantissaMask) | Effects::kFloatOneBits;
    return u.f - 1.0f;
}

static inline float RandMaskedF()
{
    Effects::gPrecomputedTableIndex &= Effects::kPreComputedTableSize - 1;
    unsigned int random32bitsValue = Effects::gPrecomputedRand32Table[Effects::gPrecomputedTableIndex++];
    union
    {
        unsigned int i;
        float f;
    } r;
    r.i = (random32bitsValue & Effects::kFloatMantissaMask) | Effects::kFloatOneBits;
    return r.f - 1.0f;
}

int Effects::FastParticleEmitter::AddBurst(int nbParticles, float T0, EVec3& ambientColor)
{
    unsigned int uvMirroringOn;
    unsigned int bgr555;
    float P;
    int current;
    int nbAddedParticles;
    unsigned int partI;
    float fVlen;
    EVec4 V;
    float tmp;

    if (nbParticles < 1)
    {
        return 0;
    }

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2ZeroStartTime)
    {
        T0 = 0.0f;
    }

    uvMirroringOn = 0;
    if ((int)(unsigned char)m_pEmitterInitData->m_iUVMirroring == 1)
    {
        uvMirroringOn = 1 << kABGR1555MirrorUVShift;
    }
    bgr555 = kABGR1555White;

    float dP = 1.0f / (float)nbParticles;
    m_runtimeFlags |= kRuntimeFlagEmitted;
    current = m_firstUsedParticleInPackets + m_particlesUsedInPackets;
    P = 0.0f;
    if (current >= m_maxParticles)
    {
        current -= m_maxParticles;
    }

    if (m_particlesUsedInPackets + nbParticles > m_maxParticles)
    {
        nbParticles = m_maxParticles - m_particlesUsedInPackets;
    }

    gpCurrentMatrix1Ptr = &m_combinedMatrix;
    for (nbAddedParticles = 0; nbAddedParticles < nbParticles; nbAddedParticles++)
    {
        partI = current % FastParticlePacket::kNumParticles;
        FastParticlePacket* pPacket = m_arrayOfPackets[current / FastParticlePacket::kNumParticles];
        FastParticleState* pState = &pPacket->state[partI];
        pPacket->timeAlive[partI] = T0;

        if (!(m_pEmitterInitData->m_flags & kEmitterFlagUnknown12) || pState->Angle0 == kAngleUninitialized)
        {
            ComputeDispersionPositionAndVelocity(pState, P, dP, T0);
            if ((m_pEmitterInitData->m_flags & kEmitterFlagRandomUVAnimOffset) &&
                !(m_pEmitterInitData->m_flags2 & kEmitterFlag2Ring))
            {
                int ri = gPrecomputedTableIndex & (kPreComputedTableSize - 1);
                gPrecomputedTableIndex = ri + 1;
                *(unsigned int*)&pState->Pos0.x = (*(unsigned int*)&pState->Pos0.x & ~kUVAnimOffsetMask) |
                                                  (gPrecomputedRand32Table[ri] & kUVAnimOffsetMask);
            }

            if (m_pEmitterInitData->m_flags & kEmitterFlagOrientToVelocity)
            {
                bool bCalculateOrientation = false;
                if ((m_pEmitterInitData->m_flags2 & kEmitterFlag2InheritEmitterVelocity) > 0)
                {
                    fVlen = PSVECMag((const Vec*)&pState->Velocity0);
                    if (fVlen > 0.01f)
                    {
                        tmp = 1.0f / fVlen;
                        bCalculateOrientation = true;
                        V.x = tmp * pState->Velocity0.x;
                        V.y = tmp * pState->Velocity0.y;
                        V.z = tmp * pState->Velocity0.z;
                    }
                }
                else
                {
                    fVlen = PSVECMag((const Vec*)(&m_pParticleBirthData->m_particleInit.Acceleration.x));
                    if (fVlen > 0.01f)
                    {
                        tmp = 1.0f / fVlen;
                        bCalculateOrientation = true;
                        const EVec3& acceleration = m_pParticleBirthData->m_particleInit.Acceleration;
                        V.x = tmp * acceleration.x;
                        V.y = tmp * acceleration.y;
                        V.z = tmp * acceleration.z;
                    }
                }

                if (bCalculateOrientation)
                {
                    if (EWindow::m_pCurrent3DWindow)
                    {
                        EMat4* pLookAt = &EWindow::m_pCurrent3DWindow->m_mLookAt;
                        float VX = PSVECDotProduct((const Vec*)pLookAt, (const Vec*)&V);
                        float VY = PSVECDotProduct((const Vec*)&(*pLookAt)[2], (const Vec*)&V);
                        pState->Angle0 = -(float)atan2(VX, VY);
                        if (m_pEmitterInitData->m_flags & kEmitterFlagRandomRotationSpeed)
                        {
                            pState->AngleDelta = -m_pEmitterInitData->m_rotationSpeed;
                        }
                        else
                        {
                            pState->AngleDelta = -m_pEmitterInitData->m_rotationSpeed * VX;
                        }
                        pState->Angle0 += m_pEmitterInitData->m_initialAngle;
                    }
                }
                else
                {
                    pState->AngleDelta = 0.0f;
                    pState->Angle0 = 0.0f;
                }
            }
            else
            {
                if (m_pEmitterInitData->m_flags & kEmitterFlagRandomInitialAngle)
                {
                    if (m_pEmitterInitData->m_flags & kEmitterFlagLimitedInitialAngle)
                    {
                        pState->Angle0 = m_pEmitterInitData->m_initialAngle +
                                         2.0f * m_pEmitterInitData->m_angleLimit * (0.5f - RandMaskedF());
                    }
                    else
                    {
                        pState->Angle0 = TWO_PI * RandMaskedF();
                    }
                }
                else
                {
                    pState->Angle0 = m_pEmitterInitData->m_initialAngle;
                }

                if (m_pEmitterInitData->m_flags & kEmitterFlagRandomRotationSpeed)
                {
                    float r = RandMaskedF();
                    if (!(m_pEmitterInitData->m_flags & kEmitterFlagRotationSpeedOneWay))
                    {
                        r = 1.0f - 2.0f * r;
                    }
                    pState->AngleDelta = m_pEmitterInitData->m_rotationSpeed * r;
                }
                else
                {
                    pState->AngleDelta = m_pEmitterInitData->m_rotationSpeed;
                }
            }

            float scale = m_pEmitterInitData->m_initialSize;
            if (m_pEmitterInitData->m_flags & kEmitterFlagSequential)
            {
                scale += P * (m_pParticleBirthData->m_particleInit.MaxSize - scale);
            }
            else if (m_pEmitterInitData->m_flags & kEmitterFlagRandomInitialSize)
            {
                scale += m_pEmitterInitData->m_initialSizeRange * RandMaskedF();
            }
            pPacket->size0[partI] = scale;

            if (m_pEmitterInitData->m_flags & kEmitterFlagRandomAlphaDelta)
            {
                pPacket->alphaDelta[partI] = m_pParticleBirthData->m_particleInit.RGBA_delta.w +
                                             m_pEmitterInitData->m_RandomAlphaRange * (1.0f - 2.0f * RandMaskedF());
            }
            else
            {
                pPacket->alphaDelta[partI] = m_pParticleBirthData->m_particleInit.RGBA_delta.w;
            }

            if (m_pEmitterInitData->m_flags & kEmitterFlagSequential)
            {
                EVec4 color;
                LerpC(color, EVec4(m_pEmitterInitData->m_colorMixerBase), EVec4(m_pEmitterInitData->m_colorMixerRange),
                      P);
                color.x *= ambientColor.x;
                color.y *= ambientColor.y;
                color.z *= ambientColor.z;
                color *= kABGR1555One;
                bgr555 = (int)color.x | (((int)color.z << kABGR1555BlueShift) | ((int)color.y << kABGR1555GreenShift));
                pPacket->ABGR1555[partI] = uvMirroringOn | bgr555;
            }
            else if (m_pEmitterInitData->m_flags & kEmitterFlagTerrainColor)
            {
                EVec4 color(m_pEmitterInitData->m_colorMixerRange);
                color = color.Mult(m_terrainColor);
                color += m_pEmitterInitData->m_colorMixerBase;
                color.x *= ambientColor.x;
                color.y *= ambientColor.y;
                color.z *= ambientColor.z;
                color *= kABGR1555One;
                bgr555 = (int)color.x | (((int)color.z << kABGR1555BlueShift) | ((int)color.y << kABGR1555GreenShift));
                pPacket->ABGR1555[partI] = uvMirroringOn | bgr555;
            }
            else if (m_pEmitterInitData->m_flags & (kEmitterFlagRandomColor | kEmitterFlagRandomGrey))
            {
                EVec4 color;
                gPrecomputedTableIndex &= kPreComputedTableSize - 1;
                unsigned int random32bitsValue = gPrecomputedRand32Table[gPrecomputedTableIndex++];
                float c = Bits01(random32bitsValue);
                const float& colorScale = kABGR1555One;
                if (m_pEmitterInitData->m_flags & kEmitterFlagRandomGrey)
                {
                    color.x = c;
                    color.y = c;
                    color.z = c;
                }
                else
                {
                    color.x = c;
                    color.y = Bits01((random32bitsValue << 8) | (random32bitsValue >> 24));
                    color.z = Bits01((random32bitsValue << 16) | (random32bitsValue >> 16));
                }

                color = ((EVec3&)color).Mult(m_pEmitterInitData->m_colorMixerRange);
                color += m_pEmitterInitData->m_colorMixerBase;
                color.x *= ambientColor.x;
                color.y *= ambientColor.y;
                color.z *= ambientColor.z;

                color.x = colorScale * color.x;
                color.y = colorScale * color.y;
                color.z = colorScale * color.z;
                bgr555 = (int)color.x | (((int)color.z << kABGR1555BlueShift) | ((int)color.y << kABGR1555GreenShift));
                pPacket->ABGR1555[partI] = uvMirroringOn | bgr555;
            }
            else
            {
                pPacket->ABGR1555[partI] = uvMirroringOn | bgr555;
            }
        }

        current++;
        P += dP;
        if (current == m_maxParticles)
        {
            current = 0;
        }
    }

    m_particlesUsedInPackets += nbAddedParticles;
    m_particlesCreated += nbAddedParticles;
    return nbAddedParticles;
}

void Effects::FastParticleEmitter::RotateEmitter(float dt)
{
    EMat4& M = m_effectToWorld;
    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2RotateEmitter)
    {
        m_yaw = m_yaw + m_pEmitterInitData->m_yawRotationSpeed * dt;
        m_pitch = m_pitch + m_pEmitterInitData->m_pitchRotationSpeed * dt;
        Mat4SetEulerAngles34(-m_pEmitterInitData->m_roll, m_pitch, m_yaw, M);
    }
    else
    {
        M.d[0][3] = 0.0f;
        M.d[0][2] = 0.0f;
        M.d[0][1] = 0.0f;
        M.d[1][3] = 0.0f;
        M.d[1][2] = 0.0f;
        M.d[1][0] = 0.0f;
        M.d[2][3] = 0.0f;
        M.d[2][1] = 0.0f;
        M.d[2][0] = 0.0f;
        M.d[2][2] = 1.0f;
        M.d[1][1] = 1.0f;
        M.d[0][0] = 1.0f;
    }
}

void Effects::FastParticleEmitter::InitParticlePool()
{
    gsNumberFastParticlePacketsInPool = kFastParticlePacketsInPool;
    gFastParticlePoolBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(
        kFastParticlePacketsInPool * sizeof(FastParticlePacket), 64, 0, 0);
    gFastParticlePacketsPool = new FastAllocPool("Fast Particle Packets", gFastParticlePoolBuffer,
                                                 sizeof(FastParticlePacket), gsNumberFastParticlePacketsInPool);
}

void Effects::FastParticleEmitter::ComputeCombinedMatrix()
{
    EMat4 T = m_effectToWorld;
    EVec3 v;
    T.d[3][3] = 1.0f;
    if (!(m_effectFlags & kEffectFlagUseEffectTranslation))
    {
        T.d[3][0] = 0.0f;
        T.d[3][1] = 0.0f;
        T.d[3][2] = 0.0f;
    }

    if (!(m_effectFlags & kEffectFlagNoParentTransform))
    {
        m_combinedMatrix.Mult4x4(T, m_parentTransform);
    }
    else
    {
        m_combinedMatrix = T;
        m_combinedMatrix.d[3][0] = m_parentTransform.d[3][0] + T.d[3][0];
        m_combinedMatrix.d[3][1] = m_parentTransform.d[3][1] + T.d[3][2];
        m_combinedMatrix.d[3][2] = m_parentTransform.d[3][2] - T.d[3][1];
    }

    if (*(int*)&m_nudgeTowardsCamera != 0 && EWindow::m_pCurrent3DWindow)
    {
        v.x = EWindow::m_pCurrent3DWindow->m_lookPos.x - m_combinedMatrix.d[3][0];
        v.y = EWindow::m_pCurrent3DWindow->m_lookPos.y - m_combinedMatrix.d[3][1];
        v.z = EWindow::m_pCurrent3DWindow->m_lookPos.z - m_combinedMatrix.d[3][2];
        v.Normalize();
        v *= m_nudgeTowardsCamera;
        m_combinedMatrix.d[3][0] += v.x;
        m_combinedMatrix.d[3][1] += v.y;
        m_combinedMatrix.d[3][2] += v.z;
    }
}

void Effects::FastParticleEmitter::Update(float currentDT, EVec3& ambientColor)
{
    bool killall;
    int currentFirstUsed;
    int currentNbUsed;
    int current;
    int counter;
    FastParticlePacket* killed_pPacket;
    unsigned int killed_partI;
    FastParticlePacket* pPacket;
    int nbAddedParticles;
    int n;
    int nbAdded;

    if (m_effectFlags & kEffectFlagNoEmission)
    {
        m_runtimeFlags |= kRuntimeFlagEmissionStopped;
    }

    m_systemLifetimeTimer += currentDT;
    if (m_systemLifetimeTimer < m_pEmitterInitData->m_delayBeforeStart)
    {
        return;
    }

    if (m_pEmitterInitData->m_systemLifetime > 0.0f && !(m_runtimeFlags & kRuntimeFlagOneShot) &&
        !(m_runtimeFlags & kRuntimeFlagEmissionStopped) &&
        m_systemLifetimeTimer >= m_pEmitterInitData->m_systemLifetime)
    {
        m_runtimeFlags |= kRuntimeFlagEmissionStopped;
        m_systemLifetimeTimer = m_pEmitterInitData->m_systemLifetime;
        Stop();
    }

    killall = false;
    if (m_pEmitterInitData->m_hardLifetime > 0.0f && m_systemLifetimeTimer >= m_pEmitterInitData->m_hardLifetime)
    {
        killall = true;
    }

    if (m_currRadiusSpeed != 0.0f)
    {
        if (m_pEmitterInitData->m_radiusDrag > FLT_MIN)
        {
            m_currRadiusSpeed -= m_pEmitterInitData->m_radiusSpeed * (currentDT / m_pEmitterInitData->m_radiusDrag);
            if (m_pEmitterInitData->m_radiusSpeed > 0.0f)
            {
                if (m_currRadiusSpeed <= 0.0f)
                {
                    m_currRadiusSpeed = 0.0f;
                }
            }
            else if (m_currRadiusSpeed >= 0.0f)
            {
                m_currRadiusSpeed = 0.0f;
            }
        }
        m_currRadius += m_currRadiusSpeed * currentDT;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagTerrainColor)
    {
        if ((m_runtimeFlags & (kRuntimeFlagUnknown5 | kRuntimeFlagTerrainColorValid)) ==
            (kRuntimeFlagUnknown5 | kRuntimeFlagTerrainColorValid))
        {
            EA_ALIGNED(EVec3, d, 4) = m_combinedMatrix[3];
            float td = 0.1f * m_terrainColorSphere.w;
            d -= m_terrainColorSphere;
            // POTENTIAL RETAIL BUG: ignores d
            if (((EVec3&)m_combinedMatrix.d[3]).MagSq() > td * td)
            {
                m_runtimeFlags &= ~kRuntimeFlagTerrainColorValid;
            }
        }

        if (!(m_runtimeFlags & kRuntimeFlagTerrainColorValid))
        {
            (EVec3&)m_terrainColorSphere = (EVec3&)m_combinedMatrix.d[3];
            m_terrainColor.x = 1.0f;
            m_terrainColor.y = 1.0f;
            m_terrainColor.z = 1.0f;
            m_terrainColor.w = 1.0f;
            m_runtimeFlags |= kRuntimeFlagTerrainColorValid;
        }
    }

    currentFirstUsed = m_firstUsedParticleInPackets;
    int nbKilled = 0;
    currentNbUsed = m_particlesUsedInPackets;
    current = currentFirstUsed;
    for (counter = currentNbUsed; counter != 0; counter--)
    {
        int packetI = current / FastParticlePacket::kNumParticles;
        int partI = current % FastParticlePacket::kNumParticles;
        pPacket = m_arrayOfPackets[packetI];
        float* pTimeAlive = &pPacket->timeAlive[partI];

        float lifetime = m_pEmitterInitData->m_particleLifetime;
        float newTimeAlive = *pTimeAlive + currentDT;
        if (m_pEmitterInitData->m_flags & kEmitterFlagDieOnLastFrame)
        {
            lifetime = DieOnLastFrame_Lifetime(pPacket, partI);
        }

        if ((lifetime >= 0.0f && newTimeAlive > lifetime) || killall)
        {
            *pTimeAlive = lifetime;
            nbKilled++;
        }
        else
        {
            *pTimeAlive = newTimeAlive;
        }

        current++;
        if (current == m_maxParticles)
        {
            current = 0;
        }
    }

    if (nbKilled != 0)
    {
        currentFirstUsed += nbKilled;
        if (currentFirstUsed >= m_maxParticles)
        {
            currentFirstUsed -= m_maxParticles;
        }
        currentNbUsed -= nbKilled;
        m_particlesKilled += nbKilled;
    }
    m_firstUsedParticleInPackets = currentFirstUsed;
    m_particlesUsedInPackets = currentNbUsed;

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2RotateEmitter)
    {
        EMat4& M = m_effectToWorld;
        if (m_pEmitterInitData->m_flags2 & kEmitterFlag2RotateEmitter)
        {
            m_yaw = m_yaw + m_pEmitterInitData->m_yawRotationSpeed * currentDT;
            m_pitch = m_pitch + m_pEmitterInitData->m_pitchRotationSpeed * currentDT;
            Mat4SetEulerAngles34(-m_pEmitterInitData->m_roll, m_pitch, m_yaw, M);
        }
        else
        {
            M.d[0][3] = 0.0f;
            M.d[0][2] = 0.0f;
            M.d[0][1] = 0.0f;
            M.d[1][3] = 0.0f;
            M.d[1][2] = 0.0f;
            M.d[1][0] = 0.0f;
            M.d[2][3] = 0.0f;
            M.d[2][1] = 0.0f;
            M.d[2][0] = 0.0f;
            M.d[2][2] = 1.0f;
            M.d[1][1] = 1.0f;
            M.d[0][0] = 1.0f;
        }
    }

    if ((m_effectFlags & kEffectFlagUseParentOrientation) || (m_pEmitterInitData->m_flags & kEmitterFlagWorldSpace) ||
        *(int*)&m_nudgeTowardsCamera != 0)
    {
        ComputeCombinedMatrix();
    }

    m_timeToNextBurst -= currentDT;
    nbAddedParticles = 0;
    if (currentDT != 0.0f && !(m_effectFlags & kEffectFlagStopped))
    {
        if (currentDT > 1.0f / 15.0f)
        {
            n = 2;
        }
        else
        {
            n = 1;
        }

        while (n-- > 0 && m_timeToNextBurst <= 0.0f)
        {
            float f = UpdateBurst(m_particlesUsedInPackets, 0.0f, &nbAdded, ambientColor);
            nbAddedParticles += nbAdded;
            if (f <= 0.0f)
            {
                break;
            }
        }
    }

    bool bSystemIsEmpty = false;
    if (m_particlesUsedInPackets == 0 &&
        ((m_runtimeFlags & kRuntimeFlagEmitted) || (m_effectFlags & kEffectFlagStopped)))
    {
        if (m_pEmitterInitData->m_particleReservoir >= 0)
        {
            bSystemIsEmpty = m_particlesCreated >= m_pEmitterInitData->m_particleReservoir;
        }
        else if (!(m_effectFlags & kEffectFlagPersistent))
        {
            bSystemIsEmpty = true;
        }
    }

    if ((m_runtimeFlags & kRuntimeFlagOneShot) && (m_runtimeFlags & kRuntimeFlagEmitted))
    {
        m_runtimeFlags |= kRuntimeFlagEmissionStopped;
    }

    m_previousPos.x = m_combinedMatrix.d[3][0];
    m_previousPos.y = m_combinedMatrix.d[3][1];
    m_previousPos.z = m_combinedMatrix.d[3][2];
    m_previousPos.w = m_combinedMatrix.d[3][3];
    m_lastDt = currentDT;
    if (m_pEmitterInitData->m_flags & kEmitterFlagWorldSpace)
    {
        m_combinedMatrix.Id();
    }

    if (bSystemIsEmpty)
    {
        m_runtimeFlags |= kRuntimeFlagEmpty;
        if (m_effectFlags & kEffectFlagDeleteWhenEmpty)
        {
            m_effectFlags |= kEffectFlagFinished;
        }
    }
}

void Effects::FastParticleEmitter::Stop()
{
    m_runtimeFlags |= kRuntimeFlagOneShot | kRuntimeFlagEmissionStopped;
    m_effectFlags &= ~kEffectFlagPersistent;
    m_effectFlags |= kEffectFlagStopped;
    if (m_pEmitterInitData->m_particleReservoir >= 0)
        m_particlesCreated = m_pEmitterInitData->m_particleReservoir;
}

static inline float RandBitsF(unsigned int v)
{
    union
    {
        unsigned int i;
        float f;
    } r;
    r.i = (v & Effects::kFloatMantissaMask) | Effects::kFloatOneBits;
    return r.f - 1.0f;
}

static inline void AddScaled(EVec3& d, float s, const EVec3& v)
{
    float x = d.x;
    float y = d.y;
    float z = d.z;
    d.x = x + s * v.x;
    d.y = y + s * v.y;
    d.z = z + s * v.z;
}

static inline void AddScaled2(EVec3& d, float s, const EVec3& v)
{
    float y;
    float x = d.x;
    y = d.y;
    float z = d.z;
    d.x = x + s * v.x;
    d.y = y + s * v.y;
    d.z = z + s * v.z;
}

static inline void AddF(float& d, float v) { d += v; }

static inline void Rot34(const EMat4& M, const EVec3& s, EVec3& d)
{
    for (int i = 0; i < 3; i++)
    {
        float t = M.d[2][i] * s[2] + (M.d[0][i] * s[0] + M.d[1][i] * s[1]);
        d[i] = t;
    }
}

void Effects::FastParticleEmitter::ComputeDispersionPositionAndVelocity(Effects::FastParticleState* pState,
                                                                        float P,
                                                                        float dP,
                                                                        float)
{
    float sina;
    float cosa;
    float sinb;
    float cosb;
    float vMag;
    float rMag;
    float a;
    float b;
    unsigned int random32bitsValue;

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2Ring)
    {
        cosa = cos(PI * (2.0f * P));
        sina = sin(PI * (2.0f * P));
        pState->Pos0.Set(m_pEmitterInitData->m_minRadius * cosa, -m_pEmitterInitData->m_minRadius * sina, 0.0f);
        pState->Velocity0.Set(0.0f, 0.0f, 0.0f);
        return;
    }

    random32bitsValue = Rand2();
    if (m_pEmitterInitData->m_flags & kEmitterFlagRandomVelocity)
    {
        vMag = m_pEmitterInitData->m_minVelocity + m_pEmitterInitData->m_diffVelocity * RandBitsF(random32bitsValue);
    }
    else
    {
        vMag = m_pEmitterInitData->m_minVelocity;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagRandomRadius)
    {
        a = RandBitsF((random32bitsValue << 16) | (random32bitsValue >> 16));
        if (m_pEmitterInitData->m_flags & kEmitterFlagRadiusSqrt)
        {
            a = fastsqrtf(a);
        }
        rMag = m_currRadius + m_pEmitterInitData->m_diffRadius * a;
    }
    else if (m_pEmitterInitData->m_flags & kEmitterFlagSequential)
    {
        rMag = m_currRadius + m_pEmitterInitData->m_diffRadius * P;
    }
    else
    {
        rMag = m_currRadius;
    }

    random32bitsValue = Rand2();
    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2SequentialArcAngle)
    {
        a = m_pEmitterInitData->m_arcAngle * P;
    }
    else
    {
        a = m_pEmitterInitData->m_arcAngle * RandBitsF(random32bitsValue);
    }

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2RandomDispersionAngle)
    {
        b = m_pEmitterInitData->m_minDispersionAngle +
            m_pEmitterInitData->m_diffDispersionAngle *
                RandBitsF((random32bitsValue << 16) | (random32bitsValue >> 16));
    }
    else if (m_pEmitterInitData->m_flags2 & kEmitterFlag2SequentialDispersionAngle)
    {
        b = m_pEmitterInitData->m_minDispersionAngle + m_pEmitterInitData->m_diffDispersionAngle * P;
    }
    else
    {
        b = m_pEmitterInitData->m_minDispersionAngle;
    }

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2Unknown15)
    {
        float dp = m_pEmitterInitData->m_arcAngle;
        float ds = sinf(m_pEmitterInitData->m_minDispersionAngle + m_pEmitterInitData->m_diffDispersionAngle) -
                   sinf(m_pEmitterInitData->m_minDispersionAngle);
        float d = __fabs(ds * (dP * dp));
        if (d > 1e-12f)
        {
            float ood = 1.0f / fastsqrtf(FLT_MIN + d);
            a = ood * (P * ds);
            b = ood * (P * dp);
            a = dp * (a - (int)a);
            b = ds * (b - (int)b) + (float)sin(m_pEmitterInitData->m_minDispersionAngle);
            b = b < -1.0f ? -1.0f : (b > 1.0f ? 1.0f : b);
            b = asin(b);
        }
        else
        {
            a = b = 0.0f;
        }
    }

    SinCosf(a, sina, cosa);
    SinCosf(b, sinb, cosb);
    float rCosB = rMag * cosb;
    pState->Pos0.Set(rCosB * cosa, -rCosB * sina, rMag * sinb);
    float vCosB = vMag * cosb;
    pState->Velocity0.Set(vCosB * cosa, -vCosB * sina, vMag * sinb);

    if (m_pEmitterInitData->m_flags & kEmitterFlagUseSystemSize)
    {
        float x;
        float y;
        float z;
        if (m_pEmitterInitData->m_flags & kEmitterFlagSystemSizeEllipsoid)
        {
            random32bitsValue = Rand2();
            a = TWO_PI * RandBitsF(random32bitsValue);
            SinCosf(a, sina, cosa);
            b = TWO_PI * RandBitsF((random32bitsValue << 16) | (random32bitsValue >> 16));
            SinCosf(b, sinb, cosb);

            if (m_pEmitterInitData->m_flags & kEmitterFlagSystemSizeFilled)
            {
                float r = Rand2f();
                if (m_pEmitterInitData->m_flags & kEmitterFlagSystemSizeHollow)
                {
                    float dy = m_pEmitterInitData->m_systemSize.z;
                    if (dy && dy > m_pEmitterInitData->m_diffRadius)
                    {
                        float f = m_pEmitterInitData->m_diffRadius / dy;
                        if (r < f)
                        {
                            r = f + (1.0f - f) * r;
                        }
                    }
                }

                x = r * sinb;
                y = r * cosb;
                z = x * sina;
                x *= cosa;
            }
            else if (m_pEmitterInitData->m_systemSize.z)
            {
                x = sinb;
                y = cosb;
                z = x * sina;
                x *= cosa;
            }
            else
            {
                x = cosa;
                y = 0.0f;
                z = sina;
            }

            if (!(m_pEmitterInitData->m_flags2 & kEmitterFlag2RandomDispersionAngle))
            {
                pState->Velocity0.x = vMag * x;
                pState->Velocity0.y = -vMag * z;
                pState->Velocity0.z = vMag * y;
            }
        }
        else
        {
            random32bitsValue = Rand2();
            x = RandBitsF(random32bitsValue);
            y = RandBitsF((random32bitsValue << 8) | (random32bitsValue >> 24));
            random32bitsValue = (random32bitsValue << 16) | (random32bitsValue >> 16);
            z = RandBitsF(random32bitsValue);

            if (m_pEmitterInitData->m_flags & kEmitterFlagSystemSizeHollow)
            {
                float dy = m_pEmitterInitData->m_systemSize.z;
                if (dy && dy > m_pEmitterInitData->m_diffRadius)
                {
                    float f = m_pEmitterInitData->m_diffRadius / dy;
                    if (x < f && y < f && z < f)
                    {
                        if (random32bitsValue & 1)
                        {
                            y = f + (1.0f - f) * y;
                        }
                        else if (random32bitsValue & 2)
                        {
                            x = f + (1.0f - f) * x;
                        }
                        else
                        {
                            z = f + (1.0f - f) * z;
                        }
                    }
                }
            }

            random32bitsValue = Rand2();
            x *= (int)(random32bitsValue & 2) - 1;
            y *= (float)((int)(((random32bitsValue << 8) | (random32bitsValue >> 24)) & 2) - 1);
            z *= (float)((int)(((random32bitsValue << 16) | (random32bitsValue >> 16)) & 2) - 1);
            if (m_pEmitterInitData->m_flags & kEmitterFlagSequential)
            {
                y = 2.0f * P - 1.0f;
            }
        }

        pState->Pos0.x += x * m_pEmitterInitData->m_systemSize.x;
        pState->Pos0.y += -z * m_pEmitterInitData->m_systemSize.y;
        pState->Pos0.z += y * m_pEmitterInitData->m_systemSize.z;
    }

    if (m_pEmitterInitData->m_flags & kEmitterFlagWorldSpace)
    {
        Rot34(*gpCurrentMatrix1Ptr, pState->Pos0, pState->Pos0);
        AddF(pState->Pos0.x, gpCurrentMatrix1Ptr->d[3][0]);
        AddF(pState->Pos0.y, gpCurrentMatrix1Ptr->d[3][1]);
        AddF(pState->Pos0.z, gpCurrentMatrix1Ptr->d[3][2]);
        Rot34(*gpCurrentMatrix1Ptr, pState->Velocity0, pState->Velocity0);
    }

    if (m_lastDt > 0.00001f)
    {
        if (m_pEmitterInitData->m_flags & kEmitterFlagWorldSpace)
        {
            EA_ALIGNED(EVec4, DP, 4);
            DP = (EVec3&)m_combinedMatrix[3];
            (EVec3&)DP -= (EVec3&)m_previousPos;
            float f = -Rand2f();
            AddScaled(pState->Pos0, f, DP);
        }

        if (m_pEmitterInitData->m_flags2 & kEmitterFlag2InheritEmitterVelocity)
        {
            EVec4 DP;
            DP = (EVec3&)m_combinedMatrix[3];
            (EVec3&)DP -= (EVec3&)m_previousPos;
            AddScaled2(pState->Velocity0, (m_pEmitterInitData->m_useEmitterVelocity / m_lastDt), DP);
        }
    }
}

float Effects::FastParticleEmitter::DieOnLastFrame_Lifetime(Effects::FastParticlePacket* pPacket, unsigned int i)
{
    Effects::FastParticleState* pState = &pPacket->state[i];
    float lifetime = m_pEmitterInitData->m_uvanimPeriod *
                     (1.0f + (int)(m_pEmitterInitData->m_particleLifetime * m_pEmitterInitData->m_uvanimOOPeriod));

    if (m_pEmitterInitData->m_flags & kEmitterFlagRandomUVAnimOffset)
    {
        float f = (1.0f / (float)kUVAnimOffsetMask) * (*(unsigned int*)&pState->Pos0.x & kUVAnimOffsetMask);
        f -= m_pEmitterInitData->m_uvanimPeriod * (int)(f * m_pEmitterInitData->m_uvanimOOPeriod);
        lifetime -= f;
    }

    lifetime = lifetime > 0.0f ? lifetime : 0.0f;
    return lifetime;
}

static inline float FpeClamp(const float& v, float lo, const float& hi) { return v < lo ? lo : (v > hi ? hi : v); }

static inline void Vec3AddScaled(EVec3& d, const EVec3& a, float s, const EVec3& b)
{
    d[0] = a[0] + s * b[0];
    d[1] = a[1] + s * b[1];
    d[2] = a[2] + s * b[2];
}

void Effects::FastParticleEmitter::Render(ERC* prc) { DoSimulationAndRender(prc); }

void Effects::FastParticleEmitter::DoSimulationAndRender(ERC* pRC)
{
    int particleCount = m_particlesUsedInPackets;
    int current = m_firstUsedParticleInPackets;
    s_renderBufferIndex = 0;
    if (m_alphaScale < 1.0f / 256.0f)
    {
        return;
    }

    const FastParticleParticleInitData& particleInit = m_pParticleBirthData->m_particleInit;
    pRC->ModelMatrixId();
    m_pEmitterShader->Select(pRC, 0);
    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2StencilTest)
    {
        pRC->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 1);
    }

    EMat4 particleDrawMat;
    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2DrawWorldAligned)
    {
        particleDrawMat.Id();
    }
    else if (m_pEmitterInitData->m_flags2 & kEmitterFlag2DrawEmitterAligned)
    {
        particleDrawMat = m_combinedMatrix;
        particleDrawMat[3][0] = 0.0f;
        particleDrawMat[3][1] = 0.0f;
        particleDrawMat[3][2] = 0.0f;
        particleDrawMat[3][3] = 1.0f;
    }
    else if (EWindow::m_pCurrent3DWindow != NULL)
    {
        particleDrawMat.Transpose(EWindow::m_pCurrent3DWindow->m_mLookAt);
    }

    FastParticleQuad particleQuad;
    int submittedParticles = 0;
    for (; particleCount > 0; particleCount--, current++)
    {
        if (current >= m_maxParticles)
        {
            current = 0;
        }
        int particleIndex = current % FastParticlePacket::kNumParticles;
        FastParticlePacket* pPacket = m_arrayOfPackets[current / FastParticlePacket::kNumParticles];
        FastParticleState* pState = &pPacket->state[particleIndex];

        float timeAlive = pPacket->timeAlive[particleIndex];
        float size = pPacket->size0[particleIndex] + particleInit.size_delta * timeAlive;
        size = size < particleInit.MaxSize ? size : particleInit.MaxSize;
        if (size <= 0.005f)
        {
            continue;
        }

        EVec4 tmpV;
        (EVec3&)tmpV = particleInit.RGBA_delta;
        tmpV.w = pPacket->alphaDelta[particleIndex];
        EVec4 rgba;
        rgba.x = tmpV.x * timeAlive;
        rgba.y = tmpV.y * timeAlive;
        rgba.z = tmpV.z * timeAlive;
        rgba.w = tmpV.w * timeAlive;
        rgba.x += particleInit.RGBA0.x;
        rgba.y += particleInit.RGBA0.y;
        rgba.z += particleInit.RGBA0.z;
        rgba.w += particleInit.RGBA0.w;
        rgba.w = particleInit.AlphaIn0 + timeAlive * particleInit.AlphaInRate < rgba.w ?
                     particleInit.AlphaIn0 + timeAlive * particleInit.AlphaInRate :
                     rgba.w;

        bool bMirrorUV;
        if (m_pEmitterInitData->m_flags &
            (kEmitterFlagSequential | kEmitterFlagTerrainColor | kEmitterFlagRandomColor | kEmitterFlagRandomGrey))
        {
            rgba.x *= (1.0f / kABGR1555One) * (pPacket->ABGR1555[particleIndex] & kABGR1555ChannelMask);
            rgba.y *= (1.0f / kABGR1555One) *
                      ((pPacket->ABGR1555[particleIndex] >> kABGR1555GreenShift) & kABGR1555ChannelMask);
            rgba.z *= (1.0f / kABGR1555One) *
                      ((pPacket->ABGR1555[particleIndex] >> kABGR1555BlueShift) & kABGR1555ChannelMask);
            bMirrorUV = (pPacket->ABGR1555[particleIndex] >> kABGR1555MirrorUVShift) & 1;
        }
        else
        {
            bMirrorUV = false;
        }

        rgba.x = FpeClamp(rgba.x, particleInit.RGBAmin.x, particleInit.RGBAmax.x);
        rgba.y = FpeClamp(rgba.y, particleInit.RGBAmin.y, particleInit.RGBAmax.y);
        rgba.z = FpeClamp(rgba.z, particleInit.RGBAmin.z, particleInit.RGBAmax.z);
        rgba.w = FpeClamp(rgba.w, particleInit.RGBAmin.w, particleInit.RGBAmax.w);
        if (m_alphaScale < 0.99f)
        {
            rgba.w = rgba.w * m_alphaScale;
        }
        if (2.0f * rgba.w < 1.0f)
        {
            continue;
        }

        float val = 1.0f + particleInit.Drag * timeAlive;
        val *= val;
        val *= val;
        val = 1.0f - 1.0f / val;

        EVec4 worldPos;
        tmpV = pState->Velocity0;
        tmpV.x -= particleInit.Acceleration.x;
        tmpV.y -= particleInit.Acceleration.y;
        tmpV.z -= particleInit.Acceleration.z;
        tmpV *= particleInit.oneOverDrag;
        Vec3AddScaled(worldPos, pState->Pos0, timeAlive, particleInit.Acceleration);
        worldPos += tmpV * val;

        float tMin = timeAlive;
        tMin = tMin < particleInit.rotationTime ? tMin : particleInit.rotationTime;
        float angle = particleInit.rotationDeceleration;
        angle = 1.0f - angle * tMin;
        float angle0 = PI - pState->Angle0;
        angle = angle0 + tMin * (pState->AngleDelta * angle);

        float fRandomTimeOffset = 0.0f;
        if (m_pEmitterInitData->m_flags & kEmitterFlagRandomUVAnimOffset)
        {
            unsigned int uiRandomTimeOffset = (*(unsigned int*)&pState->Pos0.x & kFloatMantissaMask) | kFloatOneBits;
            fRandomTimeOffset = *(float*)&uiRandomTimeOffset;
            fRandomTimeOffset *= particleInit.randomFirstFrameMultiplier;
        }

        if (particleInit.nbFramesU > 1.0f)
        {
            float du = particleInit.animSpeedU * (timeAlive + fRandomTimeOffset);
            unsigned int iFrameU = (int)du;
            du = particleInit.nbFramesU * (du - (int)iFrameU);
            iFrameU = (int)du;
            float uLeft = iFrameU * particleInit.oneOverNbFramesU;
            float uRight = (iFrameU + 1) * particleInit.oneOverNbFramesU;
            particleQuad.m_texCoords.x = uLeft;
            particleQuad.m_texCoords.y = uRight;
        }
        else
        {
            particleQuad.m_texCoords.x = 0.0f;
            particleQuad.m_texCoords.y = 1.0f;
        }

        if (particleInit.nbFramesV > 1.0f)
        {
            float dv = particleInit.animSpeedV * (timeAlive + fRandomTimeOffset);
            unsigned int iFrameV = (int)dv;
            dv = particleInit.nbFramesV * (dv - (int)iFrameV);
            iFrameV = (int)dv;
            float uTop = iFrameV * particleInit.oneOverNbFramesV;
            float uBottom = (iFrameV + 1) * particleInit.oneOverNbFramesV;
            particleQuad.m_texCoords.z = uTop;
            particleQuad.m_texCoords.w = uBottom;
        }
        else
        {
            particleQuad.m_texCoords.z = 0.0f;
            particleQuad.m_texCoords.w = 1.0f;
        }

        if (bMirrorUV)
        {
            particleQuad.m_texCoords.x = -particleQuad.m_texCoords.x;
            particleQuad.m_texCoords.y = -particleQuad.m_texCoords.y;
        }

        particleQuad.m_quadIndex = submittedParticles++;
        RenderQuad(pRC, particleQuad, angle, rgba, size, worldPos, particleInit, particleDrawMat);
    }

    if (s_renderBufferIndex <= s_renderBufferSize - 8)
    {
        // POTENTIAL RETAIL BUG: draws stale quad when empty
        pRC->QuadList(s_renderBufferIndex + 4, (const float*)s_vertArray, (const float*)s_texCoordArray,
                      (const unsigned char*)s_colorArray, NULL, NULL, false);
    }

    if (m_pEmitterInitData->m_flags2 & kEmitterFlag2StencilTest)
    {
        pRC->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_NONE, 0);
    }
}

static inline void SetQuadVertex(EVec4& v, const EVec3& a, const EVec3& b)
{
    v = a;
    v += b;
}

static inline unsigned int PackChannels(float a, float b, float r, float g)
{
    int ia;
    int ib;
    int ir;
    int ig = (int)g;
    ir = (int)r;
    ib = (int)b;
    ia = (int)a;
    return (((ib & 0xFF) << 8) | (ia & 0xFF)) | ((ir << 24) | ((ig & 0xFF) << 16));
}

static inline unsigned int PackColor(const EVec4& rgba) { return PackChannels(rgba.w, rgba.z, rgba.x, rgba.y); }

inline void Effects::FastParticleEmitter::RenderQuad(ERC* pRC,
                                                     Effects::FastParticleQuad& quad,
                                                     float rotation,
                                                     EVec4& rgba,
                                                     float size,
                                                     EVec4& worldPos,
                                                     const Effects::FastParticleParticleInitData& init,
                                                     const EMat4& mat)
{
    EVec4 vToTopLeft;
    EVec4 vToTopRight;
    EVec4 vOffset;
    float scale = 0.5f * (0.99999994f * size);
    float dy;
    float sinA;
    float cosA;

    s_renderBufferIndex = (quad.m_quadIndex * 4) % s_renderBufferSize;
    rgba.w *= 2.0f;
    // RETAIL BUG: the clamped alpha is discarded, so an alpha above 255 wraps when packed into the colour
    rgba.w < 0.0f ? 0.0f : (rgba.w > 255.0f ? 255.0f : rgba.w);
    const unsigned int color = PackColor(rgba);
    ((unsigned int*)s_colorArray)[s_renderBufferIndex] = color;
    ((unsigned int*)s_colorArray)[s_renderBufferIndex + 1] = color;
    ((unsigned int*)s_colorArray)[s_renderBufferIndex + 2] = color;
    ((unsigned int*)s_colorArray)[s_renderBufferIndex + 3] = color;

    int phasein = (float)kRotationSteps * (1.0f / TWO_PI * rotation);
    float modphase = (phasein & (kRotationStepsPerQuarter - 1)) / (float)kRotationStepsPerQuarter;
    int quarter = phasein & (kRotationSteps - kRotationStepsPerQuarter);
    if (quarter == 0)
    {
        float tA = modphase - 0.5f;
        float temp = 0.71256757f + (-0.8502703f * tA) * tA;
        sinA = temp + tA;
        cosA = temp - tA;
    }
    else if (quarter == kRotationStepsPerQuarter)
    {
        float tA = 0.5f - modphase;
        float temp = 0.71256757f + (-0.8502703f * tA) * tA;
        sinA = tA + temp;
        cosA = tA - temp;
    }
    else if (quarter == 2 * kRotationStepsPerQuarter)
    {
        float tA = modphase - 0.5f;
        float temp = (0.8502703f * tA) * tA - 0.71256757f;
        sinA = temp - tA;
        cosA = temp + tA;
    }
    else
    {
        float tA = modphase - 0.5f;
        float temp = 0.71256757f + (-0.8502703f * tA) * tA;
        sinA = tA - temp;
        cosA = tA + temp;
    }

    float dx = scale * (cosA - sinA);
    dy = scale * (sinA + cosA);

    float offsetU = init.offsetU - 1.0f;
    float offsetV = init.offsetV - 1.0f;
    float localOffsetU = 0.5f * (offsetU + offsetV);
    float localOffsetV = 0.5f * (offsetV - offsetU);
    float rotOffsetU = localOffsetU * dx - localOffsetV * dy;
    float rotOffsetV = localOffsetU * dy + localOffsetV * dx;

    worldPos = Vec3TransformPoint(m_combinedMatrix, worldPos);
    Vec3CombineRows(mat, rotOffsetU, rotOffsetV, vOffset);
    worldPos += (EVec3&)vOffset;

    vToTopLeft.x = dx * mat[0].x + dy * mat[1].x;
    vToTopLeft.y = dx * mat[0].y + dy * mat[1].y;
    vToTopLeft.z = dx * mat[0].z + dy * mat[1].z;
    vToTopRight.x = -dy * mat[0].x + dx * mat[1].x;
#ifdef FORCE_WII_MATCH
    if (quad.m_quadIndex)
    {
        dx = dx;
    }
#endif
    vToTopRight.y = -dy * mat[0].y + dx * mat[1].y;
    vToTopRight.z = -dy * mat[0].z + dx * mat[1].z;

    SetQuadVertex(s_vertArray[s_renderBufferIndex], worldPos, vToTopLeft);
    SetQuadVertex(s_vertArray[s_renderBufferIndex + 1], (EVec3&)vToTopRight * -1.0f, worldPos);
    SetQuadVertex(s_vertArray[s_renderBufferIndex + 2], (EVec3&)vToTopLeft * -1.0f, worldPos);
    SetQuadVertex(s_vertArray[s_renderBufferIndex + 3], worldPos, vToTopRight);

    s_texCoordArray[s_renderBufferIndex].Set(quad.m_texCoords.x, quad.m_texCoords.w);
    s_texCoordArray[s_renderBufferIndex + 1].Set(quad.m_texCoords.x, quad.m_texCoords.z);
    s_texCoordArray[s_renderBufferIndex + 2].Set(quad.m_texCoords.y, quad.m_texCoords.z);
    s_texCoordArray[s_renderBufferIndex + 3].Set(quad.m_texCoords.y, quad.m_texCoords.w);

    if (s_renderBufferIndex + 4 == s_renderBufferSize)
    {
        pRC->QuadList(s_renderBufferSize, &s_vertArray[0].x, &s_texCoordArray[0].x, (const unsigned char*)s_colorArray,
                      NULL, NULL, false);
    }
}

bool Effects::FastParticleEmitter::Accept(Effects::EffectsVisitor& v) { return v.Visit(*this); }
