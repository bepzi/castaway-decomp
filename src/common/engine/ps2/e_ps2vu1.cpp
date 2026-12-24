#include "common/engine/ps2/e_ps2vu1.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_math.h"
#include "common/base/e_standard_trace.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include <eekernel.h>
#include <eeregs.h>
#include <libvifpk.h>

static const int kNumRegions = 4;
static const int kVu1BufferBase = sizeof(EPs2Vu1Memory) / sizeof(EVec4);
static const int kVu1BufferOffset = 270;
static const int kPacketSize = 128;
static const int kUnpackCommand = 0x60;
static const int kVu1InstructionSize = 1 << kVu1InstructionShift;
static const int kNumTexCoords = 2;
static const int kNumDualTexCoords = 4;
static const int kVertexQuadwords = 5;
static const int kMorphVertexQuadwords = 9;
static const unsigned int kDmaTagSizeMask = 0x7fff;
static const unsigned int kDmaTagIdMask = 0xf0000000;

EPs2Vu1Programs _ps2Vu1Programs;

#define HAS_MORPH_STREAM(pCallDL) ((pCallDL) && ((pCallDL)[0] || (pCallDL)[1] || (pCallDL)[2] || (pCallDL)[3]))

extern "C"
{
    extern unsigned int Vu1StateProgram[];
    extern unsigned int Vu1Unknown1Program[];
    extern unsigned int Vu1Unknown2Program[];
    extern unsigned int Vu1RectProgram[];
    extern unsigned int Vu1BillboardProgram[];
    extern unsigned int Vu1AlignedProgram[];
    extern unsigned int Vu1TriStripProgram[];
}

EPs2MicroProgramInfo _ps2MicroPrograms[kNumMicroPrograms] = {
    { Vu1StateProgram, 0x0000, 0x0890, 0, 0 },     { Vu1Unknown1Program, 0x0890, 0x0d18, 1, 1 },
    { Vu1Unknown2Program, 0x0d18, 0x0e30, 2, 2 },  { Vu1RectProgram, 0x15e0, 0x29c8, 3, 3 },
    { Vu1BillboardProgram, 0x15e0, 0x1da0, 3, 4 }, { Vu1AlignedProgram, 0x15e0, 0x1f30, 3, 5 },
    { Vu1TriStripProgram, 0x15e0, 0x33b0, 3, 6 },
};

unsigned int EPs2Vu1Programs::s_modelMatrixEntry = 0x10;
unsigned int EPs2Vu1Programs::s_modelMatricesEntry = 0x108;
unsigned int EPs2Vu1Programs::s_viewportEntry = 0x5e8;
unsigned int EPs2Vu1Programs::s_lightsEntry = 0x438;
unsigned int EPs2Vu1Programs::s_materialEntry = 0x4c8;
unsigned int EPs2Vu1Programs::s_textureMatrix1Entry = 0x4f8;
unsigned int EPs2Vu1Programs::s_textureMatrix0Entry = 0x548;
unsigned int EPs2Vu1Programs::s_unknown7Entry = 0;
unsigned int EPs2Vu1Programs::s_rectEntry = 0x15e8;
unsigned int EPs2Vu1Programs::s_rectRotEntry = 0x1820;
unsigned int EPs2Vu1Programs::s_particles0Entry = 0x2118;
unsigned int EPs2Vu1Programs::s_particles1Entry = 0x2400;
unsigned int EPs2Vu1Programs::s_particles2Entry = 0x26f8;
unsigned int EPs2Vu1Programs::s_windowMatrixEntry = 0x598;
unsigned int EPs2Vu1Programs::s_viewMatrixEntry = 0x728;
unsigned int EPs2Vu1Programs::s_projectionMatrixEntry = 0x6b0;
unsigned int EPs2Vu1Programs::s_sendRegistersEntry = 0x3c0;
unsigned int EPs2Vu1Programs::s_unknown17Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown18Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown19Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown20Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown21Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown22Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown23Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown24Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown25Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown26Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown27Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown28Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown29Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown30Entry = 0;
unsigned int EPs2Vu1Programs::s_unknown31Entry = 0;
unsigned int EPs2Vu1Programs::s_morphWeightsEntry = 0x7f0;

struct EPs2Vu1Region
{
    EPs2Vu1Region() : begin(-1), end(-1) {}

    int begin;
    int end;
};

class EPs2DmaChain
{
public:
    EPs2DmaChain() : m_open(false) {}
    ~EPs2DmaChain() { m_open = false; }

    void Begin(unsigned int* pBuffer, int size)
    {
        m_pStart = pBuffer;
        m_pCurrent = m_pStart;
        m_open = true;
        m_size = size;
        m_pDmaTag = NULL;
    }

    void Add(unsigned int word) { *m_pCurrent++ = word; }

    void Pad(int numWords)
    {
        while (numWords-- != 0)
        {
            Add(0);
        }
    }

