#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_lights.h"
#include "common/engine/graphics/e_material.h"
#include "common/engine/graphics/egeparticlelistinfo.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/ps2/e_ps2dl.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/ps2/e_ps2rendersurface.h"
#include "common/engine/ps2/e_ps2shader.h"
#include "common/engine/ps2/e_ps2texture.h"
#include "common/engine/ps2/e_ps2vu1.h"
#include <eeregs.h>
#include <eestruct.h>
#include <libvifpk.h>
#include <math.h>

extern "C"
{
    extern unsigned int TriStripVU[];
    extern EPs2DLSegment _scratchpadSegment;
}

static const int kReservedPacketSize = 32;
static const int kDmaRingAlignment = 128;
static const int kNumTags = 2;
static const int kNumGsPacketTags = 3;
static const float kColorScale = 128.0f;
static const float kMaxColor = 255.0f;

static const unsigned short kDepthTestEnable = 1 << 0;
static const int kDepthTestMethodShift = 1;
static const unsigned int kAlphaTestEnable = 1 << 0;
static const int kAlphaTestMethodShift = 1;
static const int kAlphaTestReferenceShift = 4;
static const unsigned int kAlphaTestFailKeepsDepth = 1 << 12;
static const unsigned short kDstAlphaTestEnable = 1 << 14;
static const unsigned short kDstAlphaTestSet = 1 << 15;
static const uint64_t kDitherEnable = 1;

static const unsigned int kFrameMaskAlpha = 0x80000000;
static const unsigned int kFrameMaskColor = 0x7fffffff;
static const unsigned int kFrameMaskLowByte = 0x3fff;

static const int kNumMatrixQuadwords = 4;
static const int kNumViewportQuadwords = 2;
static const int kNumMaterialQuadwords = 2;
static const int kNumLightQuadwords = 8;
static const int kFirstLightColor = 4;
static const int kNumMorphWeightQuadwords = 6;
static const int kNumParticleInfoQuadwords = 10;
static const int kVuModes = 57;
static const int kVuParticleInfo = 931;

static const int kVuBufferSize = 270;
static const int kMinStripVerts = 3;
static const int kReservedStripVerts = 4;
static const int kVertsPerStripOverlap = 2;
static const int kStripHeaderQuadwords = 1;
static const int kStripBatchTags = 4;
static const int kQuadwordsPerVert = 5;
static const int kNumXyzComponents = 4;
static const int kNumNormalComponents = 4;
static const int kNumColorComponents = 4;
static const int kNumWeights = 4;
static const int kNumMorphTargets = 4;
static const int kNumMorphComponents = 4;

static const int kRectHeaderQuadwords = 2;
static const int kQuadwordsPerRect = 2;
static const int kQuadwordsPerRotatedRect = 4;
static const int kMaxRotatedRects = 12;
static const int kParticleHeaderQuadwords = 1;
static const unsigned int kVertexSkipsTriangle = 1 << 15;
static const unsigned int kVertexFog = 1 << 4;
static const int kVertexYShift = 16;
static const int kVertexDepthShift = 4;

static const float kDefaultViewPlaneBias = 2.5f;
static const int kDrawingCenter = 2048;
static const int kSubpixelShift = 4;
static const int kHalfPixel = 8;
static const int kFrameWidthShift = 10;
static const int kFramePsmShift = 24;

static const int kNumContextRegisters = sizeof(EPs2ContextRegisters) / sizeof(EPs2Quadword);
static const int kNumCommonRegisters = sizeof(EPs2CommonRegisters) / sizeof(EPs2Quadword);
static const int kNumModeQuadwords = sizeof(EPs2Modes) / sizeof(EPs2Quadword);
static const int kNumStateQuadwords =
    E_MAX_RENDER_PASSES * kNumContextRegisters + kNumCommonRegisters + kNumModeQuadwords + 2 * kNumTags;

static const unsigned int kBlendSourceAlpha =
    (unsigned int)SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_CD, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 0);
static const unsigned int kBlendFixedAlpha =
    (unsigned int)SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_CD, SCE_GS_ALPHA_FIX, SCE_GS_ALPHA_CD, 0);
static const int kBlendBShift = 2;
static const int kBlendCShift = 4;
static const int kBlendDShift = 6;
static const float kOpaqueFix = 127.0f;

static const float kMipMapBias = -3.0f;
static const float kMipBiasScale = 16.0f;
static const int kMinMipBias = -2048;
static const int kMaxMipBias = 2047;

static const uint64_t kTextureFunctionMask = SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0);
static const uint64_t kDecalWithAlpha = SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 1, SCE_GS_DECAL, 0, 0, 0, 0, 0);
static const uint64_t kLoadPalette = SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1);
static const uint64_t kLoadPaletteMask = SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7);
static const unsigned int kTextureAlphaHigh = (unsigned int)(kUseTextureAlpha >> 32);
static const unsigned int kTextureFunctionHighMask = (unsigned int)(kTextureFunctionMask >> 32);
static const unsigned int kDecalWithAlphaHigh = (unsigned int)(kDecalWithAlpha >> 32);
static const unsigned int kLoadPaletteHigh = (unsigned int)(kLoadPalette >> 32);
static const unsigned int kMipMapTextureMask =
    (unsigned int)((kLoadPaletteMask | kTextureFunctionMask | kUseTextureAlpha) >> 32);
static const unsigned int kTextureBufferMask =
    (unsigned int)SCE_GS_SET_TEX0(0x3fff, 0, 0x3f, 0, 0, 0, 0, 0, 0, 0, 0, 0);
static const int kTextureBufferWidthShift = 14;
static const int kTextureLog2WidthShift = 26;
static const int kTextureLog2HeightShift = 30;
static const int kTextureLog2HeightHighShift = 2;
static const int kPaletteBlockShift = 37;

static const int kNumMipMapSetupRegisters = 10;
static const int kNumMipMapRegisters = 8;
static const int kMinMipMapLog2Size = 4;
static const int kMaxMipMapSize = 256;
static const int kNumMipMapsShift = 2;
static const int kFrameBufferWidthShift = 16;
static const unsigned int kMipMapFilterMask = (unsigned int)SCE_GS_SET_TEX1(1, 7, 1, 7, 0, 0, 0);
static const unsigned int kMipMapFilter =
    (unsigned int)SCE_GS_SET_TEX1(0, 0, SCE_GS_LINEAR, SCE_GS_LINEAR_MIPMAP_LINEAR, 0, 0, 0);
static const int kPagesPerLevel[EPs2ImmediateRC::kMaxMipMaps] = { 32, 8, 2, 1, 1, 1 };
static const uint64_t kClampToEdge = SCE_GS_SET_CLAMP(SCE_GS_CLAMP, SCE_GS_CLAMP, 0, 0, 0, 0);

static const unsigned int kPrimitiveSpaceSize = 4096;
static const int kScreenWidth = 640;
static const int kScreenHeight = 448;
static const int kScreenLeft = (kPrimitiveSpaceSize - kScreenWidth) / 2;
static const int kScreenTop = (kPrimitiveSpaceSize - kScreenHeight) / 2;
static const int kSpriteWidth = 32;
static const int kNumSpriteSetupRegisters = 2;
static const int kNumSpriteRegisters = 4;
static const int kNumFullScreenRegisters = kScreenWidth / kSpriteWidth * kNumSpriteRegisters + kNumSpriteSetupRegisters;
static const int kDepthTextureLog2Size = 10;
static const int kColumnWidth = 8;
static const int kColumnSubpixels = kColumnWidth << kSubpixelShift;
static const uint64_t kWhite = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, kFloatOne);
static const uint64_t kBottomRightTexCoords = SCE_GS_SET_ST(kFloatOne, kFloatOne);

const unsigned int EPs2ImmediateRC::kDmaRingSize = 786432;

unsigned int EPs2ImmediateRC::s_dmaRingUsed = 0;
unsigned int EPs2ImmediateRC::s_dmaRingPeakUsed = 0;
unsigned int EPs2ImmediateRC::s_dmaRingAllocCount = 0;

EPs2ImmediateRC _ps2ImmediateRC;
static EVec4 _ps2ViewPlane;

enum VertexStream
{
    kStreamPositions,
    kStreamNormals,
    kStreamTexCoords,
    kStreamColors,
    kStreamWeights,
    kStreamMorphTargets
};

static inline int ColorToByte(float value) { return value >= 0.0f ? (int)(value < kMaxColor ? value : kMaxColor) : 0; }

static inline unsigned int DepthToHardware(float depth)
{ return (unsigned int)(_ps2Gfx.GetNearZVal() - (float)(int)(depth * _ps2Gfx.GetNearZVal())) << kVertexDepthShift; }

static inline void WaitForDisplayListSlot()
{
    while (_ps2Renderer.m_numQueuedDisplayLists >= EPs2Renderer::kMaxQueuedDisplayLists) {}
}

static inline void CopyFromScratchpad(void* pDest, int size)
{
    *D8_MADR = (unsigned int)pDest;
    *D8_SADR = 0;
    *D8_QWC = (size + kQuadwordSize - 1) >> kQuadwordShift;
    *D8_CHCR = D_CHCR_STR_M;
    while (*D8_CHCR & D_CHCR_STR_M) {}
}

static inline void Prefetch(const void* pData) { __asm__ __volatile__("pref 0, 0(%0)" : : "r"(pData) : "memory"); }

static inline void CopySegmentHeader(EPs2DLSegment* pDest, const EPs2DLSegment* pSource)
{ *(EPs2Quadword*)pDest = *(const EPs2Quadword*)pSource; }

static inline void CopyQuadwords(EPs2Quadword* pDest, const void* pSource, int nQuadwords)
{
    const EPs2Quadword* pQuadword = (const EPs2Quadword*)pSource;
    for (int i = nQuadwords; i > 0; i--)
    {
        *pDest++ = *pQuadword++;
    }
}

inline void EPs2ImmediateRC::OpenPacket()
{
    m_packetOpen = true;
    m_pPacketStart = m_pPacket = (EPs2Quadword*)kScratchpad;
    m_packetSize = kMaxPacketSize;
}

inline bool EPs2ImmediateRC::HasPacketSpace(int nQuadwords) const
{
    if (!m_packetOpen)
    {
        return false;
    }
    return (char*)(m_pPacket + nQuadwords) - (char*)m_pPacketStart <= m_packetSize;
}

