#include "target/game/ui/targets/o2ttarget.h"
#include "target/game/appmain.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/targets/msstarget.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/m2mtarget.h"

O2TTarget* O2TTarget::m_pSingletonPtr = NULL;
signed char O2TTarget::m_CurrentSFXVolume = 0;
signed char O2TTarget::m_CurrentMusicVolume = 0;
signed char O2TTarget::m_CurrentAmbientVolume = 0;
signed char O2TTarget::m_CurrentVoiceVolume = 0;
bool O2TTarget::m_bRumbleOn = false;
bool O2TTarget::m_bCameraRotateDC = false;
bool O2TTarget::m_bCameraRotate = false;
bool O2TTarget::m_bFreeWill = false;
bool O2TTarget::m_bFreeWillClassic = false;
signed char O2TTarget::m_DelayInitiateFreeWill = 10;
static const char* const O2T_Close_Screen = "O2T_Close_Screen";
static const char* const O2T_Get_Cam_Rot_DC = "O2T_Get_Cam_Rot_DC";
static const char* const O2T_invert_cam_rot = "O2T_invert_cam_rot";
static const char* const O2T_Vibrate = "O2T_Vibrate";
static const char* const O2T_Free_Will = "O2T_Free_Will";
static const char* const O2T_Classic_Free_Will = "O2T_Classic_Free_Will";
static const char* const O2T_sfx_vol = "O2T_sfx_vol";
static const char* const O2T_sfx_step = "O2T_sfx_step";
static const char* const O2T_music_vol = "O2T_music_vol";
static const char* const O2T_music_step = "O2T_music_step";
static const char* const O2T_screen_x = "O2T_screen_x";
static const char* const O2T_screen_x_step = "O2T_screen_x_step";
static const char* const O2T_screen_y = "O2T_screen_y";
static const char* const O2T_screen_y_step = "O2T_screen_y_step";
static const char* const O2T_Change_Main_State = "O2T_Change_Main_State";
static const char* const O2T_Invert_DC_Cam = "O2T_Invert_DC_Cam";
static const char* const O2T_Time_Delay = "O2T_Time_Delay";
static const char* const O2T_TabIcon0 = "O2T_TabIcon0";
static const char* const O2T_TabIcon1 = "O2T_TabIcon1";
static const char* const O2T_TabIcon2 = "O2T_TabIcon2";
static const char* const O2T_titleIcon = "O2T_titleIcon";
static const char* const O2T_TitleText = "O2T_TitleText";
static const char* const O2T_rgKey = "O2T_rgKey";
static const char* const O2T_rgOffSetX = "O2T_rgOffSetX";
static const char* const O2T_rgOffSetY = "O2T_rgOffSetY";
static const char* const O2T_Rollover = "O2T_Rollover";
static const char* const O2T_HoverTab = "O2T_HoverTab";
static const char* const O2T_rgSizeX = "O2T_rgSizeX";
static const char* const O2T_rgSizeY = "O2T_rgSizeY";
static const char* const O2T_Set_Wii_DPD_Zones = "O2T_Set_Wii_DPD_Zones";

#if defined(EA_PLATFORM_REVOLUTION)
static const unsigned int kCalibrationBarsShader = kShader_calib_bars_ngc_text;
static const unsigned int kCalibrationBrightnessShader = kShader_calib_bright_ngc_text;
#elif defined(EA_PLATFORM_PS2)
static const unsigned int kCalibrationBarsShader = kShader_calib_bars_ps2_text;
static const unsigned int kCalibrationBrightnessShader = kShader_calib_bright_ps2_text;
#endif

static const float kVolumeStep = 0.1f;
static const float kScreenAdjustStep = 0.02f;

