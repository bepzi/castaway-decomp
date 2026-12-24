#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/graphics/e_window.h"
#include "common/base/core/e_version.h"
#include "common/base/core/e_vec3.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2immediaterc.h"
#endif

EVec3 EWindow::m_globalScale = EVec3(1.0f, 1.0f, 1.0f);
EVec3 EWindow::m_globalOffset = EVec3(0.0f, 0.0f, 0.0f);
EWindow* EWindow::m_pCurrentWindow = NULL;
#ifdef E_VIDEO_PAL
extern const int _iVideoMode = E_VIDEO_MODE_PAL;
#else
extern const int _iVideoMode = E_VIDEO_MODE_NTSC;
#endif
E3DWindow* EWindow::m_pCurrent3DWindow = NULL;

EWindow::EWindow(const TRect<float>& rect)
{
    m_rOut = m_rIn = rect;
    m_outputRectNeedsSetting = false;
    CalcWindowMat();
    SetClip(rect);
    m_pRenderSurface = NULL;
    m_whichRenderSurface = kDefaultRenderSurface;
}

EWindow::EWindow()
{
    TRect<float> rUnit(0, 0, 1, 1);
    m_rOut = m_rIn = m_rClipIn = rUnit;
    m_outputRectNeedsSetting = true;
    CalcWindowMat();
    CalcClip();
    m_pRenderSurface = NULL;
    m_whichRenderSurface = kDefaultRenderSurface;
}

EWindow::~EWindow()
{
    if (m_pCurrentWindow == this)
    {
        m_pCurrentWindow = NULL;
    }
    if ((EWindow*)m_pCurrent3DWindow == this)
    {
        m_pCurrent3DWindow = NULL;
    }
}

void EWindow::SetRenderSurface(ERenderSurface* pSurface, int which)
{
    if (m_pRenderSurface == pSurface && m_whichRenderSurface == which)
    {
        return;
    }

    m_pRenderSurface = pSurface;
    m_whichRenderSurface = which;

    TRect<float> rect;
    if (pSurface)
    {
        pSurface->GetOutputRect(rect);
    }
    else
    {
        _pGfx->GetOutputRect(rect, which);
        ScaleOutputRectForScreenshot(&rect);
    }
    SetOutputCoordinates(rect);
}

void EWindow::ScaleForScreenshot(bool bEnable, int scaleX, int scaleY, int offsetX, int offsetY)
{
    if (bEnable)
    {
        m_globalScale = EVec3(scaleX, scaleY, 1.0f);
        m_globalOffset = EVec3(offsetX, offsetY, 0.0f);
        return;
    }
    m_globalScale = EVec3(1.0f, 1.0f, 1.0f);
    m_globalOffset = EVec3(0.0f, 0.0f, 0.0f);
}

void EWindow::ScaleOutputRectForScreenshot(TRect<float>* r)
{
    float w = r->right - r->left;
    float h = r->bottom - r->top;
    r->right = r->right + w * (m_globalScale.x - 1.0f);
    r->bottom = r->bottom + h * (m_globalScale.y - 1.0f);

    float offx = w * m_globalOffset.x;
    float offy = h * m_globalOffset.y;
    r->left -= offx;
    r->right -= offx;
    r->top -= offy;
    r->bottom -= offy;
}

void EWindow::UnscaleOutputRectForScreenshot(TRect<float>* r)
{
    float w = (r->right - r->left) / m_globalScale.x;
    float h = (r->bottom - r->top) / m_globalScale.y;
    r->right = r->left + w;
    r->bottom = r->top + h;

    float offx = w * m_globalOffset.x;
    float offy = h * m_globalOffset.y;
    r->left += offx;
    r->right += offx;
    r->top += offy;
    r->bottom += offy;
}

static inline float PixelWidth(const TRect<float>& r) { return 1.0f + (r.right - r.left); }
static inline float PixelHeight(const TRect<float>& r) { return 1.0f + (r.bottom - r.top); }