    void CloseTag()
    {
        if (m_pDmaTag)
        {
            Pad(-((m_pCurrent - m_pDmaTag) & (kWordsPerQuadword - 1)) & (kWordsPerQuadword - 1));

            int nQuadwords = (m_pCurrent - m_pDmaTag) / kWordsPerQuadword - 1;
            *m_pDmaTag |= nQuadwords > 0 ? nQuadwords : 0;
        }
    }

    void OpenCall(const void* pChain)
    {
        CloseTag();
        m_pDmaTag = m_pCurrent;
        *m_pCurrent++ = kDmaTagCall;
        *m_pCurrent++ = (unsigned int)pChain;
    }

    void OpenCnt()
    {
        CloseTag();
        m_pDmaTag = m_pCurrent;
        *m_pCurrent++ = kDmaTagCnt;
        *m_pCurrent++ = 0;
    }

    void OpenRet()
    {
        CloseTag();
        m_pDmaTag = m_pCurrent;
        *m_pCurrent++ = kDmaTagRet;
        *m_pCurrent++ = 0;
    }

    void OpenRefe()
    {
        CloseTag();
        m_pDmaTag = m_pCurrent;
        *m_pCurrent++ = kDmaTagRefe;
        *m_pCurrent++ = 0;
    }

    void End()
    {
        m_open = false;
        CloseTag();
    }

private:
    unsigned int* m_pStart;
    unsigned int* m_pCurrent;
    unsigned int* m_pDmaTag;
    int m_size;
    bool m_open;
};

static unsigned int s_vu1Packet[kPacketSize / sizeof(unsigned int)] __attribute__((aligned(64)));

inline void EPs2Vu1Programs::SendPacket(const void* pPacket)
{
    _ps2Renderer.Suspend();
    EPs2Renderer::s_renderingActive = true;
    *D_STAT = D_STAT_CIS1_M;
    *D1_QWC = 0;
    *D1_TADR = (unsigned int)pPacket & kPhysicalAddressMask;
    *D1_CHCR = kStartVif1Chain;
    while (EPs2Renderer::s_renderingActive) {}
    _ps2Renderer.Resume();
}

void EPs2Vu1Programs::LoadProgram(int program)
{
    EPs2DmaChain chain;
    chain.Begin(s_vu1Packet, kPacketSize);
    chain.OpenCall(_ps2MicroPrograms[program].pCode);
    chain.Add(SCE_VIF1_SET_NOP());
    chain.Add(SCE_VIF1_SET_NOP());
    chain.OpenCnt();
    chain.Add(SCE_VIF1_SET_FLUSH());
    chain.Add(SCE_VIF1_SET_NOP());
    chain.OpenRet();
    chain.End();
    FlushCache(WRITEBACK_DCACHE);
    SendPacket(s_vu1Packet);
}

void EPs2Vu1Programs::BuildResetPacket(unsigned int* pPacket)
{
    *pPacket++ = kDmaTagCnt;
    *pPacket++ = 0;
    *pPacket++ = SCE_VIF1_SET_FLUSHE();
    *pPacket++ = SCE_VIF1_SET_NOP();

    *pPacket++ = kDmaTagRet | 4;
    *pPacket++ = 0;
    *pPacket++ = SCE_VIF1_SET_NOP();
    *pPacket++ = SCE_VIF1_SET_MSKPATH3(0);
    *pPacket++ = SCE_VIF1_SET_STMOD(0);
    *pPacket++ = SCE_VIF1_SET_STMASK();
    *pPacket++ = 0;
    *pPacket++ = SCE_VIF1_SET_STROW();
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = SCE_VIF1_SET_STCOL();
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = 0;
    *pPacket++ = SCE_VIF1_SET_STCYCL(1, 1);
    *pPacket++ = SCE_VIF1_SET_BASE(kVu1BufferBase);
    *pPacket++ = SCE_VIF1_SET_OFFSET(kVu1BufferOffset);
}

