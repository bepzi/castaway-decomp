#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/graphics/e_renderer.h"
#include "common/engine/core/e_scheduler.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/edlentry.h"
#include "common/engine/graphics/e_window.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#endif
#include "common/engine/core/e_engine.h"
#include "common/engine/core/e_app.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/manager/e_fontman.h"
#include "common/base/e_standard_heap.h"
#include "common/base/stdio/ea_printf.h"

EGraphics::EGraphics() : EGlobalManagerClient(4)
{
    m_insideBeginEnd = false;
    m_initialized = false;
    m_frameBufferClearRequest = true;
    m_frameBufferClear = true;

    m_backgroundColor = EVec3(0.0f);
    m_backgroundAlpha = 255;
    m_yScreen = -1;
    m_xScreen = -1;
    m_yOffset = 0;
    m_xOffset = 0;

    m_nShaders = 0;
    m_nTextures = 0;
    m_nRenderContexts = 0;
    m_nRenderSurfaces = 0;

    m_frameBufferFormat = -1;
    m_zBufferFormat = -1;
    m_coordSys = E_COORDSYS_XRIGHT_YFORWARD_ZUP;

    m_pFont = NULL;
    m_pRCImmediate = NULL;
    m_displayTiming = false;
    m_renderOnlyFirstPass = false;
    SetWiiWideScreen(false);
}

EGraphics::~EGraphics() { Shutdown(); }

void EGraphics::ManagedShutdown() {}

bool EGraphics::Init()
{
    m_initialized = true;
    SetBackgroundColor(EVec3(0.0f, 0.0f, 0.0f), 255, true);
    SetUpNormalMapMatrix();
    if (!_pSched->Init())
    {
        return false;
    }
    return true;
}

void EGraphics::DeselectTextures()
{
    ERC* prc = Open(RC_IMMEDIATE);
    for (int r = 0; r < E_MAX_RENDER_PASSES; r++)
    {
        prc->Texture(NULL, r);
    }
    Close(prc);
    EShader::m_gLastShaderSet = NULL;
}

void EGraphics::BeginFrame()
{
    _pSched->QueueSetupFrameBuffer(_evenodd);
    EWindow::m_pCurrentWindow = NULL;
    m_insideBeginEnd = true;
}

void EGraphics::EndFrame()
{
    DeselectTextures();
    m_insideBeginEnd = false;
    _pEngine->FrameComplete();
    _pSched->QueueSwapBuffer(_evenodd, _pEngine->GetMinRetraces());
}

void EGraphics::DoSwapBuffer(int) {}

void EGraphics::DoSetupFrameBuffer(int) {}

void EGraphics::Flush()
{
    if (!_pApp->IsCallingThread())
    {
        return;
    }
    if (m_pRCImmediate && m_pRCImmediate->m_nOpen == 0)
    {
        m_pRCImmediate->Send();
    }
    _pSched->Flush();
}

void EGraphics::GetOutputRect(TRect<float>& rect, int)
{
    rect.left = 0.0f;
    rect.top = 0.0f;
    rect.right = m_xScreen;
    rect.bottom = m_yScreen;
}

#if defined(EA_PLATFORM_REVOLUTION)
void EGraphics::SetWiiWideScreen(bool bFullScreen)
{
    m_bWiiFullScreen = bFullScreen;
    if (m_bWiiFullScreen)
    {
        m_WiiWideScreenXScale = 8.0f / 9.0f;
        m_WiiWideScreenXOffset = 100.0f;
        m_WiiWideScreenXOffsetScaled = m_WiiWideScreenXOffset / _pGfx->m_xScreen;
        SetScreenAspect(16.0f / 9.0f);
    }
    else
    {
        SetScreenAspect(4.0f / 3.0f);
        m_WiiWideScreenXScale = 1.0f;
        m_WiiWideScreenXOffset = 0.0f;
        m_WiiWideScreenXOffsetScaled = 0.0f;
    }
}
#endif

int GetWidescreenOffset() { return _pGfx->GetWiiWideScreenXOffset(); }

float EGraphics::GetScreenAspect() { return m_AspectRatio; }

float EGraphics::SetScreenAspect(float aspect)
{
    float oldAspect = m_AspectRatio;
    m_AspectRatio = aspect;
    return oldAspect;
}

void EGraphics::GetScissorRect(TRect<float>* pRect, TRect<float>& rect, TRect<float>&) { *pRect = rect; }

void EGraphics::SetBackgroundColor(const EVec3& color, int alpha, bool clear)
{
    m_backgroundColor = color;
    m_backgroundAlpha = alpha;
    m_frameBufferClearRequest = clear;
}

void EGraphics::GetBackgroundColor(EVec3& color, int& alpha)
{
    color = m_backgroundColor;
    alpha = m_backgroundAlpha;
}

EDL* EGraphics::AllocDL(RCMode) { return new EDL(kDLSegmentSize); }

