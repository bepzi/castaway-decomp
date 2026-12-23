#include "common/engine/ps2/e_ps2retainedrc.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include <string.h>

static const int kBuildVuBufferSize = 270;
static const int kVertsInBatchReserve = 4;
static const int kStripOverlap = 2;
static const unsigned int kDmaAddressMask = 0x8fffffff;
static const int kModelMatrixCallWord = 2;
static const int kNumVectorComponents = 4;
static const int kNumTexCoordComponents = 2;
static const int kNumDualTexCoordComponents = 4;
static const int kUnpackComponentsShift = 26;
static const int kVertexSkipDraw = 0x8000;
static const int kVertexOdd = 1 << 5;

static inline void AddMorphStream(EPs2VertexStreams& streams, const short* pMorph)
{ streams.Add(pMorph, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_16), kNumVectorComponents * sizeof(short)); }

static inline void AddColorAndMorphStreams(EPs2VertexStreams& streams,
                                           const unsigned char* colors,
                                           const unsigned char* weights,
                                           short** pCallDL)
{
    streams.Add(colors, SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_UNSIGNED, 0, SCE_VIF1_V4_8), kNumVectorComponents);
    streams.Add(weights, SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_UNSIGNED, 0, SCE_VIF1_V4_8), kNumVectorComponents);
    AddMorphStream(streams, pCallDL ? pCallDL[0] : NULL);
    AddMorphStream(streams, pCallDL ? pCallDL[1] : NULL);
    AddMorphStream(streams, pCallDL ? pCallDL[2] : NULL);
    AddMorphStream(streams, pCallDL ? pCallDL[3] : NULL);
}

static inline void AddVertexStreams(EPs2VertexStreams& streams,
                                    const float* xyzs,
                                    const float* texcoords,
                                    const unsigned char* colors,
                                    const signed char* normals,
                                    const unsigned char* weights,
                                    short** pCallDL,
                                    bool dualTexcoords)
{
    int numComponents = dualTexcoords ? kNumDualTexCoordComponents : kNumTexCoordComponents;
    streams.Add(xyzs, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_32), kNumVectorComponents * sizeof(float));
    streams.Add(normals, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_8), kNumVectorComponents);
    streams.Add(texcoords, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_S_32) | ((numComponents - 1) << kUnpackComponentsShift),
                numComponents * sizeof(float));
    AddColorAndMorphStreams(streams, colors, weights, pCallDL);
}

static inline void AddVertexStreams(EPs2VertexStreams& streams,
                                    const short* xyzs,
                                    const short* texcoords,
                                    const unsigned char* colors,
                                    const signed char* normals,
                                    const unsigned char* weights,
                                    short** pCallDL,
                                    bool dualTexcoords)
{
    int numComponents = dualTexcoords ? kNumDualTexCoordComponents : kNumTexCoordComponents;
    streams.Add(xyzs, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_16), kNumVectorComponents * sizeof(short));
    streams.Add(normals, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_8), kNumVectorComponents);
    streams.Add(texcoords, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_S_16) | ((numComponents - 1) << kUnpackComponentsShift),
                numComponents * sizeof(short));
    AddColorAndMorphStreams(streams, colors, weights, pCallDL);
}

