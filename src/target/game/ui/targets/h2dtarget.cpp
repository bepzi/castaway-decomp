#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/rsptarget.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/object.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/objectmodule.h"
#include <EASTL/vector.h>
#include "target/game/ui/targets/modtarget.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/global.h"
#include "target/game/pictureinpicture.h"
#include "target/game/ui/targets/mottarget.h"
#include "target/game/ui/targets/swstarget.h"
#include "target/game/ui/targets/itbtarget.h"
#include "target/game/ui/targets/mditarget.h"
#include "target/game/ui/targets/rmdtarget.h"
#include "target/game/ui/targets/acttarget.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/ui/targets/g2dtarget.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/ui/targets/trctarget.h"
#endif
#include "target/game/aptviewer.h"
#include "target/game/aptstring.h"
#include "target/game/camera.h"
#include "target/game/eorhouse.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/person.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/directinteractor.h"
#include "target/game/interactor/wallmanipulator.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/aptauxpceorgl.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/core/e_math.h"
#include "target/game/optionsrecon.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/ui/targets/plntarget.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

unsigned int H2DTarget::m_nPauseRefCount = 0;
static const char* const H2D_exists = "H2D_exists";
static const char* const H2D_SQUARE = "H2D_SQUARE";
static const char* const H2D_PAUSE = "H2D_PAUSE";
static const char* const H2D_SELECT = "H2D_SELECT";
static const char* const H2D_CANCEL = "H2D_CANCEL";
static const char* const H2D_R2 = "H2D_R2";
static const char* const HUD_rgKey = "HUD_rgKey";
static const char* const HUD_SetCurrTab = "HUD_SetCurrTab";
static const char* const HUD_SetNoTab = "HUD_SetNoTab";
static const char* const H2D_IsWideScreen = "H2D_IsWideScreen";
static const char* const H2D_MaxHoverItems = "H2D_MaxHoverItems";
#if defined(EA_PLATFORM_REVOLUTION)
const float H2DTarget::m_fSuperHudFade_CursorMovtThreshold = 140;
const float H2DTarget::m_fSuperHudFade_FrameThreshold = 150;
const float H2DTarget::m_fSuperHudFade_FrameAlphaDecrement = 1;
const float H2DTarget::m_fSuperHudFade_MaxAlpha = 100;
const float H2DTarget::m_fCursorXLimit = 1.1f;
const float H2DTarget::m_fCursorYLimit = 1.1f;
const float H2DTarget::m_fCursorXLimit_Widescreen = 1.42f;
#endif

H2DTarget::H2DTarget()
    : m_pMODTarget(NULL)
    , m_pActionMenu(NULL)
    , m_StartFire(false)
    , m_pMOTTarget(NULL)
    , m_pRSPTarget(NULL)
    , m_pACTTarget(NULL)
    , m_pITBTarget(NULL)
    , m_pMDITarget(NULL)
    , m_pRMDTarget(NULL)
    , m_pSWSTarget(NULL)
    , m_pKFTTarget(NULL)
    , m_pausePlayer(0)
    , m_spawnRMD(false)
    , m_deleteRMDTarget(false)
    , m_textButtonPressed(false)
    , m_cancelButtonPressed(false)
    , m_deferredLoadCounter(kDeferredLoadSWS)
    , m_time(0.0f)
    , m_EnableSpeedControls(false)
    , m_nLastSpeedButtons(0)
    , m_nSpeedButtons(0)
    , m_nLastSpeedState(cSimulator::kSpeedMed)
    , m_nSpeedState(cSimulator::kSpeedMed)
    , m_enableGameOverDraw(false)
    , m_gameOverStage(kGameOverStageStart)
    , notifyKFTCompleteOccured(0)
    , m_pauseTimer(0)
    , m_fastforwardTimer(0)
    , m_fastForwardState(eFastForwardState_none)
    , m_endOfGameFlag(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_bPauseMenuActive(false)
    , m_SelectedItem(kHudItemNone)
    , m_WiiMoteToGridInteractor(kNumHudItems, (char*)"hudSel", NULL, (char*)"hudDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
    , m_bSuperHudVisible(false)
    , m_bHudReturnPending(false)
    , m_bIsPaused(false)
    , m_bSuperHudHover(false)
    , m_iSuperHudFade_CursorMovtCounter(0)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_SuperHudAlpha = m_fSuperHudFade_MaxAlpha;
    if (_pGfx->GetWiiWideScreen())
    {
        m_CursorTracker.SetCutoffs(-110, 760, -35, SCREEN_HEIGHT);
    }
    m_prevCursorPoint = m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif

    m_nPauseRefCount = 0;
    _globals.m_drawTransparentObjects = eDrawTransparentObjects_none;

    UI_OBJECT_BASE_INIT(H2DTarget, "H2DTarget");

    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallDraw(UIDrawTable::eLowPriority);

    InstallGetVariableCommand(H2D_exists);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallGetVariableCommand(H2D_MaxHoverItems);
    InstallGetVariableCommand(H2D_IsWideScreen);
#endif

    InstallSetVariableCommand(H2D_SQUARE);
    InstallSetVariableCommand(H2D_PAUSE);
    InstallSetVariableCommand(H2D_SELECT);
    InstallSetVariableCommand(H2D_CANCEL);
    InstallSetVariableCommand(H2D_R2);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand(HUD_rgKey);
    InstallSetVariableCommand(HUD_SetCurrTab);
    InstallSetVariableCommand(HUD_SetNoTab);
#endif

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_H2D);
    m_pActionMenu = new ActionMenu();

    if (_fontman.IsValid(_globals.GetGameFontID()))
    {
        m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    }

    m_filterId = _globals._pAptViewer->PushAptButtonFilter(m_className);
#if !defined(EA_PLATFORM_REVOLUTION)
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT);
#endif
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_CANCEL);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SLOW_TIME);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SPEED_TIME);

    m_cancelModeEnabled = false;
    m_cancelModeFilter = 0;
    m_openedPanel = eSidePanelVisible_None;
    _gd.m_pH2DTarget = this;

    cXPerson* pPerson = _globals._pSelectedSim;
    if (pPerson)
    {
        pPerson->AttachToHUD(true);
    }

    UIDB::UIDBSetInt("DisableAnalogNavigation", 1);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "H2DTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
    else
