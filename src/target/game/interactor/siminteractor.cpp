#include "common/engine/manager/e_modelman.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/interactor/siminteractor.h"
#include "common/base/core/e_vec3.h"
#include "target/game/gamedata.h"
#include "target/game/plumbbob.h"
#include "target/game/camera.h"
#include "target/game/global.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/interactor/interactortypes.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/flashpimenu.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/iobjectman.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/cameramanager.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/isiminstance.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/interaction.h"
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_bound3.h"
#include "target/game/assets/models.h"
#include "target/game/assets/samples.h"

EVec3 InteractorModule::SimInteractor::s_invalidPos(-1000.0f);
const float InteractorModule::SimInteractor::s_gravityWellVelocity = 30.0f;
const float InteractorModule::SimInteractor::m_closeToSimThreshold = 0.0625f;
const float InteractorModule::SimInteractor::s_gravityWellTimeToAct = 2.0f;
const float InteractorModule::SimInteractor::s_distanceToCutAfterSelect2 = 9.0f;
const float InteractorModule::SimInteractor::s_rumbleIntensityForWell = 0.15f;
const float InteractorModule::SimInteractor::s_beamStartGrowTime = 0.5f;
const float InteractorModule::SimInteractor::s_beamGrowDuration = 1.0f;

static const float kFadeSquareTime = 0.5f;
static const float kFadeSquareInitGrowth = 4.0f;
static const float kFadeSquareMinScale = 0.5f;

FadeSquare::FadeSquare()
{
    m_model = (ERModel*)_modelman.AddRefAsync(kModel_cursor_square);
    StopDraw();
}

FadeSquare::~FadeSquare()
{
    if (m_model)
    {
        m_model->DelRef();
    }
    else
    {
        _modelman.DelRefAsync(kModel_cursor_square, EResourceManager::ENABLE_CACHING);
    }
}

void FadeSquare::StartDraw(EVec3& pos, bool initEfect)
{
    m_pos = pos;
    m_fading = false;
    m_time = kFadeSquareTime;
    m_initEffect = initEfect;
}

void FadeSquare::StartFade() { m_fading = true; }

void FadeSquare::StopDraw()
{
    m_fading = true;
    m_time = 0.0f;
}

void FadeSquare::Update(float elapsedTime)
{
    if (m_model == NULL)
    {
        m_model = (ERModel*)_modelman.GetRef(kModel_cursor_square);
    }

    if (!m_fading)
    {
        return;
    }

    m_time -= elapsedTime;
    if (m_initEffect && m_time <= 0.0f)
    {
        m_initEffect = false;
        m_time = kFadeSquareTime + m_time;
    }
}

bool FadeSquare::ShouldDraw() { return m_time > 0.0f; }

void FadeSquare::Draw(ERC* pERC, EVec3& color)
{
    if (!m_model)
    {
        return;
    }

    ELights lightList;
    lightList.numDir = 1;
    lightList.numPoint = 0;

    ESimsCam* pCam = _globals.GetCam();
    lightList.dir[0].vDir = pCam->GetTarget() - pCam->GetEye();
    float swapTmp = lightList.dir[0].vDir.x;
    lightList.dir[0].vDir.x = -lightList.dir[0].vDir.y;
    lightList.dir[0].vDir.y = swapTmp;
    lightList.dir[0].vDir.Normalize();

    lightList.dir[0].vColor = color;
    lightList.amb.vColor = color * PlumbBob::s_plumbBobParms.m_ambScale;

    EMat4 orient;
    orient.Id();
    orient.PostTranslate(m_pos);
    if (m_initEffect)
    {
        orient.PreScale(m_model->m_scaler * (1.0f + kFadeSquareInitGrowth * m_time));
    }
    else
    {
        orient.PreScale(m_model->m_scaler * (kFadeSquareMinScale + m_time));
    }

    pERC->Lights(&lightList);
    pERC->ModelMatrix(&orient);

    if (m_initEffect)
    {
        pERC->SetAlpha(kFadeSquareTime - m_time);
    }
    else
    {
        pERC->SetAlpha(m_time);
    }

    m_model->Draw(pERC);
}

InteractorModule::SimInteractor::SimInteractor()
    : m_nextFadeSquare(0)
    , m_time(0.0f)
    , m_timeToSnap(0.0f)
    , m_bSetupCutToSimWasRequested(false)
    , m_bRequestedImmediateCutTo(false)
    , m_savePlumbBobShadowId(-1)
    , m_pPlumbBob(NULL)
    , m_gravityWell(0.0f)
    , m_gravityWellDist2(kMaxGravityWellDist2)
    , m_gravityWellLast(0.0f)
    , m_lastGravityWellInfluence(0.0f)
    , m_gravityObject(NULL)
    , m_lastGravityObject(NULL)
    , m_simSwitcherMode(false)
    , m_simSwitcherCountDown(0)
{
}

