#include "target/game/pictureinpicture.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include <math.h>
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_boundsphere.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/utility/e_debugmenu.h"
#include "common/engine/utility/interestfade.h"
#include "target/game/eorhouse.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/isiminstance.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

EPictureInPicture::EPictureInPicture()
{
    resetPiP();
    m_pFont = NULL;
    m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    m_pFont->SetSize(36.0f, 1.0f, true);
    m_pFont->LoadFont();
    m_ObjectId = -1;
    m_pFrameShaderTL = _shaderman.AddRef(kShader_pip_tl, NULL, 0);
    m_pFrameShaderTR = _shaderman.AddRef(kShader_pip_tr, NULL, 0);
    m_pFrameShaderBL = _shaderman.AddRef(kShader_pip_bl, NULL, 0);
    m_pFrameShaderBR = _shaderman.AddRef(kShader_pip_br, NULL, 0);
    m_pFrameShaderTop = _shaderman.AddRef(kShader_pip_top, NULL, 0);
    m_pFrameShaderBottom = _shaderman.AddRef(kShader_pip_btm, NULL, 0);
    m_pFrameShaderLeft = _shaderman.AddRef(kShader_pip_lft, NULL, 0);
    m_pFrameShaderRight = _shaderman.AddRef(kShader_pip_rgt, NULL, 0);
}

EPictureInPicture::~EPictureInPicture() { SAFE_DEL_REF(m_pFont); }

void EPictureInPicture::Update()
{
    if (m_IsPiPActive)
    {
        if (_gd.m_pH2DTarget->ShouldH2DBeVisible() != true || m_pLastObject == NULL)
        {
            resetPiP();
        }
        else if (m_Duration > 0.001f)
        {
            m_TimeAccumulator += _dt;
            if (m_TimeAccumulator >= m_Duration || m_TimeAccumulator > 120.0f)
            {
                resetPiP();
            }
        }
    }
}

