#ifndef COMMON_ENGINE_NGC_E_NGCRENDERER_H
#define COMMON_ENGINE_NGC_E_NGCRENDERER_H

#include <revolution/GX/GXFifo.h>
#include <revolution/GX/GXFrameBuf.h>
#include <revolution/GX/GXTypes.h>
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/graphics/e_material.h"
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#include "common/engine/graphics/e_pointlight.h"
#include "common/engine/graphics/e_rc_enums.h"
#include "common/engine/graphics/e_renderer.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/ngc/e_ngcrendereraaimpl.h"
#include "common/engine/ngc/e_ngcrendererfogimpl.h"
#include "common/engine/ngc/e_ngcrenderertevimpl.h"

class EDL;
struct EDLEntry;
class EEvent;
struct EGEVert;
class EMat4;
class EMutex;
class ENgcRenderStateCache;
class ENgcShader;
class ENgcTexture;
class ERenderer;
class EScheduler;
class ETexture;
class EVec2;
class EVec3;
class EVec4;

static const unsigned int kBlackYUYV = 0x10801080;
static const unsigned int kNoOverrideColor = 0xFFFFFFFF;

struct ENgcRendCommand
{
    int type;
    void* pData;
    int unk[2];
};

class ENgcRenderer : public ERenderer
{
public:
    static const int kNumFrameBuffers = 2;
    static const int kNumDLCommands = E_DL_VERTEX_MORPH_END + 1;
    static const int kCallStackSize = 10;
    static const int kNumVertexMorphWeights = 24;
    static const GXTexFmt kFrameEffectsBufferFormat = GX_TF_RGB565;

private:
    friend class ENgcScheduler;
    friend class ENgcRC;
    friend class ENgcShader;
    friend void SyncPerEntity(bool);
    friend class ERFont;

public:
    virtual ~ENgcRenderer();
    virtual ETexture* GetCurrentTexture(int i);
    virtual int GetNumberOfFullScenePasses();
    virtual void BeginFullScenePass(int);
    virtual void EndFullScenePass(int);
    void UseShadowTexture(bool b) { m_isUsingShadowTexture = b; }
    ENgcRenderer();
    bool Init(int& screenx, int& screeny);
    void* CreateGXDisplayList(EDL* pDL,
                              _GXPrimitive prim,
                              int nIndices,
                              const unsigned short* indices,
                              int nVerts,
                              const float*,
                              const float* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              unsigned int& byteCount,
                              bool dualTexCoords);
    void* CreateGXDisplayList(EDL* pDL,
                              _GXPrimitive prim,
                              int nIndices,
                              const unsigned short* indices,
                              int nVerts,
                              const short*,
                              const short* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              unsigned int& byteCount,
                              bool dualTexCoords);
    void* CreateGXDisplayList(EDL* pDL,
                              _GXPrimitive prim,
                              int nVerts,
                              const float*,
                              const float* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              unsigned int& byteCount,
                              bool dualTexCoords);
    void* CreateGXDisplayList(EDL* pDL,
                              _GXPrimitive prim,
                              int nVerts,
                              const short* xyzs,
                              const short* texcoords,
                              const unsigned char* colors,
                              const signed char* normals,
                              unsigned int& byteCount,
                              bool dualTexCoords,
                              bool skinned);
    void SetClearColor(const EVec3& color, int alpha, bool clear);
    void* GetExternalFrameBuffer();
    _GXRenderModeObj* GetRenderMode()
    {
        _GXRenderModeObj* rmode;
        if (m_xFrameBuffer)
        {
            rmode = &m_renderMode;
        }
        else
        {
            rmode = NULL;
        }
        return rmode;
    }
    static void VIPreRetraceCallback(unsigned long retraceCount);
    static void VIPostRetraceCallback(unsigned long);
    static void BreakPtCallback();
    static void DrawSyncCallback(unsigned short token);
    void InitGX(_GXRenderModeObj* rMode);
    void InitGXVertexFormats();
    bool InitVideo(int& screenx, int& screeny);
    void InitData();
    void ClearRect(EVec4& rect, EVec4& color);
    void EndFrame(ENgcRendCommand* pCmd);
    void UpdateLightingEquation();
    void UpdateDrawState()
    {
        if (m_isLightSetupNeeded)
        {
            UpdateLightingEquation();
            m_isLightSetupNeeded = false;
        }
        if (m_tevStagesSetupNeeded)
        {
            m_tevImpl.UpdateTEVStages(m_passCount, m_fixedAlpha, m_overrideColor, m_isUsingShadowTexture);
            m_tevStagesSetupNeeded = false;
        }
    }
    void SetLightingOff();
    void Execute(EDLEntry* pe);
    void ExecuteDisplayList(ENgcRendCommand* pCmd);
    void TriStrip(EDLEntry* pe);
    void TriStrip(const EGEVert* verts, int nVerts);
    void WeightedBlend(_GXPrimitive prim,
                       int nVerts,
                       const float* pos,
                       const signed char* normals,
                       const float* tcs,
                       const unsigned char* colors,
                       const unsigned char* weights,
                       bool dualTexCoords);
    void TriStripPacked(EDLEntry* pe);
    void TriStripPacked(int nVerts,
                        const float* pos,
                        const float* texcoords,
                        const unsigned char* colors,
                        const signed char* normals,
                        const unsigned char* weights,
                        const unsigned char* pCallDL,
                        bool dualTexCoords);
    void TriStripPackedInt(EDLEntry* pe);
    void LineList(EDLEntry* pe);
    void LineList(const EGEVert* verts, int nVerts);
    void DisplayList(EDLEntry* pe);
    void Goto(EDLEntry* pe);
    void End(EDLEntry*);
    void SaveState(EDLEntry*);
    void RestoreState(EDLEntry*);
    void Viewport(EDLEntry* pe);
    void SetViewport(float left, float top, float width, float height);
    void ClipRect(EDLEntry*);
    void Scissor(EDLEntry* pEntry);
    void ModelMatrices(EDLEntry* pe);
    void ModelMatrices(const EMat4* pMatrices, int count);
    void ModelMatrixIndex(int slot, int index);
    void ModelMatrixIndices(EDLEntry* pe);
    void ViewMatrix(EDLEntry* pe);
    void ProjectionMatrix(EDLEntry* pe);
    void WindowMatrix(EDLEntry* pEntry);
    void TextureMatrix(EDLEntry* pe);
    void Texture(EDLEntry* pe);
    bool SetTexture(ENgcTexture* pNewTexture, int renderPass);
    void EnableGeometryModes(EDLEntry* pe);
    void DisableGeometryModes(EDLEntry* pe);
    void SetGeometryModes(EDLEntry* pe);
    void EnableRasterModes(EDLEntry* pe);
    void DisableRasterModes(EDLEntry* pe);
    void SetRasterModes(EDLEntry* pe);
    void SetAlpha(float alpha);
    void SetFogValues(float intensity, const EVec4& color);
    void Lights(EDLEntry* pe);
    void Rect(EDLEntry* pEntry);
    void DirectRect(EDLEntry* pe);
    void Material(EDLEntry* pe);
    void MipMapSetup(EDLEntry*);
    void Debug(EDLEntry*);
    void GeometrySetup(EDLEntry*);
    void ZTest(EDLEntry* pe);
    void AlphaTest(EDLEntry* pe);
    void RenderSurface(EDLEntry* pEntry);
    void TriIndexed(EDLEntry*);
    void SaveImageData(EDLEntry*);
    void SpriteListPacked(EDLEntry* pe);
    void SpriteListPacked(int nVerts,
                          const float* xyzs,
                          const float* texcoords,
                          const unsigned char* colors,
                          const signed char*,
                          const unsigned char*);
    void QuadList(EDLEntry* pe);
    void QuadList(int nVerts,
                  const float* xyzs,
                  const float* texcoords,
                  const unsigned char* colors,
                  const signed char* normals,
                  const unsigned char* weights,
                  const unsigned char* pCallDL,
                  bool dualTexcoords);
    void SetCombineMode(EDLEntry* pe);
    void SetBlendMode(EDLEntry* pe);
    void MovieFrame(EDLEntry* pe);
    void RectListRot(EDLEntry* pe);
    void RectList(EDLEntry* pe);
    void Stencil(EDLEntry* pe);
    void NgcTexInvalidateAll(EDLEntry*);
    void NgcGXDisplayListApplyAndCall(unsigned char* pCallDL, unsigned int size);
    void NgcGXDisplayListInt(EDLEntry* pe);
    void NgcGXDisplayList(EDLEntry* pe);
    void NgcTriListInt(EDLEntry* pe);
    void NgcTriList(EDLEntry* pe);
    void NgcScreenTriList(EDLEntry* pe);
    void ReadMetrics(EDLEntry*);
    void Shader(EDLEntry* pe);
    void SetShaderPass(int pass);
    void SetShader(ENgcShader* shd, unsigned int);
    void ScrambleRect(EDLEntry* pe);
    void ScrambleRect(const EVec2& ul, const EVec2& lr, float z);
    void VertexMorph(EDLEntry* pe);
    void VertexMorphEnd(EDLEntry*);
    void WeightedBlendInt(_GXPrimitive prim,
                          int nVerts,
                          short* pos,
                          signed char* normals,
                          short* tcs,
                          unsigned char* colors,
                          unsigned char* weights,
                          bool dualTexCoords);
    ENgcRenderStateCache* GetRenderStateCache();
    void* GetPreviousFrameBuffer(int* pWidth, int* pHeight);
    _GXRenderModeObj GetCurrentRenderMode();
    void* ParticleListBegin(unsigned int iParticles, unsigned int iParticleType);
    void ParticleListEnd(unsigned int iParticles);
    void VertexMorphWeightsList(float* weights);
    bool EnablePrevFrameCopy(bool enable);
    bool ForceDisableFullSceneAA(bool disable);
    void ForceDisableFog(bool forceDisabled);
    void TriFan(EDLEntry*);
    void TriList(EDLEntry*);
    void LineStrip(EDLEntry*);
    void PointList(EDLEntry*);
    void SpriteList(EDLEntry*);
    void SendGSDisplayList(EDLEntry*);
    void CallbackParam(EDLEntry*);
    void Callback(EDLEntry*);
    void GEList(EDLEntry*);
    void RecalcMatrices(EDLEntry*);
    void SetMipMap(EDLEntry*);
    void Vertex(EDLEntry*);
    void PointListPacked(EDLEntry*);
    void NoOp(EDLEntry*);
    void VerifyMpg(EDLEntry*);
    void ParticleList(EDLEntry*);
    void ParticleListRot(EDLEntry*);
    void LineStreakList(EDLEntry*);
    void SetAlpha(EDLEntry*);
    void CopyScreenToTexture(EDLEntry*);

private:
    unsigned char m_shadowAlpha;
    int m_currentBufferIndex;
    unsigned char* m_xFrameBuffers[kNumFrameBuffers];
    unsigned char* m_xFrameBuffer;
    int m_xFBSize;
    int m_xFBPitch;
    void* m_FifoMem;
    unsigned int m_lastRetraceCount;
    bool m_clear;
    _GXRenderModeObj m_renderMode;
    unsigned int m_overrideColor;
    float m_fixedAlpha;
    GXFifoObj* m_FifoObj;
    _GXColor m_clearColor;
    unsigned int m_clearZ;
    float m_ViewInvXpose[3][4];
    float m_IdentityMtx[3][4];
    float m_RectOrthoMtx[4][4];
    float m_ScreenOrthoMtx[4][4];
    EMat4 m_mWindow;
    EDLEntry* m_pc;
    bool m_done;
    EDLEntry* m_callStack[kCallStackSize];
    int m_callStackPos;
    bool m_isUsingShadowTexture;
    bool m_isInitialized;
    bool m_tevStagesSetupNeeded;
    bool m_isLightSetupNeeded;
    int m_passCount;
    EMaterial m_material;
    EShaderRenderPassDef m_renderPassDefs[E_NGCRS_MAX_RENDER_PASSES];
    bool m_hasReflection;
    bool m_shaderUses2ndUV;
    bool m_usesVertexIntensity;
    EMat4 m_texturePtMatrix[E_NGCRS_MAX_RENDER_PASSES];
    ELights m_lights;
    EPointLight m_pointLight;
    unsigned char m_dirLights;
    unsigned char m_pointLights;
    EMat4 m_modelMatrixList[E_MAX_MODEL_MATRICES];
    int m_modelMatrixCount;
    unsigned char m_activeTextures;
    ENgcTexture* m_pCurrentTextures[E_NGCRS_MAX_RENDER_PASSES];
    EDL* m_currentDL;
    ENgcShader* m_pShader;
    unsigned char m_zTest;
    unsigned char m_zMethod;
    unsigned char m_zWrite;
    unsigned char m_frameEffectsProcessed;
    int m_nSyncPerEntity;
    float m_bloomThreshold;
    float m_bloomIntensity;
    void* m_particles;
    int m_numParticles;
    int m_particleType;
    float m_vertexMorphWeightsArray[kNumVertexMorphWeights];

public:
    bool m_vertexMorphingOnOff;

private:
    ENgcRenderStateCache gNGCRenderStateCache;
    NGCRendererTevImpl m_tevImpl;
    NGCRendererAAImpl m_aaImpl;
    NGCRendererFogImpl m_fogImpl;

public:
    static unsigned short s_lastTokenToGX;
    static unsigned short s_lastTokenFromGX;
    static unsigned char s_breakPointSet;
    static EMutex s_copyMutex;
    static bool s_frameAvailable;
    static long s_missedVBlanks;
    static void* s_frameXfb;
    static EEvent* s_frameEvent;
    static void (ENgcRenderer::* m_jumpTable[kNumDLCommands])(EDLEntry*);
};

void CheckRenderFIFOError();
void SyncPerEntity(bool b);
extern EMutex _ngcCreateGXMutex;
extern float _gxAmbientLightMultiplier;
extern float _gxDiffuseLightMultiplier;
extern int _ngcSkip2D;
extern int _tvHZ;
extern const _GXColor _gxWhite;

extern ENgcRenderer _ngcRenderer;

#endif