void EPs2Vu1Programs::Init()
{
    EPs2Vu1Region regions[kNumRegions];
    int nPrograms = sizeof(_ps2MicroPrograms) / sizeof(_ps2MicroPrograms[0]);
    int i;

    for (i = 0; i < nPrograms; i++)
    {
        EPs2MicroProgramInfo& info = _ps2MicroPrograms[i];
        if (!info.pCode)
        {
            continue;
        }

        int nQuadwords = info.pCode[0] & kDmaTagSizeMask;
        unsigned int& endTag = info.pCode[(nQuadwords + 1) * kWordsPerQuadword];
        endTag = (endTag & ~kDmaTagIdMask) | kDmaTagRet;
        info.size = nQuadwords * kWordsPerQuadword * sizeof(unsigned int);

        if (info.region >= 0)
        {
            EPs2Vu1Region& region = regions[info.region];
            region.begin = region.begin == -1 ? (int)info.start : EMIN((int)info.start, region.begin);
            region.end = region.end == -1 ? (int)info.end : EMAX(region.end, (int)info.end);
        }
    }

    bool valid = true;
    for (i = 0; i < kNumRegions; i++)
    {
        for (int j = i + 1; j < kNumRegions; j++)
        {
            const EPs2Vu1Region& other = regions[j];
            valid &= regions[i].begin < other.begin || regions[i].begin >= other.end;
        }
    }
    E_ASSERT(valid);

    for (i = 0; i < kNumRegions; i++)
    {
        EORDbgTrace("VU1 Region %d: begin=%5d end=%5d\n", i, regions[i].begin / kVu1InstructionSize,
                    regions[i].end / kVu1InstructionSize);
    }

    for (i = 0; i < nPrograms; i++)
    {
        const EPs2MicroProgramInfo& info = _ps2MicroPrograms[i];
        EORDbgTrace("VU1 MPG %d: begin=%5d end=%5d len=%5d region=%d\n", i, info.start / kVu1InstructionSize,
                    info.end / kVu1InstructionSize, (info.end - info.start) / kVu1InstructionSize, info.region);
    }

    FlushCache(WRITEBACK_DCACHE);
    LoadProgram(kMicroProgramState);
    LoadProgram(kMicroProgramUnknown1);
    LoadProgram(kMicroProgramUnknown2);

    EPs2DmaChain chain;
    chain.Begin(s_vu1Packet, kPacketSize);

    chain.OpenCnt();
    chain.Add(SCE_VIF1_SET_BASE(kVu1BufferBase));
    chain.Add(SCE_VIF1_SET_OFFSET(kVu1BufferOffset));
    chain.Add(SCE_VIF1_SET_STCOL());
    chain.Add(0);
    chain.Add(0);
    chain.Add(0);
    chain.Add(0);

    chain.OpenCnt();
    chain.Add(SCE_VIF1_SET_NOP());
    chain.Add(SCE_VIF1_SET_NOP());
    chain.OpenRefe();
    chain.End();

    FlushCache(WRITEBACK_DCACHE);
    SendPacket(s_vu1Packet);
}

void EPs2Vu1Programs::GetVertexFormat(const float*,
                                      const unsigned char*,
                                      bool dualTexcoords,
                                      int,
                                      int,
                                      short**,
                                      EPs2VertexFormat& format)
{
    format.flags = kVertexTriStrip;
    if (dualTexcoords)
    {
        format.numTexCoords = kNumDualTexCoords;
        format.texCoordType = kUnpackCommand | SCE_VIF1_V4_32;
        format.flags |= kVertexDualTexCoords;
    }
    else
    {
        format.numTexCoords = kNumTexCoords;
        format.texCoordType = kUnpackCommand | SCE_VIF1_V2_32;
    }

    format.quadwordsPerVertex = kVertexQuadwords;
    format.entry = (int)TriStripVU >> kVu1InstructionShift;
}

void EPs2Vu1Programs::GetVertexFormat(const short*,
                                      const unsigned char* weights,
                                      bool dualTexcoords,
                                      int,
                                      int,
                                      short** pCallDL,
                                      EPs2VertexFormat& format)
{
    format.flags = kVertexShorts | kVertexTriStrip;
    if (dualTexcoords)
    {
        format.numTexCoords = kNumDualTexCoords;
        format.texCoordType = kUnpackCommand | SCE_VIF1_V4_16;
        format.flags |= kVertexDualTexCoords;
    }
    else
    {
        format.numTexCoords = kNumTexCoords;
        format.texCoordType = kUnpackCommand | SCE_VIF1_V2_16;
    }

    if (weights)
    {
        format.flags |= kVertexWeights;
        if (HAS_MORPH_STREAM(pCallDL))
        {
            format.quadwordsPerVertex = kMorphVertexQuadwords;
            format.entry = (int)TriStripShortWeightsMorphVU >> kVu1InstructionShift;
        }
        else
        {
            format.quadwordsPerVertex = kVertexQuadwords;
            format.entry = (int)TriStripShortWeightsVU >> kVu1InstructionShift;
        }
    }
    else if (HAS_MORPH_STREAM(pCallDL))
    {
        format.quadwordsPerVertex = kMorphVertexQuadwords;
        format.entry = (int)TriStripShortMorphVU >> kVu1InstructionShift;
    }
    else
    {
        format.quadwordsPerVertex = kVertexQuadwords;
        format.entry = (int)TriStripShortVU >> kVu1InstructionShift;
    }
}

void EPs2Vu1Programs::GetVertexFormat(const short* texcoords,
                                      const unsigned char* weights,
                                      bool dualTexcoords,
                                      int unknown4,
                                      int unknown5,
                                      short** pCallDL,
                                      bool markOddVerts,
                                      EPs2VertexFormat& format)
{
    GetVertexFormat(texcoords, weights, dualTexcoords, unknown4, unknown5, pCallDL, format);
    if (markOddVerts)
    {
        format.flags |= kVertexUnknown6;
        format.flags &= ~kVertexWeights;
        format.entry = (int)TriStripShortMarkOddVU >> kVu1InstructionShift;
    }
}

int EPs2Vu1Programs::GetMicroProgram(int vertexFlags)
{ return (vertexFlags & kVertexPrimitiveMask) == kVertexRect ? kMicroProgramRect : kMicroProgramTriStrip; }
