#include "target/game/statemachine/thesims.h"
#include "common/base/core/e_version.h"
#include "common/engine/manager/e_fontman.h"
#include "target/game/statemachine/urbzmode.h"
#include "target/game/wrapper/wrapper.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/statemachine/pregamestate.h"
#include "target/game/statemachine/inlevel.h"
#include "target/game/statemachine/startscreen.h"
#include "target/game/statemachine/livemode.h"
#include "target/game/ui/targets/mm5target.h"
#include "target/game/ui/targets/ealtarget.h"
#include "target/game/global.h"
#include "target/game/fader.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/utility/e_ctrl.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/statemachine/trcstate.h"
#include <revolution/SC/scapi.h>
#endif
#include "common/engine/resource/hddthread.h"
#include "common/engine/utility/qtimer.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/resource/e_resloader.h"
#include "common/engine/core/background.h"
#include "target/game/bg.h"
#include "target/game/gamedata.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/optionsrecon.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/targets/m2mtarget.h"
#if defined(EA_PLATFORM_PS2)
#include "target/game/ui/targets/ps2/boottarget.h"
#endif
#ifdef E_LOCALIZATION
#include "target/game/languagesel.h"
#endif
#include "target/game/ui/core/uisupport.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/datasets.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const float kLicenseDisplayTime = 2.0f;
static const float kLicenseEndTime = 3.0f;
static const float kLicenseFadeRate = 2.0f;

static const float kWarningMinDisplayTime = 1.5f;
static const float kWristStrapStepTime = 5.0f;
#if defined(EA_PLATFORM_REVOLUTION)
static const float kWarningMaxDisplayTime = 20.0f;
static const float kWarningFadeTime = 0.5f;
static const unsigned int kWristStrapStepScreenB = 4;
#else
static const float kWarningMaxDisplayTime = 60.0f;
static const float kWarningFadeTime = 1.0f;
static const unsigned int kWristStrapStepScreenB = 1;
#endif

static const float kMaxisLogoDisplayTime = 6.0f;
static const float kMaxisLogoFadeTime = 1.0f;

static const int kIntroMovieIgnoreInputFrames = 3;

TheSimsNGCLicenseState::TheSimsNGCLicenseState()
    : StateMachineState(TheSimsStateMachine::kStateNGCLicense, -1), m_pFont(NULL), m_fAlpha(0.0f)
{ m_szLicenseText[0] = 0; }

void TheSimsNGCLicenseState::Startup()
{
    StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
    m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);

    m_szLicenseText[0] = 'L';
    m_szLicenseText[1] = 'i';
    m_szLicenseText[2] = 'c';
    m_szLicenseText[3] = 'e';
    m_szLicenseText[4] = 'n';
    m_szLicenseText[5] = 's';
    m_szLicenseText[6] = 'e';
    m_szLicenseText[7] = 'd';
    m_szLicenseText[8] = ' ';
    m_szLicenseText[9] = 'b';
    m_szLicenseText[10] = 'y';
    m_szLicenseText[11] = ' ';
    m_szLicenseText[12] = 'N';
    m_szLicenseText[13] = 'i';
    m_szLicenseText[14] = 'n';
    m_szLicenseText[15] = 't';
    m_szLicenseText[16] = 'e';
    m_szLicenseText[17] = 'n';
    m_szLicenseText[18] = 'd';
    m_szLicenseText[19] = 'o';
    m_szLicenseText[20] = 0;
    m_fAlpha = 0.0f;
#else
    OwnerSetNextState(TheSimsStateMachine::kStateMemCardCheck, 0.0f);
#endif
}

void TheSimsNGCLicenseState::Shutdown()
{
    StateMachineState::Shutdown();
    SAFE_DEL_REF(m_pFont);
}

void TheSimsNGCLicenseState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (GetStateMachine()->GetTimeInState() < kLicenseDisplayTime)
    {
        if (m_fAlpha < 1.0f)
        {
            m_fAlpha += kLicenseFadeRate * GetStateMachine()->GetFrameDeltaTime();
        }
    }
    else if (m_fAlpha > 0.0f)
    {
        m_fAlpha -= kLicenseFadeRate * GetStateMachine()->GetFrameDeltaTime();
    }
    else
    {
        m_fAlpha = 0.0f;
        if (GetStateMachine()->GetTimeInState() > kLicenseEndTime)
        {
            OwnerSetNextState(TheSimsStateMachine::kStateMemCardCheck, 0.0f);
        }
    }
}

void TheSimsNGCLicenseState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), _BLACK, 0.0f);

    m_pFont->Select(prc);
    m_pFont->SetSize(24.0f, 1.0f, true);
    m_pFont->SetColor(EVec4(1.0f, 1.0f, 1.0f, 1.0f));
    m_pFont->Draw(prc, m_szLicenseText, EVec2(0.5f, 0.4f), E_FAX_CENTER, E_FAY_CENTER, NULL, NULL, E_MATTYPE_APPLYCHAR,
                  NULL, true);

    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f - m_fAlpha),
              0.0f);
}

