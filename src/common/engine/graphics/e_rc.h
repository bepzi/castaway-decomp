#ifndef COMMON_ENGINE_GRAPHICS_E_RC_H
#define COMMON_ENGINE_GRAPHICS_E_RC_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/graphics/e_rc_enums.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/core/e_string.h"

#if defined(EA_PLATFORM_PS2)
static const float kAlphaScale = 127.0f;
static const int kVertexDataAlign = 16; // one quadword
#elif defined(EA_PLATFORM_REVOLUTION)
static const float kAlphaScale = 255.0f;
static const int kVertexDataAlign = 32; // one cache line
#else
static const float kAlphaScale = 255.0f;
static const int kVertexDataAlign = 16;
#endif

static const int kFloatsPerPosition = 4;
static const int kShortsPerPosition = 4;
static const int kFloatsPerTexCoord = 2; // u, v
static const int kBytesPerColor = 4;     // r, g, b, a
static const int kBytesPerNormal = 4;
static const int kBytesPerWeights = 4;

class EDL;
struct EDLEntry;
struct EGEPackedParticle;
struct EGELineStreak;
struct EGEParticleListInfo;
struct EGEVert;
struct ELights;
class EMat4;
struct EMaterial;
class EMovie;
class ERenderSurface;
class ETexture;
class EVec2;
class EVec3;
class EVec4;
struct EViewport;

class DepthFade
{
public:
    DepthFade()
        : m_camPos(0.0f)
        , m_camDir(0.0f)
        , m_depth(0.0f)
        , m_radius(0.0f)
        , m_attenuation(0.0f)
        , m_changed(false)
        , m_fadePlane(0.0f)
    {
    }
    ~DepthFade() {}

private:
    EVec3 m_camPos;
    EVec3 m_camDir;
    float m_depth;
    float m_radius;
    float m_attenuation;
    bool m_changed;
    EVec4 m_fadePlane;
};

class ERC
{
public:
    static const int kNumMatrixIndices = 4;