inline void EPs2ImmediateRC::AddTag(unsigned int tag,
                                    int nQuadwords,
                                    const void* pAddress,
                                    unsigned int vifCode0,
                                    unsigned int vifCode1)
{
    m_pPacket->Word(0) = tag | nQuadwords;
    m_pPacket->Word(1) = (unsigned int)pAddress;
    m_pPacket->Word(2) = vifCode0;
    m_pPacket->Word(3) = vifCode1;
    m_pPacket++;
}

inline EPs2Quadword* EPs2ImmediateRC::AddUnpack(int vuAddress, int nQuadwords)
{
    m_pPacket->Word(0) = kDmaTagCnt | nQuadwords;
    m_pPacket->Word(1) = 0;
    m_pPacket->Word(2) = SCE_VIF1_SET_NOP();
    m_pPacket->Word(3) = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | vuAddress, nQuadwords, SCE_VIF1_V4_32);
    m_pPacket++;
    EPs2Quadword* pData = m_pPacket;
    m_pPacket += nQuadwords;
    return pData;
}

inline EPs2Quadword* EPs2ImmediateRC::AddUnpackToAddress(int vuAddress, int nQuadwords)
{
    AddTag(kDmaTagCnt, nQuadwords, NULL, SCE_VIF1_SET_NOP(),
           SCE_VIF1_SET_UNPACK(vuAddress, nQuadwords, SCE_VIF1_V4_32));
    m_pPacket += nQuadwords;
    return m_pPacket - nQuadwords;
}

inline EPs2Quadword* EPs2ImmediateRC::AddDmaTag(unsigned int tag, int nQuadwords, const void* pAddress)
{
    m_pPacket->words[0] = tag | nQuadwords;
    m_pPacket->words[1] = (unsigned int)pAddress;
    EPs2Quadword* pTag = m_pPacket;
    m_pPacket++;
    return pTag;
}

inline void EPs2ImmediateRC::AddFlush()
{
    EPs2Quadword* pTag = AddDmaTag(kDmaTagCnt, 0, NULL);
    pTag->Word(2) = SCE_VIF1_SET_FLUSH();
    pTag->Word(3) = SCE_VIF1_SET_NOP();
}

inline void EPs2ImmediateRC::AddUnpackRef(int vuAddress, int nQuadwords, const void* pData)
{
    m_pPacket->Word(0) = kDmaTagRef | nQuadwords;
    m_pPacket->Word(1) = (unsigned int)pData;
    m_pPacket->Word(2) = SCE_VIF1_SET_NOP();
    m_pPacket->Word(3) = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | vuAddress, nQuadwords, SCE_VIF1_V4_32);
    m_pPacket++;
}

inline void EPs2ImmediateRC::AddCall(const void* pPacket)
{
    m_pPacket->Word(0) = kDmaTagCall;
    m_pPacket->Word(1) = (unsigned int)pPacket;
    m_pPacket->Word(2) = SCE_VIF1_SET_NOP();
    m_pPacket->Word(3) = SCE_VIF1_SET_NOP();
    m_pPacket++;
}

inline uint64_t* EPs2ImmediateRC::BeginGsPacket(int size)
{
    int nRegisters = size >> 1;
    int nQuadwords = nRegisters + 1;
    AddTag(kDmaTagCnt, nQuadwords, NULL, SCE_VIF1_SET_NOP(),
           SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, nQuadwords, SCE_VIF1_V4_32));
    m_gsPacketSize = size;
    m_pGsPacket = m_pPacket;
    m_pPacket += nQuadwords;
    m_pGsPacket->low = SCE_GIF_SET_TAG(nRegisters, 1, 0, 0, SCE_GIF_PACKED, 1);
    m_pGsPacket->high = SCE_GIF_PACKED_AD;
    return &m_pGsPacket[1].low;
}

inline void EPs2ImmediateRC::RunMicroProgram(unsigned int address)
{ AddTag(kDmaTagCnt, 0, NULL, SCE_VIF1_SET_NOP(), SCE_VIF1_SET_MSCAL(address)); }

inline void EPs2ImmediateRC::UseMicroProgram(int program)
{
    if (!IsMicroProgramLoaded(program))
    {
        LoadMicroProgram(program);
    }
}

void EPs2ImmediateRC::UpdateState(int skipMipMaps)
{
    if (m_dirtyFlags & kDirtyTextures)
    {
        SelectTextures(skipMipMaps);
    }
    if (m_dirtyFlags)
    {
        SendState();
    }
}

EPs2ImmediateRC::EPs2ImmediateRC() : m_fogChanged(true), m_fogValue(0.0f), m_vFogColor(0.0f)
{
    m_microProgram = kMicroProgramUnknown2;
    m_mipBias = 0.0f;
    m_pRing = NULL;
    m_pRingWrite = NULL;
    m_pRingRead = NULL;
}

EPs2ImmediateRC::~EPs2ImmediateRC() {}

void* EPs2ImmediateRC::operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, kQuadwordSize, 0, 0); }

void EPs2ImmediateRC::operator delete(void* p) { MainHeap()->Free(p); }

void EPs2ImmediateRC::Init(RCMode mode)
{
    if (!m_pRing)
    {
        unsigned char* pRing = (unsigned char*)((unsigned int)_ps2Engine.GetDmaRing() & ~kUncachedMask);
        m_pRing = pRing;
        m_pRingWrite = pRing;
        m_pRingRead = pRing;
    }

    m_mode = mode;
    m_pdl = new EDL(EPs2DL::kSegmentSize);
    m_closed = false;
    m_matrixList = NULL;
    m_matrixListCount = 0;
    m_packetOpen = false;
    m_pPacketStart = NULL;
    m_pPacket = NULL;
    m_pMipMapTexture = NULL;
    InitState();
    OpenPacket();

    E3DWindow window;
    window.Select(this);
    m_render.alpha = 1.0f;
    SetVertexMorphingOnOrOff(true);
}

void EPs2ImmediateRC::Terminate()
{
    Texture(NULL, 0);
    Texture(NULL, 1);
    if (m_dirtyFlags & kDirtyTextures)
    {
        SelectTextures(0);
    }
    FinishPacket();

    m_anyCommands = true;
    m_closed = true;
    m_pdl->m_allocGroup.DeallocateAll();
    m_pdl->m_flushableAllocGroup.DeallocateAll();
    delete m_pdl;
    m_pdl = NULL;
}

void EPs2ImmediateRC::BeginCommand(int command, int) {}

void EPs2ImmediateRC::SendPacket()
{
    AddTag(kDmaTagEnd, 0, NULL, SCE_VIF1_SET_NOP(), SCE_VIF1_SET_NOP());
    m_packetOpen = false;

    WaitForDisplayListSlot();

    int size = (char*)m_pPacket - (char*)m_pPacketStart;
    void* pData = _ps2ImmediateRC.AllocRing(size);
    CopyFromScratchpad(pData, size);
    _ps2Renderer.QueueDisplayList(pData, m_pRingWrite, size);
    m_pPacket = NULL;
    m_pPacketStart = NULL;
}

void EPs2ImmediateRC::FinishPacket()
{
    AddFlush();
    SendPacket();
    _ps2Renderer.NextTextureBatch();
    m_render.passes[0].pLoadedTexture = NULL;
    m_render.passes[1].pLoadedTexture = NULL;
    m_dirtyFlags |= kDirtyTextures;
}

EPs2Quadword* EPs2ImmediateRC::ReservePacket(int nQuadwords)
{
    int size = nQuadwords * sizeof(EPs2Quadword);
    if ((char*)m_pPacket - (char*)m_pPacketStart + size > kMaxPacketSize - kReservedPacketSize)
    {
        SendPacket();
        OpenPacket();
    }
    return m_pPacket;
}

EPs2Quadword* EPs2ImmediateRC::GetPacketPointer() { return m_pPacket; }

void EPs2ImmediateRC::SetPacketPointer(EPs2Quadword* pPacket) { m_pPacket = pPacket; }

void EPs2ImmediateRC::TriStrip(const EGEVert* pVerts, int nVerts)
{
    if (nVerts < kMinStripVerts)
    {
        return;
    }

    UpdateState(0);
    UseMicroProgram(kMicroProgramTriStrip);

    int nQuadwords = nVerts * kQuadwordsPerVert;
    ReservePacket(nQuadwords + kStripHeaderQuadwords + kNumTags);
    EPs2Quadword* pData = AddUnpack(0, nQuadwords + kStripHeaderQuadwords);
    pData->ints[0] = nVerts;
    EPs2Quadword* pVertData = pData + kStripHeaderQuadwords;
    CopyQuadwords(pVertData, pVerts, nQuadwords);

    for (int i = 0; i < kVertsPerStripOverlap; i++)
    {
        pVertData[i * kQuadwordsPerVert].words[3] |= kVertexSkipsTriangle;
    }
    for (int i = kVertsPerStripOverlap; i < nVerts; i++)
    {
        pVertData[i * kQuadwordsPerVert].words[3] &= ~kVertexSkipsTriangle;
    }

    RunMicroProgram((int)TriStripVU >> kVu1InstructionShift);
}

#define ADD_STREAM(pStream, stream, componentSize, components, type, flags)                                \
    {                                                                                                      \
        int count = nBatchVerts;                                                                           \
        int stride = (components) * (componentSize);                                                       \
        int size = count * stride;                                                                         \
        while (size & (kQuadwordSize - 1))                                                                 \
        {                                                                                                  \
            size += stride;                                                                                \
            count++;                                                                                       \
        }                                                                                                  \
        int nQuadwords = size >> kQuadwordShift;                                                           \
        const void* pSource = pStream;                                                                     \
        int address = (stream);                                                                            \
        E_ASSERT(HasPacketSpace(nQuadwords));                                                              \
        EPs2Quadword* pTag = AddDmaTag(kDmaTagCnt, nQuadwords, NULL);                                      \
        m_pPacket += nQuadwords;                                                                           \
        pTag->words[2] = SCE_VIF1_SET_NOP();                                                               \
        pTag->words[3] = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | (address + 1), count, type) | (flags); \
        CopyQuadwords(pTag + 1, pSource, nQuadwords);                                                      \
    }

