#include "target/game/interactor/rayinteractor.h"
#include "common/base/core/e_debug.h"
#include "target/game/interactor/raypicker.h"
#include "target/game/ui/core/uisupport.h"
#include "common/base/core/e_array.h"
#include "target/game/esim.h"
#include "common/base/core/e_vec3.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/camera.h"
#include "target/game/cameramanager.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/eorhouse.h"
#include <float.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/skeleton_enums.h"

EVec3 InteractorModule::RayInteractor::s_invalidPos(-1000.0f);
const float InteractorModule::RayInteractor::m_closeToSimThreshold = 0.0625f;
const float InteractorModule::RayInteractor::s_distanceToCutAfterSelect2 = 9.0f;
const float InteractorModule::RayInteractor::s_beamStartGrowTime = 0.5f;
const float InteractorModule::RayInteractor::s_beamGrowDuration = 1.0f;
const unsigned short InteractorModule::RayInteractor::m_TextureWidth = 128;
const unsigned short InteractorModule::RayInteractor::m_TextureHeight = 64;
const unsigned char InteractorModule::RayInteractor::m_TextureDepth = 32;
InteractorModule::RayInteractor* InteractorModule::RayInteractor::m_SingletonRayInteractor = NULL;
float InteractorModule::RayInteractor::m_FloorPosScaleFactor = 5.0f;
float InteractorModule::RayInteractor::m_CameraSpeedScaleFactor = 2.0f;
float InteractorModule::RayInteractor::m_ScreenWidth = SCREEN_WIDTH;
float InteractorModule::RayInteractor::m_ScreenHeight = SCREEN_HEIGHT;
float InteractorModule::RayInteractor::m_sCameraPanningSpeed = 10.0f;
float InteractorModule::RayInteractor::m_LotScaleFactor = 0.1f;
float InteractorModule::RayInteractor::m_sMinimumCameraTurnRadius = 6.0f;

#if defined(EA_PLATFORM_REVOLUTION)
static const int kRayInteractorCursorLeft = -50;
static const int kRayInteractorCursorRight = SCREEN_WIDTH + 20;
static const int kRayInteractorCursorTop = -35;
static const int kRayInteractorCursorBottom = SCREEN_HEIGHT + 20;
#else
static const int kRayInteractorCursorLeft = 40;
static const int kRayInteractorCursorRight = SCREEN_WIDTH - 40;
static const int kRayInteractorCursorTop = 40;
static const int kRayInteractorCursorBottom = 358;
#endif

static const float kMaxGroundHeight = 2.0f;
static const float kRayFloorHeight = 0.05f;
static const float kPickRadiusGrowth = 0.2f;
static const float kMinPickAlpha = 0.5f;

InteractorModule::RayInteractor::RayInteractor()
    : m_time(0.0f)
    , m_timeToSnap(0.0f)
    , m_bSetupCutToSimWasRequested(false)
    , m_bRequestedImmediateCutTo(false)
    , m_savePlumbBobShadowId(-1)
    , m_pPlumbBob(NULL)
    , m_LastSelectedRayIntersectPos(EVec3(0.0f, 0.0f, -1.0f))
    , m_bSquareKeyPressed(false)
    , m_bResetArrow(false)
    , m_bObjectHighlighted(false)
    , m_NearestWall(NULL)
    , m_RayDirectionLast(0.0f)
    , m_simSwitcherMode(false)
    , m_simSwitcherCountDown(0)
    , m_CursorTracker(kRayInteractorCursorLeft,
                      kRayInteractorCursorRight,
                      kRayInteractorCursorTop,
                      kRayInteractorCursorBottom)
    , m_CursorPoint(0.0f, 0.0f)
    , m_CameraDelta(0.0f, 0.0f)
{
    m_SingletonRayInteractor = this;
    m_interestFade = PyramidFade::kInterestFade_NonInteractableObjects;
    ResetCursor();
    m_RayPicker.SetMultisamplingOn(true);
}

InteractorModule::RayInteractor::~RayInteractor()
{
    if (m_simSwitcherMode && _gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->DeactivateSimSwitcher();
    }

    m_SingletonRayInteractor = NULL;
}

void InteractorModule::RayInteractor::OnCreate()
{ InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this); }

void InteractorModule::RayInteractor::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