void EPs2RetainedRC::BeginSegment()
{
    if (m_segmentOpen)
    {
        return;
    }

    unsigned int* pPacket = m_pPacket;
    EPs2DLSegment* pPrevious;
    if (!m_pFirstSegment)
    {
        m_pFirstSegment = (EPs2DLSegment*)pPacket;
        pPrevious = NULL;
        pPacket += kWordsPerSegment;
        m_pLastSegment = m_pFirstSegment;
    }
    else
    {
        pPrevious = m_pLastSegment;
        pPrevious->pNext = (EPs2DLSegment*)pPacket;
        m_pLastSegment = (EPs2DLSegment*)pPacket;
        pPacket += kWordsPerSegment;
    }

    m_pLastSegment->pNext = NULL;

    unsigned int address = 0;
    if (m_matrixIndicesChanged)
    {
        for (int i = 0; i < kNumMatrixIndices; i++)
        {
            m_pLastSegment->matrixIndices[i] = m_matrixIndices[i];
        }

        int numMatrices = kNumMatrixIndices;
        while (numMatrices > 0 && m_matrixIndices[numMatrices - 1] == kMatrixIndexUnset)
        {
            numMatrices--;
        }

        if (pPrevious)
        {
            while (numMatrices > 0 &&
                   m_pLastSegment->matrixIndices[numMatrices - 1] == pPrevious->matrixIndices[numMatrices - 1])
            {
                numMatrices--;
            }
        }

        if (numMatrices > 1)
        {
            numMatrices = kNumMatrixIndices;
            address = EPs2Vu1Programs::s_modelMatricesEntry >> kVu1InstructionShift;
        }
        else if (numMatrices > 0)
        {
            address = EPs2Vu1Programs::s_modelMatrixEntry >> kVu1InstructionShift;
        }

        m_pLastSegment->numMatrices = numMatrices;
        m_matrixIndicesChanged = false;
    }
    else
    {
        m_pLastSegment->numMatrices = 0;
        if (pPrevious)
        {
            for (int i = 0; i < kNumMatrixIndices; i++)
            {
                m_pLastSegment->matrixIndices[i] = pPrevious->matrixIndices[i];
            }
        }
        else
        {
            for (int i = 0; i < kNumMatrixIndices; i++)
            {
                m_pLastSegment->matrixIndices[i] = kMatrixIndexUnset;
            }
        }
    }

    m_pPacket = pPacket;
    m_pPacketStart = pPacket;
    m_segmentOpen = true;
    m_packetSize = kBufferSize - ((unsigned char*)pPacket - m_pBuffer);
    m_pDmaTag = NULL;
    OpenDmaCnt();
    if (address)
    {
        RunMicroProgram(address, true);
    }

    *m_pPacket++ = m_vifCycle;
}

void EPs2RetainedRC::EndSegment()
{
    if (!m_segmentOpen)
    {
        return;
    }

    *m_pPacket++ = SCE_VIF1_SET_STCYCL(1, 1);
    *m_pPacket++ = SCE_VIF1_SET_FLUSH();
    OpenDmaRet();
    CloseDmaTag();
    m_segmentOpen = false;
    m_pLastSegment->size = GetPacketSize() >> kQuadwordShift;
}

void EPs2RetainedRC::UseVifCycle(unsigned int vifCode)
{
    if (m_vifCycle != vifCode)
    {
        SetVifCycle(vifCode);
    }
}

void EPs2RetainedRC::SetVifCycle(unsigned int vifCode)
{
    m_vifCycle = vifCode;
    *m_pPacket++ = vifCode;
}

EPs2RetainedRC::~EPs2RetainedRC() {}

void EPs2RetainedRC::Init(RCMode mode)
{
    m_mode = mode;
    m_pdl = _pGfx->AllocateDL(mode);
    m_pdl->m_type = 1;
    m_nSegs++;
    m_pdl->m_pStart = NULL;
    m_nEntriesLeftInSeg = 0;
    m_pEntry = NULL;
    m_anyCommands = false;
    m_closed = false;
    m_pLastSegment = NULL;
    for (int i = 0; i < kNumMatrixIndices; i++)
    {
        m_matrixIndices[i] = kMatrixIndexUnset;
    }

    m_matrixIndicesChanged = false;
    m_matrixList = NULL;
    m_matrixListCount = 0;
    m_segmentOpen = false;
    m_pFirstSegment = NULL;
    m_pLastSegment = NULL;
    m_pFirstExtraBuffer = NULL;
    m_pLastExtraBuffer = NULL;
    m_highestReferencedMatrixIndex = -1;
    m_vifCycle = SCE_VIF1_SET_STCYCL(1, 1);
    m_pBuffer = (unsigned char*)ResourceHeap()->MallocAlignedWrapper(kBufferSize, kQuadwordSize, 0, 0);
    m_pPacket = (unsigned int*)m_pBuffer;
    SetVertexMorphingOnOrOff(true);
}

void EPs2RetainedRC::Terminate()
{
    EndSegment();
    m_pdl->m_allocGroup.DeallocateAll();
    m_pdl->m_flushableAllocGroup.DeallocateAll();
    m_pdl->m_terminated = true;
    m_pdl->m_matricesUsed = m_highestReferencedMatrixIndex + 1;
    m_closed = true;

    int size = (unsigned char*)m_pPacket - m_pBuffer;
    m_pFirstSegment = (EPs2DLSegment*)DMAHeap()->MallocAlignedWrapper(size, kQuadwordSize, 0, 0);
    int numDmaTags = CopySegments((EPs2DLSegment*)m_pBuffer, m_pFirstSegment);
    GetDL()->m_numDmaTags = numDmaTags;
    GetDL()->m_pBuffer = m_pFirstSegment;
    GetDL()->m_pExtraBuffers = m_pFirstExtraBuffer;
    ResourceHeap()->Free(m_pBuffer);
    m_pdl->m_type = 1;
}

