#ifndef COMMON_ENGINE_PS2_E_PS2RETAINEDRC_H
#define COMMON_ENGINE_PS2_E_PS2RETAINEDRC_H

#include "common/engine/graphics/e_dl.h"
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2rc.h"
#include "common/engine/ps2/e_ps2vu1.h"
#include <libvifpk.h>
#include <string.h>

static const int kBuildVuBufferSize = 270;
static const int kVertsInBatchReserve = 4;
static const int kStripOverlap = 2;
static const int kNumVectorComponents = 4;
static const int kNumTexCoordComponents = 2;
static const int kNumDualTexCoordComponents = 4;
static const int kUnpackComponentsShift = 26;

class EPs2DL;

struct EPs2DLBuffer
{ EPs2DLBuffer* pNext; };

struct EPs2DLSegment
{
    EPs2DLSegment* pNext;
    unsigned int numMatrices;
    unsigned char matrixIndices[4];
    unsigned int size;
};

enum EPs2StripProgram
{
    kStripProgramNone = 0,
    kStripProgramModelMatrices = 1,
    kStripProgramModelMatrix = 2,
    kStripProgramShortWeightsMorph = 3,
    kStripProgramShortWeights = 4,
    kStripProgramShortMorph = 5,
    kStripProgramShort = 6,
    kStripProgramShortMarkOdd = 7,
    kStripProgramFloat = 8
};

typedef void (*EPs2ConvertVertices)(int nVerts, const void* pSource, unsigned char** ppDest, unsigned int* pVifCode);

struct EPs2VertexStream
{
    int vertexSize;
    unsigned int vifCode;
    const void* pData;
    EPs2ConvertVertices pConvert;
};

struct EPs2VertexStreams
{
    static const int kMaxStreams = 9;

    EPs2VertexStreams() : numStreams(0) {}

    void Add(const void* pData, unsigned int vifCode, int vertexSize)
    {
        EPs2VertexStream& stream = streams[numStreams++];
        stream.vifCode = vifCode;
        stream.vertexSize = vertexSize;
        stream.pData = pData;
        stream.pConvert = NULL;
    }

    int numStreams;
    EPs2VertexStream streams[kMaxStreams];
};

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

struct EPs2StripRelocation
{
    unsigned int offset;
    unsigned int program;
};

struct EPs2StripCounts
{
    int numVerts;
    int numSentVerts;
    int numBatches;
};

struct EPs2StripPacket
{
    const void* GetPacket() const { return this + 1; }
    const EPs2StripRelocation* GetRelocations() const
    { return (const EPs2StripRelocation*)((const char*)(this + 1) + size); }
    const EPs2StripCounts* GetCounts() const
    { return (const EPs2StripCounts*)((const char*)(this + 1) + size + relocationsSize); }

    int unknown0;
    unsigned int size;
    unsigned int relocationsSize;
    unsigned int dmaTagOffset;
    int continuesSegment;
};