InteractorModule::SimInteractor::~SimInteractor()
{
    if (m_simSwitcherMode && _gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->DeactivateSimSwitcher();
    }
}

void InteractorModule::SimInteractor::OnCreate()
{ InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this); }

void InteractorModule::SimInteractor::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

void InteractorModule::SimInteractor::OnStart(const InteractorModule::Interactor::InteractorParams* params)
{
    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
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

    m_playerId = params->iPlayerID;
    InteractorManager::GetInputManager()->OpenSession(m_playerId, this, EAArrayCount(butSems), butSems,
                                                      EAArrayCount(stickSems), stickSems, "SimInteractor",
                                                      EController::kDefaultFilterPriority);

    SetupCamera();
    m_pos = s_invalidPos;
    ResetInputState();

    m_pPlumbBob = PlumbBob::GetPlumbob();
    m_pCamera = NULL;
    m_lastRumbleWell = EVec3(0.0f);
    m_bSetupCutToSimWasRequested = false;
    m_bPlumbBobReturnHasStarted = false;
    m_bPlumbBobParticlesInitialized = false;
    m_gravityObject = NULL;
    m_lastGravityObject = NULL;

    m_state = FOLLOWING_SIM;
    for (int i = 0; i < kNumFadeSquares; i++)
    {
        m_fadeSquare[i].StopDraw();
    }

    m_nextFadeSquare = 0;
    m_time = 0.0f;
}

void InteractorModule::SimInteractor::OnStop()
{
    _globals._playerInteractorType[m_playerId] = RAY_INTERACTOR;
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    m_pPlumbBob = PlumbBob::GetPlumbob();
    if (m_pPlumbBob)
    {
        m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
    }
}

void InteractorModule::SimInteractor::ParseControls()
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
}

static const float kFadeSquareHeight = 0.05f;

void InteractorModule::SimInteractor::Update(float dt)
{
    Interactor::Update(dt);
    ParseControls();

    if (m_time < kMaxInteractorTime)
    {
        m_time += _dt;
    }

    EVec3 selectedSimPos;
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
                EVec3 centerOfSquare(0.5f + (int)m_pos.x, 0.5f + (int)m_pos.y, kFadeSquareHeight);
                m_fadeSquare[m_nextFadeSquare].StartDraw(centerOfSquare, true);
                m_fadeSquare[m_nextFadeSquare].StartFade();
            }
        }
    }

    if (m_pos == s_invalidPos)
    {
        m_pos.x = m_pos.y = 1.0f;
        m_pos.z = 0.0f;
        EVec3 centerOfSquare(0.5f + (int)m_pos.x, 0.5f + (int)m_pos.y, kFadeSquareHeight);
        m_fadeSquare[m_nextFadeSquare].StartDraw(centerOfSquare, true);
        m_fadeSquare[m_nextFadeSquare].StartFade();
    }

    if (m_pPlumbBob)
    {
        m_pPlumbBob->ClearFrameUpdateCount();
    }

    for (int i = 0; i < kNumFadeSquares; i++)
    {
        m_fadeSquare[i].Update(_dt);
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
            if (!m_bStickCentered[kMoveStick])
            {
                EVec3 testPos(m_pos);
                MoveCursorAlongCameraTargetVector(testPos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                  m_pCamera->GetCursorSpeed());

                if (IsPosOutsideWorld(testPos))
                {
                    m_StickInputValueRead[kMoveStick].x = 0.0f;
                    m_StickInputValueRead[kMoveStick].y = 0.0f;
                }
                else
                {
                    m_pos = testPos;
                }
            }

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
                    float dist = vecToSimPos2D.MagSq();

                    if (dist <= m_closeToSimThreshold)
                    {
                        m_gravityWell.z = selectedSimPos.z;
                    }

                    float dz = m_gravityWell.z - m_pos.z;
                    m_pos.z = m_pos.z + dz * ESimsCam::s_newControlParms.m_gravityWellZFactor;

                    m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
                    m_pPlumbBob->SetTargetPos(&selectedSimPos);

                    if ((int)m_lastPos.x != (int)m_pos.x || (int)m_lastPos.y != (int)m_pos.y)
                    {
                        m_fadeSquare[m_nextFadeSquare].StartFade();

                        EVec3 centerOfSquare(0.5f + (int)m_pos.x, 0.5f + (int)m_pos.y, kFadeSquareHeight);
                        for (int i = 0; i < kNumFadeSquares; i++)
                        {
                            if (m_fadeSquare[i].GetPos() == centerOfSquare)
                            {
                                m_fadeSquare[i].StopDraw();
                            }
                        }

                        m_nextFadeSquare = (m_nextFadeSquare + 1) % kNumFadeSquares;
                        m_fadeSquare[m_nextFadeSquare].StartDraw(centerOfSquare, false);
                    }

                    if (m_bAction)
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
            m_bSetupCutToSimWasRequested = false;
            ImmediatelyCutCursorAndCameraToPos(selectedSimPos);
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

    if (!m_simSwitcherMode)
    {
        return;
    }

    if (!_gd.m_pH2DTarget)
    {
        return;
    }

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
            SnapToPos(newInteractorPos);
        }
    }

    if (!m_simSwitcherMode)
    {
        return;
    }

    bool forceReleaseSimSwitcher = false;
    if (!_globals._pSelectedSim)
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