void InteractorModule::RayInteractor::OnStart(const InteractorModule::Interactor::InteractorParams*)
{
    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
        { ECTRL_CMD_OPEN_XAM_BASE, InteractorInputManager::EICMD_ACCEPT_3 },
        { ECTRL_CMD_CHANGE_CONTROL_MODE, InteractorInputManager::EICMD_CHANGE_CONTROL_MODE },
        { ECTRL_CMD_SWITCH_SIM_LEFT, InteractorInputManager::EICMD_SWITCH_SIM_PREV },
#if defined(EA_PLATFORM_REVOLUTION)
        { ECTRL_CMD_CONTROLLER_CURSOR_X, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X },
        { ECTRL_CMD_CONTROLLER_CURSOR_Y, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y }
#endif
    };

    InteractorInputManager::StickSemantic stickSems[] = {
        { E_STICK_LEFT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CURSOR_TRANSLATE_X },
        { E_STICK_LEFT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y },
        { E_STICK_RIGHT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
        { E_STICK_RIGHT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y }
    };

    m_playerId = 0;
    InteractorManager::GetInputManager()->OpenSession(m_playerId, this, EAArrayCount(butSems), butSems,
                                                      EAArrayCount(stickSems), stickSems, "RayInteractor",
                                                      EController::kDefaultFilterPriority);

#if defined(EA_PLATFORM_REVOLUTION)
    m_bCameraSetup = false;
#endif
    SetupCamera();
    m_pos = s_invalidPos;
    ResetInputState();

    m_pPlumbBob = PlumbBob::GetPlumbob();
    m_pCamera = NULL;
    m_lastRumbleWell = EVec3(0.0f);
    m_bSetupCutToSimWasRequested = false;
    m_bPlumbBobReturnHasStarted = false;
    m_bPlumbBobParticlesInitialized = false;

    m_state = FOLLOWING_SIM;
    m_time = 0.0f;

    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "RayInteractor::OnStart");
    SetBaseCursorStateAndHighlight(CURTarget::kCursorState_Arrow, false);

    m_SingletonRayInteractor = this;
    m_NearestWall = NULL;
    m_bObjectHighlighted = false;
    m_bResetArrow = false;
    m_bSquareKeyPressed = false;
    ResetCursor();

    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::kTutorial_ClassicControl,
                                                  "intro_classic_control_title", "intro_classic_control", true, true,
                                                  NULL);
    }
}

void InteractorModule::RayInteractor::OnStop()
{
    _globals._playerInteractorType[m_playerId] = RAY_INTERACTOR;
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    m_pPlumbBob = PlumbBob::GetPlumbob();
    if (m_pPlumbBob)
    {
        m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
    }

    m_LastSelectedRayIntersectPos.z = -1.0f;
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "RayInteractor::OnStop");
    m_SingletonRayInteractor = NULL;

    m_RayHitObjectList.clear();
    m_FinalObjectsHitByRay.clear();
    m_vNearestWalls.clear();
    m_NearestWall = NULL;
    m_bObjectHighlighted = false;
}

void InteractorModule::RayInteractor::ParseControls()
{
    m_bStickCentered[kCameraStick] = false;
    m_bStickCentered[kMoveStick] = false;

    if (fabsf(m_StickInputValueRead[kMoveStick].x) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold &&
        fabsf(m_StickInputValueRead[kMoveStick].y) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold)
    {
        m_bStickCentered[kMoveStick] = true;
    }

    if (fabsf(m_StickInputValueRead[kCameraStick].x) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold &&
        fabsf(m_StickInputValueRead[kCameraStick].y) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold)
    {
        m_bStickCentered[kCameraStick] = true;
    }

    if (!m_bStickCentered[kMoveStick])
    {
        m_bSetupCutToSimWasRequested = false;
    }
}