void* EPs2RetainedRC::AllocVertexData(size_t size)
{
    int alignedSize = (size + kQuadwordSize - 1) & ~(kQuadwordSize - 1);
    EPs2DLBuffer* pBuffer =
        (EPs2DLBuffer*)DMAHeap()->MallocAlignedWrapper(alignedSize + kQuadwordSize, kQuadwordSize, 0, 0);
    if (!m_pFirstExtraBuffer)
    {
        m_pFirstExtraBuffer = pBuffer;
    }

    if (m_pLastExtraBuffer)
    {
        m_pLastExtraBuffer->pNext = pBuffer;
    }

    m_pLastExtraBuffer = pBuffer;
    pBuffer->pNext = NULL;

    unsigned char* pData = (unsigned char*)m_pLastExtraBuffer + kQuadwordSize;
    for (int i = size; i < alignedSize; i++)
    {
        pData[i] = 0;
    }

    return pData;
}

int EPs2RetainedRC::CopySegments(EPs2DLSegment* pSource, EPs2DLSegment* pDest)
{
    if (!pSource)
    {
        return 0;
    }

    int nDmaTags = 0;
    while (pSource)
    {
        while (pSource->numMatrices && pSource->matrixIndices[pSource->numMatrices - 1] == kMatrixIndexUnset)
        {
            pSource->numMatrices--;
        }

        if (pSource->size)
        {
            nDmaTags++;
        }

        nDmaTags += pSource->numMatrices;

        EPs2Quadword* pTo = (EPs2Quadword*)pDest;
        EPs2Quadword* pFrom = (EPs2Quadword*)pSource;
        for (int i = pSource->size + 1; i > 0; i--)
        {
            *pTo++ = *pFrom++;
        }

        if (!pSource->pNext)
        {
            break;
        }

        pDest->pNext = pDest + (pSource->size + 1);
        pDest = pDest->pNext;
        pSource = pSource->pNext;
    }

    return nDmaTags;
}

void* EPs2RetainedRC::operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, kQuadwordSize, 0, 0); }

void EPs2RetainedRC::operator delete(void* p) { MainHeap()->Free(p); }

void EPs2RetainedRC::ReservePacket(unsigned int size)
{
    if (GetPacketSize() + size > m_packetSize - kPacketReserve)
    {
        EndSegment();
        BeginSegment();
    }
}

void EPs2RetainedRC::TriStrip(const EGEVert* pVerts, int nVerts)
{
    EPs2VertexStreams streams;
    streams.Add(pVerts, SCE_VIF1_SET_UNPACK(0, 0, SCE_VIF1_V4_32), sizeof(EGEVert));

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat((const float*)NULL, NULL, false, 0, 0, NULL, format);
    AddStrip(nVerts, streams, format);
}

unsigned int EPs2RetainedRC::GetProgramAddress(unsigned int program)
{
    switch (program)
    {
        case kStripProgramNone:
            return 0;
        case kStripProgramModelMatrices:
            return EPs2Vu1Programs::s_modelMatricesEntry >> kVu1InstructionShift;
        case kStripProgramModelMatrix:
            return EPs2Vu1Programs::s_modelMatrixEntry >> kVu1InstructionShift;
        case kStripProgramShortWeightsMorph:
            return (int)TriStripShortWeightsMorphVU >> kVu1InstructionShift;
        case kStripProgramShortWeights:
            return (int)TriStripShortWeightsVU >> kVu1InstructionShift;
        case kStripProgramShortMorph:
            return (int)TriStripShortMorphVU >> kVu1InstructionShift;
        case kStripProgramShort:
            return (int)TriStripShortVU >> kVu1InstructionShift;
        case kStripProgramShortMarkOdd:
            return (int)TriStripShortMarkOddVU >> kVu1InstructionShift;
        case kStripProgramFloat:
            return (int)TriStripVU >> kVu1InstructionShift;
    }

    return 0;
}