void EPs2ImmediateRC::TriStrip(int nVerts,
                               const float* xyzs,
                               const float* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               const unsigned char* weights,
                               short** pCallDL,
                               bool dualTexcoords)
{
    if (nVerts < kMinStripVerts)
    {
        return;
    }

    EPs2VertexFormat format;
    _ps2Vu1Programs.GetVertexFormat(texcoords, weights, dualTexcoords, 0, 0, pCallDL, format);
    UpdateState(0);
    UseMicroProgram(kMicroProgramTriStrip);

    int maxVerts = ((kVuBufferSize / format.quadwordsPerVertex) & ~1) - kReservedStripVerts;
    int nVertsPerBatch = maxVerts - kVertsPerStripOverlap;
    int nQuadwordsPerBatch = kStripBatchTags;
    int nQuadwordsPerVert = 1;

    if (normals)
    {
        nQuadwordsPerBatch++;
        nQuadwordsPerVert++;
    }
    if (texcoords)
    {
        nQuadwordsPerBatch++;
        nQuadwordsPerVert++;
    }
    if (colors)
    {
        nQuadwordsPerBatch++;
        nQuadwordsPerVert++;
    }
    if (weights)
    {
        nQuadwordsPerBatch++;
        nQuadwordsPerVert++;
    }
    if (pCallDL)
    {
        nQuadwordsPerBatch += kNumMorphTargets;
        nQuadwordsPerVert += kNumMorphTargets;
    }

    int nBatches = nVerts / maxVerts + (nVerts % maxVerts > 0);
    ReservePacket(nBatches * nQuadwordsPerBatch + nVerts * nQuadwordsPerVert);

    int first = 0;
    do
    {
        int nBatchVerts;
        int nAdvance;
        if (maxVerts < nVerts)
        {
            nBatchVerts = maxVerts;
            nAdvance = nVertsPerBatch;
        }
        else
        {
            nBatchVerts = nVerts;
            nAdvance = nVerts;
        }

        AddUnpack(0, 1)->ints[0] = nBatchVerts;

        int nQuadwords = (nBatchVerts * kNumXyzComponents * (int)sizeof(float)) >> kQuadwordShift;
        const void* pSource = xyzs + first * kNumXyzComponents;
        E_ASSERT(HasPacketSpace(nQuadwords));
        EPs2Quadword* pTag = AddDmaTag(kDmaTagCnt, nQuadwords, NULL);
        m_pPacket += nQuadwords;
        pTag->words[2] = SCE_VIF1_SET_STCYCL(1, format.quadwordsPerVertex);
        pTag->words[3] =
            SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | (kStreamPositions + 1), nBatchVerts, SCE_VIF1_V4_32);
        CopyQuadwords(pTag + 1, pSource, nQuadwords);

        if (normals)
        {
            ADD_STREAM(normals + first * kNumNormalComponents, kStreamNormals, sizeof(char), kNumNormalComponents,
                       SCE_VIF1_V4_8, 0);
        }

        if (texcoords)
        {
            ADD_STREAM(texcoords + format.numTexCoords * first, kStreamTexCoords, sizeof(float), format.numTexCoords,
                       format.texCoordType, 0);
        }

        if (colors)
        {
            ADD_STREAM(colors + first * kNumColorComponents, kStreamColors, sizeof(char), kNumColorComponents,
                       SCE_VIF1_V4_8, SCE_VIF1_UNPACK_UNSIGNED);
        }

        if (weights)
        {
            ADD_STREAM(weights + first * kNumWeights, kStreamWeights, sizeof(char), kNumWeights, SCE_VIF1_V4_8,
                       SCE_VIF1_UNPACK_UNSIGNED);
        }

        if (pCallDL)
        {
            for (int i = 0; i < kNumMorphTargets; i++)
            {
                // POTENTIAL RETAIL BUG: the offset counts shorts, but the data is unpacked as bytes
                ADD_STREAM(pCallDL[i] + first * kNumMorphComponents, kStreamMorphTargets + i, sizeof(char),
                           kNumMorphComponents, SCE_VIF1_V4_8, SCE_VIF1_UNPACK_UNSIGNED);
            }
        }

        EPs2Quadword* pEndTag = AddDmaTag(kDmaTagCnt, 0, NULL);
        pEndTag->words[2] = SCE_VIF1_SET_STCYCL(1, 1);
        pEndTag->words[3] = SCE_VIF1_SET_MSCAL(format.entry);

        nVerts -= nAdvance;
        first += nAdvance;
    } while (nVerts != 0);
}

void EPs2ImmediateRC::TriStrip(int nVerts,
                               const short* xyzs,
                               const short* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               const unsigned char* weights,
                               short** pCallDL,
                               bool dualTexcoords)
{
}

void EPs2ImmediateRC::TriStripRef(int nVerts,
                                  const float* xyzs,
                                  const float* texcoords,
                                  const unsigned char* colors,
                                  const signed char* normals,
                                  const unsigned char* weights,
                                  short** pCallDL,
                                  bool dualTexcoords)
{
}

void EPs2ImmediateRC::TriStripRef(int nVerts,
                                  const short* xyzs,
                                  const short* texcoords,
                                  const unsigned char* colors,
                                  const signed char* normals,
                                  const unsigned char* weights,
                                  short** pCallDL,
                                  bool dualTexcoords)
{
}

void EPs2ImmediateRC::Rect(const EVec2& vUpperLeft,
                           const EVec2& vLowerRight,
                           const EVec4* vColor,
                           const EVec2& vUpperLeftTC,
                           const EVec2& vLowerRightTC,
                           float depth)
{
}

void EPs2ImmediateRC::DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth) {}

void EPs2ImmediateRC::ParticleList(int nParticles, const EGEPackedParticle* pParticles) {}

void EPs2ImmediateRC::ParticleListRot(int nParticles, const EGEPackedParticle* pParticles) {}