TheSimsNGCHealthWarningState::TheSimsNGCHealthWarningState()
    : StateMachineState(TheSimsStateMachine::kStateNGCHealthWarning, -1)
    , m_pLogoWrapper(NULL)
    , m_pLogoPane(NULL)
    , m_shaderIdScreenA(0)
    , m_shaderIdScreenB(0)
{
}

void TheSimsNGCHealthWarningState::Startup()
{
    StateMachineState::Startup();
#if !defined(EA_PLATFORM_REVOLUTION)
    OwnerSetNextState(TheSimsStateMachine::kStateMemCardCheck, 0.0f);
#endif

    m_pLogoWrapper = new Wrapper("");
    m_pLogoWrapper->WrapperStartup(NULL);

    if (_globals.m_pFont != NULL)
    {
        Wrapper::SetDefaultFont(_globals.m_pFont);
    }
    else
    {
        Wrapper::SetDefaultFont(_fontman.AddRef(_globals.GetGameFontID(), NULL, 0));
    }

    m_pLogoPane = new BackgroundPane(0, 1, 0, 1);
    m_pLogoWrapper->AddPane(m_pLogoPane);

#if defined(EA_PLATFORM_REVOLUTION)
    int osLanguage = SCGetLanguage();
    switch (osLanguage)
    {
        default:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_english : kShader_strapa_608x456_english;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_english : kShader_strapb_608x456_english;
            break;
        case SC_LANG_FR:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_french : kShader_strapa_608x456_french;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_french : kShader_strapb_608x456_french;
            break;
        case SC_LANG_DE:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_german : kShader_strapa_608x456_german;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_german : kShader_strapb_608x456_german;
            break;
        case SC_LANG_IT:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_italian : kShader_strapa_608x456_italian;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_italian : kShader_strapb_608x456_italian;
            break;
        case SC_LANG_SP:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_spanish_eu : kShader_strapa_608x456_spanish_eu;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_spanish_eu : kShader_strapb_608x456_spanish_eu;
            break;
        case SC_LANG_NL:
            m_shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_dutch : kShader_strapa_608x456_dutch;
            m_shaderIdScreenB =
                _pGfx->GetWiiWideScreen() ? kShader_strapb_16_9_832x456_dutch : kShader_strapb_608x456_dutch;
            break;
    }

    m_pLogoPane->SetBackgroundShader(m_shaderIdScreenA);
#endif
}

void TheSimsNGCHealthWarningState::Shutdown()
{
    StateMachineState::Shutdown();
    m_pLogoWrapper->WrapperShutdown();
    SAFE_DELETE(m_pLogoWrapper);
    m_pLogoPane = NULL;
}

void TheSimsNGCHealthWarningState::Reset()
{
    StateMachineState::Reset();
    m_pLogoWrapper->WrapperReset();
    m_pLogoPane->EnableDraw();
    m_fader.FadeActivate();
    m_pLogoPane->SetAlpha(1.0f);
}

void TheSimsNGCHealthWarningState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    m_fader.FadeUpdate(fDeltaSeconds);

    if (m_fader.IsFadingIn() || m_fader.IsFadingOut())
    {
        m_pLogoPane->SetAlpha(m_fader.GetFadeOpacity());
    }
    else if (m_fader.IsFadedOut())
    {
#if !defined(EA_PLATFORM_REVOLUTION)
        OwnerSetNextState(TheSimsStateMachine::kStateNGCLicense, 0.0f);
#elif defined(E_LOCALIZATION)
        OwnerSetNextState(TheSimsStateMachine::kStateChooseLanguage, 0.0f);
#else
        OwnerSetNextState(TheSimsStateMachine::kStateWiiNunchuckRequired, 0.0f);
#endif
    }
    else if (GetStateMachine()->GetTimeInState() >= kWarningMinDisplayTime &&
             _pCtrlMan->GetPlayerController()->GetBtnDownAny(E_BTN_BUTTONS_MASK, 0))
    {
        m_fader.FadeOut(kWarningFadeTime);
    }
    else if (GetStateMachine()->GetTimeInState() >= kWarningMaxDisplayTime)
    {
        m_fader.FadeOut(kWarningFadeTime);
    }
    else
    {
        unsigned int wristStrapScreenAnimStep = GetStateMachine()->GetTimeInState() / kWristStrapStepTime;
        switch (wristStrapScreenAnimStep)
        {
            case 0:
            case 2:
                m_pLogoPane->ReleaseBackgroundShader();
                m_pLogoPane->SetBackgroundShader(m_shaderIdScreenA);
                break;
            case kWristStrapStepScreenB:
            default:
                m_pLogoPane->ReleaseBackgroundShader();
                m_pLogoPane->SetBackgroundShader(m_shaderIdScreenB);
                break;
        }
    }
}