void InteractorModule::RayInteractor::Update(float delta)
{
    DirectInteractor* dc_interactor =
        (DirectInteractor*)InteractorManager::GetSingleton()->GetPlayerInteractor(0, DIRECT_INTERACTOR);
    if (dc_interactor)
    {
        return;
    }

    if (m_bResetArrow)
    {
        ResetCursor();
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!m_bCameraSetup)
    {
        SetupCamera();
    }
#endif

    CastRay();
    CalculateCameraRotationPoint();
    Interactor::Update(delta);
    ParseControls();

    if (m_simSwitcherMode)
    {
        m_bSquareKeyPressed = false;
    }

    if (IsSimulatorPaused())
    {
        m_bSquareKeyPressed = false;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    bool menuAvail =
        _gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->IsMenuAvailable();
    bool paused = _gd.m_pH2DTarget && _gd.m_pH2DTarget->GetPauseMenuActive();
#endif

    if (!kHasControllerCursor || (!BlockInteractorUpdate() && !m_simSwitcherMode))
    {
#if defined(EA_PLATFORM_REVOLUTION)
        m_CursorTracker.Update(m_StickInputValueRead[kMoveStick], m_CursorPoint, m_CameraDelta, m_bSquareKeyPressed,
                               m_ControllerCursorPosition);
#else
        m_CursorTracker.Update(m_StickInputValueRead[kMoveStick], m_CursorPoint, m_CameraDelta, m_bSquareKeyPressed,
                               EVec2(0.0f));
#endif

        if (m_bSquareKeyPressed)
        {
            CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Panning);
        }
        else
        {
            CURTarget::Instance()->SetCursorState(m_BaseCursorState);
        }
    }
    else
    {
        m_CameraDelta.x = 0.0f;
        m_CameraDelta.y = 0.0f;
    }

    UpdateCameraPosition();
    UpdateInteractorOnFloorPosition();

    if (m_time < kMaxInteractorTime)
    {
        m_time += _dt;
    }

    EVec3 selectedSimPos;
    if (m_simSwitcherMode && _gd.m_pH2DTarget)
    {
        cXPerson* pNewPlayer = _gd.m_pH2DTarget->GetSimSwitcherPlayer();
        if (pNewPlayer && pNewPlayer != _globals._pSelectedSim)
        {
            _globals.SetSelectedPerson(pNewPlayer);
            if (_globals._pSelectedSim)
            {
                const FTilePt& simPos = _globals._pSelectedSim->GetLocation();
                EVec3 newInteractorPos;
                newInteractorPos.x = simPos.y.whole / (float)kFracsPerTile;
                newInteractorPos.y = simPos.x.whole / (float)kFracsPerTile;
                newInteractorPos.z = 0.0f;
                MoveToNewSim(newInteractorPos);
            }
        }

        if (m_simSwitcherMode)
        {
            bool forceReleaseSimSwitcher = false;
            if (!_globals._pSelectedSim || _gd.m_SimSwitcherLockout)
            {
                forceReleaseSimSwitcher = true;
            }
            else if (m_simSwitcherCountDown > 0 && --m_simSwitcherCountDown == 0)
            {
                forceReleaseSimSwitcher = true;
            }

            if (forceReleaseSimSwitcher)
            {
                m_simSwitcherCountDown = 0;
                m_simSwitcherMode = false;
                _gd.m_pH2DTarget->DeactivateSimSwitcher();
            }
        }
    }

    const cXPerson* pPerson = _globals._pSelectedSim;
    if (!pPerson)
    {
        return;
    }

    GetPersonPosition(&selectedSimPos, pPerson, false, true);
    FTilePt simTile(selectedSimPos.y, selectedSimPos.x);
    simTile.CenterOnTile();

    if (!m_bPlumbBobParticlesInitialized && !GetFixedWorld()->OutOfBounds(CTilePt(simTile, 0)))
    {
        if (m_pPlumbBob)
        {
            m_bPlumbBobParticlesInitialized = true;
            if (m_pos == s_invalidPos)
            {
                m_pos = selectedSimPos;
                m_pos.z = 0.0f;
            }
        }
    }

    if (m_pos == s_invalidPos)
    {
        m_pos.y = 1.0f;
        m_pos.x = 1.0f;
        m_pos.z = 0.0f;
    }

    if (m_pPlumbBob)
    {
        m_pPlumbBob->ClearFrameUpdateCount();
    }

    if (m_pCamera && !IsCameraDirectorInControl())
    {
        if (m_bSnapTo)
        {
            m_bSnapTo = false;
            m_pos = m_snapPos;
        }
        else
        {
            switch (m_state)
            {
                case FOLLOWING_SIM:
                    m_state = FREE_MOVE;
                    break;

                case FREE_MOVE:
                {
                    EVec2 vecToSimPos2D(selectedSimPos.x, selectedSimPos.y);
                    EVec2 curPos2D(m_pos.x, m_pos.y);
                    vecToSimPos2D -= curPos2D;
                    m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
                    m_pPlumbBob->SetTargetPos(&selectedSimPos);

                    if (m_bAction && _gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionMenuFlashReady())
                    {
                        m_state = WAITING_FOR_MENU;
                        ExecuteActionMenu();
                        m_bAction = false;
                    }
                    break;
                }

                case WAITING_FOR_MENU:
                    if (!m_bStickCentered[kMoveStick])
                    {
                        m_state = FREE_MOVE;
                    }
                    break;
            }
        }

        if (m_bSetupCutToSimWasRequested)
        {
            m_timeToSnap = 0.0f;
            MoveToNewSim(selectedSimPos);
        }
    }

    if (IsCameraDirectorInControl() && m_pPlumbBob)
    {
        ReturnPlumbobToSim(m_pPlumbBob, selectedSimPos);
    }

    if (m_pPlumbBob)
    {
        m_pPlumbBob->Update(m_playerId);
        m_pPlumbBob->GetExtents(m_extents);
        if (m_pPlumbBob->GetParticleVisibility())
        {
            E_ASSERT(!IsSimulatorPaused());
        }
        else
        {
            E_ASSERT(IsSimulatorPaused());
        }
    }
}

void InteractorModule::RayInteractor::GetInteractorInfo(InteractorModule::InteractorInfo& info)
{
    if (m_pos.x < 0.0f || m_pos.y < 0.0f)
    {
        return;
    }

    info.m_floorPos.x = m_pos.x;
    info.m_floorPos.y = m_pos.y;
    info.m_extents = m_extents;
}

