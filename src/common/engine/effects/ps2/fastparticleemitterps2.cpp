#include "common/engine/effects/fastparticleemitter.h"
#include "common/engine/effects/fastparticleemitterinitdata.h"
#include "common/engine/effects/fastparticlebirthdata.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2vu1.h"
#include "common/engine/resource/e_rtexture.h"
#include <eekernel.h>
#include <eestruct.h>
#include <libvifpk.h>

extern "C"
{
    extern unsigned int FastParticleVU_Aligned[];
    extern unsigned int FastParticleVU_Billboard[];
}

struct EmitterConstants
{
    EMat4 matrix;
    EVec4 screenCenter;
    EVec4 screenScale;
    EVec4 colorScale;
};

static const int kNumEmitterConstants = sizeof(EmitterConstants) / sizeof(EPs2Quadword);
static const int kNumBirthDataQuadwords = sizeof(FastParticleBirthDataPs2) / sizeof(EPs2Quadword);
static const int kNumPacketQuadwords = sizeof(Effects::FastParticlePacket) / sizeof(EPs2Quadword);

static const int kVuBufferBase = 73;
static const int kVuBufferOffset = 293;
static const int kVuDefaultBufferOffset = 270;
static const int kVuPacketTimes = 1;
static const int kVuPacketColors = kVuPacketTimes + 3 * Effects::FastParticlePacket::kNumParticles;
static const int kVuPacketStates = kVuPacketColors + Effects::FastParticlePacket::kNumParticles;
static const int kVuEmitterConstants = 931;
static const int kVuBirthData = kVuEmitterConstants + kNumEmitterConstants;

static const int kGsCenter = 2048;
static const uint64_t kZBufWriteMask = (uint64_t)1 << 32;

static int s_vuBufferBase = 0;
static int s_vuBufferOffset = 0;
static int s_nUnknown = 1;

void Effects::FastParticleEmitter::InitVU1Buffers()
{
    s_vuBufferBase = kVuBufferBase;
    s_vuBufferOffset = kVuBufferOffset;
}

void FastParticleBirthDataPs2::InitTags(int emitterFlags2)
{
    m_vifUnpack[0] = 0;
    m_vifUnpack[1] = (uint64_t)SCE_VIF1_SET_UNPACK(kVuBirthData, 10, SCE_VIF1_V4_32) << 32;

    m_gifTag[0] = SCE_GIF_SET_TAG(Effects::FastParticlePacket::kNumParticles, 1, 1,
                                  SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 0, 1, 0, 1, 0, 0, 0, 0), SCE_GIF_PACKED, 3);
    m_gifTag[1] = SCE_GS_ST | (SCE_GS_RGBAQ << 4) | (SCE_GS_XYZF2 << 8);

    if (emitterFlags2 & (Effects::kEmitterFlag2DrawWorldAligned | Effects::kEmitterFlag2DrawEmitterAligned))
    {
        m_vifRun[0] = SCE_VIF1_SET_MSCALF((int)FastParticleVU_Aligned >> 3);
    }
    else
    {
        m_vifRun[0] = SCE_VIF1_SET_MSCALF((int)FastParticleVU_Billboard >> 3);
    }
    m_vifRun[1] = 0;
}

void Effects::FastParticleEmitter::InitPacketVifCodes()
{
    for (int i = 0; i < m_nbPackets; i++)
    {
        FastParticlePacket* pPacket = m_arrayOfPackets[i];
        pPacket->vifUnpackRanges = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, 1, SCE_VIF1_V4_8);
        pPacket->vifUnpackTimes = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | kVuPacketTimes,
                                                      3 * FastParticlePacket::kNumParticles, SCE_VIF1_S_32);
        pPacket->vifUnpackStates = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | kVuPacketStates,
                                                       2 * FastParticlePacket::kNumParticles, SCE_VIF1_V4_32);
        pPacket->vifUnpackColors =
            SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | SCE_VIF1_UNPACK_UNSIGNED | kVuPacketColors,
                                FastParticlePacket::kNumParticles, SCE_VIF1_V4_5);
        pPacket->vifRun = SCE_VIF1_SET_MSCNT();
        pPacket->vifPadding[0] = SCE_VIF1_SET_NOP();
        pPacket->vifPadding[1] = SCE_VIF1_SET_NOP();
    }
}