void TheSimsNGCHealthWarningState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    m_pLogoWrapper->WrapperDraw(prc);
}

#if defined(EA_PLATFORM_REVOLUTION)
TheSimsWiiNunchuckRequiredState::TheSimsWiiNunchuckRequiredState()
    : StateMachineState(TheSimsStateMachine::kStateWiiNunchuckRequired, -1), m_pLogoWrapper(NULL), m_pLogoPane(NULL)
{
}

void TheSimsWiiNunchuckRequiredState::Startup()
{
    StateMachineState::Startup();
    TRCStateMachine::Monitor(true, 0);
    m_pLogoWrapper = new Wrapper("");
    m_pLogoWrapper->WrapperStartup(NULL);

    if (_globals.m_pFont != NULL)
    {
        Wrapper::SetDefaultFont(_globals.m_pFont);
    }
    else
    {
        Wrapper::SetDefaultFont(_fontman.AddRef(_globals.GetGameFontID(), NULL, 0));
    }

    m_pLogoPane = new BackgroundPane(0, 1, 0, 1);
    m_pLogoWrapper->AddPane(m_pLogoPane);

#ifdef E_LOCALIZATION
    unsigned int shaderId;
    int menuSelectedLanguage = _quickdataman.GetCurrentLanguage();
    switch (menuSelectedLanguage)
    {
        case kLanguageDutch:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_dutch_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_dutch;
            }
            break;
        case kLanguageEnglish:
        case kLanguageGreek:
        default:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_uk_english_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_uk_english;
            }
            break;
        case kLanguageFrench:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_french_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_french;
            }
            break;
        case kLanguageGerman:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_german_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_german;
            }
            break;
        case kLanguageItalian:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_italian_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_italian;
            }
            break;
        case kLanguagePortuguese:
            if (_pGfx->GetWiiWideScreen())
            {
                shaderId = kShader_wii_nunchuck_required_portuguese_w;
            }
            else
            {
                shaderId = kShader_wii_nunchuck_required_portuguese;
            }
            break;
        case kLanguageSpanish:
            shaderId = _pGfx->GetWiiWideScreen() ? kShader_wii_nunchuck_required_spanish_w :
                                                   kShader_wii_nunchuck_required_spanish;
            break;
    }
#else
    unsigned int shaderId = _pGfx->GetWiiWideScreen() ? kShader_wii_nunchuck_required_us_english_w :
                                                        kShader_wii_nunchuck_required_us_english;
#endif

    m_pLogoPane->SetBackgroundShader(shaderId);
}

void TheSimsWiiNunchuckRequiredState::Shutdown()
{
    StateMachineState::Shutdown();
    m_pLogoWrapper->WrapperShutdown();
    SAFE_DELETE(m_pLogoWrapper);
    m_pLogoPane = NULL;
}

void TheSimsWiiNunchuckRequiredState::Reset()
{
    StateMachineState::Reset();
    m_pLogoWrapper->WrapperReset();
    m_pLogoPane->EnableDraw();
    m_fader.FadeActivate();
    m_pLogoPane->SetAlpha(1.0f);
}

void TheSimsWiiNunchuckRequiredState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    m_fader.FadeUpdate(fDeltaSeconds);

    if (m_fader.IsFadingIn() || m_fader.IsFadingOut())
    {
        m_pLogoPane->SetAlpha(m_fader.GetFadeOpacity());
    }
    else if (m_fader.IsFadedOut())
    {
        OwnerSetNextState(TheSimsStateMachine::kStateMemCardCheck, 0.0f);
    }
    else
    {
        TRCStateMachine* pTRCStateMachine =
            (TRCStateMachine*)StateMachineManager::GetManager()->FindMachineById('TRCS');
        pTRCStateMachine->DisableNotification(PAD_DATA_TYPE_CORE, 0);
        pTRCStateMachine->DisableNotification(PAD_DATA_TYPE_NUNCHUK, 0);

        StateMachine* pSM = GetStateMachine();
        bool bClassic = pTRCStateMachine != NULL && pTRCStateMachine->GetPadType() == 1;
        bool bScreenTimeout = pSM->GetTimeInState() >= kWarningMaxDisplayTime;
        bool bPressed = pSM->GetTimeInState() >= kWarningMinDisplayTime &&
                        _pCtrlMan->GetPlayerController()->GetBtnDownAny(E_BTN_BUTTONS_MASK, 0);
        if (bClassic && (bScreenTimeout || bPressed))
        {
            pTRCStateMachine->Reset();
            pTRCStateMachine->EnableNotification(PAD_DATA_TYPE_CORE, 0);
            pTRCStateMachine->EnableNotification(PAD_DATA_TYPE_NUNCHUK, 0);
            TRCStateMachine::Monitor(false, 0);
            m_fader.FadeOut(kWarningFadeTime);
        }
    }
}