#endif
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "H2DTarget::H2DTarget");
    }
}

H2DTarget::~H2DTarget()
{
    while (m_nPauseRefCount != 0)
    {
        ReleasePause(false);
    }

    _globals._pAptViewer->PopAptButtonFilter(m_filterId);
    SAFE_DELETE(m_pKFTTarget);
    SAFE_DELETE(m_pSWSTarget);
    SAFE_DELETE(m_pMDITarget);
    SAFE_DELETE(m_pMODTarget);
    SAFE_DELETE(m_pACTTarget);
    SAFE_DELETE(m_pRSPTarget);
    SAFE_DELETE(m_pMOTTarget);
    SAFE_DELETE(m_pActionMenu);
    SAFE_DELETE(m_pRMDTarget);
    SAFE_DELETE(m_pITBTarget);

    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_H2D);
    UIObjectBaseClean();

    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "H2DTarget::~H2DTarget");
    }
    else
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "H2DTarget::~H2DTarget");
    }
}

void H2DTarget::SetVariable(const char* szCommand, const char* szParams)
{
#if !defined(EA_PLATFORM_REVOLUTION)
    if (strcmp(H2D_SQUARE, szCommand) == 0)
    {
        if (_globals.m_pauseMenuLockout)
        {
            return;
        }

        CloseSidePanels();

        switch (m_openedPanel)
        {
            case eSidePanelVisible_Motives:
                if (m_pRSPTarget)
                {
                    m_openedPanel = eSidePanelVisible_RelationshipSidePanel;
                    m_pRSPTarget->ShowRelationshipSidePanel();
                    UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
                }
                break;

            case eSidePanelVisible_RelationshipSidePanel:
                m_openedPanel = eSidePanelVisible_None;
                UIAUDIO::Instance()->PlaySound(kSample_ui_close_sub);
                break;

            case eSidePanelVisible_None:
            default:
                if (m_pMOTTarget)
                {
                    m_openedPanel = eSidePanelVisible_Motives;
                    m_pMOTTarget->ShowMotives();
                    UIAUDIO::Instance()->PlaySound(kSample_ui_open);
                }
                break;
        }
        return;
    }
#endif

    if (strcmp(H2D_PAUSE, szCommand) == 0)
    {
        if (_globals.m_pauseMenuLockout)
        {
            return;
        }
        if (_globals.m_pG2DTarget && (_globals.m_pG2DTarget->IsG2DActive() || _globals.m_pG2DTarget->IsG2DSpawned()))
        {
            return;
        }

        UIDB::UIDBSetInt("PlayerNumber", 0);
        cXPerson* pSelectedPerson = _globals.GetSelectedPerson();
        if (pSelectedPerson)
        {
            Neighborhood& hood = *GetNeighborhood();
            Neighbor* pSelf = hood.FindNeighborByGUID(pSelectedPerson->GetDef()->guid);

            unsigned short name[255];
            unsigned short last_name[255];
            name[0] = 0;
            last_name[0] = 0;

            if (pSelf)
            {
                const BString2& p_name = pSelf->GetSelector()->GetUserName();
                const BString2& b_last_name = pSelf->GetSelector()->GetUserLastName();

                if (p_name.size())
                {
                    ewcscpy(name, p_name.c_str());
                }
                if (b_last_name.size())
                {
                    ewcscpy(last_name, b_last_name.c_str());
                }

                UIDB::UIDBSetString("Player1FirstName", name);
                UIDB::UIDBSetString("Player1LastName", last_name);
            }
        }

        if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl() &&
            _globals.m_pCameraDirector->GetLetterBox())
        {
            return;
        }

        if (m_pSWSTarget)
        {
            if (m_pSWSTarget && !m_pSWSTarget->IsSimSwitcherActive() && !StateMachineFlow::IsFlowRequestPending())
            {
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
            }
        }
    }
    else if (strcmp(H2D_SELECT, szCommand) == 0)
    {
        if (_globals.m_pauseMenuLockout)
        {
            return;
        }

#if defined(EA_PLATFORM_REVOLUTION)
        if (m_bSuperHudVisible && m_SelectedItem < kNumHudItems)
        {
            switch (m_SelectedItem)
            {
                case kHudItemTools:
                    if (!StateMachineFlow::IsFlowRequestPending())
                    {
                        m_bHudReturnPending = true;
                        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_FASTTOOLS_INVENTORY);
                    }
                    break;

                case kHudItemPauseMenu:
                    if (!StateMachineFlow::IsFlowRequestPending())
                    {
                        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
                    }
                    break;

                case kHudItemGoals:
                    if (StateMachineFlow::IsFlowRequestPending())
                    {
                        break;
                    }

                    for (int i = 0; i < GoalUnlock::kNumBooks; i++)
                    {
                        if (UISimulatorSupport::IsBookUnlocked(i))
                        {
                            m_bHudReturnPending = true;
                            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_GOALS);
                            break;
                        }
                    }
                    break;

                case kHudItemRelationships:
                    if (StateMachineFlow::IsFlowRequestPending() || !m_pRSPTarget)
                    {
                        break;
                    }

                    if (m_pRSPTarget->IsRelationshipSidePanelDisplayed())
                    {
                        m_pRSPTarget->HideRelationshipSidePanel();
                    }
                    else
                    {
                        m_pRSPTarget->ShowRelationshipSidePanel();
                    }
                    break;

                case kHudItemSimSwitcher:
                    if (StateMachineFlow::IsFlowRequestPending() || !m_pSWSTarget)
                    {
                        break;
                    }

                    if (!m_pSWSTarget->IsSimSwitcherActive() && !_gd.m_SimSwitcherLockout)
                    {
                        ActivateSimSwitcher();
                    }
                    else
                    {
                        DeactivateSimSwitcher();
                    }
                    break;

                case kHudItemTime:
                    if (m_bIsPaused)
                    {
                        ReleasePause(false);
                        DisplayFastForwardState(eFastForwardState_none);
                    }
                    else
                    {
                        IncPause(false);
                        DisplayFastForwardState(eFastForwardState_pause);
                    }

                    m_bIsPaused = !m_bIsPaused;
                    break;
            }
            return;
        }