void EPs2ImmediateRC::Rect(const EVec2& vUpperLeft,
                           const EVec2& vLowerRight,
                           const EVec2& vUpperLeftTC,
                           const EVec2& vLowerRightTC,
                           const EVec4& vColor,
                           float depth)
{
    EVec4 vScaledColor;
    vScaledColor = vColor * kColorScale;
    vScaledColor.Clamp(0.0f, kMaxColor);
    unsigned int z = DepthToHardware(depth);

    UpdateState(0);
    UseMicroProgram(kMicroProgramRect);

    ReservePacket(kQuadwordsPerRect + kRectHeaderQuadwords + kNumTags);
    unsigned int fog = kVertexFog;
    float* pData = AddUnpack(0, kQuadwordsPerRect + kRectHeaderQuadwords)->floats;
    *(int*)pData++ = 1;
    *(int*)pData++ = 0;
    *(int*)pData++ = z;
    *(int*)pData++ = fog;

    *(int*)pData++ = (int)vScaledColor.x;
    *(int*)pData++ = (int)vScaledColor.y;
    *(int*)pData++ = (int)vScaledColor.z;
    *(int*)pData++ = (int)vScaledColor.w;

    *pData++ = vUpperLeft.x;
    *pData++ = vUpperLeft.y;
    *pData++ = vLowerRight.x;
    *pData++ = vLowerRight.y;
    *pData++ = vUpperLeftTC.x;
    *pData++ = vUpperLeftTC.y;
    *pData++ = vLowerRightTC.x;
    *pData++ = vLowerRightTC.y;

    RunMicroProgram(EPs2Vu1Programs::s_rectEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::RectList(int nRects, float* pRects, const EVec4& vColor, float depth)
{
    if (nRects == 0)
    {
        return;
    }

    EVec4 vScaledColor;
    vScaledColor = vColor * kColorScale;
    vScaledColor.Clamp(0.0f, kMaxColor);
    unsigned int z = DepthToHardware(depth);

    UpdateState(0);
    UseMicroProgram(kMicroProgramRect);

    int nQuadwords = nRects * kQuadwordsPerRect;
    ReservePacket(nQuadwords + kRectHeaderQuadwords + kNumTags);
    EPs2Quadword* pData = AddUnpack(0, nQuadwords + kRectHeaderQuadwords);
    pData[0].words[0] = nRects;
    pData[0].words[1] = 0;
    pData[0].words[2] = z;
    pData[0].words[3] = kVertexFog;
    pData[1].ints[0] = (int)vScaledColor.x;
    pData[1].ints[1] = (int)vScaledColor.y;
    pData[1].ints[2] = (int)vScaledColor.z;
    pData[1].ints[3] = (int)vScaledColor.w;
    CopyQuadwords(&pData[kRectHeaderQuadwords], pRects, nQuadwords);
    RunMicroProgram(EPs2Vu1Programs::s_rectEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::RectListRot(int nRects, float* pRects, const EVec4& vColor, float depth)
{
    EVec4 vScaledColor;
    vScaledColor = vColor * kColorScale;
    vScaledColor.Clamp(0.0f, kMaxColor);
    unsigned int z = DepthToHardware(depth);

    UpdateState(0);
    UseMicroProgram(kMicroProgramRect);

    int nRemaining = nRects;
    EPs2Quadword* pSource = (EPs2Quadword*)pRects;
    do
    {
        int nBatchRects = nRemaining > kMaxRotatedRects ? kMaxRotatedRects : nRemaining;
        int nQuadwords = nBatchRects * kQuadwordsPerRotatedRect;
        ReservePacket(nQuadwords + kRectHeaderQuadwords + kNumTags);

        EPs2Quadword* pData = AddUnpack(0, nQuadwords + kRectHeaderQuadwords);
        pData[0].words[0] = nBatchRects;
        pData[0].words[1] = kVertexSkipsTriangle | kVertexFog;
        pData[0].words[2] = z;
        pData[0].words[3] = kVertexFog;
        pData[1].ints[0] = (int)vScaledColor.x;
        pData[1].ints[1] = (int)vScaledColor.y;
        pData[1].ints[2] = (int)vScaledColor.z;
        pData[1].ints[3] = (int)vScaledColor.w;
        CopyQuadwords(&pData[kRectHeaderQuadwords], pSource, nQuadwords);
        RunMicroProgram(EPs2Vu1Programs::s_rectRotEntry >> kVu1InstructionShift);

        pSource += nQuadwords;
        nRemaining -= nBatchRects;
    } while (nRemaining != 0);
}

void EPs2ImmediateRC::ParticleListInfo(EGEParticleListInfo* pInfo)
{
    ReservePacket(kNumParticleInfoQuadwords + kNumTags);
    AddDmaTag(kDmaTagCnt, 0, NULL)->high = SCE_VIF1_SET_FLUSHE();
    CopyQuadwords(AddUnpackToAddress(kVuParticleInfo, kNumParticleInfoQuadwords), pInfo, kNumParticleInfoQuadwords);
}

void* EPs2ImmediateRC::ParticleListBegin(unsigned int nParticles, unsigned int type)
{
    int particleSizes[] = { 48, 32, 32 };
    m_numParticles = nParticles;
    m_particleType = type;
    unsigned int quadwordsPerParticle = particleSizes[type] / sizeof(EPs2Quadword);
    UpdateState(0);
    UseMicroProgram(kMicroProgramRect);

    int nQuadwords = nParticles * quadwordsPerParticle;
    ReservePacket(nQuadwords + kParticleHeaderQuadwords + kNumTags + 1);
    m_pParticlePacket = AddUnpack(0, nQuadwords + kParticleHeaderQuadwords);
    m_pParticlePacket->ints[0] = nParticles;
    m_pParticleData = m_pParticlePacket + kParticleHeaderQuadwords;
    return m_pParticleData;
}

void EPs2ImmediateRC::DisplayList(EDL* pDL)
{
    EPs2DL* pPs2DL = (EPs2DL*)pDL;
    pPs2DL->m_frame = _ps2Renderer.m_frame;
    if (m_microProgram != pPs2DL->GetMicroProgram())
    {
        LoadMicroProgram(pPs2DL->GetMicroProgram());
    }

    int nPasses = m_pShader->GetShaderDef()->nRenderPasses;
    bool fitsHardware = nPasses <= E_MAX_RENDER_PASSES;
    for (int pass = 0; pass < nPasses; pass += E_MAX_RENDER_PASSES)
    {
        int nHardwarePasses = 1;
        if (((nPasses - pass) & 1) == 0)
        {
            nHardwarePasses = 2;
        }
        if (!fitsHardware)
        {
            m_pShader->SelectPasses(this, nHardwarePasses, pass, 0, pass + 1, 1);
        }
        UpdateState(0);

        EPs2DLSegment* pSegment = pPs2DL->m_pBuffer;
        ReservePacket(pPs2DL->m_numDmaTags);
        while (pSegment)
        {
            CopySegmentHeader(&_scratchpadSegment, pSegment);

            if (_scratchpadSegment.numMatrices)
            {
                int address = 0;
                Prefetch(_scratchpadSegment.pNext);
                for (unsigned int i = 0; i < _scratchpadSegment.numMatrices; i++)
                {
                    AddUnpackRef(address, kNumMatrixQuadwords, &m_matrixList[_scratchpadSegment.matrixIndices[i]]);
                    address += kNumMatrixQuadwords;
                }
            }

            if (_scratchpadSegment.size)
            {
                AddCall(pSegment + 1);
            }

            pSegment = _scratchpadSegment.pNext;
        }
    }
}

void EPs2ImmediateRC::SinglePassDisplayList(EDL* pDL)
{
    EPs2DL* pPs2DL = (EPs2DL*)pDL;
    pPs2DL->m_frame = _ps2Renderer.m_frame;
    if (m_microProgram != pPs2DL->GetMicroProgram())
    {
        LoadMicroProgram(pPs2DL->GetMicroProgram());
    }
    UpdateState(0);

    EPs2DLSegment* pSegment = pPs2DL->m_pBuffer;
    while (pSegment)
    {
        CopySegmentHeader(&_scratchpadSegment, pSegment);

        if (_scratchpadSegment.numMatrices)
        {
            int address = 0;
            Prefetch(_scratchpadSegment.pNext);
            ReservePacket(_scratchpadSegment.numMatrices * (kNumMatrixQuadwords + 1));
            for (unsigned int i = 0; i < _scratchpadSegment.numMatrices; i++)
            {
                int index = _scratchpadSegment.matrixIndices[i];
                EPs2Quadword* pData = AddUnpack(address, kNumMatrixQuadwords);
                CopyQuadwords(pData, &m_matrixList[index], kNumMatrixQuadwords);
                address += kNumMatrixQuadwords;
            }
        }

        if (_scratchpadSegment.size)
        {
            ReservePacket(1);
            AddCall(pSegment + 1);
        }

        pSegment = _scratchpadSegment.pNext;
    }
}

void EPs2ImmediateRC::ParticleListEnd(unsigned int)
{
    unsigned int address;
    if (m_particleType == 0)
    {
        address = EPs2Vu1Programs::s_particles0Entry >> kVu1InstructionShift;
    }
    else if (m_particleType == 1)
    {
        address = EPs2Vu1Programs::s_particles1Entry >> kVu1InstructionShift;
    }
    else
    {
        address = EPs2Vu1Programs::s_particles2Entry >> kVu1InstructionShift;
    }

    RunMicroProgram(address);
    m_numParticles = 0;
}

void EPs2ImmediateRC::PointList(int nVerts,
                                const float* xyzs,
                                const float* texcoords,
                                const unsigned char* colors,
                                const signed char* normals,
                                const unsigned char* weights)
{
}

void EPs2ImmediateRC::LineList(const EGEVert* pVerts, int nVerts) {}

void EPs2ImmediateRC::LineStrip(const EGEVert* pVerts, int nVerts) {}

void EPs2ImmediateRC::LineStreakList(int nStreaks,
                                     const EVec4& vStartColor,
                                     const EVec4& vEndColor,
                                     EGELineStreak* pStreaks)
{
}

void EPs2ImmediateRC::Debug(unsigned int val1, unsigned int val2) {}

void EPs2ImmediateRC::MipMapSetup(const EGEVert*, bool, bool) {}

void EPs2ImmediateRC::SetMicroProgram(int program)
{
    if (program == kMicroProgramNone || m_microProgram == program)
    {
        return;
    }
    LoadMicroProgram(program);
}

void EPs2ImmediateRC::LoadMicroProgram(int program)
{
    if (program == kMicroProgramNone)
    {
        return;
    }

    const EPs2MicroProgramInfo& info = _ps2MicroPrograms[program];
    const void* pData = (const EPs2Quadword*)info.pCode + 1;
    int nQuadwords = info.size >> kQuadwordShift;
    ReservePacket(1);
    EPs2Quadword* pTag = AddDmaTag(kDmaTagRef, nQuadwords, pData);
    pTag->Word(2) = SCE_VIF1_SET_FLUSH();
    pTag->Word(3) = SCE_VIF1_SET_NOP();
    m_microProgram = program;
}

void EPs2ImmediateRC::Scissor(TRect<float>* pRect)
{
    int left = (int)(pRect->left + 0.5f);
    int right = (int)(pRect->right + 0.5f);
    int top = (int)(pRect->top + 0.5f);
    int bottom = (int)(pRect->bottom + 0.5f);

    if (right < 0 || left >= m_render.surfaceWidth || bottom < 0 || top >= m_render.surfaceHeight)
    {
        left = top = 1;
        right = bottom = 0;
    }
    else
    {
        if (left < 0)
        {
            left = 0;
        }
        else if (left >= m_render.surfaceWidth)
        {
            left = m_render.surfaceWidth - 1;
        }

        if (top < 0)
        {
            top = 0;
        }
        else if (top >= m_render.surfaceHeight)
        {
            top = m_render.surfaceHeight - 1;
        }

        if (right < 0)
        {
            right = 0;
        }
        else if (right >= m_render.surfaceWidth)
        {
            right = m_render.surfaceWidth - 1;
        }

        if (bottom < 0)
        {
            bottom = 0;
        }
        else if (bottom >= m_render.surfaceHeight)
        {
            bottom = m_render.surfaceHeight - 1;
        }
    }

    m_hardware.contexts[0].scissor.fields.left = left;
    m_hardware.contexts[0].scissor.fields.right = right;
    m_hardware.contexts[0].scissor.fields.top = top;
    m_hardware.contexts[0].scissor.fields.bottom = bottom;
    m_hardware.contexts[1].scissor.fields.left = left;
    m_hardware.contexts[1].scissor.fields.right = right;
    m_hardware.contexts[1].scissor.fields.top = top;
    m_hardware.contexts[1].scissor.fields.bottom = bottom;
    m_dirtyFlags |= kDirtyPass0 | kDirtyPass1;
}

void EPs2ImmediateRC::Material(EMaterial* pMaterial)
{
    ReservePacket(kNumMaterialQuadwords + kNumTags);
    EVec4* pColors = (EVec4*)AddUnpack(0, kNumMaterialQuadwords);
    pColors[0].x = pMaterial->vAmbientColor.x * kColorScale;
    pColors[0].y = pMaterial->vAmbientColor.y * kColorScale;
    pColors[0].z = pMaterial->vAmbientColor.z * kColorScale;
    pColors[0].w = kColorScale;
    pColors[1].x = pMaterial->vDiffuseColor.x * kColorScale;
    pColors[1].y = pMaterial->vDiffuseColor.y * kColorScale;
    pColors[1].z = pMaterial->vDiffuseColor.z * kColorScale;
    pColors[1].w = kColorScale;
    RunMicroProgram(EPs2Vu1Programs::s_materialEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::Unknown92(const EVec3* pColors)
{
    ReservePacket(kNumMaterialQuadwords + kNumTags);
    EVec4* pData = (EVec4*)AddUnpack(0, kNumMaterialQuadwords);
    pData[0].x = pColors[0].x;
    pData[0].y = pColors[0].y;
    pData[0].z = pColors[0].z;
    pData[0].w = kColorScale;
    pData[1].x = pColors[1].x;
    pData[1].y = pColors[1].y;
    pData[1].z = pColors[1].z;
    pData[1].w = kColorScale;
    RunMicroProgram(EPs2Vu1Programs::s_materialEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::Lights(ELights* pLights)
{
    if (!pLights)
    {
        return;
    }

    ReservePacket(kNumLightQuadwords + kNumTags);
    EPs2Quadword* pData = AddUnpack(0, kNumLightQuadwords);
    pData[0].floats[0] = pLights->amb.vColor.x;
    pData[0].floats[1] = pLights->amb.vColor.y;
    pData[0].floats[2] = pLights->amb.vColor.z;

    pData[1].floats[0] = -pLights->dir[0].vDir.x;
    pData[1].floats[1] = -pLights->dir[1].vDir.x;
    pData[1].floats[2] = -pLights->dir[2].vDir.x;
    pData[1].floats[3] = -pLights->dir[3].vDir.x;

    pData[2].floats[0] = -pLights->dir[0].vDir.y;
    pData[2].floats[1] = -pLights->dir[1].vDir.y;
    pData[2].floats[2] = -pLights->dir[2].vDir.y;
    pData[2].floats[3] = -pLights->dir[3].vDir.y;

    pData[3].floats[0] = -pLights->dir[0].vDir.z;
    pData[3].floats[1] = -pLights->dir[1].vDir.z;
    pData[3].floats[2] = -pLights->dir[2].vDir.z;
    pData[3].floats[3] = -pLights->dir[3].vDir.z;

    int i;
    for (i = 0; i < pLights->numDir; i++)
    {
        float* pColor = pData[kFirstLightColor + i].floats;
        const EVec3& vColor = pLights->dir[i].vColor;
        *pColor++ = vColor.x;
        *pColor++ = vColor.y;
        *pColor++ = vColor.z;
    }
    for (; i < ELights::kMaxDirLights; i++)
    {
        pData[kFirstLightColor + i].quadword = 0;
    }
    RunMicroProgram(EPs2Vu1Programs::s_lightsEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::LightsRadiosity(const EVec3&, const EVec3&, float) {}

void EPs2ImmediateRC::ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval)
{
    _ps2Gfx.m_pZClearShader->Select(this, 0);
    Rect(EVec2(xUpperLeft, yUpperLeft), EVec2(xLowerRight, yLowerRight), EVec2(0.0f), EVec2(0.0f),
         EVec4(1.0f, 0.0f, 0.0f, 0.0f), zval);
}

void EPs2ImmediateRC::SetFogValues(float value, const EVec4& vColor)
{
    if (m_fogValue != value || m_vFogColor != vColor)
    {
        m_fogChanged = true;
    }
    m_fogValue = value;
    m_vFogColor = vColor;
}

void EPs2ImmediateRC::ZTest(bool enable, int method, int write, int renderPass)
{
    if (!enable)
    {
        method = E_ZTEST_ALWAYS;
    }

    m_hardware.contexts[renderPass].test.fields.depthTest = (method << kDepthTestMethodShift) | kDepthTestEnable;
    if (m_hardware.contexts[renderPass].zBuf.fields.base)
    {
        m_hardware.contexts[renderPass].zBuf.fields.writeDisabled = write == 1;
    }
    m_dirtyFlags |= kDirtyPass0 << renderPass;
}

void EPs2ImmediateRC::AlphaTest(bool enable, int method, float threshold, int renderPass)
{
    if (method == E_ALPHATEST_ALWAYS)
    {
        enable = false;
    }

    int reference = ColorToByte(threshold * kAlphaScale);
    m_render.passes[renderPass].alphaTest =
        (unsigned short)((method << kAlphaTestMethodShift) | (enable ? kAlphaTestEnable : 0) |
                         (reference << kAlphaTestReferenceShift) | kAlphaTestFailKeepsDepth);
    m_hardware.contexts[renderPass].test.fields.alphaTest =
        m_render.passes[renderPass].alphaTest | m_render.stencilTest;
    m_dirtyFlags |= kDirtyPass0 << renderPass;
}

void EPs2ImmediateRC::Stencil(int write, int test, int value)
{
    switch (write)
    {
        case E_STENCILWRITE_COLOR:
            m_hardware.contexts[0].frame.fields.writeMask = kFrameMaskAlpha;
            m_hardware.contexts[1].frame.fields.writeMask = kFrameMaskAlpha;
            break;
        case E_STENCILWRITE_ALPHA:
            m_hardware.contexts[0].frame.fields.writeMask = kFrameMaskColor;
            m_hardware.contexts[1].frame.fields.writeMask = kFrameMaskColor;
            break;
        case E_STENCILWRITE_COLOR_ALPHA:
        default:
            m_hardware.contexts[0].frame.fields.writeMask = 0;
            m_hardware.contexts[1].frame.fields.writeMask = 0;
            break;
    }

    m_hardware.contexts[0].fba.fields.setAlphaBit = value != 0;
    m_hardware.contexts[1].fba.fields.setAlphaBit = value != 0;

    switch (test)
    {
        case E_STENCILTEST_NONE:
        default:
            m_render.stencilTest = 0;
            break;
        case E_STENCILTEST_INVDSTALPHA:
            m_render.stencilTest = kDstAlphaTestEnable;
            break;
        case E_STENCILTEST_DSTALPHA:
            m_render.stencilTest = kDstAlphaTestEnable | kDstAlphaTestSet;
            break;
    }

    m_hardware.contexts[0].test.fields.alphaTest &= kAlphaTestMask;
    m_hardware.contexts[0].test.fields.alphaTest |= m_render.stencilTest;
    m_hardware.contexts[1].test.fields.alphaTest &= kAlphaTestMask;
    m_hardware.contexts[1].test.fields.alphaTest |= m_render.stencilTest;
    m_dirtyFlags |= kDirtyPass0 | kDirtyPass1;
}

void EPs2ImmediateRC::SetColorModulation(int, EVec4) {}

void EPs2ImmediateRC::EnableColorModulation(bool) {}

void EPs2ImmediateRC::SetBlendModePass3(int, int, int, int, int) {}

void EPs2ImmediateRC::SetTextureAlphaValue(unsigned char, unsigned char, unsigned char) {}

void EPs2ImmediateRC::SetAlpha(float alpha)
{
    if (alpha == m_render.alpha && m_render.unknown24 == 0)
    {
        if (alpha < 1.0f)
        {
            m_dirtyFlags |= kDirtyAlpha;
        }
        return;
    }

    m_render.alpha = alpha;
    m_render.unknown24 = 0;
    m_dirtyFlags |= kDirtyModes;
    if (alpha < 1.0f)
    {
        m_dirtyFlags |= kDirtyAlpha;
    }
}

void EPs2ImmediateRC::SetAlphaPlane(float, EVec4, float, float) {}

void EPs2ImmediateRC::SetBlendMode(int a, int b, int c, int d, float alpha, int pass)
{
    m_hardware.contexts[pass].alpha.fields.blend = (d << kBlendDShift) | (c << kBlendCShift) | (b << kBlendBShift) | a;
    unsigned char fix = (int)(alpha * kAlphaScale);
    m_render.passes[pass].blendFix = fix;
    m_hardware.contexts[pass].alpha.fields.fix = fix;
    m_dirtyFlags |= kDirtyPass0 << pass;
}

void EPs2ImmediateRC::SetCombineMode(int mode, int pass)
{
    m_hardware.contexts[pass].tex0.value &= ~kTextureFunctionMask;
    m_hardware.contexts[pass].tex0.value |= SCE_GS_SET_TEX0(0, 0, 0, 0, 0, 0, mode, 0, 0, 0, 0, 0);
    m_dirtyFlags |= kDirtyPass0 << pass;
}

void EPs2ImmediateRC::SetMipMap(float mipBias, int renderPass)
{
    int bias = (int)((mipBias + m_render.mipBias[renderPass] + m_mipBias + kMipMapBias) * kMipBiasScale);
    if (bias > kMaxMipBias)
    {
        bias = kMaxMipBias;
    }
    else if (bias < kMinMipBias)
    {
        bias = kMinMipBias;
    }
    m_hardware.contexts[renderPass].tex1.fields.mipBias = bias;
    m_dirtyFlags |= kDirtyPass0 << renderPass;
}

void EPs2ImmediateRC::SetMipBias(float scale) { m_mipBias = -logf(scale) / logf(2.0f); }

void EPs2ImmediateRC::EnvironmentMap(bool enable, bool reflect, int renderPass) {}

void EPs2ImmediateRC::Send() {}

void EPs2ImmediateRC::SpriteList(const EGEVert* pVerts, int nVerts) {}

void EPs2ImmediateRC::SpriteList(int nVerts,
                                 const float* xyzs,
                                 const float* texcoords,
                                 const unsigned char* colors,
                                 const signed char* normals,
                                 const unsigned char* weights)
{
}

void EPs2ImmediateRC::TextureMatrix(const EMat4* pmTexture,
                                    ETCTransformSource source,
                                    bool useLookAt,
                                    bool perspectiveDivide,
                                    int renderPass)
{
    if (!pmTexture)
    {
        switch (renderPass)
        {
            case 0:
                DisableGeometryModes(E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTURELOOKAT);
                break;
            case 1:
                DisableGeometryModes(E_GEOMETRY_TEXTUREMATRIX1 | E_GEOMETRY_TEXTURELOOKAT);
                break;
        }
        return;
    }

    unsigned int modeFlags = 0;
    unsigned int address = 0;

    switch (renderPass)
    {
        case 0:
            m_hardware.modes.texCoordSources[0] = source;
            modeFlags = E_GEOMETRY_TEXTUREMATRIX0;
            address = EPs2Vu1Programs::s_textureMatrix0Entry >> kVu1InstructionShift;
            break;
        case 1:
            m_hardware.modes.texCoordSources[1] = source;
            modeFlags = E_GEOMETRY_TEXTUREMATRIX1;
            address = EPs2Vu1Programs::s_textureMatrix1Entry >> kVu1InstructionShift;
            break;
    }
    EnableGeometryModes(modeFlags);

    ReservePacket(kNumMatrixQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, kNumMatrixQuadwords), pmTexture, kNumMatrixQuadwords);
    RunMicroProgram(address);
}

void EPs2ImmediateRC::WindowMatrix(const EMat4* pmWindow)
{
    ReservePacket(kNumMatrixQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, kNumMatrixQuadwords), pmWindow, kNumMatrixQuadwords);
    RunMicroProgram(EPs2Vu1Programs::s_windowMatrixEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::Viewport(EViewport* pViewport)
{
    ReservePacket(kNumViewportQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, kNumViewportQuadwords), pViewport, kNumViewportQuadwords);
    RunMicroProgram(EPs2Vu1Programs::s_viewportEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::ProjectionMatrix(const EMat4* pmProjection)
{
    ReservePacket(kNumMatrixQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, kNumMatrixQuadwords), pmProjection, kNumMatrixQuadwords);
    RunMicroProgram(EPs2Vu1Programs::s_projectionMatrixEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::ViewMatrix(const EMat4* pmView, int viewPlaneBias, float bias)
{
    EMat4 mInverse;
    mInverse.InvertOrthonormal(*pmView);
    EVec3 vDirection = mInverse.VectorRotate(EVec3(0.0f, 0.0f, -1.0f));
    EVec3 vPosition = mInverse * EVec3(0.0f, 0.0f, 0.0f);

    float distance;
    if (viewPlaneBias == E_VIEWPLANEBIAS_CUSTOM)
    {
        distance = vDirection * vPosition + bias;
    }
    else if (viewPlaneBias == E_VIEWPLANEBIAS_NONE)
    {
        distance = vDirection * vPosition;
    }
    else
    {
        distance = vDirection * vPosition + kDefaultViewPlaneBias;
    }
    _ps2ViewPlane = EVec4(vDirection, -distance);

    ReservePacket(kNumMatrixQuadwords + 1 + kNumTags);
    EPs2Quadword* pData = AddUnpack(0, kNumMatrixQuadwords + 1);
    EMat4* pmData = (EMat4*)pData;
    (*pmData)[0] = (*pmView)[0];
    (*pmData)[1] = (*pmView)[1];
    (*pmData)[2] = (*pmView)[2];
    (*pmData)[3] = (*pmView)[3];
    *(EVec4*)&pData[kNumMatrixQuadwords] = vPosition;
    RunMicroProgram(EPs2Vu1Programs::s_viewMatrixEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::RenderSurface(ERenderSurface* pSurface, int which)
{
    if (!pSurface)
    {
        if (!m_render.pSurface && m_render.whichSurface == which)
        {
            return;
        }
        m_render.pSurface = NULL;
        m_render.whichSurface = which;
    }
    else
    {
        if (m_render.pSurface == pSurface)
        {
            return;
        }
        m_render.pSurface = pSurface;
    }

    int width;
    int height;
    int basePage;
    int psm;
    int zBasePage;
    int zPsm;
    bool clearColor;
    unsigned int color;
    bool clearDepth;
    float depth;

    if (pSurface)
    {
        EPs2RenderSurface* pPs2Surface = (EPs2RenderSurface*)pSurface;
        pPs2Surface->GetBufferInfo(width, height, basePage, psm, zBasePage, zPsm);
        pPs2Surface->GetClearInfo(clearColor, color, clearDepth, depth);
    }
    else
    {
        _ps2Gfx.GetBufferInfo(which, width, height, basePage, psm, zBasePage, zPsm);
        unsigned char* pColor = (unsigned char*)&color;

        if (!_ps2Gfx.m_frameBufferClear || !_ps2Gfx.m_frameBufferClearPending)
        {
            clearColor = false;
            color = 0;
            clearDepth = false;
            depth = 1.0f;
        }
        else
        {
            _ps2Gfx.m_frameBufferClearPending = false;
            clearColor = true;
            _ps2Gfx.m_backgroundColor.ToU8s(pColor);
            pColor[3] = _ps2Gfx.m_backgroundAlpha;
            clearDepth = true;
            depth = 1.0f;
        }
    }

    m_render.surfaceWidth = width;
    m_render.surfaceHeight = height;

    for (int i = 0; i < E_MAX_RENDER_PASSES; i++)
    {
        m_hardware.contexts[i].frame.fields.buffer = (psm << kFramePsmShift) | (width << kFrameWidthShift) | basePage;
        m_hardware.contexts[i].xyOffset.fields.x = ((kDrawingCenter - (width >> 1)) << kSubpixelShift) + kHalfPixel;
        m_hardware.contexts[i].xyOffset.fields.y = ((kDrawingCenter - (height >> 1)) << kSubpixelShift) + kHalfPixel;

        m_hardware.contexts[i].scissor.fields.left = 0;
        m_hardware.contexts[i].scissor.fields.right = width - 1;
        m_hardware.contexts[i].scissor.fields.top = 0;
        m_hardware.contexts[i].scissor.fields.bottom = height - 1;

        m_hardware.contexts[i].zBuf.fields.buffer = (zPsm << kFramePsmShift) | zBasePage;
        if (zBasePage == 0)
        {
            m_hardware.contexts[i].zBuf.fields.writeDisabled = 1;
        }
    }

    if (psm == SCE_GS_PSMCT16 || psm == SCE_GS_PSMCT16S)
    {
        m_hardware.common.dither.value = kDitherEnable;
    }
    else
    {
        m_hardware.common.dither.value = 0;
    }
    m_dirtyFlags |= kDirtyPass0 | kDirtyPass1 | kDirtyCommonRegisters;

    if (clearColor || clearDepth)
    {
        SendState();
        _ps2Renderer.Clear(this, NULL, clearColor, color, clearDepth, depth);
    }
}

void EPs2ImmediateRC::UpdateAlpha()
{
    int nPasses = (m_hardware.modes.geometryModes & E_GEOMETRY_SECONDPASS) ? 2 : 1;
    for (int i = 0; i < nPasses; i++)
    {
        if (m_hardware.modes.rasterModes[i] & E_RASTER_ALPHABLEND)
        {
            m_hardware.contexts[i].alpha.fields.fix = (int)(m_render.passes[i].blendFix * m_render.alpha);
        }
        else
        {
            m_hardware.modes.rasterModes[i] |= E_RASTER_ALPHABLEND;
            m_hardware.contexts[i].tex0.fields.high &= ~kTextureFunctionHighMask;

            bool textureHasAlpha = (m_hardware.contexts[i].tex0.fields.high & kTextureAlphaHigh) != 0;
            bool lighting = (m_hardware.modes.geometryModes & E_GEOMETRY_LIGHTING) != 0;
            if (lighting && (!textureHasAlpha || nPasses == 1))
            {
                m_hardware.contexts[i].alpha.fields.blend = kBlendSourceAlpha;
            }
            else
            {
                m_hardware.contexts[i].alpha.fields.blend = kBlendFixedAlpha;
                m_hardware.contexts[i].alpha.fields.fix = (int)(m_render.alpha * kOpaqueFix);
            }
        }
        m_hardware.modes.rasterModes[i] &= ~E_RASTER_ANTIALIAS;
        m_dirtyFlags |= kDirtyPass0 << i;
    }
    m_dirtyFlags |= kDirtyModes;
}

void EPs2ImmediateRC::SendState()
{
    if (m_dirtyFlags & kDirtyAlpha)
    {
        UpdateAlpha();
    }

    ReservePacket(kNumStateQuadwords);

    EPs2Quadword* pRegisters = m_pPacket + kNumTags;
    unsigned int nRegisters = 0;
    if (m_dirtyFlags & kDirtyPass0)
    {
        CopyQuadwords(pRegisters, &m_hardware.contexts[0], kNumContextRegisters);
        pRegisters += kNumContextRegisters;
        nRegisters += kNumContextRegisters;
    }

    if (m_dirtyFlags & kDirtyPass1)
    {
        CopyQuadwords(pRegisters, &m_hardware.contexts[1], kNumContextRegisters);
        pRegisters += kNumContextRegisters;
        nRegisters += kNumContextRegisters;
    }

    if (m_dirtyFlags & kDirtyCommonRegisters)
    {
        CopyQuadwords(pRegisters, &m_hardware.common, kNumCommonRegisters);
        pRegisters += kNumCommonRegisters;
        nRegisters += kNumCommonRegisters;
    }

    if (nRegisters != 0)
    {
        EPs2Quadword*& pPacket = m_pPacket;
        EPs2Quadword* pTag = pPacket;
        pTag->words[0] = kDmaTagCnt | (nRegisters + kNumTags);
        pTag->words[1] = 0;
        pTag->words[2] = SCE_VIF1_SET_NOP();
        pTag->words[3] = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, nRegisters + 1, SCE_VIF1_V4_32);
        pTag[1].low = SCE_GIF_SET_TAG(nRegisters, 1, 0, 0, SCE_GIF_PACKED, 1);
        pTag[1].high = SCE_GIF_PACKED_AD;
        pPacket = pRegisters;
        RunMicroProgram(EPs2Vu1Programs::s_sendRegistersEntry >> kVu1InstructionShift);
    }

    if (m_dirtyFlags & kDirtyModes)
    {
        m_hardware.modes.alpha = m_render.alpha;
        CopyQuadwords(AddUnpackToAddress(kVuModes, kNumModeQuadwords), &m_hardware.modes, kNumModeQuadwords);
    }
    m_dirtyFlags &= ~kDirtyAll;
}

void EPs2ImmediateRC::SelectTextures(int skipMipMaps)
{
    m_dirtyFlags &= ~kDirtyTextures;

    EPs2Texture* pTexture0 = NULL;
    if (m_hardware.modes.rasterModes[0] & E_RASTER_TEXTURE)
    {
        pTexture0 = m_render.passes[0].pTexture;
    }

    EPs2Texture* pTexture1 = NULL;
    if ((m_hardware.modes.geometryModes & E_GEOMETRY_SECONDPASS) &&
        (m_hardware.modes.rasterModes[1] & E_RASTER_TEXTURE))
    {
        pTexture1 = m_render.passes[1].pTexture;
    }

    if (pTexture0 == m_render.passes[0].pLoadedTexture && pTexture1 == m_render.passes[1].pLoadedTexture)
    {
        return;
    }
    m_render.passes[0].pLoadedTexture = pTexture0;
    m_render.passes[1].pLoadedTexture = pTexture1;
    if (!pTexture0 && !pTexture1)
    {
        return;
    }

    unsigned int nBlocks = 0;
    bool upload0 = false;
    bool upload1 = false;
    if (pTexture0 && pTexture0->m_needsUpload && pTexture0->m_textureBatch != _ps2Renderer.m_textureBatch)
    {
        nBlocks = pTexture0->m_numBlocks;
        upload0 = true;
    }
    if (pTexture1 && pTexture1 != pTexture0 && pTexture1->m_needsUpload &&
        pTexture1->m_textureBatch != _ps2Renderer.m_textureBatch)
    {
        nBlocks += pTexture1->m_numBlocks;
        upload1 = true;
    }

    if (nBlocks > _ps2Renderer.m_textureBatchSize)
    {
        FinishPacket();
        OpenPacket();
        nBlocks = 0;
        m_render.passes[0].pLoadedTexture = pTexture0;
        m_render.passes[1].pLoadedTexture = pTexture1;
        if (pTexture0 && pTexture0->m_needsUpload)
        {
            nBlocks = pTexture0->m_numBlocks;
            upload0 = true;
        }
        if (pTexture1 && pTexture1 != pTexture0 && pTexture1->m_needsUpload)
        {
            nBlocks += pTexture1->m_numBlocks;
            upload1 = true;
        }
    }

    if (nBlocks != 0)
    {
        unsigned int block = _ps2Renderer.m_textureBatchBlock;
        if (upload0)
        {
            if (pTexture0->m_pImageData)
            {
                pTexture0->m_imageBlock = block;
            }
            block += pTexture0->m_numBlocks;

            if (pTexture0->m_hasPalette)
            {
                pTexture0->m_paletteBlock = block - EPs2Texture::kPaletteBlocks;
            }
            else
            {
                pTexture0->m_paletteBlock = 0;
            }
            _ps2Renderer.QueueTexture(pTexture0);
        }

        if (upload1)
        {
            pTexture1->m_imageBlock = block;
            block += pTexture1->m_numBlocks;

            if (pTexture1->m_hasPalette)
            {
                pTexture1->m_paletteBlock = block - EPs2Texture::kPaletteBlocks;
            }
            else
            {
                pTexture1->m_paletteBlock = 0;
            }
            _ps2Renderer.QueueTexture(pTexture1);
        }

        _ps2Renderer.m_textureBatchBlock += nBlocks;
        _ps2Renderer.m_textureBatchSize -= nBlocks;
    }

    if (pTexture0)
    {
        uint64_t tex0 = pTexture0->m_tex0;
        tex0 |= pTexture0->m_imageBlock;
        tex0 |= (uint64_t)pTexture0->m_paletteBlock << kPaletteBlockShift;
        m_hardware.contexts[0].tex0.value = (m_hardware.contexts[0].tex0.value & kTextureFunctionMask) | tex0;
        m_hardware.contexts[0].tex1.fields.filter = pTexture0->m_filter;
        m_hardware.contexts[0].clamp.fields.wrapModes = pTexture0->m_clamp;

        if (pTexture0->m_hasPalette)
        {
            m_hardware.contexts[0].tex0.value |= kLoadPalette;
        }
        else
        {
            m_hardware.contexts[0].tex0.value &= ~kLoadPaletteMask;
        }

        if ((m_hardware.modes.rasterModes[0] & E_RASTER_ALPHABLEND) ||
            (m_pShader->GetShaderDef()->rp[0].passFlags & E_PASS_ALPHATEST))
        {
            m_hardware.contexts[0].tex0.value |= kUseTextureAlpha;
        }
        else
        {
            m_hardware.contexts[0].tex0.value &= ~kUseTextureAlpha;
        }

        m_dirtyFlags |= kDirtyPass0;
    }
    else
    {
        m_hardware.contexts[0].tex0.value &= ~kLoadPaletteMask;
    }

    if (pTexture1)
    {
        uint64_t tex0 = pTexture1->m_tex0;
        tex0 |= pTexture1->m_imageBlock;
        tex0 |= (uint64_t)pTexture1->m_paletteBlock << kPaletteBlockShift;
        m_hardware.contexts[1].tex0.value = (m_hardware.contexts[1].tex0.value & kTextureFunctionMask) | tex0;
        m_hardware.contexts[1].tex1.fields.filter = pTexture1->m_filter;
        m_hardware.contexts[1].clamp.fields.wrapModes = pTexture1->m_clamp;

        if (pTexture1->m_hasPalette && !(pTexture0 && pTexture0->m_hasPalette))
        {
            m_hardware.contexts[1].tex0.value |= kLoadPalette;
        }
        else
        {
            m_hardware.contexts[1].tex0.value &= ~kLoadPaletteMask;
        }

        if ((m_hardware.modes.rasterModes[1] & E_RASTER_ALPHABLEND) ||
            (m_pShader->GetShaderDef()->rp[1].passFlags & E_PASS_ALPHATEST))
        {
            m_hardware.contexts[1].tex0.value |= kUseTextureAlpha;
        }
        else
        {
            m_hardware.contexts[1].tex0.value &= ~kUseTextureAlpha;
        }

        m_dirtyFlags |= kDirtyPass1;
    }
    else
    {
        m_hardware.contexts[1].tex0.value &= ~kLoadPaletteMask;
    }

    if (pTexture0 && pTexture0->m_canMipMap && !skipMipMaps &&
        (pTexture1 || (pTexture0->m_textureDef.flags & E_TEXDEF_MIPMAP)))
    {
        if (pTexture0 != m_pMipMapTexture)
        {
            MakeMipMaps(pTexture0);
        }
        SelectMipMaps();
    }
}

void EPs2ImmediateRC::SelectMipMaps()
{
    m_hardware.contexts[0].tex0.fields.low = (m_hardware.contexts[0].tex0.fields.low & ~kTextureBufferMask) |
                                             (m_mipMapPage * EPs2VramManager::kBlocksPerPage);

    m_hardware.common.mipTbp1.value = SCE_GS_SET_MIPTBP1(m_mipMapBlocks[0], m_mipMapWidths[0], m_mipMapBlocks[1],
                                                         m_mipMapWidths[1], m_mipMapBlocks[2], m_mipMapWidths[2]);
    m_hardware.common.mipTbp2.value = SCE_GS_SET_MIPTBP2(m_mipMapBlocks[3], m_mipMapWidths[3], m_mipMapBlocks[4],
                                                         m_mipMapWidths[4], m_mipMapBlocks[5], m_mipMapWidths[5]);

    m_hardware.contexts[0].tex1.fields.mipMapFlags =
        (m_hardware.contexts[0].tex1.fields.mipMapFlags & ~kMipMapFilterMask) | (m_numMipMaps << kNumMipMapsShift) |
        kMipMapFilter;

    m_hardware.contexts[0].tex0.value &= ~kLoadPaletteMask;
    if (m_render.passes[1].pLoadedTexture && m_render.passes[1].pLoadedTexture->m_hasPalette)
    {
        m_hardware.contexts[1].tex0.value |= kLoadPalette;
        m_dirtyFlags |= kDirtyPass1;
    }
    m_dirtyFlags |= kDirtyPass0 | kDirtyCommonRegisters;
}

static inline uint64_t* DrawMipMap(uint64_t* pRegister,
                                   uint64_t tex0,
                                   unsigned int frame,
                                   int log2Width,
                                   int log2Height)
{
    *pRegister++ = tex0;
    *pRegister++ = SCE_GS_TEX0_1;
    *pRegister++ = frame;
    *pRegister++ = SCE_GS_FRAME_1;
    *pRegister++ = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 0, 0, 0);
    *pRegister++ = SCE_GS_PRIM;

    *pRegister++ = SCE_GS_SET_ST(0, 0);
    *pRegister++ = SCE_GS_ST;
    *pRegister++ = SCE_GS_SET_XYZ(0, 0, 0);
    *pRegister++ = SCE_GS_XYZ3;
    *pRegister++ = kBottomRightTexCoords;
    *pRegister++ = SCE_GS_ST;
    *pRegister++ = (((1 << log2Height) << kSubpixelShift) << kVertexYShift) | ((1 << log2Width) << kSubpixelShift);
    *pRegister++ = SCE_GS_XYZ2;

    *pRegister++ = 0;
    *pRegister++ = SCE_GS_TEXFLUSH;
    return pRegister;
}

void EPs2ImmediateRC::MakeMipMaps(EPs2Texture* pTexture)
{
    m_numMipMaps = 1;
    m_pMipMapTexture = pTexture;
    int log2Width = pTexture->m_log2Width;
    int log2Height = pTexture->m_log2Height;
    for (; m_numMipMaps < kMaxMipMaps && log2Width >= kMinMipMapLog2Size && log2Height >= kMinMipMapLog2Size;
         m_numMipMaps++)
    {
        log2Width--;
        log2Height--;
    }

    int size = (m_numMipMaps * kNumMipMapRegisters + kNumMipMapSetupRegisters) * 2;
    ReservePacket((size >> 1) + kNumGsPacketTags);
    uint64_t* pRegister = BeginGsPacket(size);

    *pRegister++ = SCE_GS_SET_ALPHA(SCE_GS_ALPHA_CS, SCE_GS_ALPHA_CD, SCE_GS_ALPHA_AS, SCE_GS_ALPHA_CD, 0);
    *pRegister++ = SCE_GS_ALPHA_1;
    *pRegister++ = 0;
    *pRegister++ = SCE_GS_FBA_1;
    *pRegister++ = 0;
    *pRegister++ = SCE_GS_DTHE;
    *pRegister++ = SCE_GS_SET_XYOFFSET(kHalfPixel, kHalfPixel);
    *pRegister++ = SCE_GS_XYOFFSET_1;
    *pRegister++ = SCE_GS_SET_TEX1(0, 0, SCE_GS_LINEAR, SCE_GS_LINEAR, 0, 0, 0);
    *pRegister++ = SCE_GS_TEX1_1;
    *pRegister++ = kClampToEdge;
    *pRegister++ = SCE_GS_CLAMP_1;
    *pRegister++ = SCE_GS_SET_ZBUF(0, 0, 1);
    *pRegister++ = SCE_GS_ZBUF_1;
    *pRegister++ = SCE_GS_SET_TEST(0, SCE_GS_ALPHA_ALWAYS, 0, 0, 0, 0, 1, SCE_GS_DEPTH_ALWAYS);
    *pRegister++ = SCE_GS_TEST_1;
    *pRegister++ = SCE_GS_SET_SCISSOR(0, kMaxMipMapSize - 1, 0, kMaxMipMapSize - 1);
    *pRegister++ = SCE_GS_SCISSOR_1;
    *pRegister++ = SCE_GS_SET_RGBAQ(0, 0, 0x80, 0x3f, kFloatOne);
    *pRegister++ = SCE_GS_RGBAQ;

    log2Width = pTexture->m_log2Width;
    log2Height = pTexture->m_log2Height;
    m_mipMapPage = _ps2Gfx.m_mipMapBasePage;

    unsigned int tex0High = m_hardware.contexts[0].tex0.fields.high;
    tex0High &= ~kMipMapTextureMask;
    unsigned int bufferWidth = pTexture->m_bufferWidth;
    if (pTexture->m_hasPalette)
    {
        tex0High |= kLoadPaletteHigh | kDecalWithAlphaHigh;
    }
    else
    {
        tex0High |= kDecalWithAlphaHigh;
    }
    pRegister = DrawMipMap(pRegister, ((uint64_t)tex0High << 32) | m_hardware.contexts[0].tex0.fields.low,
                           (bufferWidth << kFrameBufferWidthShift) | m_mipMapPage, log2Width, log2Height);

    int page = m_mipMapPage;
    for (m_numMipMaps = 0;
         m_numMipMaps < kMaxMipMaps - 1 && log2Width >= kMinMipMapLog2Size && log2Height >= kMinMipMapLog2Size;
         m_numMipMaps++)
    {
        unsigned int tex0Low = (log2Height << kTextureLog2HeightShift) | (log2Width << kTextureLog2WidthShift) |
                               (bufferWidth << kTextureBufferWidthShift) | (page * EPs2VramManager::kBlocksPerPage);
        unsigned int tex0High = (log2Height >> kTextureLog2HeightHighShift) | kDecalWithAlphaHigh;

        page += kPagesPerLevel[m_numMipMaps];
        bufferWidth >>= 1;
        if (bufferWidth == 0)
        {
            bufferWidth = 1;
        }

        log2Width--;
        log2Height--;
        pRegister = DrawMipMap(pRegister, ((uint64_t)tex0High << 32) | tex0Low,
                               (bufferWidth << kFrameBufferWidthShift) | page, log2Width, log2Height);
        m_mipMapBlocks[m_numMipMaps] = page * EPs2VramManager::kBlocksPerPage;
        m_mipMapWidths[m_numMipMaps] = bufferWidth;
    }

    RunMicroProgram(EPs2Vu1Programs::s_sendRegistersEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::ModelMatrices(const EMat4* matrixList, int matrixCount)
{
    if (!matrixList)
    {
        return;
    }

    int nQuadwords = matrixCount * kNumMatrixQuadwords;
    ReservePacket(nQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, nQuadwords), matrixList, nQuadwords);
    if (matrixCount == 1)
    {
        RunMicroProgram(EPs2Vu1Programs::s_modelMatrixEntry >> kVu1InstructionShift);
    }
    else
    {
        RunMicroProgram(EPs2Vu1Programs::s_modelMatricesEntry >> kVu1InstructionShift);
    }
}

void EPs2ImmediateRC::ModelMatrixList(const EMat4* matrixList, int matrixCount)
{
    m_matrixList = (EMat4*)matrixList;
    m_matrixListCount = matrixCount;
}

void EPs2ImmediateRC::ModelMatrixIndex(int matrixNum, int listIndex) {}

inline void EPs2ImmediateRC::ModelMatrixId()
{
    ReservePacket(kNumTags);
    AddUnpackRef(0, kNumMatrixQuadwords, &_mId);
    RunMicroProgram(EPs2Vu1Programs::s_modelMatrixEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::FlushQueuedMatrices() {}

void EPs2ImmediateRC::VertexMorphWeightsList(float* pWeights)
{
    if (!pWeights)
    {
        return;
    }

    ReservePacket(kNumMorphWeightQuadwords + kNumTags);
    CopyQuadwords(AddUnpack(0, kNumMorphWeightQuadwords), pWeights, kNumMorphWeightQuadwords);
    RunMicroProgram(EPs2Vu1Programs::s_morphWeightsEntry >> kVu1InstructionShift);
}

void EPs2ImmediateRC::CopyDepthToAlpha(EPs2Texture* pDepth,
                                       EPs2Texture* pDest,
                                       EPs2Texture* pZBuffer,
                                       unsigned int width,
                                       unsigned int height)
{
    unsigned short destPage = pDest->m_imageBlock / EPs2VramManager::kBlocksPerPage;
    unsigned short zPage = pZBuffer->m_imageBlock / EPs2VramManager::kBlocksPerPage;
    unsigned int left = (kPrimitiveSpaceSize - width) / 2;
    unsigned int top = (kPrimitiveSpaceSize - height) / 2;

    EPs2ContextRegisters& context = m_hardware.contexts[0];
    uint64_t clamp = context.clamp.value;
    uint64_t frame = context.frame.value;
    uint64_t scissor = context.scissor.value;
    uint64_t test = context.test.value;
    uint64_t tex0 = context.tex0.value;
    uint64_t tex1 = context.tex1.value;
    uint64_t xyOffset = context.xyOffset.value;
    uint64_t zBuf = context.zBuf.value;

    context.frame.value = SCE_GS_SET_FRAME(destPage, width / kPixelsPerBufferWidth, SCE_GS_PSMCT16, kFrameMaskLowByte);
    context.zBuf.value = SCE_GS_SET_ZBUF(zPage, SCE_GS_PSMZ24, 1);
    context.scissor.value = SCE_GS_SET_SCISSOR(0, width - 1, 0, height * 2 - 1);
    context.test.value = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_DEPTH_ALWAYS);
    context.xyOffset.value = SCE_GS_SET_XYOFFSET(left << kSubpixelShift, top << kSubpixelShift);
    context.tex0.value = SCE_GS_SET_TEX0(pDepth->m_imageBlock, width / kPixelsPerBufferWidth, SCE_GS_PSMZ16,
                                         kDepthTextureLog2Size, kDepthTextureLog2Size, 1, SCE_GS_DECAL, 0, 0, 0, 0, 0);
    context.clamp.value = kClampToEdge;
    context.tex1.value = 0;

    m_dirtyFlags |= kDirtyPass0;
    SendState();

    int nColumns = width / kColumnWidth;
    int size = (nColumns / 2 * kNumSpriteRegisters + kNumSpriteSetupRegisters) * 2;
    ReservePacket((size >> 1) + kNumGsPacketTags);
    uint64_t* pRegister = BeginGsPacket(size);
    *pRegister++ = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 1, 0, 0);
    *pRegister++ = SCE_GS_PRIM;
    *pRegister++ = kWhite;
    *pRegister++ = SCE_GS_RGBAQ;

    for (int i = 0; i < nColumns; i += 2)
    {
        int x0 = ((left + kColumnWidth) << kSubpixelShift) + i * kColumnSubpixels;
        int y0 = top << kSubpixelShift;
        int x1 = (left << kSubpixelShift) + (i + 2) * kColumnSubpixels;
        int y1 = (top << kSubpixelShift) + ((height * 2) << kSubpixelShift);
        int v1 = ((height * 2) << kSubpixelShift) + kHalfPixel;

        *pRegister++ = SCE_GS_SET_UV(i * kColumnSubpixels + kHalfPixel, kHalfPixel);
        *pRegister++ = SCE_GS_UV;
        *pRegister++ = SCE_GS_SET_XYZ(x0, y0, 0);
        *pRegister++ = SCE_GS_XYZ2;
        *pRegister++ = SCE_GS_SET_UV((i + 1) * kColumnSubpixels + kHalfPixel, v1);
        *pRegister++ = SCE_GS_UV;
        *pRegister++ = SCE_GS_SET_XYZ(x1, y1, 0);
        *pRegister++ = SCE_GS_XYZ2;
    }

    RunMicroProgram(EPs2Vu1Programs::s_sendRegistersEntry >> kVu1InstructionShift);
    ReservePacket(1);
    AddFlush();

    context.clamp.value = clamp;
    context.frame.value = frame;
    context.scissor.value = scissor;
    context.test.value = test;
    context.tex0.value = tex0;
    context.tex1.value = tex1;
    context.xyOffset.value = xyOffset;
    context.zBuf.value = zBuf;
    m_dirtyFlags |= kDirtyPass0;
}

void EPs2ImmediateRC::DrawFullScreenTexture()
{
    UpdateState(0);

    int size = kNumFullScreenRegisters * 2;
    ReservePacket((size >> 1) + kNumGsPacketTags);
    uint64_t* pRegister = BeginGsPacket(size);
    *pRegister++ = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 1, 0, 0);
    *pRegister++ = SCE_GS_PRIM;
    *pRegister++ = kWhite;
    *pRegister++ = SCE_GS_RGBAQ;

    int x = 0;
    for (int i = 0; i < kScreenWidth / kSpriteWidth; i++)
    {
        int u0 = (x << kSubpixelShift) + kHalfPixel;
        int u1 = ((x + kSpriteWidth) << kSubpixelShift) + kHalfPixel;
        int x0 = (kScreenLeft + x) << kSubpixelShift;
        int x1 = (kScreenLeft + x + kSpriteWidth) << kSubpixelShift;

        *pRegister++ = SCE_GS_SET_UV(u0, kHalfPixel);
        *pRegister++ = SCE_GS_UV;
        *pRegister++ = SCE_GS_SET_XYZ(x0, kScreenTop << kSubpixelShift, 0);
        *pRegister++ = SCE_GS_XYZ2;
        *pRegister++ = SCE_GS_SET_UV(u1, (kScreenHeight << kSubpixelShift) + kHalfPixel);
        *pRegister++ = SCE_GS_UV;
        *pRegister++ = SCE_GS_SET_XYZ(x1, (kScreenTop + kScreenHeight) << kSubpixelShift, 0);
        *pRegister++ = SCE_GS_XYZ2;
        x += kSpriteWidth;
    }

    RunMicroProgram(EPs2Vu1Programs::s_sendRegistersEntry >> kVu1InstructionShift);
    ReservePacket(1);
    AddFlush();
}

inline bool EPs2ImmediateRC::IsRingUsed(unsigned char* pStart, int size)
{
    unsigned char* pWrite = m_pRingWrite;
    unsigned char* pRead = (unsigned char*)m_pRingRead;
    if (pWrite == pRead)
    {
        return false;
    }

    if (pRead < pWrite)
    {
        return pStart < pWrite && pStart + size >= pRead;
    }
    return pStart < pWrite || pStart + size >= pRead;
}

void* EPs2ImmediateRC::AllocRing(int size)
{
    size = (size + kDmaRingAlignment - 1) & ~(kDmaRingAlignment - 1);
    s_dmaRingAllocCount++;

    unsigned char* pData = m_pRingWrite;
    if (pData + size >= m_pRing + kDmaRingSize)
    {
        pData = m_pRing;
    }
    m_pRingWrite = pData + size;
    return pData;
}

void EPs2ImmediateRC::WaitForRing(unsigned char* pStart, int size)
{
    while (IsRingUsed(pStart, size)) {}
}

void EPs2ImmediateRC::MovieFrame(EMovie* pMovie) {}

void EPs2ImmediateRC::Flush()
{
    if (!_pApp->IsCallingThread())
    {
        return;
    }
    if (!m_pdl)
    {
        return;
    }
    if (!m_packetOpen)
    {
        return;
    }
    if (m_pPacketStart == m_pPacket)
    {
        return;
    }

    FinishPacket();
    OpenPacket();
}