void TheSimsWiiNunchuckRequiredState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    m_pLogoWrapper->WrapperDraw(prc);
}
#endif

TheSimsEAMovieState::TheSimsEAMovieState()
    : StateMachineState(TheSimsStateMachine::kStateEAMovie, -1), m_aptDisabled(false)
{
}

void TheSimsEAMovieState::Startup()
{
    StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
#endif
    _pActualAudio->SetMusicVolume(1.0f);

    if (_globals.Cheats.m_configSkipStartupMovies || _globals.Cheats.m_configSkipMaxisLogo)
    {
        OwnerSetNextState(TheSimsStateMachine::kStateMaxisLogo, 0.0f);
    }
    else
    {
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        m_aptDisabled = false;
        if (_gd.m_pEALTarget == NULL)
        {
            _gd.m_pEALTarget = new EALTarget();
        }
    }

    _gd.SetBlackGraphicsBackgroundColor();
}

void TheSimsEAMovieState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (_gd.m_pEALTarget->IsDone())
    {
        OwnerSetNextState(TheSimsStateMachine::kStateMaxisLogo, 0.0f);
    }
}

void TheSimsEAMovieState::Draw(ERC* prc) { StateMachineState::Draw(prc); }

void TheSimsEAMovieState::Shutdown()
{
    if (m_aptDisabled)
    {
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        m_aptDisabled = false;
    }
    SAFE_DELETE(_gd.m_pEALTarget);
    StateMachineState::Shutdown();
    _gd.SetUglyGraphicsBackgroundColor();
}

TheSimsMemCardCheckState::TheSimsMemCardCheckState() : StateMachineState(TheSimsStateMachine::kStateMemCardCheck, -1)
{
#if defined(EA_PLATFORM_PS2)
    m_pBootTarget = NULL;
#endif
}

void TheSimsMemCardCheckState::Startup()
{
    StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
#else
    _pCtrlMan->MapPlayerToController(0);
#endif

    _globals.SetUIDrawEnable(true);
    _globals.SetUIUpdateEnable(true);
    _globals._pAptViewer->AllowControllerReading(true);
#if !defined(EA_PLATFORM_PS2)
    OwnerSetNextState(TheSimsStateMachine::kStateEAMovie, 0.0f);
#endif
}

void TheSimsMemCardCheckState::Shutdown()
{
#if defined(EA_PLATFORM_PS2)
    SAFE_DELETE(m_pBootTarget);
#endif
    StateMachineState::Shutdown();
}

void TheSimsMemCardCheckState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
#if defined(EA_PLATFORM_PS2)
    if (m_pBootTarget == NULL)
    {
        if (G2DTarget::m_bInitComplete && _globals.m_pG2DTarget != NULL)
        {
            m_pBootTarget = new BootTarget();
        }
    }
    else if (m_pBootTarget->IsFinished())
    {
        OwnerSetNextState(TheSimsStateMachine::kStateEAMovie, 0.0f);
    }
#endif
}

void TheSimsMemCardCheckState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    E_ASSERT(_globals.m_pWhiteShader);
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), _BLACK, 0.0f);
}

TheSimsMaxisLogoState::TheSimsMaxisLogoState()
    : StateMachineState(TheSimsStateMachine::kStateMaxisLogo, -1), m_pLogoWrapper(NULL), m_pLogoPane(NULL)
{
}

void TheSimsMaxisLogoState::Startup()
{
    StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
#endif
    m_pLogoWrapper = new Wrapper("");
    m_pLogoWrapper->WrapperStartup(NULL);

    if (_globals.m_pFont != NULL)
    {
        Wrapper::SetDefaultFont(_globals.m_pFont);
    }
    else
    {
        Wrapper::SetDefaultFont(_fontman.AddRef(_globals.GetGameFontID(), NULL, 0));
    }

    m_pLogoPane = new BackgroundPane(0, 1, 0, 1);
    m_pLogoWrapper->AddPane(m_pLogoPane);
    m_pLogoPane->SetBackgroundShader(kShader_maxis_logo_black_clean);
    OwnerSetNextState(TheSimsStateMachine::kStateSimsIntroMovie, 0.0f);
}

void TheSimsMaxisLogoState::Shutdown()
{
    StateMachineState::Shutdown();
    m_pLogoWrapper->WrapperShutdown();
    SAFE_DELETE(m_pLogoWrapper);
    m_pLogoPane = NULL;
}

void TheSimsMaxisLogoState::Reset()
{
    StateMachineState::Reset();
    m_pLogoWrapper->WrapperReset();
    m_pLogoPane->EnableDraw();

    m_pLogoPane->SetTextItemText(0, _globals.GetNewUIString("maxis_logo_brand", NULL));
    m_pLogoPane->SetTextItemFontSize(0, 12.0f);
    m_pLogoPane->SetTextItemStyle(0, kWhiteWithDropShadow);
    EVec2 v(0.5f, 0.88f);
    m_pLogoPane->SetTextItemPos(0, v);

    m_fader.FadeActivate();
    m_fader.FadeIn(kMaxisLogoFadeTime);
    m_pLogoPane->SetAlpha(0.0f);
}