#endif
        if (m_pACTTarget && m_cancelModeEnabled)
        {
            m_pACTTarget->CancelCurrentObject();
        }
    }
    else if (strcmp(H2D_CANCEL, szCommand) == 0)
    {
        if (!m_cancelButtonPressed)
        {
            m_cancelButtonDownCount = 0;
            m_cancelButtonPressed = true;
        }
    }
    else if (UIObjectBase::varcmp(H2D_R2, szCommand))
    {
        if (_globals._pCurHouse)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
            _globals._pCurHouse->SetNextWallMode();
        }
    }
    else if (UIObjectBase::varcmp("KFTNotifyComplete", szCommand))
    {
        notifyKFTCompleteOccured = 1;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (UIObjectBase::varcmp(HUD_rgKey, szCommand))
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (UIObjectBase::varcmp(HUD_SetCurrTab, szCommand))
    {
        if (!DoProcessDPDMovt())
        {
            return;
        }

        Sscanf(szParams, "%d", &m_SelectedItem);
        if (m_SelectedItem == kHudItemMotives)
        {
            return;
        }

        if (m_SelectedItem < kNumHudItems && _globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }

        SetSuperHUDAlpha(m_fSuperHudFade_MaxAlpha);
        m_bSuperHudHover = true;
    }
    else if (UIObjectBase::varcmp(HUD_SetNoTab, szCommand))
    {
        if (!DoProcessDPDMovt())
        {
            return;
        }

        m_SelectedItem = kHudItemNone;
        m_bSuperHudHover = false;

        if (m_pMOTTarget)
        {
            m_pMOTTarget->SetTextButtonPressed(false);
        }
    }
#endif
}

#if defined(EA_PLATFORM_REVOLUTION)
bool H2DTarget::DoProcessDPDMovt()
{
    bool bCanProcess = false;
    bool ret = false;
    if (!_gd.m_pPAZTarget && !m_bPauseMenuActive && !IsSimSwitcherActive() && !m_bHudReturnPending && !m_pKFTTarget &&
        !_gd.m_SimSwitcherLockout)
    {
        bCanProcess = true;
    }

    if (bCanProcess)
    {
        bool bFree = true;
        if (_globals.m_pG2DTarget && _globals.m_pG2DTarget->IsG2DSpawned())
        {
            bFree = false;
        }
        if (bFree)
        {
            ret = true;
        }
    }

    return ret;
}
#endif

bool H2DTarget::IsMoodActive() { return m_pMODTarget && m_pMODTarget->IsMoodActive(); }

char* H2DTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (UIObjectBase::varcmp(H2D_exists, szVar))
    {
        strcpy(retStr, "loaded");
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (UIObjectBase::varcmp(H2D_MaxHoverItems, szVar))
    {
        char wsString[8];
        Sprintf(wsString, "%d", kNumHudItems);
        strcpy(retStr, wsString);
    }
    else if (UIObjectBase::varcmp(H2D_IsWideScreen, szVar))
    {
        char wsString[8];
        Sprintf(wsString, "%d", _pGfx->GetWiiWideScreen());
        strcpy(retStr, wsString);
    }
#endif

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

#if defined(EA_PLATFORM_REVOLUTION)
void H2DTarget::SetSuperHUDAlpha(float alpha)
{
    m_SuperHudAlpha = alpha;

    char alphaString[8];
    Sprintf(alphaString, "%d", m_SuperHudAlpha);
    _globals._pAptViewer->NewCallFunction("hudSetAlpha", NULL, NULL, 1, alphaString);
    _globals._pAptViewer->NewCallFunction("rspSetAlpha", NULL, NULL, 1, alphaString);

    if (m_pMOTTarget)
    {
        m_pMOTTarget->SetAlpha(m_SuperHudAlpha * 255 / 100);
    }
}
#endif

static const int kDeferredLoadMaxSteps = 15;
static const int kDeferredLoadDone = 100;
static const int kNumUpdateSlices = 6;

void H2DTarget::Update()
{
    static int count = 0;
    static float delayTimer = 0.0f;

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ShouldH2DBeVisible() && DoProcessDPDMovt() &&
        ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);

        float xLimit = _pGfx->GetWiiWideScreen() ? m_fCursorXLimit_Widescreen : m_fCursorXLimit;
        float yLimit = m_fCursorYLimit;
        if (m_CurrentControllerCursorPosXY.x > -xLimit && m_CurrentControllerCursorPosXY.x < xLimit &&
            m_CurrentControllerCursorPosXY.y > -yLimit && m_CurrentControllerCursorPosXY.y < yLimit)
        {
            float dx = m_CursorPoint[0] - m_prevCursorPoint[0];
            float dy = m_CursorPoint[1] - m_prevCursorPoint[1];
            float distanceMoved = fastsqrtf(dx * dx + dy * dy);

            if (!m_bSuperHudHover && distanceMoved < m_fSuperHudFade_CursorMovtThreshold)
            {
                m_iSuperHudFade_CursorMovtCounter++;
                if ((float)m_iSuperHudFade_CursorMovtCounter > m_fSuperHudFade_FrameThreshold)
                {
                    if (m_SuperHudAlpha > 0)
                    {
                        SetSuperHUDAlpha(0.0f > (float)m_SuperHudAlpha - m_fSuperHudFade_FrameAlphaDecrement ?
                                             0.0f :
                                             (float)m_SuperHudAlpha - m_fSuperHudFade_FrameAlphaDecrement);
                    }
                    else if (m_pRSPTarget)
                    {
                        m_pRSPTarget->HideRelationshipSidePanel();
                    }
                }
            }
            else
            {
                m_prevCursorPoint[0] = m_CursorPoint[0];
                m_prevCursorPoint[1] = m_CursorPoint[1];
                m_iSuperHudFade_CursorMovtCounter = 0;

                if ((float)m_SuperHudAlpha < m_fSuperHudFade_MaxAlpha)
                {
                    SetSuperHUDAlpha(m_fSuperHudFade_MaxAlpha);
                }
            }

            if (!m_bSuperHudVisible)
            {
                m_bSuperHudVisible = true;
                _globals._pAptViewer->NewCallFunction("hudShowButtons", NULL, NULL, 0);

                if ((float)m_SuperHudAlpha < m_fSuperHudFade_MaxAlpha)
                {
                    SetSuperHUDAlpha(m_fSuperHudFade_MaxAlpha);
                }

                if (m_pMOTTarget)
                {
                    m_openedPanel = eSidePanelVisible_Motives;
                    m_pMOTTarget->ShowMotives();
                    UIAUDIO::Instance()->PlaySound(kSample_ui_open);
                }
            }
        }
        else if (m_bSuperHudVisible)
        {
            m_bSuperHudVisible = false;
            _globals._pAptViewer->NewCallFunction("hudHideButtons", NULL, NULL, 0);
            CloseSidePanels();
        }
    }