void EPs2RetainedRC::TriStripDLRef(const unsigned char* dl,
                                   int nVerts,
                                   const short* xyzs,
                                   const short* texcoords,
                                   const unsigned char* colors,
                                   const signed char* normals,
                                   const unsigned char* weights,
                                   short** pCallDL,
                                   bool dualTexcoords)
{
    const EPs2StripPacket* pStrip = (const EPs2StripPacket*)dl;
    const EPs2StripRelocation* pRelocations = pStrip->GetRelocations();
    unsigned int nRelocations = pStrip->relocationsSize / sizeof(EPs2StripRelocation);
    memcpy(m_pPacket, pStrip->GetPacket(), pStrip->size);

    for (unsigned int i = 0; i < nRelocations; i++)
    {
        const EPs2StripRelocation* pRelocation = pRelocations + i;
        unsigned int* pCode = (unsigned int*)((char*)m_pPacket + pRelocation->offset);
        *pCode = SCE_VIF1_SET_MSCAL(GetProgramAddress(pRelocation->program));
    }

    if (!pStrip->continuesSegment)
    {
        unsigned int* pPacket = m_pPacket;
        EPs2DLSegment* pPrevious = NULL;
        m_segmentOpen = true;
        if (!m_pFirstSegment)
        {
            m_pFirstSegment = (EPs2DLSegment*)pPacket;
            m_pLastSegment = (EPs2DLSegment*)pPacket;
        }
        else
        {
            pPrevious = m_pLastSegment;
            pPrevious->pNext = (EPs2DLSegment*)pPacket;
            m_pLastSegment = (EPs2DLSegment*)pPacket;
            pPacket += kWordsPerSegment;
        }

        unsigned int address = 0;
        if (m_matrixIndicesChanged)
        {
            for (int i = 0; i < kNumMatrixIndices; i++)
            {
                m_pLastSegment->matrixIndices[i] = m_matrixIndices[i];
            }

            int numMatrices = kNumMatrixIndices;
            while (numMatrices > 0 && m_matrixIndices[numMatrices - 1] == kMatrixIndexUnset)
            {
                numMatrices--;
            }

            if (pPrevious)
            {
                while (numMatrices > 0 &&
                       m_pLastSegment->matrixIndices[numMatrices - 1] == pPrevious->matrixIndices[numMatrices - 1])
                {
                    numMatrices--;
                }
            }

            if (numMatrices > 1)
            {
                numMatrices = kNumMatrixIndices;
                address = EPs2Vu1Programs::s_modelMatricesEntry >> kVu1InstructionShift;
            }
            else if (numMatrices > 0)
            {
                address = EPs2Vu1Programs::s_modelMatrixEntry >> kVu1InstructionShift;
            }

            m_pLastSegment->numMatrices = numMatrices;
        }
        else if (pPrevious)
        {
            for (int i = 0; i < kNumMatrixIndices; i++)
            {
                m_pLastSegment->matrixIndices[i] = pPrevious->matrixIndices[i];
            }
        }

        if (!pPrevious)
        {
            pPacket += kWordsPerSegment;
        }

        m_pPacketStart = pPacket;
        m_packetSize = kBufferSize - ((unsigned char*)m_pPacket - m_pBuffer);
        if (address)
        {
            pPacket[kModelMatrixCallWord] = SCE_VIF1_SET_MSCAL(address);
        }
    }

    const EPs2StripCounts* pCounts = pStrip->GetCounts();
    m_pdl->m_nVerts += pCounts->numVerts;
    m_pdl->m_stripSum += pCounts->numSentVerts;
    m_pdl->m_nStrips += pCounts->numBatches;

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, format);
    AddVertexFlags(format.flags);
    if (pStrip->dmaTagOffset)
    {
        m_pDmaTag = (unsigned int*)((char*)m_pPacket + pStrip->dmaTagOffset);
    }

    m_pPacket = (unsigned int*)((char*)m_pPacket + pStrip->size);
}

