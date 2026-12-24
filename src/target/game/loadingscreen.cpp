#include "target/game/loadingscreen.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/manager/e_shaderman.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#endif
#include "common/engine/effects/frameeffects.h"
#include "common/engine/effects/frameeffectsmanager.h"
#include "target/game/global.h"
#include "target/game/camera.h"
#include "target/game/appmain.h"
#include "target/game/statemachine/livemode.h"
#include <stdlib.h>
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"

static const int kMessageNumberUnset = 123456789;
static const int kMessageNumberStep = 17;

#define FOOTPRINT_WIDTH 32.0f
#define FOOTPRINT_HEIGHT 16.0f
#define FOOTPRINT_GAIT 20.0f

#if defined(EA_PLATFORM_REVOLUTION)
#define FOOTPRINT_SCREEN_X(x) (((x) - _pGfx->GetWiiWideScreenXOffset()) / SCREEN_WIDTH)
#else
#define FOOTPRINT_SCREEN_X(x) ((x) / SCREEN_WIDTH)
#endif

enum LoadingScreenInitState
{
    kLoadingScreenInitPending = 0,
    kLoadingScreenInitDone = 3
};

static const float kLoadingScreenFieldOfView = 45.0f;
static const float kLoadingScreenNearPlane = 1.0f;
static const float kLoadingScreenFarPlane = 200.0f;
static const float kLoadingScreenOrthoFarPlane = 1000.0f;

static const float kBackgroundRed = 217.0f / 255.0f;
static const float kBackgroundGreen = 213.0f / 255.0f;
static const float kBackgroundBlue = 188.0f / 255.0f;

static const float kWideScreenGaitScale = 1.6f;
static const float kLeftFootY = 0.6f;
static const float kRightFootY = 0.7f;

static const float kLoadingTextSize = 16.0f;
static const float kLoadingTextY = 0.85f;

static bool s_bDrawPressStart;
static EVec3 s_camEye(0.0f, -2.75f, 0.0f);
#if defined(EA_PLATFORM_PS2)
static EVec3 s_camTarget(0.0f, 0.0f, 0.25f);
#else
static EVec3 s_camTarget(0.0f, 0.0f, 0.0f);
#endif
static EVec3 s_camUp(0.0f, 0.0f, 1.0f);
static EVec3 s_glowColor(0.12f, 0.12f, 0.12f);
static EVec3 s_plumbBobLightColor(0.0f, 1.0f, 0.0f);
static EVec3 s_plumbBobLightDir(0.5773f, 0.5773f, -0.5773f);
static EVec3 s_plumbBobAmbientColor(0.4f, 0.4f, 0.6f);
int CLoadingScreen::m_messageNumber = kMessageNumberUnset;

CLoadingScreen::CLoadingScreen(CLoadingScreen::eLoadingScreenMode mode, const char*)
    : m_bDrawEnable(false)
    , m_mode(mode)
    , m_pBgShader(NULL)
    , m_pLeftFootShader(NULL)
    , m_pRightFootShader(NULL)
    , m_pIrisTransition(NULL)
    , m_bLoadingText(false)
    , m_updateState(kLoadingScreenInitPending)
    , m_tileAnimOffset(0)
    , m_hintMessageEnable(false)
    , m_timeOfBirth(0)
{
    m_timeOfBirth = timeGetTime();
    ProfileLoadStages_LoadingScreenStart(m_timeOfBirth);

    s_bDrawPressStart = false;
    m_pLeftFootShader = _shaderman.AddRef(kShader_ls_footprint_left, NULL, 0);
    m_pRightFootShader = _shaderman.AddRef(kShader_ls_footprint_right, NULL, 0);

    for (int i = 0; i < kNumFeet / 2; i++)
    {
        m_feetAlphas[i * 2] = 0.0f;
        m_feetAlphas[i * 2 + 1] = 0.0f;
    }

    m_totalFeetTime = 0.0f;
    m_currentFoot = 0;

    switch (m_mode)
    {
        case eLoadingScreenMode_to_cas:
        case eLoadingScreenMode_to_freeplay:
        case eLoadingScreenMode_to_caf:
        case eLoadingScreenMode_to_lot:
        case eLoadingScreenMode_to_lot_with_iris:
        case eLoadingScreenMode_from_cas:
            m_hintMessageEnable = true;
        case eLoadingScreenMode_to_main:
        case eLoadingScreenMode_to_main_with_iris:
        case eLoadingScreenMode_to_pregame:
            m_bLoadingText = true;
            break;
        case eLoadingScreenMode_LAST:
            break;
    }

    if (m_messageNumber == kMessageNumberUnset)
    {
        m_messageNumber = rand() >> 1;
    }

    if (m_hintMessageEnable)
    {
        m_messageNumber += kMessageNumberStep;
    }

    m_alphaOne = false;
}