void TheSimsMaxisLogoState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (_globals.Cheats.m_configSkipMaxisLogo)
    {
        OwnerSetNextState(TheSimsStateMachine::kStateSimsIntroMovie, 0.0f);
        return;
    }

    m_fader.FadeUpdate(fDeltaSeconds);
    if (m_fader.IsFadingIn() || m_fader.IsFadingOut())
    {
        m_pLogoPane->SetAlpha(m_fader.GetFadeOpacity());
    }
    else if (m_fader.IsFadedOut())
    {
        OwnerSetNextState(TheSimsStateMachine::kStateSimsIntroMovie, 0.0f);
    }
    else if (GetStateMachine()->GetTimeInState() >= kMaxisLogoDisplayTime)
    {
        m_fader.FadeOut(kMaxisLogoFadeTime);
    }
}

void TheSimsMaxisLogoState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(0.0f, 0.0f, 0.0f, 1.0f), 0.0f);
    m_pLogoWrapper->WrapperDraw(prc);
}

TheSimsSimsIntroMovieState::TheSimsSimsIntroMovieState()
    : StateMachineState(TheSimsStateMachine::kStateSimsIntroMovie, -1), m_aptDisabled(false)
{
}

void TheSimsSimsIntroMovieState::Startup()
{
    StateMachineState::Startup();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
#endif
    OwnerSetNextState(TheSimsStateMachine::kStateStartScreen, 0.0f);
    m_bFadeOut = false;
    _gd.SetBlackGraphicsBackgroundColor();
}

void TheSimsSimsIntroMovieState::Shutdown()
{
    if (m_aptDisabled)
    {
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        m_aptDisabled = false;
    }
    StateMachineState::Shutdown();
    _gd.SetUglyGraphicsBackgroundColor();
}

void TheSimsSimsIntroMovieState::Update(float fDeltaSeconds)
{
    static int frames;

    StateMachineState::Update(fDeltaSeconds);
#if defined(EA_PLATFORM_REVOLUTION)
    frames++;
    if (_pCtrlMan->GetCmdPressedAllCtrl(ECTRL_CMD_START_GAME, NULL, EController::kIgnoreFilters) &&
        frames > kIntroMovieIgnoreInputFrames)
    {
        m_bFadeOut = true;
    }
#else
    if (_pCtrlMan->GetController(0)->GetCmdPressed(ECTRL_CMD_JUST_START, EController::kIgnoreFilters))
    {
        m_bFadeOut = true;
    }
#endif

    if (m_bFadeOut && _pActualAudio->AdjustMusicVolume(0.05f))
    {
        _app.StopMovie();
    }

    if (!_app.IsMovieStarting() && !_app.IsMoviePlaying())
    {
        OwnerSetNextState(TheSimsStateMachine::kStateStartScreen, 0.0f);
    }
}

enum EnterMainMenuStage
{
    kEnterMainMenuStart = 0,
    kEnterMainMenuLoadSamples = 1,
    kEnterMainMenuWaitForGlobals = 2,
    kEnterMainMenuSetDefaults = 3,
    kEnterMainMenuApplyOptions = 4,
    kEnterMainMenuWaitForDataset = 5,
    kEnterMainMenuFinish = 6
};

void TheSimsEnterMainMenuState::Reset()
{
    StateMachineState::Reset();
    if (_globals.m_pVibrate != NULL)
    {
        _globals.m_pVibrate->StopAllVibration();
    }
    SetStage(kEnterMainMenuStart);
    _gd.StageInitTiming(NULL, kEnterMainMenuFinish + 1);
    _gd.SetAuthorMode(false);
    _gd.m_bLoadDefaultNeighborhood = false;
}

void TheSimsEnterMainMenuState::Shutdown() { StateMachineState::Shutdown(); }

static void BGExec_SetDefaults()
{
    _globals.SetDefaults();
    _bg.End();
}

static void BGCall_SetDefaults()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_SetDefaults);
}

TheSimsEnterMainMenuState::TheSimsEnterMainMenuState()
    : StateMachineState(TheSimsStateMachine::kStateEnterMainMenu, -1)
    , m_bGlobalsDatasetLoaded(false)
    , m_nMainMenuDatasetID(0)
{
}