float InteractorModule::SimInteractor::GetBeamScale()
{ return eastl::max(0.01f, eastl::min(1.0f, (m_time - s_beamStartGrowTime) / s_beamGrowDuration)); }

void InteractorModule::SimInteractor::GetInteractorInfo(InteractorModule::InteractorInfo& info)
{
    info.m_floorPos.x = m_pos.x;
    info.m_floorPos.y = m_pos.y;
    info.m_extents = m_extents;
}

void InteractorModule::SimInteractor::PreDraw(InteractorModule::InteractorVisualizer& v) { v.PreDraw(*this); }

void InteractorModule::SimInteractor::Draw(InteractorModule::InteractorVisualizer& v) { v.Draw(*this); }

void InteractorModule::SimInteractor::OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd,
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

    if (player->IsInSocialMode() && !player->IsPet() &&
        (cmd == InteractorInputManager::EICMD_ACCEPT_1 || cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE ||
         cmd == InteractorInputManager::EICMD_SWITCH_SIM_NEXT || cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV))
    {
        return;
    }

    if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV && m_simSwitcherCountDown < kSimSwitcherRepeatFrames)
    {
        m_simSwitcherCountDown = kSimSwitcherRepeatFrames;
        if (!m_simSwitcherMode && _globals._pSelectedSim && _gd.m_pH2DTarget)
        {
            m_simSwitcherMode = true;
            _gd.m_pH2DTarget->ActivateSimSwitcher();
        }
    }
}

void InteractorModule::SimInteractor::OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                       float)
{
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
        m_bAction = true;
        return;
    }

    if (cmd == InteractorInputManager::EICMD_ACCEPT_2)
    {
        m_bSetupCutToSimWasRequested = true;
    }
    else if (cmd == InteractorInputManager::EICMD_CHANGE_CONTROL_MODE)
    {
        if (_gd.m_pPAZTarget)
        {
            return;
        }

        InteractorModule::Interactor::InteractorParams params;
        params.type = InteractorModule::DIRECT_INTERACTOR;
        params.iPlayerID = m_playerId;
        params.fnNotificationCallBack = NULL;
        params.uiCallbackUserData = 0;
        InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);

        if (_gd.m_pHUDTarget)
        {
            _gd.m_pHUDTarget->CloseMenu(false);
        }

        if (player && !player->IsPet())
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

        if (doSwitch && _gd.m_pH2DTarget && !m_simSwitcherMode)
        {
            if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV)
            {
#if defined(EA_PLATFORM_REVOLUTION)
                m_bSetupCutToSimWasRequested = true;
#endif
                m_simSwitcherMode = true;
                m_simSwitcherCountDown = kSimSwitcherPressFrames;
                _gd.m_pH2DTarget->ActivateSimSwitcher();
            }
            else
            {
                _globals.AdvanceSelectedPerson();
                player = _globals._pSelectedSim;
                if (player)
                {
                    const FTilePt& simPos = player->GetLocation();
                    EVec3 newInteractorPos;
                    newInteractorPos.x = simPos.y.whole / (float)kFracsPerTile;
                    newInteractorPos.y = simPos.x.whole / (float)kFracsPerTile;
                    newInteractorPos.z = 0.0f;
                    SnapToPos(newInteractorPos);
                }
            }
        }
    }
    else if (cmd == InteractorInputManager::EICMD_CANCEL &&
             (!UISimulatorSupport::SelectedSimIsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        player->CancelLastAction();
    }
}

void InteractorModule::SimInteractor::OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd)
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
    else if (cmd == InteractorInputManager::EICMD_ACCEPT_2)
    {
        m_bSetupCutToSimWasRequested = false;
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
#if defined(EA_PLATFORM_REVOLUTION)
    else if (cmd == InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X)
    {
        m_ControllerCursorPosition.x = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y)
    {
        m_ControllerCursorPosition.y = 0.0f;
    }
#endif
    else if (cmd == InteractorInputManager::EICMD_SWITCH_SIM_PREV && m_simSwitcherMode && _gd.m_pH2DTarget)
    {
        m_simSwitcherMode = false;
        m_simSwitcherCountDown = 0;
        _gd.m_pH2DTarget->DeactivateSimSwitcher();
    }
}

