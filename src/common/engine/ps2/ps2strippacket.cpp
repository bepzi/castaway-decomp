#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/ps2/e_ps2retainedrc.h"
#include <string.h>

static const int kMinStripLength = 3;
static const int kMaxStripRelocations = 16;
static const int kMaxStripVerts = 240;

class EPs2StripPacketBuilder
{
public:
    EPs2StripPacketBuilder() {}
    void BuildStrips(ESubModelShader* pShader);

protected:
    void BuildStrip(ESMSStrip* pStrip, bool dualTexcoords);
    void SetMatrixIndices(const ESMSStrip* pStrip)
    {
        for (int i = 0; i < pStrip->cMatrices; i++)
        {
            if (m_matrixIndices[i] != pStrip->mIndices[i])
            {
                m_matrixIndices[i] = pStrip->mIndices[i];
                m_segmentOpen = false;
            }
        }
    }
    int GetSize() const { return (char*)m_pPacket - (char*)m_pPacketStart; }
    void AddWord(unsigned int word) { *m_pPacket++ = word; }
    void AddData(const void* pData, int size)
    {
        memcpy(m_pPacket, pData, size);
        m_pPacket += size / sizeof(unsigned int);
    }
    void AddMscal(EPs2StripProgram program)
    {
        m_pRelocations[m_nRelocations].offset = GetSize();
        m_pRelocations[m_nRelocations].program = program;
        m_nRelocations++;
        AddWord(SCE_VIF1_SET_MSCAL(0));
    }

    bool m_segmentOpen;
    unsigned char m_matrixIndices[ESMSStrip::kNumMatrixIndices];
    unsigned int* m_pPacketStart;
    unsigned int* m_pPacket;
    EPs2StripRelocation* m_pRelocations;
    int m_nRelocations;
    EPs2StripCounts m_counts;
};

EPs2StripPacketBuilder _stripPacketBuilder;

void EPs2StripPacketBuilder::BuildStrip(ESMSStrip* pStrip, bool dualTexcoords)
{
    bool continuesSegment = m_segmentOpen;
    m_segmentOpen = true;
    if (pStrip->nVerts > kMaxStripVerts)
    {
        return;
    }

    const short* texcoords = (const short*)pStrip->vertTcs;
    short** pMorphDeltas = pStrip->GetMorphDeltas(true);

    EPs2VertexStreams streams;
    AddVertexStreams(streams, (const short*)pStrip->vertPositions, texcoords, pStrip->vertColors, pStrip->vertNormals,
                     pStrip->vertWeights, pMorphDeltas, dualTexcoords);

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, pStrip->vertWeights, dualTexcoords, 0, 0, pMorphDeltas, format);

    bool hasMorph = pMorphDeltas[0] || pMorphDeltas[1] || pMorphDeltas[2] || pMorphDeltas[3];
    EPs2StripProgram program = hasMorph ? kStripProgramShortMorph : kStripProgramShort;
    if (pStrip->vertWeights)
    {
        program = hasMorph ? kStripProgramShortWeightsMorph : kStripProgramShortWeights;
    }

    m_pPacketStart = (unsigned int*)kScratchpad;
    m_pPacket = m_pPacketStart;
    m_nRelocations = 0;
    m_counts.numVerts = pStrip->nVerts;
    m_counts.numSentVerts = 0;
    m_counts.numBatches = 0;

    EPs2StripPacket packet;
    packet.unknown0 = 0;
    packet.dmaTagOffset = 0;
    packet.continuesSegment = continuesSegment;
    if (!continuesSegment)
    {
        memset(m_pPacket, 0, sizeof(EPs2DLSegment));
        m_pPacket += sizeof(EPs2DLSegment) / sizeof(unsigned int);
        packet.dmaTagOffset = GetSize();
        AddWord(kDmaTagCnt);
        AddWord(0);
        AddWord(SCE_VIF1_SET_NOP());
        AddWord(SCE_VIF1_SET_NOP());
    }

    int maxVerts = ((kBuildVuBufferSize / format.quadwordsPerVertex) & ~1) - kVertsInBatchReserve;
    int nVerts = pStrip->nVerts;
    int first = 0;
    do
    {
        int nBatchVerts = nVerts;
        int nAdvance = nVerts;
        if (maxVerts < nVerts)
        {
            nBatchVerts = maxVerts;
            nAdvance = maxVerts - kStripOverlap;
        }

        m_counts.numSentVerts += nBatchVerts;
        m_counts.numBatches++;

        AddWord(SCE_VIF1_SET_STCYCL(1, 1));
        AddWord(SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, 1, SCE_VIF1_S_32));
        AddWord(nBatchVerts);
        AddWord(SCE_VIF1_SET_STCYCL(1, format.quadwordsPerVertex));

        for (int i = 0; i < streams.numStreams; i++)
        {
            const EPs2VertexStream& stream = streams.streams[i];
            if (stream.pData)
            {
                AddWord(SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | (i + 1), nBatchVerts, 0) | stream.vifCode);
                AddData((const char*)stream.pData + first * stream.vertexSize, nBatchVerts * stream.vertexSize);
            }
        }

        AddMscal(program);

        nVerts -= nAdvance;
        first += nAdvance;
    } while (nVerts != 0);

    packet.size = GetSize();
    packet.relocationsSize = m_nRelocations * sizeof(EPs2StripRelocation);

    char* pBuffer = (char*)MainHeap()->MallocAlignedWrapper(
        sizeof(packet) + packet.size + packet.relocationsSize + sizeof(m_counts), kQuadwordSize, 0, 0);
    pStrip->pOther = (unsigned char*)pBuffer;
    memcpy(pBuffer, &packet, sizeof(packet));
    pBuffer += sizeof(packet);
    memcpy(pBuffer, m_pPacketStart, packet.size);
    pBuffer += packet.size;
    memcpy(pBuffer, m_pRelocations, packet.relocationsSize);
    pBuffer += packet.relocationsSize;
    memcpy(pBuffer, &m_counts, sizeof(m_counts));
}

void EPs2StripPacketBuilder::BuildStrips(ESubModelShader* pShader)
{
    if (!(pShader->m_flags & E_SMS_FIXED_POINT))
    {
        return;
    }

    EPs2StripRelocation relocations[kMaxStripRelocations];
    m_pRelocations = relocations;
    m_segmentOpen = false;
    memset(m_matrixIndices, E_MODELMATRIX_UNSET, sizeof(m_matrixIndices));

    for (int i = 0; i < pShader->m_strips.GetSize(); i++)
    {
        ESMSStrip* pStrip = &pShader->m_strips[i];
        if (pStrip->matricesDL)
        {
            SetMatrixIndices(pStrip);
        }
        if (pStrip->stripLength >= kMinStripLength)
        {
            BuildStrip(pStrip, (pShader->m_flags & E_SMS_DUAL_TEXCOORDS) != 0);
        }
    }
}