void EPictureInPicture::Draw(ERC* prc)
{
    if (m_IsPiPActive)
    {
        cXObject* ObjPtr = GetObjectModule()->GetObjectFromID(m_ObjectId);
        if (ObjPtr == NULL || !ObjPtr->IsInWorld())
        {
            m_pLastObject = NULL;
            return;
        }
        ISimInstance* ISim = ObjPtr->GetISimInstance();
        EBoundSphere Sphere;
        EVec3 Target;
        if (ISim == NULL)
        {
            Target = ObjPtr->GetCTilePt().GetEVec3M();
            Sphere.vCenter = ObjPtr->GetCTilePt().GetEVec3M();
            Sphere.radius = 2.0f;
        }
        else
        {
            Target = ISim->GetObCenter();
            ISim->GetBoundSphere(Sphere);
        }
        float Radius = Sphere.radius;
        if (Radius < 2.0f)
        {
            Radius = 2.0f;
        }
        float Scale = Radius / 2.0f;
        EVec3 Eye(Target);
        Eye.x -= 7.5f * Scale;
        Eye.y -= 15.0f * Scale;
        Eye.z += 15.0f * Scale;
        EVec3 Up;
        Up.y = 0.0f;
        Up.x = 0.0f;
        Up.z = 1.0f;
        m_Window.SetLookAt(Eye, Target, Up);
        TRect<float> Rect = GetPIPRect();
        Rect.left = ClampToPixelX(Rect.left);
        Rect.right = ClampToPixelX(Rect.right);
        Rect.top = ClampToPixelY(Rect.top);
        Rect.bottom = ClampToPixelY(Rect.bottom);
        m_Window.SetViewport(Rect);
        if (m_TimeAccumulator < 0.25f)
        {
            return;
        }
        Rect.bottom -= 1.0f / SCREEN_HEIGHT;
        Rect.right -= 1.0f / SCREEN_WIDTH;
        EWindow* pOldWin = EWindow::GetCurrentWindow();
        E3DWindow* pOld3DWin = EWindow::GetCurrent3DWindow();
        m_Window.Select(prc);
        prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
        g_heightFade.SetCeilingForceInvisible(true);
        _globals._pCurHouse->Draw(prc);
        g_heightFade.SetCeilingForceInvisible(_globals._pCurHouse->GetWallUpDownState() == WallDown);
        prc->ModelMatrixId();
        if (pOld3DWin)
        {
            pOld3DWin->Select(prc);
        }
        else if (pOldWin)
        {
            pOldWin->Select(prc);
        }
        EVec2 UpperLeft;
        EVec2 LowerRight;
        if (m_pFrameShaderTL && m_pFrameShaderTR && m_pFrameShaderBL && m_pFrameShaderBR && m_pFrameShaderTop &&
            m_pFrameShaderBottom && m_pFrameShaderLeft && m_pFrameShaderRight)
        {
            m_pFrameShaderTop->Select(prc, 0);
            UpperLeft.x = Rect.left + 11.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.right - 5.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.top - 5.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.top + 11.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderBottom->Select(prc, 0);
            UpperLeft.x = Rect.left + 11.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.right - 5.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.bottom - 6.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.bottom + 10.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderLeft->Select(prc, 0);
            UpperLeft.x = Rect.left - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.left + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.top + 11.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.bottom - 6.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderRight->Select(prc, 0);
            UpperLeft.x = Rect.right - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.right + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.top + 11.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.bottom - 6.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderTL->Select(prc, 0);
            UpperLeft.x = Rect.left - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.left + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.top - 5.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.top + 11.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderTR->Select(prc, 0);
            UpperLeft.x = Rect.right - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.right + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.top - 5.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.top + 11.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderBL->Select(prc, 0);
            UpperLeft.x = Rect.left - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.left + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.bottom - 6.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.bottom + 10.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
            m_pFrameShaderBR->Select(prc, 0);
            UpperLeft.x = Rect.right - 5.0f / SCREEN_WIDTH;
            LowerRight.x = Rect.right + 11.0f / SCREEN_WIDTH;
            UpperLeft.y = Rect.bottom - 6.0f / SCREEN_HEIGHT;
            LowerRight.y = Rect.bottom + 10.0f / SCREEN_HEIGHT;
            prc->Rect(UpperLeft, LowerRight, _defULTextureCoord, _defLRTextureCoord, _WHITE, 0.0f);
        }
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
#define PIP_LEFT (650.0f / SCREEN_WIDTH)
#define PIP_TOP (40.0f / SCREEN_HEIGHT)
#else
#define PIP_LEFT (20.0f / SCREEN_WIDTH)
#define PIP_TOP (20.0f / SCREEN_HEIGHT)
#endif

TRect<float> EPictureInPicture::GetPIPRect()
{
    TRect<float> Rect;
    float Size = 0.1f * (m_Size + 1);
    float AspectRatio = _pGfx->GetScreenAspect();
    Rect.left = PIP_LEFT;
    Rect.right = PIP_LEFT + Size;
    Rect.top = PIP_TOP;
    Rect.bottom = PIP_TOP + Size * AspectRatio;
    return Rect;
}

float EPictureInPicture::ClampToPixelX(float cx)
{
    float halfpixel = 0.5f / SCREEN_WIDTH;
    cx += halfpixel;
    cx *= 320.0f;
    cx = fabsf(cx);
    cx = cx / 320.0f + halfpixel;
    return cx;
}

float EPictureInPicture::ClampToPixelY(float cy)
{
    float halfpixel = 0.5f / SCREEN_HEIGHT;
    cy += halfpixel;
    cy *= SCREEN_HEIGHT;
    cy = fabsf(cy);
    cy = cy / SCREEN_HEIGHT + halfpixel;
    return cy;
}

void EPictureInPicture::resetPiP()
{
    m_IsPiPActive = false;
    m_pLastObject = NULL;
    m_Zoom = 1;
    m_Size = 0;
    m_DisplayText[0] = 0;
    m_IsThereACaption = false;
    m_TimeAccumulator = 0.0f;
    m_Duration = 0.0f;
    m_SlowDownGame = false;
}

void EPictureInPicture::DoPictureInPicture(bool inTurnOn,
                                           cXObject* inObject,
                                           bool,
                                           int inMSTimeout,
                                           int inZoom,
                                           int inSize,
                                           bool,
                                           bool justCenter,
                                           const unsigned short* inText,
                                           bool slowDownGame)
{
    if (inTurnOn == true && m_pLastObject == inObject)
    {
        resetPiP();
    }
    if (!inTurnOn)
    {
        resetPiP();
        return;
    }
    if (justCenter != true)
    {
        if (m_IsPiPActive != true)
        {
            m_pLastObject = inObject;
            m_IsPiPActive = true;
            m_ObjectId = inObject->GetID();
            m_Zoom = inZoom;
            m_Size = inSize;
            if (inText && ewcslen(inText))
            {
                ewcscpy(m_DisplayText, inText);
                m_IsThereACaption = true;
            }
            else
            {
                m_IsThereACaption = false;
            }
            if (inMSTimeout > 0)
            {
                m_Duration = 0.001f * inMSTimeout;
            }
            else
            {
                m_Duration = -1.0f;
            }
            m_SlowDownGame = slowDownGame;
            setupPortal();
        }
    }
}

void EPictureInPicture::setupPortal()
{
    TRect<float> Rect = GetPIPRect();
    float Size = 0.1f * (m_Size + 1);
    float AspectRatio = _pGfx->GetScreenAspect();
    m_Window.SetViewport(Rect);
    m_Window.SetProjection(45.0f / AspectRatio * Size, 1.0f, 1.0f, 200.0f);
}