O2TTarget::O2TTarget(int)
    : m_O2TLoaded(false)
    , m_CurrentTopLevelState(eStateO2TargetAudio)
    , m_PreviousTopLevelState(eStateO2TargetAudio)
    , m_bSaveActive(false)
    , m_SaveGameState(0)
    , m_OptionsSate(0)
    , m_CurrentGameState(0)
    , m_CurrentOptionsState(0)
    , m_bAttemptingToQuit(false)
    , m_bIsCancelling(false)
    , m_bDialogActive(false)
    , m_pMSSTarget(new MSSTarget)
    , m_bSelfDestruct(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(47, "o2tSel", NULL, "o2tDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_pSingletonPtr = this;

    UI_OBJECT_BASE_INIT(O2TTarget, "O2TTarget");
    InstallUpdate(UIUpdateTable::eLowPriority);

    InstallGetVariableCommand("O2T_exists");
    InstallGetVariableCommand(O2T_sfx_vol);
    InstallGetVariableCommand(O2T_sfx_step);
    InstallGetVariableCommand(O2T_music_vol);
    InstallGetVariableCommand(O2T_music_step);
    InstallGetVariableCommand(O2T_screen_x);
    InstallGetVariableCommand(O2T_screen_x_step);
    InstallGetVariableCommand(O2T_screen_y);
    InstallGetVariableCommand(O2T_screen_y_step);
    InstallGetVariableCommand(O2T_Free_Will);
    InstallGetVariableCommand(O2T_Classic_Free_Will);
    InstallGetVariableCommand(O2T_invert_cam_rot);
    InstallGetVariableCommand(O2T_Get_Cam_Rot_DC);
    InstallGetVariableCommand("O2T_CancelEnabled");
    InstallGetVariableCommand("O2T_ambience_step");
    InstallGetVariableCommand("O2T_ambience_vol");
    InstallGetVariableCommand("O2T_voice_step");
    InstallGetVariableCommand("O2T_voice_vol");
    InstallGetVariableCommand(O2T_Vibrate);
    InstallGetVariableCommand("O2T_Invert_CC_Cam");
    InstallGetVariableCommand(O2T_Invert_DC_Cam);
    InstallGetVariableCommand(O2T_Time_Delay);

    InstallSetVariableCommand(O2T_Change_Main_State);
    InstallSetVariableCommand(O2T_Close_Screen);
    InstallSetVariableCommand(O2T_sfx_vol);
    InstallSetVariableCommand(O2T_music_vol);
    InstallSetVariableCommand(O2T_screen_x);
    InstallSetVariableCommand(O2T_screen_y);
    InstallSetVariableCommand("O2T_CurrTab");
    InstallSetVariableCommand("O2T_TabsReady");
    InstallSetVariableCommand("O2T_ShowHelp");
    InstallSetVariableCommand("O2T_Invert_CC_Cam");
    InstallSetVariableCommand(O2T_Vibrate);
    InstallSetVariableCommand(O2T_Free_Will);
    InstallSetVariableCommand(O2T_Classic_Free_Will);
    InstallSetVariableCommand("O2T_voice_vol");
    InstallSetVariableCommand("O2T_ambience_vol");
    InstallSetVariableCommand(O2T_Invert_DC_Cam);
    InstallSetVariableCommand("O2T_ScreenWizard");
    InstallSetVariableCommand("O2T_ScreenWizardExit");
    InstallSetVariableCommand("O2T_Quit_Game");
    InstallSetVariableCommand("O2T_SettingsSave");
    InstallSetVariableCommand(O2T_Time_Delay);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand(O2T_rgKey);
    InstallSetVariableCommand(O2T_rgOffSetX);
    InstallSetVariableCommand(O2T_rgOffSetY);
    InstallSetVariableCommand(O2T_Rollover);
    InstallSetVariableCommand(O2T_HoverTab);
    InstallSetVariableCommand(O2T_rgSizeX);
    InstallSetVariableCommand(O2T_rgSizeY);
    InstallSetVariableCommand(O2T_Set_Wii_DPD_Zones);
#endif

    InstallGetLocalizableCommand("O2T_TabName");
    InstallGetLocalizableCommand("O2T_Vibrate_Text");
    InstallGetLocalizableCommand("O2T_Music_Vol_Text");
    InstallGetLocalizableCommand("O2T_Invert_DC_Cam_Text");
    InstallGetLocalizableCommand("O2T_Sound_FX_Vol_Text");
    InstallGetLocalizableCommand("O2T_Invert_CM_Cam_Text");
    InstallGetLocalizableCommand("O2T_Screen_Pos_Text");
    InstallGetLocalizableCommand("O2T_Free_Will_Text");
    InstallGetLocalizableCommand("O2T_Classic_Free_Will_Text");
    InstallGetLocalizableCommand(O2T_TitleText);

    Install2DObject(O2T_titleIcon, kShader_main_game_hi, 0);
    Install2DObject("O2T_ScreenWizard", kCalibrationBarsShader, 0);
    Install2DObject("O2T_ScreenWizard2", kCalibrationBrightnessShader, 0);

    InstallAudio("O2T_UI_BROWSE_KBD_SAMPLE", kSample_ui_browse_kbd);
    InstallAudio("O2T_UI_LEVEL_ADJUST_SAMPLE", kSample_ui_level_adjust);
    InstallAudio("O2T_UI_CANCEL_SAMPLE", kSample_ui_cancel);
    InstallAudio("O2T_UI_SELECT_SAMPLE", kSample_ui_select);
    InstallAudio("O2T_UI_BACK_SAMPLE", kSample_ui_back);
    InstallAudio("O2T_SndTabChanged", kSample_ui_panel_scroll);
    InstallAudio("O2T_SndError", kSample_ui_cancel);
    InstallAudio("O2T_OpenPanel", kSample_ui_open_sub);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_O2ETarget);
    RememberAudioOptions();
    RememberGameOptions();
    m_ControllerFilterID = pushAptButtonFilterALL("O2TTarget");

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }

    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "O2TTarget::O2TTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#else
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "O2TTarget::O2TTarget");
#endif
}

