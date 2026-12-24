#include "target/game/statemachine/startscreen.h"
#include "target/game/statemachine/thesims.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/resource/hddthread.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/boxx.h"
#include "target/game/ui/core/uiaudio.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#include "target/game/statemachine/trcstate.h"
#endif
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static EVec4 s_press_start_color(0.47f, 0.78431f, 0.35f, 1.0f);
static EVec2 s_press_start_position(0.5f, 0.7f);

static const float kBarHeight = 32.0f;
static const float kPromptFlashTime = 0.43f;
#if defined(EA_PLATFORM_REVOLUTION)
static const float kPressStartDelay = 5.0f;
#define PRESS_START_TEXT_ID "press_start_ngc"
#elif defined(EA_PLATFORM_PS2)
static const float kPressStartDelay = 4.0f;
#define PRESS_START_TEXT_ID "press_start_ps2"
#endif

enum StartScreenStateId
{
    kStartScreenStateStart = 0
};

class StartScreenVars
{
public:
    StartScreenVars() { Startup(); }
    void Startup();
    void Shutdown();
    void Reset();
    void Update(float fDeltaSeconds);
    void DrawPressStart(ERC* prc) const;

    float m_fStartDoneTime;
    float m_fStartTimeout;
    float m_fFlashTimer;
    bool m_bDrawPrompt;
    EVec2 m_vBarPos;
    float m_fBarWidth;
    float m_fHighestProgress;
    EWindow* m_pClipWin;
    bool m_bDrawFirstTime;
    bool m_bMovieNeedsFading;
    bool m_bDelayStart;
    bool m_bAttractMode;
    float m_pressStartDelayTimer;
};

static StartScreenVars* s_pVars;

void StartScreenVars::Startup()
{
    m_pClipWin = new EWindow();
    m_pClipWin->SetClip(TRect<float>(m_vBarPos.x - 0.5f * m_fBarWidth, m_vBarPos.y, m_vBarPos.x + 0.5f * m_fBarWidth,
                                     m_vBarPos.y + kBarHeight / _pGfx->GetScreenYSize()));
}

void StartScreenVars::Shutdown() { SAFE_DELETE(m_pClipWin); }

void StartScreenVars::Reset()
{
    m_fStartDoneTime = 0.0f;
    m_fStartTimeout = 15.0f;
    m_fFlashTimer = 0.0f;
    m_bDrawPrompt = true;
    m_vBarPos = EVec2(0.5f, 0.805f);
    m_fBarWidth = 0.6f;
    m_fHighestProgress = 0.0f;
    m_bDrawFirstTime = false;
    m_bMovieNeedsFading = false;
    m_bDelayStart = false;
    m_bAttractMode = false;
    m_pressStartDelayTimer = 0.0f;
}

void StartScreenVars::Update(float fDeltaSeconds)
{
    m_fStartDoneTime += fDeltaSeconds;
    m_fFlashTimer += fDeltaSeconds;
    if (m_fFlashTimer >= kPromptFlashTime)
    {
        m_bDrawPrompt = !m_bDrawPrompt;
        m_fFlashTimer -= kPromptFlashTime;
    }
}

void StartScreenVars::DrawPressStart(ERC* prc) const
{
    ERFont* pFont = _globals.m_pFont;
    if (!m_bDrawPrompt)
    {
        return;
    }

    pFont->SetSize(25.0f, 1.0f, true);
    pFont->Select(prc);
    pFont->SetColor(s_press_start_color);
    pFont->DrawDs(prc, _globals.GetNewUIString(PRESS_START_TEXT_ID, NULL), s_press_start_position, E_FAX_CENTER,
                  E_FAY_TOP, NULL, 2.0f, 1.0f, true);
}

class StartScreenStartState : public StateMachineFlow
{
public:
    StartScreenStartState(int id) : StateMachineFlow(id, 'FSTA')
    {
        m_pBg = NULL;
        m_pLogo = NULL;
    }

    virtual void Startup()
    {
        StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
        TRCStateMachine::Monitor(true, 0);
#endif
        g_hddThread.SetPriorityHigh();

        s_pVars->m_fStartDoneTime = 0.0f;
        s_pVars->m_bDrawPrompt = true;
        s_pVars->m_fFlashTimer = 0.0f;
        s_pVars->m_bDelayStart = true;

        if (s_pVars->m_pressStartDelayTimer == 0.0f)
        {
            _gd.CopyrightFadeIn();
        }

        m_pBg = (ERShader*)_shaderman.AddRefAsync(kShader_s2c_bg_gradient);
        m_pLogo = (ERShader*)_shaderman.AddRefAsync(_gd.GetLocalizedSims2Logo());
    }

