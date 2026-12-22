#include "common/engine/utility/e_keyboard.h"
#include "common/engine/ngc/e_ngcgraphics.h"
#include "common/engine/ngc/gx_missing.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/engine/ngc/e_ngcrendersurface.h"
#include "common/engine/ngc/e_ngcrc.h"
#include "common/engine/ngc/e_ngctexture.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/ngc/e_ngcshader.h"
#include "common/engine/ngc/e_ngcdl.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_textureman.h"
#include <new>
#include "common/engine/ngc/e_ngcmovie.h"
#include "common/base/stdio/ea_printf.h"

EGraphics* _pGfx;
ENgcGraphics _ngcGfx;
static unsigned char _ngcDrawPerfStats;

ENgcGraphics::~ENgcGraphics() { _pGfx = NULL; }

bool ENgcGraphics::Init()
{
    if (!EGraphics::Init())
    {
        return false;
    }
    if (!_ngcRenderer.Init(m_xScreen, m_yScreen))
    {
        return false;
    }

    EShaderDef sd;
    sd.nRenderPasses = 1;
    sd.geometryModes = 0;
    sd.rp[0].blendSettings = E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST);
    sd.rp[0].blendFix = 0;
    sd.rp[0].passFlags = E_PASS_ZWRITE;
    sd.rp[0].alphaTestThreshold = 0.0f;
    sd.rp[0].rasterModes = E_RASTER_ALPHABLEND;
    m_pClearZShader = CreateShader(sd);

    InitShadowSurface();
    return true;
}

void ENgcGraphics::InitShadowSurface()
{
    ETextureDef td;
    td.pfnAllocAlign = NULL;
    td.pfnFree = NULL;
    td.flags = 0;
    td.bitsPerPaletteEntry = 0;
    td.mipMapLevels = 0;
    td.name = "*ShadowMap*";
    td.xsize = SCREEN_WIDTH;
    td.ysize = SCREEN_HEIGHT_PAL;
    td.bitsPerImagePixel = 32;
    td.imageFormat = E_TEX_IMAGE_RGBA;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
    td.flags |= E_TEXDEF_SWIZZLED;
    m_shadowMapTexture = CreateTexture(td);
}

void ENgcGraphics::PrepareFrameBufferToRenderShadow(ERC* prc)
{
    _ngcRenderer.SetViewport(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT_PAL);
    GXSetDither(GX_FALSE);
    GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
    GXSetScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT_PAL);
    GXSetScissorBoxOffset(0, 0);
    prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f),
              0.0f);
    GXSetScissor(1, 1, SCREEN_WIDTH - 2, SCREEN_HEIGHT_PAL - 2);
}

void ENgcGraphics::CopyFrameBufferToShadowTexture(ERC*)
{ static_cast<ENgcTexture*>(m_shadowMapTexture)->CopyFrameBufferIntoTexture(); }

void ENgcGraphics::SetBackgroundColor(const EVec3& color, int alpha, bool clear)
{
    EGraphics::SetBackgroundColor(color, alpha, clear);
    _ngcRenderer.SetClearColor(color, alpha, clear);
}

void ENgcGraphics::GetScreenShot(const char*) {}

void ENgcGraphics::Destroy(ERenderSurface* pSurf)
{
    ((ENgcRenderSurface*)pSurf)->DestroySubtextures();
    EGraphics::Destroy(pSurf);
}

EDL* ENgcGraphics::AllocDL(RCMode) { return new ENgcDL; }

void ENgcGraphics::FreeDL(EDL* pdl, RCMode) { delete (ENgcDL*)pdl; }

ERC* ENgcGraphics::AllocRC(RCMode mode)
{
    if (mode == RC_RETAINED)
    {
        return new ENgcRC;
    }
    static ENgcRC _ngcImmediateRC;
    return &_ngcImmediateRC;
}

EKeyboard* _pKeyboard;

class ENgcKeyboard : public EKeyboard
{
public:
    ENgcKeyboard();
};

ENgcKeyboard::ENgcKeyboard() { _pKeyboard = this; }

ENgcKeyboard _ngcKeyboard;

void ENgcGraphics::FreeRC(ERC* prc, RCMode mode)
{
    if (mode == RC_RETAINED)
    {
        delete prc;
    }
}

ETexture* ENgcGraphics::AllocTexture() { return new (_textureman.Alloc(sizeof(ENgcTexture), 8)) ENgcTexture; }

void ENgcGraphics::FreeTexture(ETexture* pTexture) { delete pTexture; }

EShader* ENgcGraphics::AllocShader() { return new (_shaderman.Alloc(sizeof(ENgcShader), 8)) ENgcShader; }

void ENgcGraphics::FreeShader(EShader* pShader) { delete pShader; }

ERenderSurface* ENgcGraphics::AllocRenderSurface() { return new ENgcRenderSurface; }

void ENgcGraphics::FreeRenderSurface(ERenderSurface* p) { delete p; }

EMovie* ENgcGraphics::AllocMovie() { return new ENgcMovie; }

void ENgcGraphics::FreeMovie(EMovie* p) { delete p; }

void ENgcGraphics::EndFrame()
{
    if (_ngcPerfStatsEnabled)
    {
        ERC* prc = Open(RC_IMMEDIATE);
        ((ENgcRC*)prc)->ReadMetrics();
        Close(prc);

        if (_ngcDrawPerfStats)
        {
            if (!m_pFont)
            {
                LoadSystemFont();
            }

            if (m_pFont)
            {
                char szBuffer[32];
                float leftIndent = 0.05f;
                float topIndent = m_vLTInd.y;
                EVec2 vSize = m_pFont->GetStringSize("XXXXXXXXXXXXXXXXXX: ", NULL, true);
                float numspace = vSize.x;
                float yspace = 1.1f * m_pFont->GetLineSpacing(NULL, true);

                EWindow win;
                ERC* prc = Open(RC_IMMEDIATE);
                win.Select(prc);
                m_pFont->Select(prc);

                for (int i = 0; i < _ngcPerf0StatCount; i++)
                {
                    m_pFont->Draw(prc, _ngcPerf0Stats[i].text, EVec2(leftIndent, topIndent + i * yspace), E_FAX_LEFT,
                                  E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                    Sprintf(szBuffer, "%d (%.1f)", _ngcPerf0Stats[i].count,
                            100.0f * _ngcPerf0Stats[i].count / _ngcPerf0Stats[i].cycles);
                    m_pFont->Draw(prc, szBuffer, EVec2(leftIndent + numspace, topIndent + i * yspace), E_FAX_LEFT,
                                  E_FAY_TOP, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, true);
                }
                Close(prc);
            }
        }
    }

    EGraphics::EndFrame();
}

void ENgcGraphics::DrawCensorRects(ERC* prc)
{
    for (int c = 0; c < m_currentCensor; c++)
    {
        EVec2 screenUL(m_rgCensorUpperLeft[c].x, m_rgCensorUpperLeft[c].y);
        EVec2 screenLR(m_rgCensorLowerRight[c].x, m_rgCensorLowerRight[c].y);
        ((ENgcRC*)prc)->ScrambleRect(screenUL, screenLR, m_rgCensorLowerRight[c].z);
    }
    m_currentCensor = 0;
}

void ENgcGraphics::ProcessFrameEffects() {}