void InteractorModule::SimInteractor::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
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

void InteractorModule::SimInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    m_bAction = false;
    m_bSetupCutToSimWasRequested = false;
}

void InteractorModule::SimInteractor::SetPlumbBob(PlumbBob* pPlumbBob)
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

void InteractorModule::SimInteractor::ImmediatelyCutCursorAndCameraToPos(const EVec3& pos)
{
    m_bRequestedImmediateCutTo = true;
    m_pos = pos;
    m_pCamera->ForceTarget(pos);
}

void InteractorModule::SimInteractor::ResetSnapTimer()
{
    m_timeToSnap = ESimsCam::s_newControlParms.m_timeToSnapBack;
    m_bPlumbBobReturnHasStarted = false;
}

float InteractorModule::SimInteractor::GetSelectionRadius()
{
    float radius = Interactor::GetSelectionRadius();
    if (m_state == FOLLOWING_SIM)
    {
        radius = 0.0f;
    }

    return radius;
}

void InteractorModule::SimInteractor::UpdateOverlapIntersection(InteractorModule::Interactor::OverlapData* pOverlapData)
{
    if (pOverlapData)
    {
        EVec3 center = pOverlapData->m_pBound->Center();
        center.z = pOverlapData->m_pBound->vMax.z;
        EVec3 delta = center - m_pos;
        delta.z = 0.0f;

        float dist2 = delta.MagSq();
        if (dist2 < m_gravityWellDist2)
        {
            m_gravityWellBound = *pOverlapData->m_pBound;
            m_gravityWell = center;
            m_gravityWellDist2 = dist2;
            m_gravityObject = pOverlapData->m_pObject;
        }
    }
    else
    {
        m_gravityWellLast = m_gravityWell;
        m_gravityWellBound.vMin.Set(0.0f);
        m_gravityWellBound.vMax.Set(0.0f);
        m_gravityWell = m_pos;
        m_gravityWell.z = 0.0f;
        m_gravityWellDist2 = kMaxGravityWellDist2;
    }
}

void InteractorModule::SimInteractor::ExecuteActionMenu()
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
                if (TNodeList<ISimInstance*>::GetData(nli) == handSimInstance)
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

void InteractorModule::SimInteractor::ReturnPlumbobToSim(PlumbBob*, EVec3&) { m_state = FOLLOWING_SIM; }

bool InteractorModule::SimInteractor::IsSimulatorPaused() { return GetSimulator()->GetSpeedMultiplier() == 0.0f; }

void InteractorModule::SimInteractor::UpdateObjectHighlights(EIObjectMan* objMan)
{
    cXObject* pSelectedObject = NULL;
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        pSelectedObject = _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject();
    }

    if (pSelectedObject)
    {
        objMan->TurnOffAllHighlights(0);
        ISimInstance* pSelectedInstance = pSelectedObject->GetISimInstance();
        if (pSelectedInstance)
        {
            pSelectedInstance->SetHighlight(kCursFlagHighlightPlayer1, true);
        }
    }
    else
    {
        TNodeList<ISimInstance*> allObjects(true);
        objMan->GetObjects(allObjects);
        for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
        {
            ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);

            EBound3 cursorBound;
            float radius = GetSelectionRadius();
            cursorBound.vMax.Set(m_pos.x + radius, m_pos.y + radius, kCursorBoundHeight);
            cursorBound.vMin.Set(m_pos.x - radius, m_pos.y - radius, 0.0f);

            const EBound3& mBound = instance->GetBounds();
            bool shouldHighlight;
            bool overlap = mBound.Overlap(cursorBound);
            if (overlap && instance->HasInteractions())
            {
                shouldHighlight = true;
            }
            else
            {
                shouldHighlight = false;
            }

            if (m_playerId == 0)
            {
                instance->SetHighlight(kCursFlagHighlightPlayer1, shouldHighlight);
            }
            else
            {
                instance->SetHighlight(kCursFlagHighlightPlayer2, shouldHighlight);
            }
        }
    }
}

void InteractorModule::SimInteractor::SetupCamera()
{
    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
    if (pCam)
    {
        pCam->SetMode(ESimsCam::CAM_MODE_ZOOM);
    }
}

bool InteractorModule::SimInteractor::ChooseAction(Interaction* pAction)
{
    if (!pAction || !pAction->GetPerson())
    {
        return false;
    }

    return pAction->GetPerson()->AddAction(pAction);
}