    virtual void Shutdown()
    {
        StateMachineState::Shutdown();
        _shaderman.DelRefAsync(kShader_s2c_bg_gradient, EResourceManager::ENABLE_CACHING);
        m_pBg = NULL;
        _shaderman.DelRefAsync(_gd.GetLocalizedSims2Logo(), EResourceManager::ENABLE_CACHING);
        m_pLogo = NULL;
    }

    virtual void Update(float fDeltaSeconds)
    {
        StateMachineState::Update(fDeltaSeconds);
        if (m_pBg == NULL)
        {
            m_pBg = (ERShader*)_shaderman.GetRef(kShader_s2c_bg_gradient);
        }
        if (m_pLogo == NULL)
        {
            m_pLogo = (ERShader*)_shaderman.GetRef(_gd.GetLocalizedSims2Logo());
        }

        if (LoadingScreenStateMachine::LoadInProgress())
        {
            if (_gd.CopyrightIsFadedIn() && !_gd.CopyrightIsFadedOut() && !_gd.CopyrightIsFadeOut() &&
                _gd.CopyrightUpLongEnough())
            {
                _gd.CopyrightFadeOut();
            }

            if (LoadingScreenStateMachine::IsFadedIn())
            {
                GetStateMachine()->OwnerSetNextState(TheSimsStateMachine::kStateEnterMainMenu, 0.0f);
            }
            return;
        }

        s_pVars->m_pressStartDelayTimer += _dt;
#if defined(EA_PLATFORM_REVOLUTION)
        bool bStartPressed = _pCtrlMan->GetCmdPressedExclAllCtrl(ECTRL_CMD_JUST_START, NULL, 0);
#else
        bool bStartPressed =
            _pCtrlMan->GetController(0)->GetCmdPressed(ECTRL_CMD_JUST_START, EController::kIgnoreFilters);
#endif
        if (bStartPressed && s_pVars->m_pressStartDelayTimer >= kPressStartDelay)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
        }

        if (StateMachineFlow::IsFlowRequestPending() &&
            StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MAINMENU)
        {
            StateMachineFlow::AcceptFlowRequest();
            UIAUDIO::Instance()->PlaySound(kSample_ui_select);
            _pActualAudio->PlayMusic(EPMDesc("music_menu_theme_loop", true));
            _pActualAudio->SetMusicVolume(_globals.m_pOptionsRecon->m_nMusicVolume /
                                          (OptionsRecon::kMaxVolume / kFrontendMusicVolumeScale));
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_main);
        }
    }

    virtual void Draw(ERC* prc)
    {
        StateMachineState::Draw(prc);
#if defined(EA_PLATFORM_REVOLUTION)
        SetOrthoProjectionMode(true);
#endif

        if (m_pBg != NULL)
        {
            m_pBg->Select(prc, 0);
#if defined(EA_PLATFORM_REVOLUTION)
            prc->Rect(EVec2(-_pGfx->GetWiiWideScreenXOffsetScaled(), 0.0f),
                      EVec2(1.0f + _pGfx->GetWiiWideScreenXOffsetScaled(), 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                      EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
#else
            prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                      EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
#endif
        }

        if (m_pLogo != NULL)
        {
            static const float kLogoHalfWidth = 192.0f / SCREEN_WIDTH;
            static const float kLogoHalfHeight = 96.0f / SCREEN_HEIGHT;
            m_pLogo->Select(prc, 0);
            prc->Rect(EVec2(0.5f - kLogoHalfWidth, 0.45f - kLogoHalfHeight),
                      EVec2(0.5f + kLogoHalfWidth, 0.45f + kLogoHalfHeight), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                      EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }

        if (s_pVars->m_pressStartDelayTimer >= kPressStartDelay)
        {
            s_pVars->m_pressStartDelayTimer = kPressStartDelay;
            s_pVars->DrawPressStart(prc);
        }

#if defined(EA_PLATFORM_REVOLUTION)
        SetOrthoProjectionMode(false);
#endif
    }

private:
    ERShader* m_pBg;
    ERShader* m_pLogo;
};

void TheSimsStartScreenStateMachine::Startup()
{
    StateMachine::Startup();
    s_pVars = new StartScreenVars();
    AddState(new StartScreenStartState(kStartScreenStateStart));
    _datasetman.PreloadResource("startscreen");
    LoadingScreenStateMachine::LoadFinishing();
}

void TheSimsStartScreenStateMachine::Shutdown()
{
    StateMachine::Shutdown();
    DeleteAllStates();
    s_pVars->Shutdown();
    SAFE_DELETE(s_pVars);
}

void TheSimsStartScreenStateMachine::Reset()
{
    s_pVars->Reset();
    StateMachine::Reset();
    _globals.SetListenFlag(true);
    _pCtrlMan->MapPlayerToController(0);
    SetNextState(kStartScreenStateStart, 0.0f);
}

void TheSimsStartScreenStateMachine::Update(float fDeltaSeconds)
{
    s_pVars->Update(fDeltaSeconds);
    StateMachine::Update(fDeltaSeconds);
}