void InteractorModule::RayInteractor::PreDraw(InteractorModule::InteractorVisualizer& v) { v.PreDraw(*this); }

void InteractorModule::RayInteractor::Draw(InteractorModule::InteractorVisualizer& v) { v.Draw(*this); }

bool InteractorModule::RayInteractor::CurrentHitPointisValid() const
{
    if (!CURTarget::Instance()->GetCursorHighlight() &&
        CURTarget::Instance()->GetCursorState() == CURTarget::kCursorState_Arrow)
    {
        return false;
    }

    return m_RayIntersectPos.z >= 0.0f;
}

void InteractorModule::RayInteractor::OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                        float)
{
    if (m_simSwitcherMode && cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE)
    {
        return;
    }

    cXPerson* player = _globals._pSelectedSim;
    if (player && player->IsInSocialMode() && !player->IsPet() &&
        (cmd == InteractorInputManager::EICMD_ACCEPT_1 || cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE ||
         cmd == InteractorInputManager::EICMD_SWITCH_SIM_NEXT || cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV))
    {
        return;
    }

    if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV && m_simSwitcherCountDown < kSimSwitcherRepeatFrames)
    {
        m_simSwitcherCountDown = kSimSwitcherRepeatFrames;

        bool doSwitch = true;
        CameraDirector* camDir = _globals.m_pCameraDirector;
        if (camDir && camDir->IsInControl())
        {
            if (camDir->CanCancel())
            {
                camDir->ReleaseCurrentCamera();
            }
            else
            {
                doSwitch = false;
            }
        }

        if (doSwitch && !m_simSwitcherMode && _globals._pSelectedSim && !_gd.m_SimSwitcherLockout && _gd.m_pH2DTarget)
        {
            m_simSwitcherMode = true;
            _gd.m_pH2DTarget->ActivateSimSwitcher();
        }
    }
}

void InteractorModule::RayInteractor::OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                       float)
{
    if (m_simSwitcherMode && cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE)
    {
        return;
    }

    cXPerson* player = _globals._pSelectedSim;
    if (!player)
    {
        return;
    }

    if (player->IsInSocialMode() &&
        (cmd == InteractorInputManager::EICMD_ACCEPT_1 || cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE ||
         cmd == InteractorInputManager::EICMD_SWITCH_SIM_NEXT || cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV))
    {
        return;
    }

    if (cmd == InteractorInputManager::EICMD_ACCEPT_1 &&
        (!player->IsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        if (CurrentHitPointisValid() || m_bObjectHighlighted == true)
        {
            m_bAction = true;
        }
    }
    else if (cmd == InteractorInputManager::EICMD_ACCEPT_2)
    {
        m_bSetupCutToSimWasRequested = true;
    }
    else if (cmd == InteractorInputManager::EICMD_ACCEPT_3)
    {
        m_bSquareKeyPressed = true;
    }
    else if (cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE)
    {
        if (_gd.m_pPAZTarget)
        {
            return;
        }

        Interactor::InteractorParams params;
        if (_globals.Cheats.m_enableAllInteractors)
        {
            params.type = SIM_INTERACTOR;
        }
        else
        {
            params.type = DIRECT_INTERACTOR;
        }

        params.iPlayerID = m_playerId;
        params.fnNotificationCallBack = NULL;
        params.uiCallbackUserData = 0;
        InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);

        if (_gd.m_pHUDTarget)
        {
            _gd.m_pHUDTarget->CloseMenu(false);
        }

        if (!_globals.Cheats.m_enableAllInteractors && player &&
            (!player->IsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
        {
            if (player->IsSleeping())
            {
                player->CancelAllButLastActions();
            }
            else
            {
                player->CancelAllActions();
            }
        }
    }
    else if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV)
    {
        bool doSwitch = true;
        CameraDirector* camDir = _globals.m_pCameraDirector;
        if (camDir && camDir->IsInControl())
        {
            if (camDir->CanCancel())
            {
                camDir->ReleaseCurrentCamera();
            }
            else
            {
                doSwitch = false;
            }
        }

        if (doSwitch && _gd.m_pH2DTarget && !_gd.m_SimSwitcherLockout && !m_simSwitcherMode)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            m_bSetupCutToSimWasRequested = true;
#endif
            m_simSwitcherMode = true;
            m_simSwitcherCountDown = kSimSwitcherPressFrames;
            _gd.m_pH2DTarget->ActivateSimSwitcher();
        }
    }
    else if (cmd == InteractorInputManager::EICMD_CANCEL)
    {
        if (!UISimulatorSupport::SelectedSimIsPet() || _globals.Cheats.m_enablePlayerSelectablePets)
        {
            player->CancelLastAction();
        }
    }
}