#endif

    if (m_deferredLoadCounter < kDeferredLoadDone)
    {
        switch (m_deferredLoadCounter)
        {
            case kDeferredLoadSWS:
                IncPause(false);
                if (!m_pSWSTarget)
                {
                    m_pSWSTarget = new SWSTarget();
                }
                break;
            case kDeferredLoadMOT:
                if (!m_pMOTTarget)
                {
                    m_pMOTTarget = new MOTTarget();
                }
                break;
            case kDeferredLoadRSP:
                if (!m_pRSPTarget)
                {
                    m_pRSPTarget = new RSPTarget();
                }
                break;
            case kDeferredLoadUnused3:
                break;
            case kDeferredLoadMOD:
                if (!m_pMODTarget)
                {
                    m_pMODTarget = new MODTarget();
                }
                break;
            case kDeferredLoadMDI:
                if (!m_pMDITarget)
                {
                    m_pMDITarget = new MDITarget();
                }
                break;
            case kDeferredLoadFinish:
                m_deferredLoadCounter = kDeferredLoadDone;
                ReleasePause(false);
                EnableSpeedControls(true);
                break;
            default:
                if (m_deferredLoadCounter >= kDeferredLoadMaxSteps)
                {
                    m_deferredLoadCounter = kDeferredLoadDone;
                }
                break;
        }

        m_deferredLoadCounter++;
        return;
    }

    if (m_deferredLoadCounter < kDeferredLoadDone)
    {
        return;
    }

    UpdateSpeedControls();
    m_time += _dt;

    count++;
    int slice = count % kNumUpdateSlices;

    if (_globals._pSelectedSim)
    {
        switch (slice)
        {
            case 0:
                if (m_pMODTarget)
                {
                    m_pMODTarget->UpdateMood();
                }
                break;
            case 1:
            case 2:
                if (m_pRSPTarget)
                {
                    m_pRSPTarget->UpdateRelationshipSidePanel();
                }
                break;
            case 3:
            case 5:
                break;
            case 4:
                if (m_pMOTTarget)
                {
                    m_pMOTTarget->UpdateMotiveBars(false);
                }
                break;
        }

        EController* pController = _pCtrlMan->GetPlayerController();
        if (m_openedPanel == eSidePanelVisible_Motives || m_openedPanel == eSidePanelVisible_RelationshipSidePanel)
        {
            bool textCalloutPressed = false;
            if (pController && pController->GetCmdDown(ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, m_filterId))
            {
                textCalloutPressed = true;
            }

            if (m_openedPanel == eSidePanelVisible_RelationshipSidePanel)
            {
                if (m_textButtonPressed != textCalloutPressed && m_pRSPTarget)
                {
                    m_textButtonPressed = textCalloutPressed;
                    m_pRSPTarget->SetTextButtonPressed(textCalloutPressed);
                    m_pMODTarget->SetTextButtonPressed(m_textButtonPressed);
                }
            }
            else if (m_openedPanel == eSidePanelVisible_Motives && m_textButtonPressed != textCalloutPressed &&
                     m_pMOTTarget)
            {
                m_textButtonPressed = textCalloutPressed;
#if !defined(EA_PLATFORM_REVOLUTION)
                m_pMOTTarget->SetTextButtonPressed(textCalloutPressed);
#endif
                m_pMODTarget->SetTextButtonPressed(m_textButtonPressed);
            }
        }

        bool cancelPressed;
        if (pController && pController->GetCmdDown(ECTRL_CMD_CANCEL, m_filterId))
        {
            cancelPressed = true;
        }
        else
        {
            cancelPressed = false;
        }

#if defined(EA_PLATFORM_REVOLUTION)
        if (cancelPressed != m_cancelButtonPressed && !IsSimSwitcherActive())
#else
        if (cancelPressed != m_cancelButtonPressed)
#endif
        {
            if (!cancelPressed)
            {
                bool notifySim = true;
                if (_globals._pSelectedSim && m_pActionMenu && _globals._pSelectedSim->CancelLastAction())
                {
                    m_pActionMenu->SetBackdrop(true);
                    UIAUDIO::Instance()->PlaySound(kSample_ui_back);
                    notifySim = false;

                    InteractorModule::InteractorManager* interactorManager =
                        InteractorModule::InteractorManager::GetSingleton();
                    bool interactorInitialized = interactorManager->IsInitialized();
                    if (interactorInitialized)
                    {
                        InteractorModule::DirectInteractor* dc_interactor =
                            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                                0, InteractorModule::DIRECT_INTERACTOR);
                        if (dc_interactor)
                        {
                            dc_interactor->ClearUsingEdithMenu();
                        }
                    }
                }

                if (notifySim)
                {
                    GetSimulator()->NotifySimOfCancel();
                }
            }

            m_cancelButtonPressed = cancelPressed;
        }

        if (m_fastforwardTimer > 0)
        {
            m_fastforwardTimer--;

#if defined(EA_PLATFORM_REVOLUTION)
            if (m_fastforwardTimer == 0 && m_fastForwardState != eFastForwardState_pause)
#else
            if (m_fastforwardTimer == 0)
#endif
            {
                DisplayFastForwardState(eFastForwardState_none);
            }
        }
    }

    if (m_pITBTarget)
    {
        m_pITBTarget->UpdateIntroThoughtBalloon();
    }

    if (m_deleteRMDTarget)
    {
        if (m_pRMDTarget)
        {
            SAFE_DELETE(m_pRMDTarget);
        }

        m_deleteRMDTarget = false;
        ReleasePause(false);
    }

    if (m_spawnRMD && !_globals.m_pG2DTarget->IsG2DSpawned())
    {
        m_pRMDTarget = new RMDTarget(m_rmdType, m_rmdUnlockIndex);
        m_spawnRMD = false;
    }

    if (ShouldH2DBeVisible())
    {
        if (!m_pMODTarget->IsMoodActive())
        {
            m_pMODTarget->ShowMood();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
        }
    }
    else
    {
        if (m_pMODTarget->IsMoodActive())
        {
            m_pMODTarget->HideMood();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
        }

        if (m_pMOTTarget)
        {
            m_pMOTTarget->HideMotives();
            m_pMODTarget->HideMood();
        }
        if (m_pRSPTarget)
        {
            m_pRSPTarget->HideRelationshipSidePanel();
        }

#if defined(EA_PLATFORM_REVOLUTION)
        CURTarget::Instance()->SetCursorAlpha(0);
#endif
    }

    if (_globals.m_pG2DTarget->IsG2DActive())
    {
        DisplayFastForwardState(eFastForwardState_none);
    }

    if (m_pITBTarget && m_pITBTarget->GetUserReadTime() < -5.0f)
    {
        SAFE_DELETE(m_pITBTarget);
    }

    if (notifyKFTCompleteOccured && m_pKFTTarget)
    {
        SAFE_DELETE(m_pKFTTarget);
        ReleasePause(false);
        notifyKFTCompleteOccured = 0;
    }

    if (!_gd.IsAuthorMode() && m_endOfGameFlag)
    {
        if (!GetSimulator()->IsPaused())
        {
            switch (m_gameOverStage)
            {
                case kGameOverStageStart:
                    delayTimer = 0.0001f;
                    m_gameOverStage++;
                    break;
                case kGameOverStageDelay:
                    delayTimer -= _dt;
                    if (delayTimer < 0.0f)
                    {
                        m_gameOverStage++;
                    }
                    break;

                case kGameOverStageLockControls:
                    _globals._pAptViewer->PopAptButtonFilter(m_filterId);
                    m_filterId = pushAptButtonFilterALL(m_className);
                    delayTimer = 60.0f;

                    UnInstallSetVariableCommand(H2D_SQUARE);
                    UnInstallSetVariableCommand(H2D_PAUSE);
                    UnInstallSetVariableCommand(H2D_SELECT);
                    UnInstallSetVariableCommand(H2D_CANCEL);
                    UnInstallSetVariableCommand(H2D_R2);

                    EnableSpeedControls(false);
                    m_gameOverStage++;
                    break;

                case kGameOverStageShowMessage:
                {
                    m_enableGameOverDraw = true;

                    EController* pController = _pCtrlMan->GetPlayerController();
                    if (pController && pController->GetCmdDown(ECTRL_CMD_PAUSE, m_filterId))
                    {
                        m_gameOverStage++;
                    }

                    if (delayTimer < 54.0f)
                    {
                        EController* pController = _pCtrlMan->GetPlayerController();
                        if (pController && (pController->GetCmdDown(ECTRL_CMD_SELECT, m_filterId) ||
                                            pController->GetCmdDown(ECTRL_CMD_CANCEL, m_filterId)))
                        {
                            m_gameOverStage++;
                        }
                        delayTimer = 30.0f;
                    }

                    delayTimer -= _dt;
                    break;
                }

                case kGameOverStageQuit:
                default:
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
                    break;
            }
        }
    }
    else
    {
        m_gameOverStage = kGameOverStageStart;
    }
}

