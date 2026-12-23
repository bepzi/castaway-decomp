#ifndef COMMON_ENGINE_PS2_E_PS2IMMEDIATERC_H
#define COMMON_ENGINE_PS2_E_PS2IMMEDIATERC_H

#include <EABase/eabase.h>
#include <eestruct.h>
#include <libvifpk.h>
#include "common/engine/ps2/e_ps2packet.h"
#include "common/engine/ps2/e_ps2rc.h"

struct EPs2Quadword
{
    void Set(uint64_t l, uint64_t h)
    {
        low = l;
        high = h;
    }

    unsigned int& Word(int i) { return words[i]; }

    union
    {
        struct
        {
            uint64_t low;
            uint64_t high;
        };
        unsigned int words[4];
        int ints[4];
        float floats[4];
        u_long128 quadword;
    };
} __attribute__((aligned(16)));

class EPs2ImmediateRC : public EPs2RC
{
    friend class EPs2Renderer;

public:
    static const int kMaxMipMaps = 6;
    static const unsigned int kDmaRingSize;

    EPs2ImmediateRC();
    virtual ~EPs2ImmediateRC();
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
    virtual void ModelMatrices(const EMat4* matrixList, int matrixCount);
    virtual void ModelMatrixId();
    virtual void ViewMatrix(const EMat4* pmView, int, float);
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
    virtual void Rect(const EVec2& vUpperLeft,
                      const EVec2& vLowerRight,
                      const EVec4* vColor,
                      const EVec2& vUpperLeftTC,
                      const EVec2& vLowerRightTC,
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
    virtual void SetColorModulation(int, EVec4);
    virtual void EnableColorModulation(bool);
    virtual void SetBlendMode(int a, int b, int c, int d, float alpha, int pass);
    virtual void SetBlendModePass3(int, int, int, int, int);
    virtual void SetTextureAlphaValue(unsigned char, unsigned char, unsigned char);
    virtual void ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval);
    virtual void MovieFrame(EMovie* pMovie);
    virtual void SetAlpha(float alpha);
    virtual void SetFogValues(float, const EVec4&);
    virtual void SetAlphaPlane(float, EVec4, float, float);
    virtual void* AllocVertexData(size_t) { return NULL; }
    virtual void ParticleListInfo(EGEParticleListInfo*);
    virtual void* ParticleListBegin(unsigned int, unsigned int);
    virtual void ParticleListEnd(unsigned int);
    virtual void Init(RCMode mode);
    virtual void Terminate();
    virtual void BeginCommand(int command, int);
    virtual void GeometrySetup() {}
    virtual void FlushQueuedMatrices();
    virtual void Unknown92(const EVec3* pColors);
    void operator delete(void* p);
    void SinglePassDisplayList(EDL* pDL);
    void SetMipBias(float scale);
    void UpdateState(int skipMipMaps);
    EPs2Quadword* ReservePacket(int nQuadwords);
    EPs2Quadword* GetPacketPointer();
    void SetPacketPointer(EPs2Quadword* pPacket);
    void CopyDepthToAlpha(EPs2Texture* pDepth,
                          EPs2Texture* pDest,
                          EPs2Texture* pZBuffer,
                          unsigned int width,
                          unsigned int height);
    void DrawFullScreenTexture();
    void SetMicroProgram(int program);
    void Flush();

    static unsigned int GetDmaRingSize() { return kDmaRingSize; }
    static unsigned int GetDmaRingUsed() { return s_dmaRingUsed; }
    static unsigned int GetDmaRingPeakUsed() { return s_dmaRingPeakUsed; }
    static unsigned int GetDmaRingAllocCount() { return s_dmaRingAllocCount; }
    static void ResetDmaRingUsed() { s_dmaRingUsed = 0; }
    static void ResetDmaRingPeakUsed() { s_dmaRingPeakUsed = 0; }

    int m_microProgram;
    float m_mipBias;
    EPs2Quadword* m_pGsPacket;
    int m_gsPacketSize;
    bool m_fogChanged;
    float m_fogValue;
    EVec4 m_vFogColor;
    EPs2Quadword* m_pPacketStart;
    EPs2Quadword* m_pPacket;
    int m_packetSize;
    bool m_packetOpen;
    EPs2Texture* m_pMipMapTexture;
    unsigned int m_mipMapBlocks[kMaxMipMaps];
    int m_mipMapWidths[kMaxMipMaps];
    int m_numMipMaps;
    int m_mipMapPage;
    unsigned char* m_pRing;
    unsigned char* m_pRingWrite;
    void* volatile m_pRingRead;
    unsigned int m_numParticles;
    void* m_pParticleData;
    EPs2Quadword* m_pParticlePacket;
    int m_particleType;

private:
    void SendPacket();
    void FinishPacket();
    void* AllocRing(int size);
    void LoadMicroProgram(int program);
    void UpdateAlpha();
    void SendState();
    void SelectTextures(int skipMipMaps);
    void SelectMipMaps();
    void MakeMipMaps(EPs2Texture* pTexture);