void InteractorModule::RayInteractor::OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    if (cmd == InteractorInputManager::EICMD_ACCEPT_1)
    {
        m_bAction = false;
        if (m_state == WAITING_FOR_MENU)
        {
            m_state = FREE_MOVE;
        }

        ResetSnapTimer();
    }
    else if (cmd == InteractorInputManager::EICMD_ACCEPT_2) {}
    else if (cmd == InteractorInputManager::EICMD_ACCEPT_3)
    {
        m_bSquareKeyPressed = false;
    }
    else if (cmd == InteractorInputManager::EICMD_CURSOR_TRANSLATE_X)
    {
        m_StickInputValueRead[kMoveStick].x = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y)
    {
        m_StickInputValueRead[kMoveStick].y = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_X)
    {
        m_StickInputValueRead[kCameraStick].x = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y)
    {
        m_StickInputValueRead[kCameraStick].y = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV)
    {
        if (m_simSwitcherMode && _gd.m_pH2DTarget)
        {
            m_simSwitcherMode = false;
            m_simSwitcherCountDown = 0;
            _gd.m_pH2DTarget->DeactivateSimSwitcher();
        }
    }
}

void InteractorModule::RayInteractor::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                      float value)
{
    if (cmd == InteractorInputManager::EICMD_CURSOR_TRANSLATE_X)
    {
        m_StickInputValueRead[kMoveStick].x = value;
    }
    else if (cmd == InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y)
    {
        m_StickInputValueRead[kMoveStick].y = value;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_X)
    {
        m_StickInputValueRead[kCameraStick].x = value;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y)
    {
        m_StickInputValueRead[kCameraStick].y = value;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (cmd == InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X)
    {
        m_ControllerCursorPosition.x = value;
    }
    else if (cmd == InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y)
    {
        m_ControllerCursorPosition.y = value;
    }
#endif
}

void InteractorModule::RayInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    m_bAction = false;
    m_bSetupCutToSimWasRequested = false;
    m_CursorTracker.Reset();
}

void InteractorModule::RayInteractor::SetPlumbBob(PlumbBob* pPlumbBob)
{
    if (m_pPlumbBob)
    {
        m_pPlumbBob->SetShadow(TakePlumbBobShadowId());
    }

    m_pPlumbBob = pPlumbBob;
    if (m_pPlumbBob)
    {
        m_savePlumbBobShadowId = m_pPlumbBob->SetShadow(kModel_cursor_diamond_shadow);
    }
}

void InteractorModule::RayInteractor::ImmediatelyCutCursorAndCameraToPos(const EVec3& pos)
{
    m_bRequestedImmediateCutTo = true;
    m_pos = pos;
    m_pCamera->ForceTarget(pos);
}

void InteractorModule::RayInteractor::ResetCursor()
{
    m_CursorTracker.SetCursor(m_ScreenWidth / 2.0f, m_ScreenHeight / 2.0f);
    m_bResetArrow = false;
    m_CursorTracker.Reset();
}

void InteractorModule::RayInteractor::ResetSnapTimer()
{
    m_timeToSnap = ESimsCam::s_newControlParms.m_timeToSnapBack;
    m_bPlumbBobReturnHasStarted = false;
}

float InteractorModule::RayInteractor::GetSelectionRadius()
{
    float radius = Interactor::GetSelectionRadius();
    if (m_state == FOLLOWING_SIM)
    {
        radius = 0.0f;
    }

    return radius;
}

void InteractorModule::RayInteractor::ExecuteActionMenu()
{
    if (!_gd.m_pHUDTarget || !_gd.m_pHUDTarget->IsMenuAvailable())
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        m_bAction = false;
        return;
    }

    TNodeList<ISimInstance*> objList(true);
    _globals._pCurHouse->m_pObjectMan->GetObjectsWithCursorHighlight(kCursFlagHighlightPlayer1, objList);

    if (!objList.IsEmpty() && _globals._pSelectedSim)
    {
        ObjectSlot* os = _globals._pSelectedSim->GetObjectSlot(0);
        if (os && os->GetObjectID() != 0)
        {
            cXObject* pObj = GetObjectModule()->GetObjectFromID(os->GetObjectID());
            ISimInstance* handSimInstance = pObj->GetISimInstance();
            for (NLIteratorPtrType* nli = objList.Head(); nli; nli = ENodeList::Next(nli))
            {
                if (objList.GetData(nli) == handSimInstance)
                {
                    objList.Remove(nli);
                    ISimInstance* pIobject = pObj->GetISimInstance();
                    objList.AddHead(pIobject);
                    break;
                }
            }
        }
    }

    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    if (pPiMenu && pPiMenu->CreateObjectMenuFromObjList(objList))
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_select);
    }

    ResetInputState();
}

void InteractorModule::RayInteractor::ReturnPlumbobToSim(PlumbBob*, EVec3&) { m_state = FOLLOWING_SIM; }

bool InteractorModule::RayInteractor::IsSimulatorPaused() { return GetSimulator()->GetSpeedMultiplier() == 0.0f; }