void EPs2RetainedRC::AddStrip(int nVerts, const EPs2VertexStreams& streams, const EPs2VertexFormat& format)
{
    BeginSegment();
    AddVertexFlags(format.flags);
    m_pdl->m_nVerts += nVerts;

    int maxVerts = (kBuildVuBufferSize / format.quadwordsPerVertex) & ~1;
    maxVerts -= kVertsInBatchReserve;
    int maxAdvance = maxVerts - kStripOverlap;
    int first = 0;
    do
    {
        int nBatchVerts;
        int nAdvance;
        if (maxVerts < nVerts)
        {
            nBatchVerts = maxVerts;
            nAdvance = maxAdvance;
        }
        else
        {
            nBatchVerts = nVerts;
            nAdvance = nVerts;
        }

        m_pdl->m_stripSum += nBatchVerts;
        m_pdl->m_nStrips++;

        AddUnpack(SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, 1, SCE_VIF1_S_32), nBatchVerts);

        int vuAddress = 1;
        int nStreams = streams.numStreams;
        for (int i = 0; i < nStreams; i++, vuAddress++)
        {
            const EPs2VertexStream& stream = streams.streams[i];
            if (!stream.pData)
            {
                continue;
            }

            unsigned int vifCode = stream.vifCode;
            int vertexSize = stream.vertexSize;
            const unsigned char* pData = (const unsigned char*)stream.pData + first * vertexSize;
            int size;
            if (!stream.pConvert)
            {
                size = nBatchVerts * vertexSize;
            }
            else
            {
                unsigned char* pDest = (unsigned char*)kScratchpad;
                stream.pConvert(nBatchVerts, pData, &pDest, &vifCode);
                while ((unsigned int)pDest & (sizeof(unsigned int) - 1))
                {
                    *pDest++ = 0;
                }

                pData = (const unsigned char*)kScratchpad;
                size = pDest - pData;
            }

            int count = vertexSize <= kQuadwordSize ? nBatchVerts : size >> kQuadwordShift;
            ReservePacket(size + kUnpackOverhead);
            UseVifCycle(SCE_VIF1_SET_STCYCL(1, format.quadwordsPerVertex));
            *m_pPacket++ = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | vuAddress, count, 0) | vifCode;

            int numWords = size >> kWordShift;
            memcpy(m_pPacket, pData, numWords * sizeof(unsigned int));
            m_pPacket += numWords;
        }

        *m_pPacket++ = SCE_VIF1_SET_MSCAL(format.entry);

        nVerts -= nAdvance;
        first += nAdvance;
    } while (nVerts != 0);

    ReservePacket(0);
}

void EPs2RetainedRC::TriStrip(int nVerts,
                              const float* xyzs,
                              const float* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              const unsigned char* weights,
                              short** pCallDL,
                              bool dualTexcoords)
{
    EPs2VertexStreams streams;
    AddVertexStreams(streams, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords);

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, format);
    AddStrip(nVerts, streams, format);
}

void EPs2RetainedRC::TriStrip(int nVerts,
                              const short* xyzs,
                              const short* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              const unsigned char* weights,
                              short** pCallDL,
                              bool markOddVerts,
                              bool dualTexcoords)
{
    if (markOddVerts)
    {
        unsigned short* pFlags = (unsigned short*)xyzs + kNumVectorComponents - 1;
        int oddFlag = 0;
        for (int i = nVerts; i > 0; i--)
        {
            if (*pFlags & kVertexSkipDraw)
            {
                oddFlag = 0;
            }
            else
            {
                *pFlags |= oddFlag;
                oddFlag ^= kVertexOdd;
            }

            pFlags += kNumVectorComponents;
        }
    }

    EPs2VertexStreams streams;
    AddVertexStreams(streams, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords);

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, markOddVerts, format);
    AddStrip(nVerts, streams, format);
}