void EGraphics::FreeDL(EDL* pDL, RCMode) { delete pDL; }

ERC* EGraphics::AllocRC(RCMode) { return new ERC; }

void EGraphics::FreeRC(ERC* pRC, RCMode) { delete pRC; }

ERC* EGraphics::Open(RCMode mode)
{
    ERC* pRC = AllocRC(mode);
    if (pRC)
    {
        pRC->Init(mode);
        if (mode == RC_IMMEDIATE)
        {
            m_pRCImmediate = pRC;
        }
    }
    return pRC;
}

EDL* EGraphics::Close(ERC* pRC)
{
    if (pRC == NULL)
    {
        return NULL;
    }

    pRC->Terminate();
    pRC->m_pdl->Validate();
    EDL* pDL = pRC->m_pdl;
    RCMode mode = pRC->m_mode;
    FreeRC(pRC, mode);

    if (mode == RC_IMMEDIATE)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        // POTENTIAL RETAIL BUG: already freed
        pRC->m_pdl = NULL;
#endif
        Execute(pDL, true);
        m_pRCImmediate = NULL;
        return NULL;
    }
    return pDL;
}

void EGraphics::Execute(EDL* pDL, bool bWait) { _pSched->QueueDisplayList(pDL, bWait); }

EDL* EGraphics::AllocateDL(RCMode mode) { return AllocDL(mode); }

void EGraphics::Destroy(EDL* pDL)
{
    if (pDL)
    {
        DeallocateDL(pDL, RC_RETAINED);
    }
}

void EGraphics::DeallocateDL(EDL* pDL, RCMode mode) { FreeDL(pDL, mode); }

ETexture* EGraphics::CreateTexture(const ETextureDef& tsd)
{
    ETexture* pTexture = AllocTexture();
    if (pTexture)
    {
        m_nTextures++;
    }
    if (pTexture)
    {
        if (pTexture->Create(tsd))
        {
            return pTexture;
        }
        Destroy(pTexture);
    }
    return NULL;
}

void EGraphics::Destroy(ETexture* pTexture)
{
    if (!pTexture || !_pRend)
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    for (int p = 0; p < E_NGCRS_MAX_RENDER_PASSES; p++)
    {
        if (_pRend->GetCurrentTexture(p) == pTexture)
        {
            DeselectTextures();
            break;
        }
    }
#endif

    FreeTexture(pTexture);
    m_nTextures--;
}

EShader* EGraphics::CreateShader(EShaderDef& sd)
{
    EShader* pShader = AllocShader();
    if (pShader)
    {
        m_nShaders++;
        if (pShader->Create(sd))
        {
            return pShader;
        }
        Destroy(pShader);
    }
    return NULL;
}

void EGraphics::Destroy(EShader* pShader)
{
    if (pShader)
    {
        FreeShader(pShader);
        m_nShaders--;
    }
}

ERenderSurface* EGraphics::CreateRenderSurface(const ERenderSurfaceDef& rsd)
{
    ERenderSurface* pSurf = AllocRenderSurface();
    if (pSurf)
    {
        m_nRenderSurfaces++;
    }
    if (pSurf)
    {
        if (pSurf->Create(rsd))
        {
            return pSurf;
        }
        Destroy(pSurf);
    }
    return NULL;
}

void EGraphics::Destroy(ERenderSurface* pSurf)
{
    if (pSurf)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        Flush();
#endif
        m_nRenderSurfaces--;
        FreeRenderSurface(pSurf);
    }
}

EMovie* EGraphics::CreateMovie()
{
    EMovie* pMovie = AllocMovie();
    return pMovie;
}

void EGraphics::Destroy(EMovie* pMovie) { FreeMovie(pMovie); }

void* EGraphics::AllocVertexData(size_t size)
{
    void* p = ModelHeap()->MallocAlignedWrapper(size, kVertexDataAlign, 0, 0);
    if (p)
    {
        return p;
    }
    return NULL;
}

void EGraphics::FreeVertexData(void* data)
{
#if defined(EA_PLATFORM_REVOLUTION)
    _pGfx->Flush();
#endif
    ModelHeap()->Free(data);
}

void EGraphics::ComputeViewport(EViewport& vp, const TRect<float>& rect)
{
    float farZ = GetFarZVal();
    float nearZ = GetNearZVal();
    float halfWidth = 0.5f * (rect.right - rect.left);
    float halfHeight = 0.5f * (rect.bottom - rect.top);
    float halfDepth = 0.5f * (farZ - nearZ);

    vp.vScale[0] = halfWidth;
    vp.vScale[1] = -halfHeight;
    vp.vOffset[0] = halfWidth + rect.left;
    vp.vOffset[1] = halfHeight + rect.top;
    vp.vScale[2] = halfDepth;
    vp.vOffset[2] = nearZ + halfDepth;
    vp.vScale[3] = 1.0f;
    vp.vOffset[3] = 0.0f;
}

