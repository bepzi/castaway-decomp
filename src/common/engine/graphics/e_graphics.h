#ifndef COMMON_ENGINE_GRAPHICS_E_GRAPHICS_H
#define COMMON_ENGINE_GRAPHICS_E_GRAPHICS_H

#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/base/core/e_globalmanagerclient.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"

class EDL;
class EMovie;
class ERC;
class ERFont;
class ERLevel;
class ERenderSurface;
struct ERenderSurfaceDef;
class EShader;
struct EShaderDef;
class ETexture;
struct ETextureDef;
class EVec2;
class EVec3;
struct EViewport;

enum ECoordinateSystem
{
    E_COORDSYS_XRIGHT_YFORWARD_ZUP = 0,
    E_COORDSYS_XRIGHT_YUP_ZBACK = 1
};

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 448
#define SCREEN_HEIGHT_NTSC 480
#define SCREEN_HEIGHT_PAL 528

class EGraphics : public EGlobalManagerClient
{
private:
    friend class ENgcScheduler;

public:
    static const int kMaxCensorRects = 16;

    virtual ~EGraphics();
    virtual void ManagedShutdown();
    virtual bool Init();
    virtual void Shutdown() {}
    virtual void BeginFrame();
    virtual void EndFrame();
    virtual void Flush();
    virtual void SetBackgroundColor(const EVec3& color, int alpha, bool clear);
    virtual void GetBackgroundColor(EVec3& color, int& alpha);
    virtual ETexture* GetShadowMapTexture() { return NULL; }
    virtual ERenderSurface* GetShadowMapRenderSurface() { return NULL; }
    virtual bool FrameBufferClearFlag() { return m_frameBufferClear; }
    virtual bool FrameBufferClearRequestFlag() { return m_frameBufferClearRequest; }
    virtual void GetOutputRect(TRect<float>& rect, int);
    virtual void GetScissorRect(TRect<float>* pRect, TRect<float>& rect, TRect<float>&);
    virtual void DrawCensorRects(ERC*) {}
    virtual ERC* Open(RCMode mode);
    virtual EDL* Close(ERC* pRC);
    virtual ETexture* GetFrameBufferTexture(int) { return NULL; }
    virtual ETexture* GetDepthBufferTexture() { return NULL; }
    virtual void Execute(EDL* pDL, bool bWait);
    virtual void Destroy(EDL* pDL);
    virtual bool NeedFlushToDestroy(EDL*) { return true; }
    virtual ETexture* CreateTexture(const ETextureDef& tsd);
    virtual void Destroy(ETexture* pTexture);
    virtual bool NeedFlushToDestroy(ETexture*) { return true; }
    virtual ERenderSurface* CreateRenderSurface(const ERenderSurfaceDef& rsd);
    virtual void Destroy(ERenderSurface* pSurf);
    virtual bool NeedFlushToDestroy(ERenderSurface*) { return true; }
    virtual EMovie* CreateMovie();
    virtual void Destroy(EMovie* pMovie);
    virtual bool NeedFlushToDestroy(EMovie*) { return true; }
    virtual int GetLargestAvailableTextureMemoryBlock() { return -1; }
    virtual EShader* CreateShader(EShaderDef& sd);
    virtual void Destroy(EShader* pShader);
    virtual bool NeedFlushToDestroy(EShader*) { return true; }
    virtual void* AllocVertexData(size_t size);
    virtual void FreeVertexData(void* data);
    virtual float GetFarZVal() { return 0; }
    virtual float GetNearZVal() { return 1.0f; }
    virtual float GetScreenAspect();
    virtual float SetScreenAspect(float aspect);
    virtual int GetActualScreenXSize() { return m_xScreen; }
    virtual int GetActualScreenYSize() { return m_yScreen; }
    virtual int GetMaxTextureXSize() { return 1024; }
    virtual int GetMaxTextureYSize() { return 1024; }
    virtual void GetScreenShot(const char*) = 0;
    virtual void GrabFrameBufferChunk32(int, int, int, int, unsigned int*, int*) {}
    virtual void DeselectTextures();
    virtual void DiscardAllVram() {}
    virtual void ClearStencilBuffer() {}
    virtual void DoSwapBuffer(int);
    virtual EVec2 GetFrameBufferTextureCoordinate(EVec2 v);
    virtual void ProcessFrameEffects() {}
    void EnableFirstPassOnly() { m_renderOnlyFirstPass = true; }
    void DisableFirstPassOnly() { m_renderOnlyFirstPass = false; }
    virtual bool ManagedStartup() { return true; }
    virtual void DoSetupFrameBuffer(int);
    virtual void SelectFrameBuffer(int) {}
    virtual EDL* AllocDL(RCMode);
    virtual void FreeDL(EDL* pDL, RCMode);
    virtual ERC* AllocRC(RCMode);
    virtual void FreeRC(ERC* pRC, RCMode);
    virtual ETexture* AllocTexture() = 0;
    virtual void FreeTexture(ETexture*) = 0;
    virtual EShader* AllocShader() = 0;
    virtual void FreeShader(EShader*) = 0;
    virtual ERenderSurface* AllocRenderSurface() = 0;
    virtual void FreeRenderSurface(ERenderSurface*) = 0;
    virtual EMovie* AllocMovie() = 0;
    virtual void FreeMovie(EMovie*) = 0;
    virtual void SetUpNormalMapMatrix();
#if defined(EA_PLATFORM_REVOLUTION)
    bool GetWiiWideScreen() const { return m_bWiiFullScreen; }
    float GetWiiWideScreenXScale() const { return m_WiiWideScreenXScale; }
    float GetWiiWideScreenXOffset() const { return m_WiiWideScreenXOffset; }
    float GetWiiWideScreenXOffsetScaled() const { return m_WiiWideScreenXOffsetScaled; }
    void SetWiiWideScreen(bool bFullScreen);
#else // no widescreen mode
    bool GetWiiWideScreen() const { return false; }
    float GetWiiWideScreenXScale() const { return 1.0f; }
    int GetWiiWideScreenXOffset() const { return 0; }
    int GetWiiWideScreenXOffsetScaled() const { return 0; }
    void SetWiiWideScreen(bool) {}
#endif
    int GetScreenXSize() { return m_xScreen; }
    int GetScreenYSize() { return m_yScreen; }
    void SetScreenXOffset(int x) { m_xOffset = x; }
    void SetScreenYOffset(int y) { m_yOffset = y; }
    void SetAllowWireframe(bool allow) { m_allowWireframe = allow; }
    EGraphics();
    EDL* AllocateDL(RCMode mode);
    void DeallocateDL(EDL* pDL, RCMode mode);
    void ComputeViewport(EViewport& vp, const TRect<float>& rect);
    void LoadSystemFont();
    void DrawTiming();
    void DrawSystemText(ERC* prc, const char* szText, float x, float y);
    void DisplayTiming(bool enable, const EVec2& vPos);
    void SetCensorRect(const EVec3& ul, const EVec3& lr, bool brighten);

protected:
    bool m_insideBeginEnd;
    bool m_initialized;
    bool m_frameBufferClear;
    bool m_frameBufferClearRequest;
    bool m_displayTiming;
    int m_xScreen;
    int m_yScreen;
    int m_xOffset;
    int m_yOffset;
    int m_frameBufferFormat;
    int m_zBufferFormat;
    int m_nRenderSurfaces;
    int m_nTextures;
    int m_nShaders;
    int m_nRenderContexts;