CLoadingScreen::~CLoadingScreen()
{
    SAFE_DEL_REF(m_pBgShader);
    SAFE_DEL_REF(m_pLeftFootShader);
    SAFE_DEL_REF(m_pRightFootShader);

    if (_globals.m_pCameraDirector != NULL)
    {
        FrameEffectsManager* feMgr = _globals.m_pCameraDirector->GetFrameEffectsManager();
        if (feMgr != NULL)
        {
            DepthOfField* dofObj = feMgr->DepthOfFieldObject();
            if (dofObj != NULL && dofObj->GetEffectState() != FrameEffect::kNotRunning)
            {
                dofObj->Enable(false);
            }
        }
    }

    unsigned int seconds = (timeGetTime() - m_timeOfBirth) / 1000;
    unsigned int minutes = seconds / 60;
}

const char* CLoadingScreen::ModeToText(CLoadingScreen::eLoadingScreenMode mode)
{
    switch (mode)
    {
        case eLoadingScreenMode_to_main:
            return "To Main";
        case eLoadingScreenMode_to_pregame:
            return "To Pre-game";
        case eLoadingScreenMode_to_cas:
            return "To CAS";
        case eLoadingScreenMode_to_freeplay:
            return "To Freeplay";
        case eLoadingScreenMode_to_caf:
            return "To CAF";
        case eLoadingScreenMode_to_lot:
            return "To Lot";
        case eLoadingScreenMode_from_cas:
            return "From CAS";
        case eLoadingScreenMode_to_lot_with_iris:
            return "To Lot with Iris";
        case eLoadingScreenMode_to_main_with_iris:
            return "To Main with Iris";
    }

    return "unknown";
}

void CLoadingScreen::InitAsync()
{
    m_bDrawEnable = true;

    if (_globals.m_pCameraDirector == NULL)
    {
        return;
    }

    FrameEffectsManager* feMgr = _globals.m_pCameraDirector->GetFrameEffectsManager();
    if (feMgr == NULL)
    {
        return;
    }

    DepthOfField* dofObj = feMgr->DepthOfFieldObject();
    if (dofObj != NULL && dofObj->GetEffectState() == FrameEffect::kNotRunning)
    {
        DepthOfFieldSettings settings;
        settings.m_blurFactor = 0.3f;
        dofObj->SetTargetSettings(settings);
        dofObj->Enable(true);
    }
}

void CLoadingScreen::Update(float dt)
{
    float fadeOutFactor = 0.005f;
    float walkSpeed = 0.75f;

    m_totalFeetTime += dt;
    if (m_totalFeetTime > walkSpeed)
    {
        m_feetAlphas[m_currentFoot++] = 1.0f;
        m_totalFeetTime = 0.0f;
    }

    if (m_currentFoot >= kNumFeet)
    {
        m_currentFoot = 0;
    }

    for (int i = 0; i < kNumFeet; i++)
    {
        m_feetAlphas[i] -= fadeOutFactor;
        if (m_feetAlphas[i] < 0.0f)
        {
            m_feetAlphas[i] = 0.0f;
        }
    }

    m_tileAnimOffset++;
    switch (m_updateState)
    {
        case kLoadingScreenInitPending:
            InitAsync();
            m_updateState = kLoadingScreenInitDone;
            break;
        case kLoadingScreenInitDone:
            break;
    }
}