void InteractorModule::RayInteractor::UpdateObjectHighlights(EIObjectMan* objMan)
{ RaySceneObjectsIntersectTest(objMan); }

void InteractorModule::RayInteractor::SetupCamera()
{
    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
    if (!pCam)
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    m_bCameraSetup = true;
#endif
    pCam->SetMode(ESimsCam::CAM_MODE_RAY_INTERACTOR);
}

bool InteractorModule::RayInteractor::ChooseAction(Interaction* pAction)
{
    if (!pAction || !pAction->GetPerson())
    {
        return false;
    }

    return pAction->GetPerson()->AddAction(pAction);
}

void InteractorModule::RayInteractor::CastRay()
{
    EVec2 current_screen_pos(m_CursorPoint.x / m_ScreenWidth, m_CursorPoint.y / m_ScreenHeight);
    EVec3 ray_dir;
    _globals.TransformToWorld(current_screen_pos, ray_dir);
    m_RayDirectionLast = ray_dir;

    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return;
    }

    EVec3 cam_pos(win->m_lookPos);
    EVec3 hit_pos;
    float tBest = kMaxRayLength;

    float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
    float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
    EBound3 worldBB;
    worldBB.vMin = EVec3(0.0f, 0.0f, 0.0f);
    worldBB.vMax = EVec3(xSize, ySize, xSize);

    RayPicker::IntersectRayAABB(cam_pos, ray_dir, worldBB, tBest, hit_pos);
    if (hit_pos.z > kMaxGroundHeight)
    {
        m_bCursorPointsToGround = false;
    }
    else
    {
        m_bCursorPointsToGround = true;
    }

    hit_pos.z = kRayFloorHeight;
    m_RayIntersectPos = hit_pos;
}

void InteractorModule::RayInteractor::ClearObjectHighlights(EIObjectMan* objMan)
{
    TNodeList<ISimInstance*> allObjects(true);
    objMan->GetObjects(allObjects);
    for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
    {
        ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);
        if (m_playerId == 0)
        {
            instance->SetHighlight(kCursFlagHighlightPlayer1, false);
        }
        else
        {
            instance->SetHighlight(kCursFlagHighlightPlayer2, false);
        }
    }
    m_bObjectHighlighted = false;
}