void EPs2RetainedRC::AddStripRef(int nVerts, const EPs2VertexStreams& streams, const EPs2VertexFormat& format)
{
    int first = 0;
    BeginSegment();
    AddVertexFlags(format.flags);
    m_pdl->m_nVerts += nVerts;

    int maxVerts = (kBuildVuBufferSize / format.quadwordsPerVertex) & ~1;
    maxVerts -= kVertsInBatchReserve;
    int maxAdvance = maxVerts - kStripOverlap;

    int nUsedStreams = 0;
    int i;
    for (i = 0; i < streams.numStreams; i++)
    {
        if (streams.streams[i].pData)
        {
            nUsedStreams++;
        }
    }

    do
    {
        int nBatchVerts;
        int nAdvance;
        if (maxVerts < nVerts)
        {
            nBatchVerts = maxVerts;
            nAdvance = maxAdvance;
        }
        else
        {
            nBatchVerts = nVerts;
            nAdvance = nVerts;
        }

        m_pdl->m_stripSum += nBatchVerts;
        m_pdl->m_nStrips++;

        int vuAddress = 1;
        AddUnpack(SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, 1, SCE_VIF1_S_32), nBatchVerts);
        ReservePacket((nUsedStreams + 1) * kQuadwordSize);

        int nStreams = streams.numStreams;
        for (i = 0; i < nStreams; i++, vuAddress++)
        {
            const EPs2VertexStream& stream = streams.streams[i];
            if (!stream.pData)
            {
                continue;
            }

            int vertexSize = stream.vertexSize;
            unsigned int address = (unsigned int)stream.pData & kDmaAddressMask;
            int alignment = kQuadwordSize / vertexSize - 1;
            address += first * vertexSize;
            int count = (nBatchVerts + alignment) & ~alignment;
            int nQuadwords = (count * vertexSize) >> kQuadwordShift;

            OpenDmaRef(nQuadwords, address);

            m_vifCycle = SCE_VIF1_SET_STCYCL(1, format.quadwordsPerVertex);
            *m_pPacket++ = m_vifCycle;
            *m_pPacket++ = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | vuAddress, count, 0) | stream.vifCode;
        }

        OpenDmaCnt();
        *m_pPacket++ = SCE_VIF1_SET_MSCAL(format.entry);

        nVerts -= nAdvance;
        first += nAdvance;
    } while (nVerts != 0);

    ReservePacket(0);
}

void EPs2RetainedRC::TriStripRef(int nVerts,
                                 const float* xyzs,
                                 const float* texcoords,
                                 const unsigned char* colors,
                                 const signed char* normals,
                                 const unsigned char* weights,
                                 short** pCallDL,
                                 bool dualTexcoords)
{
    EPs2VertexStreams streams;
    AddVertexStreams(streams, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords);

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, format);
    AddStripRef(nVerts, streams, format);
}

void EPs2RetainedRC::TriStripRef(int nVerts,
                                 const short* xyzs,
                                 const short* texcoords,
                                 const unsigned char* colors,
                                 const signed char* normals,
                                 const unsigned char* weights,
                                 short** pCallDL,
                                 bool dualTexcoords)
{
    EPs2VertexStreams streams;
    AddVertexStreams(streams, xyzs, texcoords, colors, normals, weights, pCallDL, dualTexcoords);

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, format);
    AddStripRef(nVerts, streams, format);
}

void EPs2RetainedRC::TriStrip(int nVerts,
                              const short* xyzs,
                              const short* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              const unsigned char* weights,
                              short** pCallDL,
                              bool dualTexcoords)
{ TriStrip(nVerts, xyzs, texcoords, colors, normals, weights, pCallDL, false, dualTexcoords); }

void EPs2RetainedRC::RunMicroProgram(unsigned int address, bool) { *m_pPacket++ = SCE_VIF1_SET_MSCAL(address); }

void EPs2RetainedRC::AddVertexFlags(int flags)
{
    if (m_pdl->m_vertexFlags == -1)
    {
        m_pdl->m_vertexFlags = flags;
    }
    else if (m_pdl->m_vertexFlags != flags)
    {
        m_pdl->m_vertexFlags |= flags;
    }

    SetMicroProgram(_ps2Vu1Programs.GetMicroProgram(flags));
}

void EPs2RetainedRC::SetMicroProgram(int program)
{
    if (program != kMicroProgramNone && m_pdl->m_microProgram == kMicroProgramNone)
    {
        m_pdl->m_microProgram = program;
    }
}

void EPs2RetainedRC::ModelMatrixIndex(int matrixNum, int listIndex)
{
    if (m_matrixIndices[matrixNum] == listIndex)
    {
        return;
    }

    EndSegment();
    if (listIndex >= 0 && listIndex < E_MAX_MODEL_MATRICES && listIndex > m_highestReferencedMatrixIndex)
    {
        m_highestReferencedMatrixIndex = listIndex;
    }

    m_matrixIndices[matrixNum] = listIndex;
    m_matrixIndicesChanged = true;
}