    virtual ~ERC();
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
    virtual void TriIndexed(int nTris, const unsigned char* ids);
    virtual void DrawBox(const EVec3& minPt, const EVec3& maxPt);
    virtual void Vertex(int nVerts,
                        int pos,
                        const float* xyzs,
                        const float* texcoords,
                        const unsigned char* colors,
                        const signed char* normals,
                        const unsigned char* weights);
    virtual void TriFan(const EGEVert*, int);
    virtual void TriList(const EGEVert*, int);
    virtual void QuadList(const EGEVert*, int);
    virtual void
    QuadList(int, const float*, const float*, const unsigned char*, const signed char*, const short* const*, bool);
    virtual void LineList(const EGEVert* pVerts, int nVerts);
    virtual void LineStrip(const EGEVert* pVerts, int nVerts);
    virtual void PointList(const EGEVert*, int);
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
    virtual void ClipRect(const TRect<float>& rect);
    virtual void Scissor(TRect<float>* pRect);
    virtual void ModelMatrixList(const EMat4* matrixList, int matrixCount);
    virtual void ModelMatrixIndex(int matrixNum, int listIndex);
    virtual void ModelMatrices(const EMat4* matrixList, int matrixCount);
    void ModelMatrix(const EMat4* pm) { ModelMatrices(pm, 1); }
    virtual void ModelMatrixId();
    virtual void ViewMatrix(const EMat4* pmView, int, float);
    virtual void ProjectionMatrix(const EMat4* pmProjection);
    virtual void WindowMatrix(const EMat4* pmWindow);
    virtual void EnvironmentMap(bool enable, bool reflect, int renderPass);
    void EnvironmentMap(bool enable, bool reflect) { EnvironmentMap(enable, reflect, 0); }
    virtual void TextureMatrix(const EMat4* pmTexture,
                               ETCTransformSource source,
                               bool useLookAt,
                               bool perspectiveDivide,
                               int renderPass);
    virtual void Texture(ETexture* pTexture, int renderPass);
    void Texture(ETexture* pTexture, const EMat4* pmTexture)
    {
        Texture(pTexture, 0);
        TextureMatrix(pmTexture, E_TCSRC_TC0, false, false, 0);
    }
    void Texture(ETexture* pTexture) { Texture(pTexture, 0); }
    virtual void EnableGeometryModes(unsigned int modeFlags);
    virtual void DisableGeometryModes(unsigned int modeFlags);
    virtual void SetGeometryModes(unsigned int modeFlags);
    virtual void EnableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void DisableRasterModes(unsigned int modeFlags, int renderPass);
    virtual void SetRasterModes(unsigned int modeFlags, int renderPass);
    void SetRasterModes(unsigned int modeFlags) { SetRasterModes(modeFlags, 0); }
    void ClearMatrixList()
    {
        if (m_matrixList)
        {
            m_matrixList = NULL;
            m_matrixListCount = 0;
        }
    }
    void SetDefaultGeometryModes() { SetGeometryModes(E_GEOMETRY_LIGHTING); }
    virtual void SaveState();
    virtual void RestoreState();
    virtual void Lights(ELights* pLights);
    virtual void LightsRadiosity(const EVec3&, const EVec3&, float) {}
    virtual void Material(EMaterial* pMaterial);
    virtual void VertexMorphWeightsList(float*);
    virtual void Callback(void (*pfnCallback)(unsigned int, unsigned short, unsigned char),
                          unsigned int param32,
                          unsigned short param16,
                          unsigned char param8);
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
    virtual void RecalcMatrices(int pos, int count);
    virtual void ZTest(bool enable, int method, int write, int renderPass);
    virtual void AlphaTest(bool enable, int method, float threshold, int renderPass);
    virtual void Stencil(int write, int test, int value);
    virtual void RenderSurface(ERenderSurface* pSurface, int which);
    virtual void ProcessFrameEffects(int, void*) {}
    virtual void Debug(unsigned int val1, unsigned int val2);
    virtual void SaveImageData(ERenderSurface* pSurface);
    virtual void SetCombineMode(int mode, int pass);
    void SetCombineMode(int mode) { SetCombineMode(mode, 0); }
    virtual void SetColorModulation(int, EVec4);
    virtual void EnableColorModulation(bool);
    virtual void SetBlendMode(int a, int b, int c, int d, float alpha, int pass);
    virtual void SetBlendModePass3(int, int, int, int, int);
    virtual void SetTextureAlphaValue(unsigned char, unsigned char, unsigned char);
    virtual void Noop();
    virtual void ZClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, float zval);
    virtual void StencilClear(float xUpperLeft, float yUpperLeft, float xLowerRight, float yLowerRight, int value);
    virtual void SetDebugMarker(int);
    virtual void MovieFrame(EMovie* pMovie);
    virtual void SetAlpha(float alpha);
    virtual void SetFogValues(float, const EVec4&);
    virtual void CopyScreenToTexture(ETexture* pTexture, const EVec4& rect, const EVec2& p);
    virtual void SetAlphaPlane(float, EVec4, float, float);
    virtual void* AllocVertexData(size_t) { return NULL; }
    void SetCopyDataCallback(void (*pCallback)(void*, void*), void* pUserData)
    {
        m_pCopyDataCB = pCallback;
        m_pCopyDataCBUserData = pUserData;
    }
    bool HasCopyDataCallback() const { return m_pCopyDataCB != NULL; }
    virtual void ParticleListInfo(EGEParticleListInfo*);
    virtual void* ParticleListBegin(unsigned int, unsigned int);
    virtual void ParticleListEnd(unsigned int);
    virtual void SetVertexMorphingOnOrOff(bool) {}
    virtual void Init(RCMode mode);
    void SendGSDisplayList(const void* pGSData, int nBytes);
    virtual void Terminate();
    virtual EDLEntry* NewEntry(int count);
    virtual void BeginCommand(int command, int);
    virtual void EndCommand()
    {
        m_anyCommands = true;
        m_nOpen--;
    }
    virtual void GeometrySetup();
    virtual void FlushQueuedMatrices();
    ERC();
    static void Connect(EDLEntry* pFrom, EDLEntry* pTo);
    void AddDisplayListReference(EDL* pDL);
    void* Alloc(size_t size, int alignment);
    void AllocExternal(void* pData, int);
    void* AllocFlushable(size_t size, int alignment);
    void AllocFlushableExternal(void* pData, int);
    void* AllocAndCopy(const void* data, int bytes);
    void RemoveAllocExternal(void* pData);

protected:
    EDL* m_pdl;
    int m_nEntriesLeftInSeg;
    EDLEntry* m_pEntry;
    RCMode m_mode;
    bool m_closed;
    bool m_anyCommands;
    unsigned char m_nOpen;
    int m_lastCommand;
    int m_nSegs;
    int m_matrixIndices[kNumMatrixIndices];
    bool m_matrixIndicesChanged;
    EMat4* m_matrixList;
    int m_matrixListCount;
    bool m_matrixListChanged;
    int m_highestReferencedMatrixIndex;
    float m_zFadePlaneOffset;
    float m_zFadePlaneRadius;
    float m_zFadePlaneAttenuation;
    void (*m_pCopyDataCB)(void*, void*);
    void* m_pCopyDataCBUserData;

    friend class ESubModelShader;

    EString m_rcName;

private:
    friend class EGraphics;
    friend class EPs2Graphics;
};

#endif
