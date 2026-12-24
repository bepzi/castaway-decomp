#ifndef COMMON_ENGINE_EFFECTS_FASTPARTICLEEMITTER_H
#define COMMON_ENGINE_EFFECTS_FASTPARTICLEEMITTER_H

#include "common/engine/effects/effect.h"
#include "common/engine/effects/fastparticlebirthdata.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"

class EMat4;
class ERC;
class ERTexture;
class EShader;
class EVec2;
class EVec3;
class EVec4;
namespace Effects
{
    class EffectsVisitor;
    struct FastParticleEmitterDescription;
    struct FastParticleEmitterInitData;
    struct FastParticleQuad;
} // namespace Effects

class REffectsEmitter;

namespace Effects
{
    enum RuntimeFlag
    {
        kRuntimeFlagOneShot = 1 << 2,
        kRuntimeFlagEmitted = 1 << 4,
        kRuntimeFlagUnknown5 = 1 << 5,
        kRuntimeFlagEmissionStopped = 1 << 11,
        kRuntimeFlagEmpty = 1 << 15,
        kRuntimeFlagTerrainColorValid = 1 << 16
    };

    struct FastParticleState
    {
        EVec3 Pos0;
        float Angle0;
        EVec3 Velocity0;
        float AngleDelta;
    };
    struct FastParticlePacket
    {
        static const int kNumParticles = 16;

#if defined(EA_PLATFORM_PS2)
        unsigned int vifUnpackRanges;
        unsigned short ranges[2];
        unsigned int vifUnpackTimes;
#endif
        float timeAlive[kNumParticles];
        float size0[kNumParticles];
        float alphaDelta[kNumParticles];
#if defined(EA_PLATFORM_PS2)
        unsigned int vifUnpackStates;
#endif
        FastParticleState state[kNumParticles];
#if defined(EA_PLATFORM_PS2)
        unsigned int vifUnpackColors;
#endif
        unsigned short ABGR1555[kNumParticles];
#if defined(EA_PLATFORM_PS2)
        unsigned int vifRun;
        unsigned int vifPadding[2];
#endif
    };
    class FastParticleEmitter : public Effects::Effect
    {
    public:
        static const int s_renderBufferSize = 256;

    public:
        virtual ~FastParticleEmitter();
        virtual void Update(float currentDT, EVec3& ambientColor);
        virtual void Render(ERC* prc);
        virtual void Stop();
        virtual bool Accept(Effects::EffectsVisitor& v);
        void SetAlphaScale(float alphaScale) { m_alphaScale = alphaScale; }
        static void InitModule();
        static void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
        static void operator delete(void* p) { MainHeap()->Free(p); }
        void SyncTimers(const FastParticleEmitter& other)
        {
            m_lastDt = other.m_lastDt;
            m_timeToNextBurst = other.m_timeToNextBurst;
            m_systemLifetimeTimer = other.m_systemLifetimeTimer;
        }
        FastParticleEmitter();
        FastParticleEmitter(const Effects::Effect::ClientParams& params);
        void FreeParticlePackets();
        void SharedInitPart1();
        bool SharedInitPart2();
        bool PreRollParticles();
        bool AllocateParticlePackets(int n);
        bool Init(REffectsEmitter& resourceData);
        bool Init(const Effects::FastParticleEmitterDescription& description);
        float UpdateBurst(int currentCount, float T, int* nbAddedParticles, EVec3& ambientColor);
        int AddBurst(int nbParticles, float T0, EVec3& ambientColor);
        void RotateEmitter(float dt);
        static void InitParticlePool();
        void ComputeCombinedMatrix();
        void ComputeDispersionPositionAndVelocity(Effects::FastParticleState* pState, float P, float dP, float);
        float DieOnLastFrame_Lifetime(Effects::FastParticlePacket* pPacket, unsigned int i);
        void DoSimulationAndRender(ERC* pRC);
#if defined(EA_PLATFORM_PS2)
        static void InitVU1Buffers();
        void InitPacketVifCodes();
#endif
        void RenderQuad(ERC* pRC,
                        Effects::FastParticleQuad& quad,
                        float rotation,
                        EVec4& rgba,
                        float size,
                        EVec4& worldPos,
                        const Effects::FastParticleParticleInitData& init,
                        const EMat4& mat);

        int m_runtimeFlags;
        float m_alphaScale;
        float m_lastDt;
        float m_timeToNextBurst;
        float m_systemLifetimeTimer;
        int m_particlesCreated;
        int m_particlesKilled;
        signed short m_nbPackets;
        signed short m_maxParticles;
        float m_emitterScale;
        float m_emitterScaleSpeed;
        float m_yaw;
        float m_pitch;
        float m_burstPeriod;
        float m_burstParticleCountScale;
        float m_currRadius;
        float m_currRadiusSpeed;
        Effects::FastParticleEmitterInitData* m_pEmitterInitData;
        FastParticleBirthData* m_pParticleBirthData;

        static int s_renderBufferIndex;
        static EVec4 s_vertArray[s_renderBufferSize];
        static EVec2 s_texCoordArray[s_renderBufferSize];
        static unsigned int s_colorArray[s_renderBufferSize];

    private:
        ERTexture* m_pTexture;
        unsigned short m_particlesUsedInPackets;
        unsigned short m_firstUsedParticleInPackets;
        Effects::FastParticlePacket** m_arrayOfPackets;
        REffectsEmitter* m_pBinaryResource;
        float m_nudgeTowardsCamera;
#if defined(EA_PLATFORM_REVOLUTION)
        EShader* m_pEmitterShader;
#endif
    } __attribute__((aligned(8)));
} // namespace Effects

#endif