void H2DTarget::Draw(ERC* prc)
{
    if (!m_enableGameOverDraw)
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (_globals.m_pTRCTarget->IsShowing())
    {
        return;
    }
#endif

    BString2 gameOverString;
    gameOverString = _globals.GetNewUIString("gameover", NULL);

    AptParagraph paragraph;
    EVec4 vColor(0.99f, 0.99f, 0.51f, 1.0f);
    EVec2 vTL(64.0f, 201.59999f);
    EVec2 vBR(576.0f, 246.4f);

    float ew = 0.1f;
    float drawAreaWidth = vBR.x - vTL.x;
    drawAreaWidth *= 1.0f - ew;

    float fontSize = 50.0f;
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Center, gameOverString.c_str());
    float printWidth = paragraph.GetPrintWidth();
    while (printWidth > drawAreaWidth && fontSize > 9.0f)
    {
        fontSize -= 0.2f;
        paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Center, gameOverString.c_str());
        printWidth = paragraph.GetPrintWidth();
    }

    EMat4 mat;
    mat.Id();
    mat.PostScale(1.0f + ew, 1.0f, 1.0f);
    mat.PostTranslate((SCREEN_WIDTH * ew) / -2.0f, 0.0f, 0.0f);

    _globals.m_pFont->SetColor(vColor);
    EVec4 vColorScale(1.0f);
    EVec4 vColorTranslate(0.0f);

    m_pFont->Select(prc);
    prc->ZTest(false, E_ZTEST_LEQUAL, 1, 0);
    paragraph.Draw(prc, &mat, &vColorScale, &vColorTranslate);
}

int CountWallSellItems(const InteractorModule::WallManipulator::CallbackData* pData)
{
    int count = 0;
    for (eastl::vector<InteractorModule::InvStock, eastl::allocator>::const_iterator it =
             pData->m_returnedDoorWindowSellList.begin();
         it != pData->m_returnedDoorWindowSellList.end(); ++it)
    {
        count += it->count;
    }

    for (eastl::vector<InteractorModule::PatternSellCount, eastl::allocator>::const_iterator it =
             pData->m_returnedPaperSellList.begin();
         it != pData->m_returnedPaperSellList.end(); ++it)
    {
        count += it->sellCount;
    }

    for (eastl::vector<InteractorModule::FenceSellCount, eastl::allocator>::const_iterator it =
             pData->m_returnedFenceSellList.begin();
         it != pData->m_returnedFenceSellList.end(); ++it)
    {
        count += it->sellCount;
    }

    if (count > 0 && GetObjectModule()->IsBuyAndBuildDisabled())
    {
        count = 0;
    }

    return count;
}