class EPs2RetainedRC : public EPs2RC
{
public:
    virtual ~EPs2RetainedRC();
    void* operator new(size_t size);
    void operator delete(void* p);
    virtual void Send();
    virtual void TriStrip(const EGEVert* pVerts, int nVerts);
    virtual void TriStrip(int nVerts,
                          const float* xyzs,
                          const float* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          const unsigned char* weights,
                          short** pCallDL,
                          bool dualTexcoords);
    virtual void TriStripRef(int nVerts,
                             const float* xyzs,
                             const float* texcoords,
                             const unsigned char* colors,
                             const signed char* normals,
                             const unsigned char* weights,
                             short** pCallDL,
                             bool dualTexcoords);
    virtual void TriStrip(int nVerts,
                          const short* xyzs,
                          const short* texcoords,
                          const unsigned char* colors,
                          const signed char* normals,
                          const unsigned char* weights,
                          short** pCallDL,
                          bool dualTexcoords);
    virtual void TriStripRef(int nVerts,
                             const short* xyzs,
                             const short* texcoords,
                             const unsigned char* colors,
                             const signed char* normals,
                             const unsigned char* weights,
                             short** pCallDL,
                             bool dualTexcoords);
    virtual void LineList(const EGEVert* pVerts, int nVerts);
    virtual void LineStrip(const EGEVert* pVerts, int nVerts);
    virtual void PointList(int nVerts,
                           const float* xyzs,
                           const float* texcoords,
                           const unsigned char* colors,
                           const signed char* normals,
                           const unsigned char* weights);
    virtual void SpriteList(const EGEVert* pVerts, int nVerts);
    virtual void ParticleList(int nParticles, const EGEPackedParticle* pParticles);
    virtual void ParticleListRot(int nParticles, const EGEPackedParticle* pParticles);
    virtual void LineStreakList(int nStreaks,
                                const EVec4& vStartColor,
                                const EVec4& vEndColor,
                                EGELineStreak* pStreaks);
    virtual void SpriteList(int nVerts,
                            const float* xyzs,
                            const float* texcoords,
                            const unsigned char* colors,
                            const signed char* normals,
                            const unsigned char* weights);
    virtual void DisplayList(EDL* pDL);
    virtual void Viewport(EViewport* pViewport);
    virtual void Scissor(TRect<float>* pRect);
    virtual void ModelMatrixList(const EMat4* matrixList, int matrixCount);
    virtual void ModelMatrixIndex(int matrixNum, int listIndex);
    virtual void ProjectionMatrix(const EMat4* pmProjection);
    virtual void WindowMatrix(const EMat4* pmWindow);
    virtual void EnvironmentMap(bool enable, bool reflect, int renderPass);
    virtual void TextureMatrix(const EMat4* pmTexture,
                               ETCTransformSource source,
                               bool useLookAt,
                               bool perspectiveDivide,
                               int renderPass);
    virtual void Lights(ELights* pLights);
    virtual void LightsRadiosity(const EVec3&, const EVec3&, float);
    virtual void Material(EMaterial* pMaterial);
    virtual void VertexMorphWeightsList(float*);
    virtual void Rect(const EVec2& vUpperLeft,
                      const EVec2& vLowerRight,
                      const EVec2& vUpperLeftTC,
                      const EVec2& vLowerRightTC,
                      const EVec4& vColor,
                      float depth);
    virtual void RectList(int nRects, float* pRects, const EVec4& vColor, float depth);
    virtual void RectListRot(int nRects, float* pRects, const EVec4& vColor, float depth);
    virtual void DirectRect(const EVec2& vPos, const EVec2& vScale, const EVec4& vColor, float depth);
    virtual void MipMapSetup(const EGEVert*, bool, bool);
    virtual void SetMipMap(float mipBias, int renderPass);
    virtual void ZTest(bool enable, int method, int write, int renderPass);
    virtual void AlphaTest(bool enable, int method, float threshold, int renderPass);
    virtual void Stencil(int write, int test, int value);
    virtual void RenderSurface(ERenderSurface* pSurface, int which);
    virtual void Debug(unsigned int val1, unsigned int val2);
    virtual void SetCombineMode(int mode, int pass);
    virtual void EnableColorModulation(bool);
    virtual void SetBlendMode(int a, int b, int c, int d, float alpha, int pass);
    virtual void SetBlendModePass3(int, int, int, int, int);
    virtual void SetTextureAlphaValue(unsigned char, unsigned char, unsigned char);
    virtual void ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval);
    virtual void SetAlpha(float alpha);
    virtual void* AllocVertexData(size_t);
    virtual void Init(RCMode mode);
    virtual void Terminate();
    virtual EDLEntry* NewEntry(int count);
    virtual void BeginCommand(int command, int);
    virtual void FlushQueuedMatrices();
    virtual void Unknown92(const EVec3* pColors);
    virtual void TriStripDLRef(const unsigned char* dl,
                               int nVerts,
                               const short* xyzs,
                               const short* texcoords,
                               const unsigned char* colors,
                               const signed char* normals,
                               const unsigned char* weights,
                               short** pCallDL,
                               bool dualTexcoords);
    virtual void Unknown94();
    virtual void Unknown95();
    void TriStrip(int nVerts,
                  const short* xyzs,
                  const short* texcoords,
                  const unsigned char* colors,
                  const signed char* normals,
                  const unsigned char* weights,
                  short** pCallDL,
                  bool markOddVerts,
                  bool dualTexcoords);

protected:
    static const int kWordShift = 2;
    static const int kWordsPerSegment = sizeof(EPs2DLSegment) / sizeof(unsigned int);
    static const int kUnpackOverhead = 32;
    static const int kBufferSize = 256 * 1024;
    static const int kPacketReserve = 64;
    static const int kMatrixIndexUnset = 255;

    void BeginSegment();
    void EndSegment();
    void AddStrip(int nVerts, const EPs2VertexStreams& streams, const EPs2VertexFormat& format);
    void AddStripRef(int nVerts, const EPs2VertexStreams& streams, const EPs2VertexFormat& format);
    void UseVifCycle(unsigned int vifCode);
    void SetVifCycle(unsigned int vifCode);
    int CopySegments(EPs2DLSegment* pSource, EPs2DLSegment* pDest);
    void ReservePacket(unsigned int size);
    static void ConvertColors(int nVerts, const void* pSource, unsigned char** ppDest, unsigned int* pVifCode);
    unsigned int GetProgramAddress(unsigned int program);
    void RunMicroProgram(unsigned int address, bool);
    void AddVertexFlags(int flags);
    void SetMicroProgram(int program);

    EPs2DL* GetDL() const { return (EPs2DL*)m_pdl; }
    int GetPacketSize() const { return (char*)m_pPacket - (char*)m_pPacketStart; }

    void PadPacket(int numWords);
    void AlignPacket();
    void SetDmaTagSize();
    int GetPartialQuadword() const { return (m_pPacket - m_pDmaTag) & (kWordsPerQuadword - 1); }
    void CloseDmaTag();
    void OpenDmaCall(const void* pPacket);
    void AddWord(unsigned int word);
    void OpenDmaCnt();
    void OpenDmaRet();
    void AddMscal(unsigned int address);
    void AddData(const void* pData, int numWords);
    void AddUnpack(unsigned int vifCode, int value, int size);

    bool m_segmentOpen;
    EPs2DLSegment* m_pFirstSegment;
    EPs2DLSegment* m_pLastSegment;
    unsigned char* m_pBuffer;
    EPs2DLBuffer* m_pFirstExtraBuffer;
    EPs2DLBuffer* m_pLastExtraBuffer;
    unsigned int* m_pPacketStart;
    unsigned int* m_pPacket;
    unsigned int* m_pDmaTag;
    unsigned int m_packetSize;
    unsigned int m_vifCycle;
};

#endif