void TheSimsEnterMainMenuState::Startup()
{
    StateMachineState::Startup();
    _pResLoader->FreeUnreferencedResources();

    if (_globals.Cheats.m_bUseAlternateMainMenu)
    {
        Snprintf(m_szMainMenuDatasetName, sizeof(m_szMainMenuDatasetName), "mainmenualt");
    }
    else
    {
        Snprintf(m_szMainMenuDatasetName, sizeof(m_szMainMenuDatasetName), "mainmenu");
    }

    m_nMainMenuDatasetID = EResourceManager::CalcId(m_szMainMenuDatasetName, true);
    if (_datasetman.IsValid(m_nMainMenuDatasetID))
    {
        _datasetman.AddRefAsyncIfNotLoaded(m_szMainMenuDatasetName);
    }
    else
    {
        m_nMainMenuDatasetID = 0;
    }
}

void TheSimsEnterMainMenuState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    bool bDone = false;
    QTimer lqtimer;
    int iOldStage = GetStage();
    _gd.StageStartFrame();

    switch (iOldStage)
    {
        case kEnterMainMenuStart:
            NextStage(1);
        case kEnterMainMenuLoadSamples:
            _pAudiosampleman->AddRefAsync(kSample_ui_browse);
            _pAudiosampleman->AddRefAsync(kSample_ui_select);
            _pAudiosampleman->AddRefAsync(kSample_ui_back);
            _pAudiosampleman->AddRefAsync(kSample_ui_browse_kbd);
            _pAudiosampleman->AddRefAsync(kSample_ui_speed_1_to_0);
            _pAudiosampleman->AddRefAsync(kSample_ui_cancel);
            _pAudiosampleman->AddRefAsync(kSample_ui_pda_rotate);
            _pAudiosampleman->AddRefAsync(kSample_ui_warning_dialog);
            _pAudiosampleman->AddRefAsync(kSample_ui_open);
            _pAudiosampleman->AddRefAsync(kSample_ui_close);

            if (_datasetman.GetRef(kDataset_globals) == NULL)
            {
                _datasetman.AddRefAsync(kDataset_globals);
                NextStage(1);
            }
            else if (Globs::pFixedWorld == NULL)
            {
                NextStage(1);
            }
            else
            {
                NextStage(kEnterMainMenuApplyOptions - kEnterMainMenuLoadSamples);
            }
            break;

        case kEnterMainMenuWaitForGlobals:
            if (_datasetman.GetRef(kDataset_globals) == NULL)
            {
                break;
            }
#if defined(EA_PLATFORM_REVOLUTION)
            _globals.m_bCacheDataset = false;
#endif
            NextStage(1);
        case kEnterMainMenuSetDefaults:
            if (BGCall_IsComplete())
            {
                BGCall_SetDefaults();
                NextStage(1);
            }
            break;
        case kEnterMainMenuApplyOptions:
            if (BGCall_IsComplete())
            {
                if (_globals.Cheats.m_audioEnableSound)
                {
                    GetSoundPlayer()->SetOldFXVolume(_globals.m_pOptionsRecon->m_nSFXVolume);
                }
                _pGfx->DisplayTiming(_globals.Cheats.m_debugDisplayPerformanceMetrics, EVec2(0.05f));
                NextStage(1);
            }
            break;
        case kEnterMainMenuWaitForDataset:
            if (m_nMainMenuDatasetID != 0)
            {
                if (_datasetman.GetRef(m_nMainMenuDatasetID) == NULL)
                {
                    break;
                }
                _datasetman.DelRef(m_nMainMenuDatasetID, EResourceManager::ENABLE_CACHING);
            }
            NextStage(1);
        case kEnterMainMenuFinish:
            OwnerSetNextState(TheSimsStateMachine::kStateMainMenu, 0.0f);
            bDone = true;
            NextStage(1);
            break;
        default:
            return;
    }

    if (_gd.CopyrightIsFadedIn() && !_gd.CopyrightIsFadedOut() && !_gd.CopyrightIsFadeOut() &&
        _gd.CopyrightUpLongEnough())
    {
        _gd.CopyrightFadeOut();
    }

    _gd.StageEndFrame("TheSimsEnterMainMenuState::Update()", iOldStage, GetStage());
    if (bDone)
    {
        if (!m_bGlobalsDatasetLoaded)
        {
            _gd.StageEnd("TheSimsEnterMainMenuState::Update()", "Startup", false);
        }
        else
        {
            _gd.StageEnd("TheSimsEnterMainMenuState::Update()", "Restart", false);
        }
        m_bGlobalsDatasetLoaded = true;
        GetSoundPlayer()->SetGameMode(snd::kFrontEnd);
    }
}

void TheSimsEnterMainMenuState::Draw(ERC* prc) { StateMachineState::Draw(prc); }

void TheSimsEnterMainMenuState::DrawTopmost(ERC* prc) { StateMachineState::DrawTopmost(prc); }

void TheSimsMainMenuState::Startup()
{
    g_hddThread.SetPriorityHigh();
    _globals.ClearPlayerCheats();
    StateMachineState::Startup();
}