void Effects::FastParticleEmitter::DoSimulationAndRender(ERC* pRC)
{
    EPs2ImmediateRC* pPs2RC = (EPs2ImmediateRC*)pRC;
    float alphaScale = m_alphaScale;
    int particleCount = m_particlesUsedInPackets;
    EPs2Quadword* pStart = pPs2RC->GetPacketPointer();
    if (particleCount != 0 && m_pTexture != NULL && alphaScale > 0.005f)
    {
        uint64_t savedZBuf = pPs2RC->m_hardware.contexts[0].zBuf.value;
        uint64_t savedTest = pPs2RC->m_hardware.contexts[0].test.value;
        uint64_t savedAlpha = pPs2RC->m_hardware.contexts[0].alpha.value;
        uint64_t savedXYOffset = pPs2RC->m_hardware.contexts[0].xyOffset.value;

        pPs2RC->SetCombineMode(0, 0);
        pPs2RC->Texture(m_pTexture->m_pTexture, 0);
        pPs2RC->UpdateState(s_nUnknown);

        if (m_pEmitterInitData->m_flags2 & (kEmitterFlag2DrawWorldAligned | kEmitterFlag2DrawEmitterAligned))
        {
            if (m_pEmitterInitData->m_flags2 & kEmitterFlag2DrawWorldAligned)
            {
                pPs2RC->ModelMatrixId();
            }
            else if (m_pEmitterInitData->m_flags2 & kEmitterFlag2DrawEmitterAligned)
            {
                EMat4 particleDrawMat;
                particleDrawMat = m_combinedMatrix;
                particleDrawMat[3][0] = 0.0f;
                particleDrawMat[3][1] = 0.0f;
                particleDrawMat[3][2] = 0.0f;
                particleDrawMat[3][3] = 1.0f;
                pPs2RC->ModelMatrices(&particleDrawMat, 1);
            }
            pPs2RC->SetMicroProgram(kMicroProgramAligned);
        }
        else
        {
            pPs2RC->SetMicroProgram(kMicroProgramBillboard);
        }

        uint64_t alpha;
        if (m_pEmitterInitData->m_flags & kEmitterFlagBlendAdditive)
        {
            alpha = SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_ZERO, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 128);
        }
        else if (m_pEmitterInitData->m_flags & kEmitterFlagBlendSubtractive)
        {
            alpha = SCE_GS_SET_ALPHA(SCE_GS_ALPHA_ZERO, SCE_GS_ALPHA_CS, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 128);
        }
        else
        {
            alpha = SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_CD, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 128);
        }

        uint64_t test = SCE_GS_SET_TEST(
            1, m_pEmitterInitData->m_uiAlphaTestValue ? SCE_GS_ALPHA_GEQUAL : SCE_GS_ALPHA_ALWAYS,
            m_pEmitterInitData->m_uiAlphaTestValue, 0, (m_pEmitterInitData->m_flags2 & kEmitterFlag2StencilTest) != 0,
            1, 1, !(m_pEmitterInitData->m_flags2 & kEmitterFlag2NoZTest) ? SCE_GS_DEPTH_GEQUAL : SCE_GS_DEPTH_ALWAYS);

        int halfWidth = _ps2Gfx.GetScreenXSize() >> 1;
        int halfHeight = _ps2Gfx.GetScreenYSize() >> 1;
        EPs2Quadword* pPacket = pPs2RC->ReservePacket(6);
        if (pPacket)
        {
            pPacket->Set(DmaCnt(5), VifCodes(SCE_VIF1_SET_FLUSH(), SCE_VIF1_SET_DIRECT(5)));
            pPacket++;
            pPacket->Set(SCE_GIF_SET_TAG(4, 1, 0, 0, SCE_GIF_PACKED, 1), SCE_GIF_PACKED_AD);
            pPacket++;
            pPacket->Set(alpha, SCE_GS_ALPHA_1);
            pPacket++;
            pPacket->Set(test, SCE_GS_TEST_1);
            pPacket++;

            uint64_t zBuf = (m_pEmitterInitData->m_flags2 & kEmitterFlag2ZWrite ?
                                 0 :
                                 pPs2RC->m_hardware.contexts[0].zBuf.value | kZBufWriteMask) |
                            (m_pEmitterInitData->m_flags2 & kEmitterFlag2ZWrite ?
                                 pPs2RC->m_hardware.contexts[0].zBuf.value & ~kZBufWriteMask :
                                 0);
            pPacket->Set(zBuf, SCE_GS_ZBUF_1);
            pPacket++;
            pPacket->Set(SCE_GS_SET_XYOFFSET((kGsCenter - halfWidth) << 4, (kGsCenter - halfHeight) << 4),
                         SCE_GS_XYOFFSET_1);
            pPacket++;
            pPs2RC->SetPacketPointer(pPacket);
        }

        if (pPacket == NULL)
        {
            pPs2RC->SetPacketPointer(pStart);
            return;
        }

        pPacket = pPs2RC->ReservePacket(kNumEmitterConstants + m_nbPackets + 6);
        if (pPacket)
        {
            pPacket->Set(DmaCnt(kNumEmitterConstants + 2), 0);
            pPacket++;
            pPacket->Set(VifCodes(SCE_VIF1_SET_FLUSH(), SCE_VIF1_SET_NOP()),
                         VifCodes(SCE_VIF1_SET_STMOD(0), SCE_VIF1_SET_STCYCL(1, 1)));
            pPacket++;
            pPacket->Set(VifCodes(SCE_VIF1_SET_BASE(s_vuBufferBase), SCE_VIF1_SET_OFFSET(s_vuBufferOffset)),
                         VifCodes(SCE_VIF1_SET_NOP(),
                                  SCE_VIF1_SET_UNPACK(kVuEmitterConstants, kNumEmitterConstants, SCE_VIF1_V4_32)));

            EmitterConstants* pConstants = (EmitterConstants*)(pPacket + 1);
            pConstants->matrix = m_combinedMatrix;
            pConstants->screenCenter.Set(kGsCenter, kGsCenter, 2000.1f, 2000.0f);
            float width = _ps2Gfx.GetScreenXSize();
            float height = _ps2Gfx.GetScreenYSize();
            pConstants->screenScale.Set(1.0f, width / height, width * 0.5f, width * 0.5f);
            pConstants->colorScale.Set(0.0f, 255.0f, m_alphaScale, 0.0f);
            pPacket = (EPs2Quadword*)(pConstants + 1);

            pPacket->Set(DmaRef(m_pParticleBirthData, kNumBirthDataQuadwords), 0);
            pPacket++;

            int first = m_firstUsedParticleInPackets;
            int lastPacket = -1;
            while (particleCount != 0)
            {
                int packetIndex = first / FastParticlePacket::kNumParticles;
                int firstInPacket = first % FastParticlePacket::kNumParticles;
                FastParticlePacket* pParticles = m_arrayOfPackets[packetIndex];
                int available = FastParticlePacket::kNumParticles - firstInPacket;
                int count = available < particleCount ? available : particleCount;

                if (packetIndex == lastPacket)
                {
                    pParticles->ranges[1] = ((firstInPacket + count) << 8) | firstInPacket;
                }
                else
                {
                    pParticles->ranges[0] = ((firstInPacket + count) << 8) | firstInPacket;
                    pParticles->ranges[1] = 0;
                    if (count < FastParticlePacket::kNumParticles)
                    {
                        lastPacket = packetIndex;
                    }
                    pPacket->Set(DmaRef(pParticles, kNumPacketQuadwords), 0);
                    pPacket++;
                }

                first += count;
                particleCount -= count;
                if (first >= m_maxParticles)
                {
                    first -= m_maxParticles;
                }
            }

            pPacket->Set(DmaCnt(1), VifCodes(SCE_VIF1_SET_FLUSHA(), SCE_VIF1_SET_NOP()));
            pPacket++;
            pPacket->Set(VifCodes(SCE_VIF1_SET_BASE(kVuBufferBase), SCE_VIF1_SET_OFFSET(kVuDefaultBufferOffset)), 0);
            pPacket++;
            pPs2RC->SetPacketPointer(pPacket);
        }

        if (pPacket == NULL)
        {
            pPs2RC->SetPacketPointer(pStart);
            return;
        }

        pPacket = pPs2RC->ReservePacket(6);
        if (pPacket)
        {
            pPacket->Set(DmaCnt(5), VifCodes(SCE_VIF1_SET_NOP(), SCE_VIF1_SET_DIRECT(5)));
            pPacket++;
            pPacket->Set(SCE_GIF_SET_TAG(4, 1, 0, 0, SCE_GIF_PACKED, 1), SCE_GIF_PACKED_AD);
            pPacket++;
            pPacket->Set(savedAlpha, SCE_GS_ALPHA_1);
            pPacket++;
            pPacket->Set(savedTest, SCE_GS_TEST_1);
            pPacket++;
            pPacket->Set(savedZBuf, SCE_GS_ZBUF_1);
            pPacket++;
            pPacket->Set(savedXYOffset, SCE_GS_XYOFFSET_1);
            pPacket++;
            pPs2RC->SetPacketPointer(pPacket);
        }

        if (pPacket == NULL)
        {
            pPs2RC->SetPacketPointer(pStart);
            return;
        }

        FlushCache(WRITEBACK_DCACHE);
    }
}