void H2DTarget::IncPause(bool playMusic)
{
    if (m_nPauseRefCount == 0)
    {
        if (GetSimulator())
        {
            GetSimulator()->Pause();
        }

        if (playMusic && GetSoundPlayer())
        {
            GetSoundPlayer()->PauseSounds();
        }
    }

    if (playMusic && GetSoundPlayer())
    {
        GetSoundPlayer()->SetGameMode(snd::kBuildBuy);
    }

    m_nPauseRefCount++;
}

void H2DTarget::ReleasePause(bool playMusic)
{
    if (m_nPauseRefCount != 0)
    {
        m_nPauseRefCount--;
    }

    if (m_nPauseRefCount <= 1 && playMusic && GetSoundPlayer() && GetSimulator())
    {
        GetSoundPlayer()->SetGameMode(snd::kLive);
        GetSoundPlayer()->ResumeSounds();
    }

    if (m_nPauseRefCount == 0 && GetSimulator() && GetSoundPlayer())
    {
        GetSimulator()->Resume();

        if (_gd.m_pH2DTarget)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            _gd.m_pH2DTarget->m_WiiMoteToGridInteractor.ValidateRow(0, true);
#endif
        }
    }
}

bool H2DTarget::CloseSidePanels() const
{
    bool ret = false;
    if (m_pMOTTarget && m_pMOTTarget->HideMotives())
    {
        ret = true;
    }

    if (m_pRSPTarget && m_pRSPTarget->HideRelationshipSidePanel())
    {
        ret = true;
    }

    return ret;
}

void H2DTarget::SelectedPersonChanged(cXPerson* person)
{
    CleanupModelessDialogs();

    if (m_pMOTTarget)
    {
        m_pMOTTarget->SelectedPersonChanged(person);
    }

    bool isPet = person->IsPet();
    if (m_pMODTarget)
    {
        m_pMODTarget->SetPetMode(isPet);
    }

    if (isPet)
    {
        bool panelBroughtDown = false;
        if (m_openedPanel == eSidePanelVisible_RelationshipSidePanel)
        {
            m_pRSPTarget->HideRelationshipSidePanel();
            panelBroughtDown = true;
        }

        if (panelBroughtDown)
        {
            m_pMODTarget->SetDpadIcons(MODTarget::eSidePanelIcon_None);
            m_pMODTarget->SetTextButtonPressed(false);
            m_openedPanel = eSidePanelVisible_None;
        }
    }

    if (_gd.GetPlayerCamera())
    {
        _gd.GetPlayerCamera()->CenterOnSelectedSim();
    }
}

bool H2DTarget::SpawnRewardMomentDialog(int type, int unlockIndex)
{
    m_rmdType = type;
    m_rmdUnlockIndex = unlockIndex;
    m_spawnRMD = true;
    IncPause(false);
    return true;
}

void H2DTarget::ACTCancelModeExited()
{
    if (!m_cancelModeEnabled)
    {
        return;
    }

    m_cancelModeEnabled = false;
    if (m_cancelModeFilter)
    {
        _globals._pAptViewer->PopAptButtonFilter(m_cancelModeFilter);
        m_cancelModeFilter = 0;

        if (m_pMODTarget)
        {
            m_pMODTarget->RestoreLastDPadVisualState();
        }
    }
}

void H2DTarget::SpawnIntroThoughtBalloon(UIDialog* pDialog)
{
    if (!m_pITBTarget)
    {
        m_pITBTarget = new ITBTarget();
    }

    m_pITBTarget->SpawnIntroThoughtBalloon(pDialog);
}

void H2DTarget::CleanupIntroThoughtBalloon() { SAFE_DELETE(m_pITBTarget); }

void H2DTarget::SpawnModelessDialog(UIDialog* pDialog)
{
    if (m_pMDITarget)
    {
        m_pMDITarget->SpawnModelessDialog(pDialog);
    }
}

void H2DTarget::TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                        char* titleid,
                                        char* bodyid,
                                        bool bUseNewUIStrings,
                                        bool bMarkDialogAsViewed,
                                        void (*pTutorialDialogCallback)(int))
{
    m_tutorialManager.TryCreateTutorialDialog(index, titleid, bodyid, bUseNewUIStrings, bMarkDialogAsViewed,
                                              pTutorialDialogCallback);
}

void H2DTarget::CleanupModelessDialogs()
{
    if (m_pMDITarget)
    {
        m_pMDITarget->CleanupModelessDialogs();
    }
}

int H2DTarget::CountModelessDialogs()
{
    if (m_pMDITarget)
    {
        return m_pMDITarget->CountModelessDialogs();
    }
    return 0;
}

void H2DTarget::AddAction(const Interaction* a, const BString2& b, unsigned int c, ERShader* d, unsigned int e) const
{
    if (m_pACTTarget)
    {
        m_pACTTarget->AddAction(a, b, c, d, e);
    }
}

void H2DTarget::AddActionSimSwitcher(const Interaction* a,
                                     const BString2& b,
                                     unsigned int c,
                                     ERShader* d,
                                     unsigned int e) const
{
    if (m_pSWSTarget)
    {
        m_pSWSTarget->AddAction(a, b, c, d, e);
    }
}

void H2DTarget::ActivateSimSwitcher()
{
    if (m_pSWSTarget)
    {
        m_pSWSTarget->ActivateSimSwitcher();
    }
}

void H2DTarget::DeactivateSimSwitcher()
{
    if (m_pSWSTarget)
    {
        m_pSWSTarget->DeactivateSimSwitcher();
    }
}

bool H2DTarget::IsSimSwitcherActive()
{
    if (m_pSWSTarget)
    {
        return m_pSWSTarget->IsSimSwitcherActive();
    }
    return false;
}

cXPerson* H2DTarget::GetSimSwitcherPlayer()
{
    if (m_pSWSTarget)
    {
        return m_pSWSTarget->GetSimSwitcherPlayer();
    }
    return NULL;
}