bool InteractorModule::RayInteractor::RaySceneObjectsIntersectTest(EIObjectMan* objMan)
{
    static int frame_number = 0;
    frame_number++;
    frame_number %= RayPicker::kTestInterval;
    if (frame_number != 0)
    {
        return false;
    }

    if (UISimulatorSupport::SelectedSimIsPet())
    {
        SetBaseCursorStateAndHighlight(CURTarget::kCursorState_Disabled, false);
        return false;
    }

    EVec2 current_screen_pos(m_CursorPoint.x / m_ScreenWidth, m_CursorPoint.y / m_ScreenHeight);
    EVec3 ray_dir;

    CURTarget::CursorState cursorState =
        m_bCursorPointsToGround ? CURTarget::kCursorState_Feet : CURTarget::kCursorState_Arrow;
    bool cursorHighlight = false;

    _globals.TransformToWorld(current_screen_pos, ray_dir);
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return false;
    }

    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    if (!pCamera)
    {
        return false;
    }

    m_RayHitObjectList.clear();
    m_FinalObjectsHitByRay.clear();
    m_vNearestWalls.clear();
    m_NearestWall = NULL;

    EVec3 cam_pos(win->m_lookPos);
    TNodeList<ISimInstance*> allObjects(true);
    objMan->GetObjects(allObjects);
    float nearest_distance = FLT_MAX;
    EBound3 mBound;

    for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
    {
        ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);
        if (_globals._pSelectedSim && instance == _globals._pSelectedSim->GetISimInstance() &&
            _globals._pSelectedSim->GetMotive(kMotiveSleepState) >= 0.0f)
        {
            if (m_playerId == 0)
            {
                instance->SetHighlight(kCursFlagHighlightPlayer1, false);
            }
            else
            {
                instance->SetHighlight(kCursFlagHighlightPlayer2, false);
            }
            continue;
        }

        if (instance->GetXOb()->IsPerson())
        {
            ESim* sim = (ESim*)instance;
            bool model_loaded = sim->GetIsModelLoaded();
            bool is_changing = sim->GetIsChangingOutfit();
            if (!model_loaded || is_changing)
            {
                continue;
            }

            EVec3 sim_pos;
            EMat4 TempMat;
            int node_count = instance->GetAnimController()->GetNodeCount();
            if (node_count > kAdultNode_Bip01_Spine)
            {
                instance->GetAnimController()->CalcNodeOrient(kAdultNode_Bip01_Spine, TempMat);
                sim_pos = TempMat[3];
            }
            else
            {
                instance->GetPos(sim_pos);
            }

            EVec3 min_corner(sim_pos.x - kSimPickHalfSize, sim_pos.y - kSimPickHalfSize, sim_pos.z - kSimPickHalfSize);
            EVec3 max_corner(kSimPickHalfSize + sim_pos.x, kSimPickHalfSize + sim_pos.y, kSimPickHalfSize + sim_pos.z);
            mBound.vMin = min_corner;
            mBound.vMax = max_corner;
        }
        else
        {
            mBound = instance->GetBounds();
        }

        EBoundSphere sphere;
        mBound.CalcBoundSphere(sphere);
        if (sphere.radius < kMinPickRadius)
        {
            sphere.radius = kMinPickRadius;
        }
        else
        {
            sphere.radius += kPickRadiusGrowth * sphere.radius;
        }

        mBound.Compute(sphere);

        float hit_dist = FLT_MAX;
        EVec3 hit_pos;
        bool obj_hit = RayPicker::IntersectRayAABB(cam_pos, ray_dir, mBound, hit_dist, hit_pos);
        E_ASSERT(hit_dist >= 0.0f);

        instance->SetHighlight(kCursFlagHighlightPlayer1, false);
        float near_plane = m_pCamera->GetNearPlane();
        float alpha = 1.0f;
        if (obj_hit)
        {
            alpha = instance->GetInstAlpha();
        }

        if (obj_hit && hit_dist != 0.0f && !instance->IsHidden() && hit_dist > near_plane && alpha > kMinPickAlpha)
        {
            bool addToCollisionView = false;
            if (instance->GetBounds().vMax.z < g_pyramidFade.GetExcludeFromFadeHeight())
            {
                addToCollisionView = true;
            }

            cXObject* testOb = instance->GetXOb();
            if (testOb && testOb->HasZeroExtent())
            {
                addToCollisionView = false;
            }

            if (instance->HasInteractions() == true)
            {
                addToCollisionView = true;
            }

            if (addToCollisionView)
            {
                m_RayHitObjectList.push_back(instance);
            }
        }

        if (obj_hit && hit_dist < nearest_distance && hit_dist != 0.0f && !instance->IsHidden() &&
            hit_dist > near_plane && alpha > kMinPickAlpha)
        {
            nearest_distance = hit_dist;
        }
    }

    float dist = -1.0f;
    EInstance* nearest_wall = m_RayPicker.FindClosestArchitectureHit(pCamera, (int)m_CursorPoint.x,
                                                                     (int)m_CursorPoint.y, dist, m_vNearestWalls, true);
    m_NearestWall = (EIWallPart*)nearest_wall;

    bool rayPickerHitWall = false;
    bool rayPickerHitFloor = false;
    m_RayPicker.CreateImageMultiSampled(m_RayHitObjectList, (int)m_CursorPoint.x, (int)m_CursorPoint.y, m_vNearestWalls,
                                        m_FinalObjectsHitByRay, rayPickerHitFloor, rayPickerHitWall);

    if (cursorState == CURTarget::kCursorState_Feet && !rayPickerHitFloor)
    {
        cursorState = CURTarget::kCursorState_Arrow;
    }

    m_bObjectHighlighted = false;
    if (m_FinalObjectsHitByRay.empty())
    {
        // POTENTIAL RETAIL BUG: flag check always false
        if (m_bObjectHighlighted == true)
        {
            m_bObjectHighlighted = false;
        }

        SetBaseCursorStateAndHighlight(cursorState, false);
        if (cursorState == CURTarget::kCursorState_Arrow && _globals._pSelectedSim)
        {
            ISimInstance* instance = _globals._pSelectedSim->GetISimInstance();
            if (m_playerId == 0)
            {
                instance->SetHighlight(kCursFlagHighlightPlayer1, true);
            }
            else
            {
                instance->SetHighlight(kCursFlagHighlightPlayer2, true);
            }

            m_bObjectHighlighted = true;
        }

        return false;
    }

    int ind;
    bool one_obj_has_interactions = false;
    ISimInstance* instance;
    bool max_speed_set = false;

    cXObject* pSelectedObject = NULL;
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        pSelectedObject = _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject();
    }

    if (pSelectedObject)
    {
        ISimInstance* pSelectedInstance = pSelectedObject->GetISimInstance();
        if (pSelectedInstance)
        {
            pSelectedInstance->SetHighlight(kCursFlagHighlightPlayer1, true);
        }
    }
    else
    {
        for (ind = 0; ind < (int)m_FinalObjectsHitByRay.size(); ind++)
        {
            instance = m_FinalObjectsHitByRay[ind];
            if (instance && instance->HasInteractions())
            {
                if (!one_obj_has_interactions)
                {
                    one_obj_has_interactions = true;
                    cursorState = CURTarget::kCursorState_Arrow;
                    m_bObjectHighlighted = true;
                    cursorHighlight = true;
                }

                if (m_playerId == 0)
                {
                    instance->SetHighlight(kCursFlagHighlightPlayer1, true);
                }
                else
                {
                    instance->SetHighlight(kCursFlagHighlightPlayer2, true);
                }
            }
            else
            {
                if (!one_obj_has_interactions && !max_speed_set)
                {
                    max_speed_set = true;
                }

                m_bObjectHighlighted = false;
            }
        }
    }

    SetBaseCursorStateAndHighlight(cursorState, cursorHighlight);
    return true;
}