void CLoadingScreen::DrawTopmost(ERC* prc, float alpha)
{
    if (!m_bDrawEnable)
    {
        return;
    }
    if (_app.IsMoviePlaying())
    {
        return;
    }

    E3DWindow* win = &m_win;
    float fNear = kLoadingScreenNearPlane;
    float fFar = kLoadingScreenFarPlane;
    win->SetProjection(kLoadingScreenFieldOfView * _pGfx->GetScreenYSize() / _pGfx->GetScreenXSize(),
                       _pGfx->GetScreenAspect(), fNear, fFar);
    win->SetLookAt(s_camEye, s_camTarget, s_camUp);
    win->SetViewport(TRect<float>(0, 0, 1, 1));
    win->Select(prc);

#if defined(EA_PLATFORM_REVOLUTION)
    SetOrthoProjectionMode(true);
#endif

    _globals.m_pWhiteShader->Select(prc, 0);
    prc->AlphaTest(false, E_ALPHATEST_GEQUAL, 0.5f, 0);
    prc->SetBlendMode(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST, 0.0f, 0);
    prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);

#if defined(EA_PLATFORM_REVOLUTION)
    prc->Rect(EVec2(-_pGfx->GetWiiWideScreenXOffsetScaled(), 0.0f),
              EVec2(1.0f + _pGfx->GetWiiWideScreenXOffsetScaled(), 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(kBackgroundRed, kBackgroundGreen, kBackgroundBlue, alpha), 0.0f);
#else
    prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(kBackgroundRed, kBackgroundGreen, kBackgroundBlue, alpha), 0.0f);
#endif

    prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);

    float scale = 2.0f;
    float xsize = FOOTPRINT_WIDTH * scale;
    float ysize = FOOTPRINT_HEIGHT * scale;
    float gait = FOOTPRINT_GAIT * scale;
    if (_pGfx->GetWiiWideScreen())
    {
        gait *= kWideScreenGaitScale;
    }

    float fx = 0.0f;
    float fx2 = 0.0f;
    float fy = 0.0f;
    float fy2 = 0.0f;
    float startx = 0.0f;

    if (m_pLeftFootShader != NULL)
    {
        startx = -(FOOTPRINT_WIDTH * scale + gait) / 4.0f;
        for (int feet = 0; feet < kNumFeet / 2; feet++)
        {
            m_pLeftFootShader->Select(prc, 0);
            fy = kLeftFootY;
            fx = FOOTPRINT_SCREEN_X(startx + feet * xsize + feet * gait);
            fx2 = fx + xsize / SCREEN_WIDTH;
            fy2 = fy + ysize / SCREEN_HEIGHT;

            prc->Rect(EVec2(fx, fy), EVec2(fx2, fy2), EVec2(0, 1), EVec2(1, 0),
                      EVec4(1.0f, 1.0f, 1.0f, m_feetAlphas[feet * 2]), 0.0f);
            prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
            prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
        }
    }

    if (m_pRightFootShader != NULL)
    {
        startx = (FOOTPRINT_WIDTH * scale + gait) / 4.0f;
        for (int feet = 0; feet < kNumFeet / 2; feet++)
        {
            m_pRightFootShader->Select(prc, 0);
            fy = kRightFootY;
            fx = FOOTPRINT_SCREEN_X(startx + feet * xsize + feet * gait);
            fx2 = fx + xsize / SCREEN_WIDTH;
            fy2 = fy + ysize / SCREEN_HEIGHT;

            prc->Rect(EVec2(fx, fy), EVec2(fx2, fy2), EVec2(0, 1), EVec2(1, 0),
                      EVec4(1.0f, 1.0f, 1.0f, m_feetAlphas[feet * 2 + 1]), 0.0f);
            prc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
            prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
        }
    }

    prc->SetAlpha(1.0f);
    win->SetOrthoProjection(0.0f, SCREEN_WIDTH, SCREEN_HEIGHT_NTSC, 0.0f, kLoadingScreenNearPlane,
                            kLoadingScreenOrthoFarPlane);
#if defined(EA_PLATFORM_REVOLUTION)
    SetOrthoProjectionMode(false);
#endif

    if (m_bLoadingText)
    {
        BString2 loading;
        loading = GetLoadString();

        _globals.m_pFont->Select(prc);
        _globals.m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, alpha));
        _globals.m_pFont->SetSize(kLoadingTextSize, 1.0f, true);
        _globals.m_pFont->DrawDs(prc, loading.c_str(), EVec2(0.5f, kLoadingTextY), E_FAX_CENTER, E_FAY_CENTER, NULL,
                                 2.0f, alpha, true);
        prc->SetAlpha(1.0f);
    }
}

const unsigned short* CLoadingScreen::GetLoadString() { return _globals.GetNewUIString("loading_please_wait", NULL); }