void H2DTarget::RemoveAction(const Interaction* a) const
{
    if (m_pACTTarget)
    {
        m_pACTTarget->RemoveAction(a);
    }
}

void H2DTarget::RemoveAllActions() const
{
    if (m_pACTTarget)
    {
        m_pACTTarget->RemoveAllActions();
    }
}

bool H2DTarget::IsActionQueueAvailable() const
{
    bool rc = false;
    if (m_pACTTarget)
    {
        rc = m_pACTTarget->IsActionQueueAvailable();
    }
    return rc;
}

bool H2DTarget::IsActionMenuFlashReady()
{
    bool rc = false;
    if (m_pActionMenu)
    {
        rc = m_pActionMenu->IsActionMenuFlashReady();
        if (!rc && m_time > 3.0f)
        {
            rc = true;
        }
    }
    return rc;
}

void H2DTarget::MOTInWarning(int n) const
{
    if (m_pMODTarget)
    {
        m_pMODTarget->SetWarning(n);
    }
}

void H2DTarget::RewardMomentDialogClosed() { m_deleteRMDTarget = true; }

bool H2DTarget::ShouldH2DBeVisible() const
{
    if (!_gd.m_pHUDTarget)
    {
        return false;
    }
    if (!GetSimulator() || !_gd.m_bInGamePlay || !_gd.m_bInLevel ||
        (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl() &&
         _globals.m_pCameraDirector->GetLetterBox()) ||
        (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsForceDisableHud()) ||
        _globals.m_bGotoTransportMode || _globals.m_bGotoStartMode ||
        _gd.m_pHUDTarget->GetHudTransitionTarget() != HUDTarget::kHudTransitionNone ||
        LoadingScreenStateMachine::LoadInProgress())
    {
        return false;
    }
    return true;
}

static const int kFastForwardIconFrames = 6;

void H2DTarget::DisplayFastForwardState(H2DTarget::eFastForwardState state)
{
    if (state == m_fastForwardState)
    {
        m_fastforwardTimer = kFastForwardIconFrames;
        return;
    }
    if (_globals.m_pG2DTarget->IsG2DSpawned() && !_globals.m_pG2DTarget->IsG2DActive())
    {
        return;
    }

    m_reflow.OpenReflowBlock();

    switch (m_fastForwardState)
    {
        case eFastForwardState_fast:
            m_reflow.Reflow_Id("H2D_fastforward_swf");
            m_reflow.Reflow_Visibility(false);
            break;
        case eFastForwardState_very_fast:
            m_reflow.Reflow_Id("H2D_veryfastforward_swf");
            m_reflow.Reflow_Visibility(false);
            break;
        case eFastForwardState_pause:
            m_reflow.Reflow_Id("H2D_pause_swf");
            m_reflow.Reflow_Visibility(false);
            break;
        case eFastForwardState_none:
        default:
            break;
    }

    m_fastForwardState = state;

    bool hasId = false;
    switch (state)
    {
        case eFastForwardState_fast:
            m_reflow.Reflow_Id("H2D_fastforward_swf");
            m_reflow.Reflow_Visibility(true);
            m_fastforwardTimer = kFastForwardIconFrames;
            hasId = true;
            break;
        case eFastForwardState_very_fast:
            m_reflow.Reflow_Id("H2D_veryfastforward_swf");
            m_reflow.Reflow_Visibility(true);
            m_fastforwardTimer = kFastForwardIconFrames;
            hasId = true;
            break;
        case eFastForwardState_pause:
            m_reflow.Reflow_Id("H2D_pause_swf");
            m_reflow.Reflow_Visibility(true);
            m_fastforwardTimer = kFastForwardIconFrames;
            hasId = true;
            break;
        case eFastForwardState_none:
        default:
            break;
    }

    if (hasId && _pGfx->GetWiiWideScreen())
    {
        m_reflow.Reflow_X(128);
    }

    m_reflow.SubmitReflowBlock();
}

void H2DTarget::ShowPauseIcon(int player)
{
    m_reflow.ResetVisibility("H2D_pause_swf", true);
    m_pausePlayer = player;
    m_pauseTimer = kFastForwardIconFrames;
}

void H2DTarget::HidePauseIcon()
{
    m_reflow.ResetVisibility("H2D_pause_swf", false);
    m_pausePlayer = 0;
    m_pauseTimer = 0;
}

void H2DTarget::RelationshipChangeOccured(int n)
{
    if (n < 0)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_relationship_down);
    }
    else if (n > 0)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_relationship_up);
    }

    if (m_pRSPTarget && m_pRSPTarget->IsRelationshipSidePanelActive())
    {
        m_pRSPTarget->RelationshipChangeOccured();
    }
    if (m_pMODTarget)
    {
        m_pMODTarget->RelationshipChangeOccured();
    }
}

void H2DTarget::UpdateSpeedControls()
{
    if (!m_EnableSpeedControls)
    {
        return;
    }
    if (_gd.IsAuthorMode())
    {
        return;
    }

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    m_nLastSpeedButtons = m_nSpeedButtons;
    m_nSpeedButtons &= kSpeedButtonUnknown2;

#if !defined(EA_PLATFORM_REVOLUTION)
    if (pCtrl->GetCmdDown(ECTRL_CMD_SLOW_TIME, m_filterId))
    {
        m_nSpeedButtons |= kSpeedButtonPause;
    }
#endif

    if (pCtrl->GetCmdDown(ECTRL_CMD_SPEED_TIME, m_filterId))
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (m_bIsPaused)
        {
            ReleasePause(false);
            m_reflow.ResetVisibility("H2D_pause_swf", false);
            m_bIsPaused = !m_bIsPaused;
        }
#endif

        m_nSpeedButtons |= kSpeedButtonSpeedTime;
    }

    m_nLastSpeedState = m_nSpeedState;

    ObjectModule* pObj = GetObjectModule();
    if (pObj->IsFamilyMemberAwakeAndVisible() || (_globals.m_pPiP->IsPipActive() && _globals.m_pPiP->SlowDownGame()))
    {
        m_nSpeedState = cSimulator::kSpeedMed;
    }
    else
    {
        m_nSpeedState = cSimulator::kSpeedVeryFast;
    }

    bool bShouldPause = m_nSpeedButtons & kSpeedButtonPause;