void TheSimsMainMenuState::Shutdown()
{
    StateMachineState::Shutdown();
#if defined(EA_PLATFORM_REVOLUTION)
    _globals._pAptViewer->SetUnmappedControllerRead(-1);
#endif
    SAFE_DELETE(_gd.m_pMMUTarget);
}

void TheSimsMainMenuState::Reset()
{
    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        _gd.GamePlayReset();
    }

    _gd.m_bQuittingToMainMenu = false;
    StateMachineState::Reset();
    _pCtrlMan->UnmapPlayer();
    _globals._pAptViewer->SetUseButtonFilters(false);
    _gpAptViewer->AllowControllerReading(true);
#if defined(EA_PLATFORM_REVOLUTION)
    _globals.SetListenFlag(false);
    _globals._pAptViewer->SetUnmappedControllerRead(0);
#else
    _pCtrlMan->MapPlayerToController(0);
#endif
    _globals.m_pVibrate->StopAllVibration();
    _gd.SetGameState(GameData::kGameState_MainMenu);

    if (_globals.m_bKeepCurrentNGHLoaded)
    {
        return;
    }

    if (GetNghResFile() != NULL)
    {
        GetNghResFile()->reset();
    }
    if (_gd.m_pMMUTarget == NULL)
    {
        _gd.m_pMMUTarget = new MMUTarget();
    }

#if !defined(EA_PLATFORM_REVOLUTION)
    _gd.m_bIgnoreSecondController = false;
#endif
    _globals.SetUIDrawEnable(true);
    _globals.SetUIUpdateEnable(true);
    LoadingScreenStateMachine::LoadFinishing();
}

void TheSimsMainMenuState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (_gd.CopyrightIsFadedIn() && !_gd.CopyrightIsFadedOut() && !_gd.CopyrightIsFadeOut() &&
        _gd.CopyrightUpLongEnough())
    {
        _gd.CopyrightFadeOut();
    }

    if (_gd.m_bMUQuitBackToMainMenu)
    {
        _gd.m_bMUQuitBackToMainMenu = false;
    }

    int iRetVal = GetStateMachine()->GetReturnVal();
    if (iRetVal != kReturnNone)
    {
        GetStateMachine()->ResetReturnVal();
        if (iRetVal == kReturnFailed)
        {
            Reset();
            return;
        }

        if (!_globals.m_bKeepCurrentNGHLoaded)
        {
            _gd.GamePlayShutdown();
        }
        else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_PAUSE_MENU_NEIGHBORHOOD)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_NEIGHBORHOOD);
            return;
        }
        OwnerSetNextState(TheSimsStateMachine::kStateEnterMainMenu, 0.0f);
        return;
    }

    if (!StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MAINMENU)
    {
        StateMachineFlow::AcceptFlowRequest();
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET)
    {
        StateMachineFlow::AcceptFlowRequest();
        int nFamilyNum = -1;
        if (GetNeighborhood() != NULL)
        {
            nFamilyNum = GetNeighborhood()->GetNextUnusedFamilyNum();
        }
        if (nFamilyNum > 0)
        {
            _gd.SetSelectedFamily(nFamilyNum);
        }

        if (_gd.m_pM2MTarget == NULL)
        {
            UIDB::UIDBSetInt("PlayerNumber", 0);
            _gd.m_pM2MTarget = new M2MTarget();
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_ACCEPTED)
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_cas);
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            StateMachineFlow::AcceptFlowRequest();
            LeavingMainMenuCleanup();
            OwnerCallState(TheSimsStateMachine::kStatePreGame);
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_CANCELED)
    {
        StateMachineFlow::AcceptFlowRequest();
        SAFE_DELETE(_gd.m_pM2MTarget);
        _gd.m_pMMUTarget->OnStartGameComplete(false);
    }
#endif
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_ACCEPTED)
    {
        StateMachineFlow::AcceptFlowRequest();
        SAFE_DELETE(_gd.m_pM2MTarget);
        _gd.m_pMMUTarget->OnStartGameComplete(true);
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_CANCELED)
    {
        StateMachineFlow::AcceptFlowRequest();
        SAFE_DELETE(_gd.m_pM2MTarget);
        _gd.m_pMMUTarget->OnStartGameComplete(false);
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_HUD)
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_cas);
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pMMUTarget);
            OwnerCallState(TheSimsStateMachine::kStateUrbzModeNewGame);
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_NEIGHBORHOOD)
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_pregame);
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            StateMachineFlow::AcceptFlowRequest();
            LeavingMainMenuCleanup();
            OwnerCallState(TheSimsStateMachine::kStateNeighborhood);
        }
    }
    else if (StateMachineFlow::GetFlowRequest() == StateMachineFlow::GAMESTATE_PREGAME)
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_pregame);
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            StateMachineFlow::AcceptFlowRequest();
            LeavingMainMenuCleanup();
            OwnerCallState(TheSimsStateMachine::kStatePreGame);
        }
    }
}