    friend class ENgcRC;
    friend class EPs2ImmediateRC;
    friend class ERC;

    EMat4 m_mNormalMap;
    EVec3 m_backgroundColor;
    int m_backgroundAlpha;
    ERFont* m_pFont;
    ERLevel* m_pCurrentLevel;
    ECoordinateSystem m_coordSys;
    EVec2 m_vLTInd;
    bool m_rgCensorEnabled[kMaxCensorRects];
    EVec3 m_rgCensorUpperLeft[kMaxCensorRects];
    EVec3 m_rgCensorLowerRight[kMaxCensorRects];
    bool m_rgBrighten[kMaxCensorRects];
    int m_currentCensor;
    bool m_allowWireframe;
    bool m_renderOnlyFirstPass;
    float m_AspectRatio;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bWiiFullScreen;
    float m_WiiWideScreenXScale;
    float m_WiiWideScreenXOffset;
    float m_WiiWideScreenXOffsetScaled;
#endif

public:
    ERC* m_pRCImmediate;
};

int GetWidescreenOffset();

extern EGraphics* _pGfx;

#if defined(EA_PLATFORM_REVOLUTION)
#define GFX_SAFE_DESTROY(p)                   \
    do                                        \
    {                                         \
        if (p)                                \
        {                                     \
            if (_pGfx->NeedFlushToDestroy(p)) \
            {                                 \
                _pGfx->Flush();               \
            }                                 \
            _pGfx->Destroy(p);                \
            p = NULL;                         \
        }                                     \
    } while (0)
#else
#define GFX_SAFE_DESTROY(p)                                  \
    do                                                       \
    {                                                        \
        if (p)                                               \
        {                                                    \
            bool bNeedsFlush = _pGfx->NeedFlushToDestroy(p); \
            _pGfx->Destroy(p);                               \
            if (bNeedsFlush)                                 \
            {                                                \
                _pGfx->Flush();                              \
            }                                                \
            p = NULL;                                        \
        }                                                    \
    } while (0)
#endif

#endif