#if defined(EA_PLATFORM_REVOLUTION)
    bool bIsPaused = m_nLastSpeedState == kSpeedStatePaused;
    bShouldPause =
        !(m_nSpeedButtons & kSpeedButtonSpeedTime) && ((bShouldPause && !bIsPaused) || (bIsPaused && !bShouldPause));
#endif

    if (bShouldPause)
    {
        m_nSpeedState = kSpeedStatePaused;
    }
    else if (m_nSpeedState != cSimulator::kSpeedVeryFast &&
             (m_nSpeedButtons & kSpeedButtonSpeedTime) == kSpeedButtonSpeedTime)
    {
        m_nSpeedState = cSimulator::kSpeedFast;
    }

    if (m_nSpeedState == cSimulator::kSpeedFast && !_globals.IsFastForwardEnabled())
    {
        m_nSpeedState = cSimulator::kSpeedMed;
    }

    switch (m_nSpeedState)
    {
        case kSpeedStatePaused:
            DisplayFastForwardState(eFastForwardState_pause);
            break;
        case cSimulator::kSpeedFast:
            DisplayFastForwardState(eFastForwardState_fast);
            break;
        case cSimulator::kSpeedVeryFast:
            DisplayFastForwardState(eFastForwardState_very_fast);
            break;
    }

    if (m_nLastSpeedState == m_nSpeedState)
    {
        return;
    }

    unsigned int soundid = 0;
    if (m_nSpeedState == kSpeedStatePaused)
    {
        soundid = kSample_ui_speed_1_to_0;
        IncPause(false);
    }
    else
    {
        if (m_nLastSpeedState == kSpeedStatePaused)
        {
            ReleasePause(false);
        }

        if (m_nSpeedState == cSimulator::kSpeedFast || m_nSpeedState == cSimulator::kSpeedVeryFast)
        {
            soundid = kSample_ui_speed_1_to_2;
        }
        else if (m_nSpeedState == cSimulator::kSpeedMed)
        {
            if (m_nLastSpeedState == cSimulator::kSpeedFast)
            {
                soundid = kSample_ui_speed_2_to_1;
            }
            else
            {
                soundid = kSample_ui_speed_0_to_1;
            }
        }

        GetSimulator()->SetSpeed((cSimulator::SimSpeed)m_nSpeedState);
    }

    if (soundid != 0 && UIAUDIO::Instance())
    {
        UIAUDIO::Instance()->PlaySound(soundid);
    }
}

bool H2DTarget::EnableSpeedControls(bool enableSpeedControls)
{
    m_EnableSpeedControls = enableSpeedControls;
    return true;
}

bool H2DTarget::AutolaunchCrafting(int mode)
{
    PLNTarget::m_object = (KFTTarget::eKFTType)mode;
    bool rc = false;

    PlanManager* pPlanManager = PlanManager::GetInstance();
    const Plan* pPlanData = pPlanManager->GetPlan(KFTTarget::eKFTType_none, NULL, mode);
    if (!pPlanData)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        return false;
    }

    KFTTarget::eKFTType clothingType = KFTTarget::eKFTType_none;
    KFTTarget::eKFTType nonClothingType = KFTTarget::eKFTType_none;
    bool twoNonClothingTypesFound = false;
    do
    {
        // POTENTIAL RETAIL BUG: a plan's type is 1..6, never a clothing craft type
        if (KFTTarget::IsClothingType((KFTTarget::eKFTType)pPlanData->type))
        {
            clothingType = (KFTTarget::eKFTType)pPlanData->type;
        }
        else if (nonClothingType == KFTTarget::eKFTType_none)
        {
            nonClothingType = (KFTTarget::eKFTType)pPlanData->type;
        }
        else if (pPlanData->type != nonClothingType)
        {
            twoNonClothingTypesFound = true;
        }

        pPlanData = pPlanManager->GetPlan(KFTTarget::eKFTType_none, pPlanData, mode);
    } while (pPlanData != NULL);

    IncPause(false);

    if (twoNonClothingTypesFound ||
        (clothingType != KFTTarget::eKFTType_none && nonClothingType != KFTTarget::eKFTType_none))
    {
        _gd.m_CraftingMode = GameData::kCraftingModePlans;
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_PLANS);
        rc = true;
    }
    else if (clothingType != KFTTarget::eKFTType_none)
    {
        _gd.m_CraftingMode = GameData::kCraftingModeClothingPlans;
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_CLOTHING_PLANS);
        rc = true;
    }
    else if (nonClothingType != KFTTarget::eKFTType_none)
    {
        _gd.m_CraftingMode = GameData::kCraftingModeDirect;
        m_pKFTTarget = new KFTTarget((KFTTarget::eKFTType)mode, this);
        rc = true;
    }

    return rc;
}

signed short H2DTarget::GetCraftingResult() { return KFTTarget::m_planCrafted; }

void H2DTarget::ToggleHutObjectTransparency()
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_mode_change);

    switch (_globals.m_drawTransparentObjects)
    {
        case eDrawTransparentObjects_none:
            _globals.m_drawTransparentObjects = eDrawTransparentObjects_roof;
            break;
        case eDrawTransparentObjects_roof:
            _globals.m_drawTransparentObjects = eDrawTransparentObjects_hut_objects;
            break;
        case eDrawTransparentObjects_hut_objects:
            _globals.m_drawTransparentObjects = eDrawTransparentObjects_none;
            break;
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void H2DTarget::RegisterMotivesForDPD(int x, int y, int c, int d)
{
    char keyString[32];
    Sprintf(keyString, "%d:%d:0:%d:%d:%d", x, y, kHudItemMotives, c, d);
    m_WiiMoteToGridInteractor.AddKey(keyString);
}
#endif

void H2DTarget::NotifyLotEndOccured() {}

void H2DTarget::NotifyLotStartOccured()
{
    if (m_pMOTTarget)
    {
        m_pMOTTarget->UpdateMotiveBars(true);
    }
}