    void OpenPacket()
    {
        m_packetOpen = true;
        m_pPacketStart = m_pPacket = (EPs2Quadword*)kScratchpad;
        m_packetSize = kMaxPacketSize;
    }

    EPs2Quadword* AddDmaTag(unsigned int tag, const void* pAddress)
    {
        m_pPacket->words[0] = tag;
        m_pPacket->words[1] = (unsigned int)pAddress;
        EPs2Quadword* pTag = m_pPacket;
        m_pPacket++;
        return pTag;
    }

    void AddTag(unsigned int tag, const void* pAddress, unsigned int vifCode0, unsigned int vifCode1)
    {
        m_pPacket->Word(0) = tag;
        m_pPacket->Word(1) = (unsigned int)pAddress;
        m_pPacket->Word(2) = vifCode0;
        m_pPacket->Word(3) = vifCode1;
        m_pPacket++;
    }

    void AddFlush()
    {
        EPs2Quadword* pTag = AddDmaTag(kDmaTagCnt, NULL);
        pTag->Word(2) = SCE_VIF1_SET_FLUSH();
        pTag->Word(3) = SCE_VIF1_SET_NOP();
    }

    EPs2Quadword* AddUnpack(int nQuadwords, int vuAddress = 0)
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

    EPs2Quadword* AddUnpackToAddress(int nQuadwords, int vuAddress)
    {
        AddTag(kDmaTagCnt | nQuadwords, NULL, SCE_VIF1_SET_NOP(),
               SCE_VIF1_SET_UNPACK(vuAddress, nQuadwords, SCE_VIF1_V4_32));
        EPs2Quadword* pData = m_pPacket;
        m_pPacket += nQuadwords;
        return pData;
    }

    void AddUnpackRef(const void* pData, int nQuadwords, int vuAddress = 0)
    {
        m_pPacket->Word(0) = kDmaTagRef | nQuadwords;
        m_pPacket->Word(1) = (unsigned int)pData;
        m_pPacket->Word(2) = SCE_VIF1_SET_NOP();
        m_pPacket->Word(3) = SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS | vuAddress, nQuadwords, SCE_VIF1_V4_32);
        m_pPacket++;
    }

    void AddCall(const void* pPacket)
    {
        m_pPacket->Word(0) = kDmaTagCall;
        m_pPacket->Word(1) = (unsigned int)pPacket;
        m_pPacket->Word(2) = SCE_VIF1_SET_NOP();
        m_pPacket->Word(3) = SCE_VIF1_SET_NOP();
        m_pPacket++;
    }

    uint64_t* BeginGsPacket(int size)
    {
        int nRegisters = size >> 1;
        int nQuadwords = nRegisters + 1;
        AddTag(kDmaTagCnt | nQuadwords, NULL, SCE_VIF1_SET_NOP(),
               SCE_VIF1_SET_UNPACK(SCE_VIF1_UNPACK_TOPS, nQuadwords, SCE_VIF1_V4_32));
        m_gsPacketSize = size;
        m_pGsPacket = m_pPacket;
        m_pPacket += nQuadwords;
        m_pGsPacket->low = SCE_GIF_SET_TAG(nRegisters, 1, 0, 0, SCE_GIF_PACKED, 1);
        m_pGsPacket->high = SCE_GIF_PACKED_AD;
        return &m_pGsPacket[1].low;
    }

    void RunMicroProgram(unsigned int address)
    { AddTag(kDmaTagCnt, NULL, SCE_VIF1_SET_NOP(), SCE_VIF1_SET_MSCAL(address)); }

    bool IsMicroProgramLoaded(int program) const { return m_microProgram == program; }

    void UseMicroProgram(int program)
    {
        if (!IsMicroProgramLoaded(program))
        {
            LoadMicroProgram(program);
        }
    }

    static const int kMaxPacketSize = 16368;

    static unsigned int s_dmaRingUsed;
    static unsigned int s_dmaRingPeakUsed;
    static unsigned int s_dmaRingAllocCount;
};

extern EPs2ImmediateRC _ps2ImmediateRC;

#endif