void InteractorModule::RayInteractor::UpdateCameraPosition()
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return;
    }

    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    if (!pCamera)
    {
        return;
    }

    float cam_acc = m_sCameraPanningSpeed * _dt;
    float f_delta_x = m_CameraDelta.x * cam_acc;
    float f_delta_y = m_CameraDelta.y * cam_acc;
    f_delta_y = -f_delta_y;

    EMat4 cam_matrix(win->m_mLookAtPos);
    EVec3 camera_x_axis;
    EVec3 camera_z_axis;
    camera_x_axis = cam_matrix[0];
    camera_z_axis = cam_matrix[2];

    float scale_factor = GetCameraSpeedScaledByZoom();
    EVec3 delta_x_axis;
    delta_x_axis = camera_x_axis * (scale_factor * f_delta_x);
    delta_x_axis.z = 0.0f;
    EVec3 delta_z_axis;
    delta_z_axis = camera_z_axis * (scale_factor * f_delta_y);
    delta_z_axis.z = 0.0f;

    EVec3 final_offset = delta_x_axis + delta_z_axis;
    EVec3 camera_target_look_at(m_pCamera->GetTarget());
    camera_target_look_at += final_offset;
    ClampPosToLot(camera_target_look_at, NULL);

    if (m_bStickCentered[kMoveStick] != true || m_bStickCentered[kCameraStick])
    {
        pCamera->SetTarget(camera_target_look_at);
    }
}

bool InteractorModule::RayInteractor::UpdateInteractorOnFloorPosition()
{
    m_pos = m_RayIntersectPos;
    m_pos.z = 0.0f;
    return true;
}

void InteractorModule::RayInteractor::MoveToNewSim(const EVec3& new_sim_pos)
{
    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    if (!pCamera)
    {
        return;
    }

    EVec3 final_pos(new_sim_pos);
    ClampPosToLot(final_pos, NULL);
    pCamera->SetTarget(final_pos);
    m_bResetArrow = true;
}

float InteractorModule::RayInteractor::GetCameraSpeedScaledByZoom()
{
    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    float cam_zoom_ratio = pCamera->GetCurZoomRatio();
    cam_zoom_ratio += 1.0f;
    float scale_factor = (m_CameraSpeedScaleFactor / 2.0f) * cam_zoom_ratio;
    return scale_factor;
}

EVec3 InteractorModule::RayInteractor::GetPositionAlongCamZ(float dist)
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return EVec3(0.0f, 0.0f, 0.0f);
    }

    EVec3 cam_pos(win->m_lookPos);
    EMat4 cam_matrix(win->m_mLookAtPos);
    EVec3 camera_z_axis;
    camera_z_axis = cam_matrix[2];
    camera_z_axis = -camera_z_axis;
    camera_z_axis.z = 0.0f;

    EVec3 pos(cam_pos);
    pos += camera_z_axis * dist;
    pos.z = 0.0f;
    return pos;
}

void InteractorModule::RayInteractor::CalculateCameraRotationPoint()
{
    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    if (!pCamera)
    {
        return;
    }

    float cam_zoom_ratio = pCamera->GetCurZoomRatio();
    cam_zoom_ratio += 1.0f;
    cam_zoom_ratio = 1.0f / cam_zoom_ratio;
    float distance_in_front_of_cam = 2.0f * (cam_zoom_ratio * m_sMinimumCameraTurnRadius);
    m_CameraRotationPoint = GetPositionAlongCamZ(distance_in_front_of_cam);
    ClampPosToLot(m_CameraRotationPoint, NULL);
}

void InteractorModule::RayInteractor::ClampPosToLot(EVec3& posToUpdate, float* scale_lot_down)
{
    float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
    float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
    float scale = scale_lot_down ? *scale_lot_down : m_LotScaleFactor;

    float x_max = xSize - scale * xSize;
    float x_min = 1.0f + scale * xSize;
    float y_max = ySize - scale * ySize;
    float y_min = 1.0f + scale * ySize;

    posToUpdate[0] = (posToUpdate[0] < x_min) ? x_min : ((posToUpdate[0] > x_max) ? x_max : posToUpdate[0]);
    posToUpdate[1] = (posToUpdate[1] < y_min) ? y_min : ((posToUpdate[1] > y_max) ? y_max : posToUpdate[1]);
}