void EGraphics::SetUpNormalMapMatrix()
{
    m_mNormalMap.Scale(EVec3(0.5f, 0.5f, 0.0f));
    m_mNormalMap.PostTranslate(EVec3(0.5f, 0.5f, 1.0f));
}

void EGraphics::LoadSystemFont()
{
    if (m_pFont != NULL)
    {
        return;
    }

    const char* szName = "systemfont";
    unsigned int nFontID = EResourceManager::CalcId(szName, true);
    bool bHas = _fontman.GetSize(nFontID) != 0;
    if (bHas)
    {
        m_pFont = _fontman.AddRef(nFontID, NULL, 0);
    }
}

void EGraphics::DrawTiming()
{
    if (!m_displayTiming)
    {
        return;
    }
    if (!m_pFont)
    {
        return;
    }

    ERC* prc = Open(RC_IMMEDIATE);
    EWindow win;
    win.Select(prc);
    m_pFont->Select(prc);

    char szBuffer[32];
    int pos = 0;
    float leftIndent = m_vLTInd.x;
    float topIndent = m_vLTInd.y;
    EVec2 vSize = m_pFont->DoGetStringSize((void*)"XXXX: ", false, true, NULL);
    float numspace = vSize.x;
    float yspace = 14.0f / SCREEN_HEIGHT_NTSC;

    m_pFont->Draw(prc, "FPS:", EVec2(leftIndent, topIndent + pos * yspace), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                  E_MATTYPE_APPLYCHAR, NULL, true);
    Sprintf(szBuffer, "%d", _fps);
    m_pFont->Draw(prc, szBuffer, EVec2(leftIndent + numspace, topIndent + pos++ * yspace), E_FAX_LEFT, E_FAY_TOP, NULL,
                  NULL, E_MATTYPE_APPLYCHAR, NULL, true);

    m_pFont->Draw(prc, "CPU:", EVec2(leftIndent, topIndent + pos * yspace), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                  E_MATTYPE_APPLYCHAR, NULL, true);
    Sprintf(szBuffer, "%.2f", _cputime / _retracetime);
    m_pFont->Draw(prc, szBuffer, EVec2(leftIndent + numspace, topIndent + pos++ * yspace), E_FAX_LEFT, E_FAY_TOP, NULL,
                  NULL, E_MATTYPE_APPLYCHAR, NULL, true);

#if defined(EA_PLATFORM_PS2)
    m_pFont->Draw(prc, "Ren:", EVec2(leftIndent, topIndent + pos * yspace), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                  E_MATTYPE_APPLYCHAR, NULL, true);
    Sprintf(szBuffer, "%.2f", _rendtime / _retracetime);
    m_pFont->Draw(prc, szBuffer, EVec2(leftIndent + numspace, topIndent + pos++ * yspace), E_FAX_LEFT, E_FAY_TOP, NULL,
                  NULL, E_MATTYPE_APPLYCHAR, NULL, true);

    m_pFont->Draw(prc, "Vrt:", EVec2(leftIndent, topIndent + pos * yspace), E_FAX_LEFT, E_FAY_TOP, NULL, NULL,
                  E_MATTYPE_APPLYCHAR, NULL, true);
    Sprintf(szBuffer, "%d", _numVertices);
    m_pFont->Draw(prc, szBuffer, EVec2(leftIndent + numspace, topIndent + pos++ * yspace), E_FAX_LEFT, E_FAY_TOP, NULL,
                  NULL, E_MATTYPE_APPLYCHAR, NULL, true);
#endif

    Close(prc);
}

void EGraphics::DrawSystemText(ERC* prc, const char* szText, float x, float y)
{
    if (m_pFont)
    {
        m_pFont->Draw(prc, szText, EVec2(x, y), E_FAX_LEFT, E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
    }
}

void EGraphics::DisplayTiming(bool enable, const EVec2& vPos)
{
    m_vLTInd = vPos;
    if (enable && !m_pFont)
    {
        unsigned int id = EResourceManager::CalcId("systemfont", true);
        if (_fontman.IsValid(id))
        {
            m_pFont = _fontman.AddRef(id, NULL, 0);
        }
    }
    m_displayTiming = enable;
}

void EGraphics::SetCensorRect(const EVec3& ul, const EVec3& lr, bool brighten)
{
    if (m_currentCensor == kMaxCensorRects)
    {
        return;
    }
    m_rgCensorEnabled[m_currentCensor] = true;
    m_rgCensorUpperLeft[m_currentCensor] = ul;
    m_rgCensorLowerRight[m_currentCensor] = lr;
    m_rgBrighten[m_currentCensor] = brighten;
    m_currentCensor++;
}

EVec2 EGraphics::GetFrameBufferTextureCoordinate(EVec2 v) { return v; }