O2TTarget::~O2TTarget()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }

    m_pSingletonPtr = NULL;
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_O2ETarget);
    UIObjectBaseClean();
    SAFE_DELETE(m_pMSSTarget);

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }

    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "O2TTarget::~O2TTarget");
    }
#else
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "O2TTarget::~O2TTarget");
#endif
}

#if defined(EA_PLATFORM_REVOLUTION)
void O2TTarget::Update()
{
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
}
#endif

void O2TTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(O2T_Change_Main_State, szCommand) == 0)
    {
        SetTopLevelState(szCommand, szParams);
    }
    else if (strcmp("O2T_ScreenWizard", szCommand) == 0)
    {
        StartScreenWizard(szCommand, szParams);
    }
    else if (strcmp("O2T_ScreenWizardExit", szCommand) == 0)
    {
        ExitScreenWizard(szCommand, szParams);
    }
    else if (strcmp("O2T_Quit_Game", szCommand) == 0)
    {
        if (!m_bIsCancelling && !m_HelpDialog.m_enabled && !_globals.m_pG2DTarget->IsG2DActive() &&
            !_globals.m_pG2DTarget->IsG2DSpawned())
        {
            _globals.m_bKeepCurrentNGHLoaded = false;
            m_bSaveActive = true;
            AptViewer_CallFunction("O2T_GameSaveStart", NULL, NULL, 0, NULL);
            UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourcePauseQuit);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SAVE);
        }
    }
    else if (strcmp("O2T_TabsReady", szCommand) == 0)
    {
        UpdateShaders(szCommand, szParams);
    }
    else if (strcmp("O2T_CurrTab", szCommand) == 0)
    {
        int state = AtoI(szParams);
        m_PreviousTopLevelState = m_CurrentTopLevelState;

        if (state == eStateO2TargetAudio)
        {
            m_CurrentTopLevelState = eStateO2TargetAudio;
            RememberAudioOptions();
        }
        else if (state == eStateO2TargetOptions)
        {
            m_CurrentTopLevelState = eStateO2TargetOptions;
            RememberGameOptions();
        }
        else if (state == eStateO2TargetMusicSelection)
        {
            m_CurrentTopLevelState = eStateO2TargetMusicSelection;
            if (m_pMSSTarget)
            {
                m_pMSSTarget->ResetSelection();
                m_pMSSTarget->RememberMusicSelections();
            }
        }

        UpdateShaders(szCommand, szParams);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (strcmp("O2T_SettingsSave", szCommand) == 0)
    {
        OnStateChange();
    }
    else if (strcmp("O2T_ShowHelp", szCommand) == 0)
    {
        ShowHelp();
    }
    else if (strcmp("O2T_voice_vol", szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        GetSoundPlayer()->SetVOXVolume(0.5f + OptionsRecon::kMaxVolume * fVal);
    }
    else if (strcmp("O2T_ambience_vol", szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        GetSoundPlayer()->SetAmbientVolume(0.5f + OptionsRecon::kMaxVolume * fVal);
    }
    else if (strcmp(O2T_Close_Screen, szCommand) == 0)
    {
        if (m_bSelfDestruct)
        {
            delete this;
        }
        else
        {
            m_bDialogActive = true;
            Shutdown(szCommand, szParams);
        }
    }
    else if (strcmp(O2T_sfx_vol, szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        GetSoundPlayer()->SetOldFXVolume(0.5f + OptionsRecon::kMaxVolume * fVal);
    }
    else if (strcmp(O2T_music_vol, szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        GetSoundPlayer()->SetMusicVolume(0.5f + OptionsRecon::kMaxVolume * fVal);
    }
    else if (strcmp(O2T_screen_x, szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        _globals.m_pOptionsRecon->m_nScreenAdjustX = GetScreenXGlobal(fVal);
        _globals.UseOptionsScreenAdjustXY();
    }
    else if (strcmp(O2T_screen_y, szCommand) == 0)
    {
        float fVal = AtoF(szParams);
        E_ASSERT(fVal >= 0.0f && fVal <= 1.0f);
        _globals.m_pOptionsRecon->m_nScreenAdjustY = GetScreenYGlobal(fVal);
        _globals.UseOptionsScreenAdjustXY();
    }
    else if (strcmp(O2T_Vibrate, szCommand) == 0)
    {
        int iValue = AtoI(szParams);
        _globals.m_pOptionsRecon->m_bRumble = iValue != 0;

        if (iValue != 0)
        {
            int ctrlIndex = _pCtrlMan->GetPlayerControllerIndex();
            GetEORGlobals()->m_pVibrate->VibrateAll(ctrlIndex, 1.0f, 1.0f, 0.1f, 0.1f);
        }
    }
    else if (strcmp(O2T_Free_Will, szCommand) == 0)
    {
        int iValue = AtoI(szParams);
        _globals.m_pOptionsRecon->m_bFreeWill = iValue != 0;
    }
    else if (strcmp(O2T_Classic_Free_Will, szCommand) == 0)
    {
        int iValue = AtoI(szParams);
        _globals.m_pOptionsRecon->m_bFreeWillClassic = iValue != 0;
    }
    else if (strcmp("O2T_Invert_CC_Cam", szCommand) == 0)
    {
        int iValue = AtoI(szParams);
        _globals.m_pOptionsRecon->m_blCameraInvertRotation = iValue != 0;
    }
    else if (strcmp(O2T_Invert_DC_Cam, szCommand) == 0)
    {
        int iValue = AtoI(szParams);
        _globals.m_pOptionsRecon->m_blCameraInvertRotationDC = iValue != 0;
    }
    else if (strcmp(O2T_Time_Delay, szCommand) == 0)
    {
        int iVal = AtoI(szParams);
        if (iVal >= 0 && iVal <= 100)
        {
            _globals.m_pOptionsRecon->m_nDelayInitiateFreeWill = iVal;
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (varcmp(O2T_HoverTab, szCommand))
    {
        AtoI(szParams);
        m_PreviousTopLevelState = m_CurrentTopLevelState;
        UpdateShaders(szCommand, szParams);
    }
    else if (strcmp(O2T_rgKey, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp(O2T_rgOffSetX, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (strcmp(O2T_rgOffSetY, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (strcmp(O2T_rgSizeX, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
    }
    else if (strcmp(O2T_rgSizeY, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
    }
    else if (strcmp(O2T_Rollover, szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
    else if (strcmp(O2T_Set_Wii_DPD_Zones, szCommand) == 0)
    {
        int iVal = AtoI(szParams);
        if (iVal < 0 || iVal > 100)
        {
            iVal = 0;
        }

        m_WiiMoteToGridInteractor.SetMaxItems(iVal);
    }
#endif
}

char* O2TTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    *retStr = 0;

    if (strcmp("O2T_exists", szVar) == 0)
    {
        m_O2TLoaded = true;
        strcpy(retStr, "loaded");
    }
    else if (strcmp("O2T_ambience_step", szVar) == 0)
    {
        Sprintf(retStr, "%f", kVolumeStep);
    }
    else if (strcmp("O2T_ambience_vol", szVar) == 0)
    {
        Sprintf(retStr, "%f", _globals.m_pOptionsRecon->m_nAmbientVolume / (float)OptionsRecon::kMaxVolume);
    }
    else if (strcmp(O2T_Time_Delay, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_nDelayInitiateFreeWill);
    }
    else if (strcmp("O2T_voice_step", szVar) == 0)
    {
        Sprintf(retStr, "%f", kVolumeStep);
    }
    else if (strcmp("O2T_voice_vol", szVar) == 0)
    {
        Sprintf(retStr, "%f", _globals.m_pOptionsRecon->m_nVOXVolume / (float)OptionsRecon::kMaxVolume);
    }
    else if (strcmp("O2T_Invert_CC_Cam", szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_blCameraInvertRotation ? 1 : 0);
    }
    else if (strcmp(O2T_Invert_DC_Cam, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_blCameraInvertRotationDC ? 1 : 0);
    }
    else if (strcmp(O2T_sfx_vol, szVar) == 0)
    {
        Sprintf(retStr, "%f", _globals.m_pOptionsRecon->m_nSFXVolume / (float)OptionsRecon::kMaxVolume);
    }
    else if (strcmp(O2T_sfx_step, szVar) == 0)
    {
        Sprintf(retStr, "%f", kVolumeStep);
    }
    else if (strcmp(O2T_music_vol, szVar) == 0)
    {
        Sprintf(retStr, "%f", _globals.m_pOptionsRecon->m_nMusicVolume / (float)OptionsRecon::kMaxVolume);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (strcmp(O2T_music_step, szVar) == 0)
    {
        Sprintf(retStr, "%f", kVolumeStep);
    }
    else if (strcmp(O2T_screen_x, szVar) == 0)
    {
        Sprintf(retStr, "%f", GetScreenXLocal(_globals.m_pOptionsRecon->m_nScreenAdjustX));
    }
    else if (strcmp(O2T_screen_x_step, szVar) == 0)
    {
        Sprintf(retStr, "%f", kScreenAdjustStep);
    }
    else if (strcmp(O2T_screen_y, szVar) == 0)
    {
        Sprintf(retStr, "%f", GetScreenYLocal(_globals.m_pOptionsRecon->m_nScreenAdjustY));
    }
    else if (strcmp(O2T_screen_y_step, szVar) == 0)
    {
        Sprintf(retStr, "%f", kScreenAdjustStep);
    }
    else if (strcmp(O2T_Vibrate, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_bRumble ? 1 : 0);
    }
    else if (strcmp(O2T_invert_cam_rot, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_blCameraInvertRotation ? 1 : 0);
    }
    else if (strcmp(O2T_Get_Cam_Rot_DC, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_blCameraInvertRotationDC ? 1 : 0);
    }
    else if (strcmp(O2T_Free_Will, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_bFreeWill ? 1 : 0);
    }
    else if (strcmp(O2T_Classic_Free_Will, szVar) == 0)
    {
        Sprintf(retStr, "%d", _globals.m_pOptionsRecon->m_bFreeWillClassic ? 1 : 0);
    }
    else if (varcmp("O2T_CancelEnabled", szVar))
    {
        if (m_bSaveActive || m_HelpDialog.m_enabled || _globals.m_pG2DTarget->IsG2DActive() ||
            _globals.m_pG2DTarget->IsG2DSpawned())
        {
            strcpy(retStr, "0");
        }
        else
        {
            strcpy(retStr, "1");
        }
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* O2TTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    *wideStr = 0;

    if (strcmp("O2T_TabName", szVar) == 0)
    {
        if (m_CurrentTopLevelState == eStateO2TargetAudio)
        {
            ewcscpy(wideStr, _globals.GetPDAString("header_options_audio"));
        }
        else if (m_CurrentTopLevelState == eStateO2TargetOptions)
        {
            ewcscpy(wideStr, _globals.GetPDAString("header_options_other"));
        }
        else if (m_CurrentTopLevelState == eStateO2TargetMusicSelection)
        {
            ewcscpy(wideStr, _globals.GetPDAString("header_options_music"));
        }
    }
    else if (strcmp("O2T_Vibrate_Text", szVar) == 0)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        ewcscpy(wideStr, _globals.GetNewUIString("option_rumble_ngc", NULL));
#else
        ewcscpy(wideStr, _globals.GetNewUIString("option_rumble", NULL));
#endif
    }
    else if (strcmp("O2T_Music_Vol_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_music_volume", NULL));
    }
    else if (strcmp("O2T_Invert_DC_Cam_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_invert_camera_dc", NULL));
    }
    else if (strcmp("O2T_Sound_FX_Vol_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_sfx_volume", NULL));
    }
    else if (strcmp("O2T_Invert_CM_Cam_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_invert_camera", NULL));
    }
    else if (strcmp("O2T_Screen_Pos_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_calib_position", NULL));
    }
    else if (strcmp("O2T_Free_Will_Text", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_freewill", NULL));
    }
    else if (varcmp("O2T_Classic_Free_Will_Text", szVar))
    {
        ewcscpy(wideStr, _globals.GetNewUIString("option_freewill_classic", NULL));
    }
    else if (varcmp(O2T_TitleText, szVar))
    {
        const unsigned short* const pString = _globals.GetPDAString("main_game_options");
        if (pString)
        {
            ewcscpy(wideStr, pString);
        }
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void O2TTarget::SetTopLevelState(const char* szCommand, const char* szParams)
{
    int state = AtoI(szParams);
    m_PreviousTopLevelState = m_CurrentTopLevelState;
    m_CurrentTopLevelState = (O2T_TopLevelState)state;
}

void O2TTarget::Shutdown(const char* szCommand, const char* szParams)
{
    if (!m_bSaveActive && !m_HelpDialog.m_enabled && !_globals.m_pG2DTarget->IsG2DActive() &&
        !_globals.m_pG2DTarget->IsG2DSpawned())
    {
        m_bIsCancelling = true;
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
    }
}

void O2TTarget::OnStateChange()
{
    if (m_bDialogActive || _globals.m_pG2DTarget->IsG2DActive() || _globals.m_pG2DTarget->IsG2DSpawned())
    {
        return;
    }

    if (m_CurrentTopLevelState == eStateO2TargetAudio)
    {
        bool audio_modified = AudioOptionsModified();
        if (audio_modified && !m_bDialogActive)
        {
            SpawnSaveSettingsDialog();
        }
        else
        {
            AptViewer_CallFunction("O2T_SettingsSaveDone", NULL, NULL, 0, NULL);
        }
    }
    else if (m_CurrentTopLevelState == eStateO2TargetOptions)
    {
        bool options_modified = GameOptionsModified();
        if (options_modified && !m_bDialogActive)
        {
            SpawnSaveSettingsDialog();
        }
        else
        {
            AptViewer_CallFunction("O2T_SettingsSaveDone", NULL, NULL, 0, NULL);
        }
    }
    else if (m_CurrentTopLevelState == eStateO2TargetMusicSelection)
    {
        bool music_modified = m_pMSSTarget ? m_pMSSTarget->MusicSelectionsModified() : false;
        if (music_modified && !m_bDialogActive)
        {
            cSoundPlayer* pSoundPlayer = GetSoundPlayer();
            if (pSoundPlayer)
            {
                pSoundPlayer->SetGameMode(snd::kLive);
                pSoundPlayer->SetGameMode(snd::kBuildBuy);
            }

            SpawnSaveSettingsDialog();
        }
        else
        {
            AptViewer_CallFunction("O2T_SettingsSaveDone", NULL, NULL, 0, NULL);
        }
    }
    else
    {
        AptViewer_CallFunction("O2T_SettingsSaveDone", NULL, NULL, 0, NULL);
    }
}

bool O2TTarget::AudioOptionsModified()
{
    if (_globals.m_pOptionsRecon->m_nSFXVolume == m_CurrentSFXVolume &&
        _globals.m_pOptionsRecon->m_nMusicVolume == m_CurrentMusicVolume &&
        _globals.m_pOptionsRecon->m_nAmbientVolume == m_CurrentAmbientVolume &&
        _globals.m_pOptionsRecon->m_nVOXVolume == m_CurrentVoiceVolume)
    {
        return false;
    }
    return true;
}

bool O2TTarget::GameOptionsModified()
{
    if (_globals.m_pOptionsRecon->m_bRumble == m_bRumbleOn &&
        _globals.m_pOptionsRecon->m_blCameraInvertRotation == m_bCameraRotate &&
        _globals.m_pOptionsRecon->m_blCameraInvertRotationDC == m_bCameraRotateDC &&
        _globals.m_pOptionsRecon->m_bFreeWill == m_bFreeWill &&
        _globals.m_pOptionsRecon->m_bFreeWillClassic == m_bFreeWillClassic &&
        _globals.m_pOptionsRecon->m_nDelayInitiateFreeWill == m_DelayInitiateFreeWill)
    {
        return false;
    }
    return true;
}

void O2TTarget::SpawnSaveSettingsDialog()
{
    m_bDialogActive = true;

    m_SaveSettingsDialog.continueType = 0;
    m_SaveSettingsDialog.number_of_selections = 2;
    m_SaveSettingsDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_SaveSettingsDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_SaveSettingsDialog.body = _globals.GetNewUIString("option_save_prompt", NULL);
    m_SaveSettingsDialog.closeCallbackEnabled = 0;
    m_SaveSettingsDialog.timeoutEnabled = 0;

    m_SaveSettingsDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &O2TTarget::OnSaveSettingsDialogClose);
    m_SaveSettingsDialog.m_cbFtorZeroInputs =
        makeFunctor((CBFunctor0*)NULL, m_SaveSettingsDialog, &UIDialog::DialogClosedCallback);
    m_SaveSettingsDialog.m_cbFtorDialogClosed =
        makeFunctor((CBFunctor0*)NULL, m_SaveSettingsDialog, &UIDialog::DialogClosedCallback);

    m_SaveSettingsDialog.SpawnDialog();
}

void O2TTarget::OnSaveSettingsDialogClose(int iSelection)
{
    if (iSelection == UIDialog::kSelection0)
    {
        if (m_pMSSTarget)
        {
            m_pMSSTarget->CommitMusicSelections();
        }
    }
    else if (iSelection == UIDialog::kSelection1)
    {
        if (m_CurrentTopLevelState == eStateO2TargetAudio)
        {
            RestoreAudioOptions();
        }
        else if (m_CurrentTopLevelState == eStateO2TargetOptions)
        {
            RestoreGameOptions();
        }
    }

    AptViewer_CallFunction("O2T_SettingsSaveDone", NULL, NULL, 0, NULL);
    m_bDialogActive = false;
}

void O2TTarget::RememberAudioOptions()
{
    m_CurrentAmbientVolume = _globals.m_pOptionsRecon->m_nAmbientVolume;
    m_CurrentVoiceVolume = _globals.m_pOptionsRecon->m_nVOXVolume;
    m_CurrentSFXVolume = _globals.m_pOptionsRecon->m_nSFXVolume;
    m_CurrentMusicVolume = _globals.m_pOptionsRecon->m_nMusicVolume;
}

void O2TTarget::RestoreAudioOptions()
{
    _globals.m_pOptionsRecon->m_nSFXVolume = m_CurrentSFXVolume;
    GetSoundPlayer()->SetOldFXVolume(m_CurrentSFXVolume);

    _globals.m_pOptionsRecon->m_nMusicVolume = m_CurrentMusicVolume;
    GetSoundPlayer()->SetMusicVolume(m_CurrentMusicVolume);

    _globals.m_pOptionsRecon->m_nAmbientVolume = m_CurrentAmbientVolume;
    GetSoundPlayer()->SetAmbientVolume(m_CurrentAmbientVolume);

    _globals.m_pOptionsRecon->m_nVOXVolume = m_CurrentVoiceVolume;
    GetSoundPlayer()->SetVOXVolume(m_CurrentVoiceVolume);
}

void O2TTarget::RememberGameOptions()
{
    OptionsRecon* o = _globals.m_pOptionsRecon;
    m_bRumbleOn = o->m_bRumble;
    m_bCameraRotate = o->m_blCameraInvertRotation;
    m_bCameraRotateDC = o->m_blCameraInvertRotationDC;
    m_bFreeWill = o->m_bFreeWill;
    m_bFreeWillClassic = o->m_bFreeWillClassic;
    m_DelayInitiateFreeWill = o->m_nDelayInitiateFreeWill;
}

void O2TTarget::RestoreGameOptions()
{
    _globals.m_pOptionsRecon->m_bRumble = m_bRumbleOn;
    _globals.m_pOptionsRecon->m_blCameraInvertRotation = m_bCameraRotate;
    _globals.m_pOptionsRecon->m_blCameraInvertRotationDC = m_bCameraRotateDC;
    _globals.m_pOptionsRecon->m_bFreeWill = m_bFreeWill;
    _globals.m_pOptionsRecon->m_bFreeWillClassic = m_bFreeWillClassic;
    _globals.m_pOptionsRecon->m_nDelayInitiateFreeWill = m_DelayInitiateFreeWill;
}

float O2TTarget::GetScreenXLocal(signed char v)
{
    if (v < 0)
    {
        return ((v + OptionsRecon::kMaxScreenAdjust) / (float)OptionsRecon::kMaxScreenAdjust) / 2.0f;
    }
    return 0.5f + (v / (float)OptionsRecon::kMaxScreenAdjust) / 2.0f;
}

signed char O2TTarget::GetScreenXGlobal(float f)
{
    if (f < 0.5f)
    {
        return -OptionsRecon::kMaxScreenAdjust * (1.0f - 2.0f * f);
    }
    return 0.5f + OptionsRecon::kMaxScreenAdjust * (2.0f * (f - 0.5f));
}

float O2TTarget::GetScreenYLocal(signed char v)
{
    if (v < 0)
    {
        return ((v + OptionsRecon::kMaxScreenAdjust) / (float)OptionsRecon::kMaxScreenAdjust) / 2.0f;
    }
    return 0.5f + (v / (float)OptionsRecon::kMaxScreenAdjust) / 2.0f;
}

signed char O2TTarget::GetScreenYGlobal(float f)
{
    if (f < 0.5f)
    {
        return -OptionsRecon::kMaxScreenAdjust * (1.0f - 2.0f * f);
    }
    return 0.5f + OptionsRecon::kMaxScreenAdjust * (2.0f * (f - 0.5f));
}

void O2TTarget::UpdateShaders(const char*, const char* szParams)
{
    int value = AtoI(szParams);
    if (value == eStateO2TargetAudio)
    {
        Install2DObject(O2T_TabIcon0, kShader_game_options_audio_hi, 0);
        Install2DObject(O2T_TabIcon1, kShader_game_options_music, 0);
        Install2DObject(O2T_TabIcon2, kShader_game_options, 0);
    }
    else if (value == eStateO2TargetMusicSelection)
    {
        Install2DObject(O2T_TabIcon0, kShader_game_options_audio, 0);
        Install2DObject(O2T_TabIcon1, kShader_game_options_music_hi, 0);
        Install2DObject(O2T_TabIcon2, kShader_game_options, 0);
    }
    else if (value == eStateO2TargetOptions)
    {
        Install2DObject(O2T_TabIcon0, kShader_game_options_audio, 0);
        Install2DObject(O2T_TabIcon1, kShader_game_options_music, 0);
        Install2DObject(O2T_TabIcon2, kShader_game_options_hi, 0);
    }
}

void O2TTarget::ShowHelp()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (!m_bIsCancelling && !m_bSaveActive && !m_HelpDialog.m_enabled && !pUISM->IsScreenManaged(UIScreenID_G2D) &&
        !_globals.m_pG2DTarget->IsG2DActive() && !_globals.m_pG2DTarget->IsG2DSpawned())
    {
        m_HelpDialog.SpawnHelpDialog("option_help", NULL, true, NULL);
    }
}

void O2TTarget::StartScreenWizard(const char*, const char* szParams)
{
    int value = AtoI(szParams);
    if (value == 1)
    {
        Install2DObject("O2T_ScreenWizard", kCalibrationBarsShader, 0);
    }
    else
    {
        Install2DObject("O2T_ScreenWizard", kCalibrationBrightnessShader, 0);
    }
}

void O2TTarget::ExitScreenWizard(const char*, const char*) { Install2DObject("O2T_ScreenWizard", kShader_empty, 0); }

void O2TTarget::OnSaveGameComplete(bool)
{
    AptViewer_CallFunction("O2T_GameSaveDone", NULL, NULL, 0, NULL);
    m_bSaveActive = false;
}

bool O2TTarget::FlashScreenReady()
{ return _globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_O2ETarget) ? false : true; }