void EPs2RetainedRC::Rect(const EVec2& vUpperLeft,
                          const EVec2& vLowerRight,
                          const EVec2& vUpperLeftTC,
                          const EVec2& vLowerRightTC,
                          const EVec4& vColor,
                          float depth)
{
}

void EPs2RetainedRC::RectList(int nRects, float* pRects, const EVec4& vColor, float depth) {}

void EPs2RetainedRC::RectListRot(int nRects, float* pRects, const EVec4& vColor, float depth) {}

void EPs2RetainedRC::ParticleList(int nParticles, const EGEPackedParticle* pParticles) {}

void EPs2RetainedRC::ParticleListRot(int nParticles, const EGEPackedParticle* pParticles) {}

void EPs2RetainedRC::LineList(const EGEVert* pVerts, int nVerts) {}

void EPs2RetainedRC::LineStrip(const EGEVert* pVerts, int nVerts) {}

void EPs2RetainedRC::PointList(int nVerts,
                               const float* xyzs,
                               const float* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               const unsigned char* weights)
{
}

void EPs2RetainedRC::LineStreakList(int nStreaks,
                                    const EVec4& vStartColor,
                                    const EVec4& vEndColor,
                                    EGELineStreak* pStreaks)
{
}

EDLEntry* EPs2RetainedRC::NewEntry(int count) { return NULL; }

void EPs2RetainedRC::FlushQueuedMatrices() {}

void EPs2RetainedRC::BeginCommand(int command, int) {}

void EPs2RetainedRC::Scissor(TRect<float>* pRect) {}

void EPs2RetainedRC::Debug(unsigned int val1, unsigned int val2) {}

void EPs2RetainedRC::MipMapSetup(const EGEVert*, bool, bool) {}

void EPs2RetainedRC::SetMipMap(float mipBias, int renderPass) {}

void EPs2RetainedRC::DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth) {}

void EPs2RetainedRC::DisplayList(EDL* pDL) {}

void EPs2RetainedRC::Material(EMaterial* pMaterial) {}

void EPs2RetainedRC::Lights(ELights* pLights) {}

void EPs2RetainedRC::LightsRadiosity(const EVec3&, const EVec3&, float) {}

void EPs2RetainedRC::WindowMatrix(const EMat4* pmWindow) {}

void EPs2RetainedRC::Unknown94() {}

void EPs2RetainedRC::ProjectionMatrix(const EMat4* pmProjection) {}

void EPs2RetainedRC::Viewport(EViewport* pViewport) {}

void EPs2RetainedRC::Unknown95() {}

void EPs2RetainedRC::ZTest(bool enable, int method, int write, int renderPass) {}

void EPs2RetainedRC::AlphaTest(bool enable, int method, float threshold, int renderPass) {}

void EPs2RetainedRC::Stencil(int write, int test, int value) {}

void EPs2RetainedRC::EnableColorModulation(bool) {}

void EPs2RetainedRC::SetBlendMode(int a, int b, int c, int d, float alpha, int pass) {}

void EPs2RetainedRC::SetTextureAlphaValue(unsigned char, unsigned char, unsigned char) {}

void EPs2RetainedRC::SetBlendModePass3(int, int, int, int, int) {}

void EPs2RetainedRC::RenderSurface(ERenderSurface* pSurface, int which) {}

void EPs2RetainedRC::SetAlpha(float alpha) {}

void EPs2RetainedRC::EnvironmentMap(bool enable, bool reflect, int renderPass) {}

void EPs2RetainedRC::Send() {}

void EPs2RetainedRC::SetCombineMode(int mode, int pass) {}

void EPs2RetainedRC::SpriteList(const EGEVert* pVerts, int nVerts) {}

void EPs2RetainedRC::SpriteList(int nVerts,
                                const float* xyzs,
                                const float* texcoords,
                                const unsigned char* colors,
                                const signed char* normals,
                                const unsigned char* weights)
{
}

void EPs2RetainedRC::ModelMatrixList(const EMat4* matrixList, int matrixCount) {}

void EPs2RetainedRC::VertexMorphWeightsList(float*) {}

void EPs2RetainedRC::ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval) {}

void EPs2RetainedRC::TextureMatrix(const EMat4* pmTexture,
                                   ETCTransformSource source,
                                   bool useLookAt,
                                   bool perspectiveDivide,
                                   int renderPass)
{
}

void EPs2RetainedRC::Unknown92(const EVec3* pColors) {}