void EWindow::Select(ERC* prc)
{
    TRect<float> rOrigOut;
    TRect<float> rOrigClipOutClamped;
    if (m_outputRectNeedsSetting || !m_pRenderSurface)
    {
        TRect<float> rOut;
        if (m_pRenderSurface)
        {
            m_pRenderSurface->GetOutputRect(rOut);
        }
        else
        {
            _pGfx->GetOutputRect(rOut, m_whichRenderSurface);
            rOrigOut = m_rOut;
            rOrigClipOutClamped = m_rClipOutClamped;
            ScaleOutputRectForScreenshot(&rOut);
        }
        SetOutputCoordinates(rOut);
        m_outputRectNeedsSetting = false;
    }

    m_pCurrentWindow = this;
    m_pCurrent3DWindow = Cast3DWindow();
    prc->RenderSurface(m_pRenderSurface, m_whichRenderSurface);

    TRect<float> pScissorRect;
    if (!m_pRenderSurface)
    {
#if defined(EA_PLATFORM_PS2)
        _ps2ImmediateRC.SetMipBias(m_globalScale.x);
#endif
        if (rOrigOut == rOrigClipOutClamped)
        {
            TRect<float> rScreen;
            _pGfx->GetOutputRect(rScreen, m_whichRenderSurface);
            _pGfx->GetScissorRect(&pScissorRect, rScreen, rScreen);
        }
        else
        {
            _pGfx->GetScissorRect(&pScissorRect, rOrigClipOutClamped, rOrigOut);
            TRect<float> rOutClip;
            _pGfx->GetScissorRect(&rOutClip, rOrigOut, rOrigOut);

            pScissorRect.left *= m_globalScale.x;
            pScissorRect.top *= m_globalScale.y;
            pScissorRect.right *= m_globalScale.x;
            pScissorRect.bottom *= m_globalScale.y;

            float offX = PixelWidth(rOutClip);
            float offY = PixelHeight(rOutClip);
            offX *= m_globalOffset.x;
            offY *= m_globalOffset.y;
            pScissorRect.left -= offX;
            pScissorRect.right -= offX;
            pScissorRect.top -= offY;
            pScissorRect.bottom -= offY;
        }
    }
    else
    {
        _pGfx->GetScissorRect(&pScissorRect, m_rClipOutClamped, m_rOut);
    }

    prc->Scissor(&pScissorRect);
    prc->WindowMatrix(&m_mWindow);
    EShader::m_gLastShaderSet = NULL;
}

#pragma auto_inline off
void EWindow::CalcWindowMat()
{
    float inWidth = m_rIn.Width();
    float inHeight = m_rIn.Height();
    float xScale;
    float yScale;

    if (inWidth == 0.0f)
    {
        xScale = 1.0f;
    }
    else
    {
        xScale = m_rOut.Width() / inWidth;
    }

    if (inHeight == 0.0f)
    {
        yScale = 1.0f;
    }
    else
    {
        yScale = m_rOut.Height() / inHeight;
    }

    m_mWindow.Translate(EVec3(-m_rIn.left, -m_rIn.top, 0.0f));
    m_mWindow.PostScale(EVec3(xScale, yScale, 1.0f));
    m_mWindow.PostTranslate(EVec3(m_rOut.left, m_rOut.top, 0.0f));
    WindowMatrixChanged();
}
#pragma auto_inline reset

void EWindow::CalcClip()
{
    InToOut(m_rClipIn.left, m_rClipIn.top, m_rClipOut.left, m_rClipOut.top);
    InToOut(m_rClipIn.right, m_rClipIn.bottom, m_rClipOut.right, m_rClipOut.bottom);

    if (m_rOut.right > m_rOut.left)
    {
        m_rClipOutClamped.left = (m_rClipOut.left > m_rOut.left) ? m_rClipOut.left : m_rOut.left;
        m_rClipOutClamped.right = (m_rClipOut.right < m_rOut.right) ? m_rClipOut.right : m_rOut.right;
    }
    else
    {
        m_rClipOutClamped.left = (m_rClipOut.left < m_rOut.left) ? m_rClipOut.left : m_rOut.left;
        m_rClipOutClamped.right = (m_rClipOut.right > m_rOut.right) ? m_rClipOut.right : m_rOut.right;
    }

    if (m_rOut.bottom > m_rOut.top)
    {
        m_rClipOutClamped.top = (m_rClipOut.top > m_rOut.top) ? m_rClipOut.top : m_rOut.top;
        m_rClipOutClamped.bottom = (m_rClipOut.bottom < m_rOut.bottom) ? m_rClipOut.bottom : m_rOut.bottom;
    }
    else
    {
        m_rClipOutClamped.top = (m_rClipOut.top < m_rOut.top) ? m_rClipOut.top : m_rOut.top;
        m_rClipOutClamped.bottom = (m_rClipOut.bottom > m_rOut.bottom) ? m_rClipOut.bottom : m_rOut.bottom;
    }
}

void EWindow::CalcClipIn()
{
    OutToIn(m_rClipOut.left, m_rClipOut.top, m_rClipIn.left, m_rClipIn.top);
    OutToIn(m_rClipOut.right, m_rClipOut.bottom, m_rClipIn.right, m_rClipIn.bottom);
}

void EWindow::SetClip(const TRect<float>& rClip)
{
    m_rClipIn = rClip;
    CalcClip();
}

void EWindow::SetInputCoordinates(const TRect<float>& rIn)
{
    if (m_rIn != rIn)
    {
        m_rIn = rIn;
        CalcWindowMat();
        CalcClipIn();
        InputCoordinatesChanged();
    }
}

void EWindow::SetOutputCoordinates(const TRect<float>& rOut)
{
    if (m_rOut != rOut)
    {
        m_rOut = rOut;
        CalcWindowMat();
        CalcClip();
        OutputCoordinatesChanged();
    }
}