void TheSimsMainMenuState::LeavingMainMenuCleanup() const
{
    SAFE_DELETE(_gd.m_pMMUTarget);
    SAFE_DELETE(_gd.m_pM2MTarget);
}

void TheSimsMainMenuState::Draw(ERC* prc) { StateMachineState::Draw(prc); }

#ifdef E_LOCALIZATION
void TheSimsChooseLanguageState::Startup()
{
    StateMachineState::Startup();
    _gd.SetUglyGraphicsBackgroundColor();
    _globals._pAptViewer->AllowControllerReading(false);
    m_pLanguageSel = new LanguageSel();
    if (m_pLanguageSel)
    {
        m_pLanguageSel->Startup();
    }
}

void TheSimsChooseLanguageState::Shutdown()
{
    StateMachineState::Shutdown();
    if (m_pLanguageSel)
    {
        m_pLanguageSel->Shutdown();
        SAFE_DELETE(m_pLanguageSel);
    }
}

void TheSimsChooseLanguageState::Reset()
{
    StateMachineState::Reset();
    if (m_pLanguageSel)
    {
        m_pLanguageSel->Reset();
    }
}

void TheSimsChooseLanguageState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (!m_pLanguageSel)
    {
        return;
    }

    m_pLanguageSel->Update();
    if (m_pLanguageSel->IsDone())
    {
        UIButtonImages::LocalizeXBoxImages();
        UIButtonImages::LocalizePS2Images();
#if !defined(EA_PLATFORM_REVOLUTION)
        OwnerSetNextState(TheSimsStateMachine::kStateNGCHealthWarning, 0.0f);
#else
        OwnerSetNextState(TheSimsStateMachine::kStateWiiNunchuckRequired, 0.0f);
#endif
    }
}

void TheSimsChooseLanguageState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    if (m_pLanguageSel)
    {
        m_pLanguageSel->Draw(prc);
    }
}
#endif

void TheSimsStateMachine::Startup()
{
    StateMachine::Startup();
    AddState(new TheSimsNGCHealthWarningState());
#if defined(EA_PLATFORM_REVOLUTION)
    AddState(new TheSimsWiiNunchuckRequiredState());
#endif
    AddState(new TheSimsNGCLicenseState());
    AddState(new TheSimsMemCardCheckState());
    AddState(new TheSimsEAMovieState());
    AddState(new TheSimsMaxisLogoState());
    AddState(new TheSimsSimsIntroMovieState());
    AddState(new TheSimsStartScreenStateMachine(kStateStartScreen, 'STRT'));
    AddState(new TheSimsEnterMainMenuState());
    AddState(new TheSimsMainMenuState(kStateMainMenu));
    AddState(new PreGameState(kStatePreGame));
    AddState(new PreGameSetupState(kStatePreGameSetup));
    AddState(new NeighborhoodState(kStateNeighborhood));
    AddState(new PreGameCreateAFamilyState(kStatePreGameCreateAFamily));
    AddState(new InLevelStoryState(kStateInLevelStory));
    AddState(new UrbzModeNewGameState(kStateUrbzModeNewGame));
    AddState(new LiveModeInitState(kStateLiveModeInit));
    AddState(new LiveModeChangeHouseStateMachine(kStateLiveModeChangeHouse, 'CHNG'));
    AddState(new InLevelCreateASimState(kStateInLevelCreateASim));
#ifdef E_LOCALIZATION
    AddState(new TheSimsChooseLanguageState(kStateChooseLanguage));
#endif

    EGlobal::SetupSubstitutionStrings();
    _globals.SetListenFlag(false);
#if defined(E_LOCALIZATION) && !defined(EA_PLATFORM_REVOLUTION)
    SetNextState(kStateChooseLanguage, 0.0f);
#else
    SetNextState(kStateNGCHealthWarning, 0.0f);
#endif
}

void TheSimsStateMachine::Shutdown()
{
    StateMachineFlow::Shutdown();
    SAFE_DELETE(_gd.m_pMMUTarget);
}

void TheSimsStateMachine::Update(float fDeltaSeconds)
{
    bool pre = _gd.SystemPreUpdate();
    if (pre)
    {
        StateMachineFlow::Update(fDeltaSeconds);
    }
}

void TheSimsStateMachine::Draw(ERC* prc)
{
    if (_gd.SystemPreDraw(prc))
    {
        _gd.m_bPreDrawStatus = true;
        StateMachineFlow::Draw(prc);
    }
    else
    {
        _gd.m_bPreDrawStatus = false;
    }
    _gd.SystemPostDraw(prc);
}

DummyMode::DummyMode() { m_state = EGameStateId(EGameStateId::kDummyMode); }

DummyMode::~DummyMode() {}

void DummyMode::Init(int) {}

void DummyMode::Reset(int) {}

void DummyMode::Update() {}

void DummyMode::Draw(ERC*) {}
