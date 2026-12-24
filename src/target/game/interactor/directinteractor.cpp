#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/interactor/interactor.h"
#include "common/engine/core/e_app.h"
#include "common/engine/resource/reffects_attachment.h"
#include "target/game/level/e_instance.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/resource/e_ranim.h"
#include "target/game/level/e_ipointlight.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eroom.h"
#include "target/game/isiminstance.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/interactor/directinteractor.h"
#include "target/game/player.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/utility/e_misc.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/flashpimenu.h"
#include "target/game/gamedata.h"
#include "common/base/core/e_linkedlist.h"
#include "target/game/plumbbob.h"
#include <math.h>
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_math.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/optionsrecon.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/camera.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/global.h"
#include "common/base/core/e_bound3.h"
#include "target/game/iobject.h"
#include "target/game/physics.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/objectmodule.h"
#include <EASTL/vector.h>
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/esim.h"
#include "common/engine/core/e_engine.h"
#include "target/game/iobjectman.h"
#include "target/game/cameramanager.h"
#include "target/game/influencemap.h"
#include "target/game/collisionmap.h"
#include "target/game/interactor/interactorutils.h"

namespace InteractorModule
{
    extern const float c_SelectionConeAngle;
    extern const float c_MaxWalkStickMagnitude;
    extern const float c_MaxTurningStickMagnitude;
    extern const float c_MaxIdleStickMagnitude;
    const float c_SelectionConeAngle = ANGLE_DTOR(20.0f);
    const float c_MaxWalkStickMagnitude = 0.98f * 0.98f;
    const float c_MaxTurningStickMagnitude = 0.0f;
    const float c_MaxIdleStickMagnitude = 0.0f;
} // namespace InteractorModule

EVec3 InteractorModule::DirectInteractor::s_invalidPos(-1000.0f);

void InteractorModule::DirectInteractor::SwapControlModes() { m_swapControlModes = true; }

InteractorModule::DirectInteractor::DirectInteractor()
    : m_controlStatus(kDCStatusNoFreeMove)
    , m_pPlayer(NULL)
    , m_normalConeRadians(c_SelectionConeAngle)
    , m_pPlumbBob(NULL)
    , m_bPlumbBobParticlesInitialized(false)
    , m_bAutonomy(false)
    , m_simSwitcherMode(false)
    , m_simSwitcherCountDown(0)
    , m_ClosestDistanceToWallAllowedForRun(1.0f)
    , m_stickMovementOccured(false)
    , m_playerMoveOccured(false)
    , m_actionProximity(0)
    , m_lastObjList(true)
    , m_pISimAdvanceRight(NULL)
    , m_pISimAdvanceLeft(NULL)
    , m_pISimExpandMenu(NULL)
    , m_dcObjectChange(false)
    , m_usingEdithMenu(false)
{
    m_interestFade = PyramidFade::kInterestFade_AllObjects;
    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    pPiMenu->InitDirectControlData();
}

InteractorModule::DirectInteractor::~DirectInteractor()
{
    if (m_simSwitcherMode && _gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pSWSTarget)
    {
        _gd.m_pH2DTarget->DeactivateSimSwitcher();
    }

    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    pPiMenu->InitDirectControlData();
}

void InteractorModule::DirectInteractor::OnCreate()
{ InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this); }

void InteractorModule::DirectInteractor::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

static const int kDirectInteractorFilterPriority = 90;

void InteractorModule::DirectInteractor::OnStart(const InteractorModule::Interactor::InteractorParams*)
{
    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
#if !defined(EA_PLATFORM_REVOLUTION)
        { ECTRL_CMD_SWITCH_SIM_LEFT, InteractorInputManager::EICMD_SWITCH_SIM_PREV },
        { ECTRL_CMD_OPEN_XAM_REL, InteractorInputManager::EICMD_CHANGE_TOOL },
#endif
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_SHOW_CATALOG }
    };

    InteractorInputManager::StickSemantic stickSems[] = {
        { E_STICK_LEFT, E_STICK_AXIS_X, InteractorInputManager::EICMD_PLAYER_MOVE_X },
        { E_STICK_LEFT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_PLAYER_MOVE_Y },
        { E_STICK_RIGHT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
        { E_STICK_RIGHT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y }
    };

    InteractorManager::GetInputManager()->OpenSession(0, this, EAArrayCount(butSems), butSems, EAArrayCount(stickSems),
                                                      stickSems, "DirectInteractor", kDirectInteractorFilterPriority);

    SetupCamera();
    m_posInited = false;
    m_pos = s_invalidPos;
    m_pPlayer = _globals._pSelectedSim;
    E_ASSERT(m_pPlayer);
    ResetInputState();

    m_pPlumbBob = PlumbBob::GetPlumbob();
    E_ASSERT(m_pPlumbBob);
    m_pPlumbBob->SetBobbing(true);
    m_pPlumbBob->SetRotating(true);

    ResetIdleTime();
    m_swapControlModes = false;
    ClearCancelTimer();

    if (m_pPlayer)
    {
        SendNeutralFreeMoveInput();
    }
}

void InteractorModule::DirectInteractor::OnStop()
{
    _globals._playerInteractorType[m_playerId] = DIRECT_INTERACTOR;
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    m_pPlumbBob = PlumbBob::GetPlumbob();
    if (m_pPlumbBob)
    {
        m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
    }
}

void InteractorModule::DirectInteractor::ParseControls()
{
    m_bStickCentered[kMoveStick] = false;
    m_bStickCentered[kCameraStick] = false;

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

static const int kSecondsPerMinute = 60;

SAnimator2::eAnimState InteractorModule::DirectInteractor::GetDesiredAnimState(bool bFlag, const EVec2& stick)
{
    SAnimator2::eAnimState desiredAnimState;
    if (bFlag)
    {
        desiredAnimState = SAnimator2::kAnimStateFMIdle;
    }
    else
    {
        float fStickMagnitude = stick.Mag();
        if (fStickMagnitude <= c_MaxIdleStickMagnitude)
        {
            desiredAnimState = SAnimator2::kAnimStateFMIdle;
        }
        else if (fStickMagnitude <= c_MaxTurningStickMagnitude)
        {
            desiredAnimState = SAnimator2::kAnimStateFMTurning;
        }
        else
        {
            desiredAnimState = fStickMagnitude <= c_MaxWalkStickMagnitude ? SAnimator2::kAnimStateFMWalking :
                                                                            SAnimator2::kAnimStateFMRunning;
        }
    }

    return desiredAnimState;
}

bool InteractorModule::DirectInteractor::InitPlayerPos()
{
    EVec3 selectedSimPos;
    bool bRetVal = true;

    FTilePt playerLocation(m_pPlayer->GetLocation());
    selectedSimPos.y = playerLocation.x.whole / (float)kFracsPerTile;
    selectedSimPos.x = playerLocation.y.whole / (float)kFracsPerTile;
    selectedSimPos.z = 0.0f;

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

    if (!IsPosOutsideWorld(selectedSimPos))
    {
        m_posInited = true;
        m_pos = selectedSimPos;
        m_bSnapTo = false;
    }
    else
    {
        bRetVal = false;
    }

    return bRetVal;
}

void InteractorModule::DirectInteractor::UpdatePlumbBob()
{
    EVec3 simPos;
    GetPersonPosition(&simPos, m_pPlayer, false, true);
    SAnimator2* anim = m_pPlayer->GetSAnimator();
    if (anim)
    {
        float z = simPos.z;
        anim->GetBonePos(SAnimator::kHeadBoneID, simPos);
        simPos.z = z;
    }

    m_pPlumbBob->SetState(PlumbBob::PLUMB_BOB_MOTION_MOVE_TO_TARGET);
    m_pPlumbBob->SetTargetPos(&simPos);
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

inline bool InteractorModule::DirectInteractor::CameraDirectorPermitsDirectControl()
{
    bool bRetVal = true;
    if (!m_pCamera || IsCameraDirectorInControl())
    {
        bRetVal = false;
    }

    return bRetVal;
}

void InteractorModule::DirectInteractor::UpdateControlStatus()
{
    m_controlStatus = kDCStatusFreeMove;
    if (!CameraDirectorPermitsDirectControl())
    {
        m_controlStatus = kDCStatusCameraDirectorInControl;
    }
    else if (m_bSnapTo)
    {
        m_controlStatus = kDCStatusSnapTo;
    }
    else if (m_pPlayer)
    {
        SAnimator2* animator = m_pPlayer->GetSAnimator();
        if (!animator->IsDirectControlEnabled())
        {
            m_controlStatus = kDCStatusNoFreeMove;
        }
    }
}

void InteractorModule::DirectInteractor::SetVelocityModifiers()
{
    if (m_pPlayer)
    {
        SAnimator2* animator = m_pPlayer->GetSAnimator();
        animator->SetCameraZoomRatio(m_pCamera->GetCurZoomRatio());
    }
}

void InteractorModule::DirectInteractor::SendNeutralFreeMoveInput()
{
    if (!m_pPlayer)
    {
        return;
    }

    SAnimator2* animator = m_pPlayer->GetSAnimator();
    if (animator)
    {
        animator->SetDesiredFacing(kNoDesiredFacing);
        animator->SetDesiredAnimState(SAnimator2::kAnimStateFMIdle);
    }
}

void InteractorModule::DirectInteractor::InterpretFreeMoveInput()
{
    if (!m_pPlayer)
    {
        return;
    }

    SAnimator2* animator = m_pPlayer->GetSAnimator();
    SAnimator2::eAnimState desiredAnimState =
        GetDesiredAnimState(m_bStickCentered[kMoveStick], m_StickInputValueRead[kMoveStick]);

    float fDesiredFacing;
    if (desiredAnimState != SAnimator2::kAnimStateFMIdle)
    {
        float fStickAngle = 0.0f;
        fDesiredFacing = GetCameraRelativeStickAngle(m_StickInputValueRead[kMoveStick], m_pCamera, &fStickAngle);
    }
    else
    {
        fDesiredFacing = kNoDesiredFacing;
    }

    animator->SetDesiredFacing(fDesiredFacing);
    animator->SetDesiredAnimState(desiredAnimState);
}

inline void InteractorModule::DirectInteractor::UpdateInteractorPos()
{
    if (m_pPlayer)
    {
        SAnimator2* animator = m_pPlayer->GetSAnimator();
        m_pos = animator->GetEngineFormatPos();
    }
}

bool InteractorModule::DirectInteractor::HasStickMoved(const EVec2& stick)
{
    static EVec2 last_stick = EVec2(0.0f);
    if (stick != last_stick)
    {
        last_stick = stick;
        return true;
    }

    return false;
}

void InteractorModule::DirectInteractor::Update(float delta)
{
    _globals.SetFastForwardEnable(!m_stickMovementOccured);

    if (GetSimulator()->IsStalled())
    {
        if (m_simSwitcherMode && _gd.m_pH2DTarget &&
            (_globals.m_pG2DTarget->HasPendingTransition() || _globals.m_pG2DTarget->IsG2DSpawned()))
        {
            m_simSwitcherCountDown = 0;
            m_simSwitcherMode = false;
            _gd.m_pH2DTarget->DeactivateSimSwitcher();
        }

        return;
    }

    ParseControls();
    Interactor::Update(delta);

    if (!_globals._pSelectedSim)
    {
        ResetIdleTime();
        return;
    }

    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    m_pPlayer = _globals._pSelectedSim;

    if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalFreeWill) == 0)
    {
        ResetIdleTime();
    }

    if (!m_bAutonomy && m_pPlayer->IsPet() && !_globals.Cheats.m_enablePlayerSelectablePets)
    {
        m_pPlayer->SetIdlePlayerSimAutonomous();
    }
    else if (!m_bAutonomy && m_idleTime > (_globals.m_pOptionsRecon->m_nDelayInitiateFreeWill * kSecondsPerMinute))
    {
        if (m_pPlayer->CountActions(true) > 0)
        {
            ResetIdleTime();
        }
        else
        {
            m_pPlayer->GetSAnimator()->SetDesiredAnimState(SAnimator2::kAnimStateFMImpatientIdle);
            m_controlStatus = kDCStatusNoFreeMove;
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsSimSwitcherActive())
#else
    if (m_simSwitcherMode && _gd.m_pH2DTarget)
#endif
    {
        cXPerson* pNewPlayer = _gd.m_pH2DTarget->GetSimSwitcherPlayer();
        if (pNewPlayer && pNewPlayer != m_pPlayer)
        {
            _globals.SetSelectedPerson(pNewPlayer);
            if (_globals._pSelectedSim && _globals._pSelectedSim != m_pPlayer)
            {
                if (m_pPlayer)
                {
                    SAnimator2* animator = m_pPlayer->GetSAnimator();
                    if (animator && !animator->IsSimulatorControlled())
                    {
                        animator->StartDefaultIdle();
                    }

                    SendNeutralFreeMoveInput();
                }

                // POTENTIAL RETAIL BUG: checks the wrong target
                if (_gd.m_pH2DTarget)
                {
                    _gd.m_pHUDTarget->CloseMenu(false);
                }

                pPiMenu->ResetDirectControlData();
                m_pPlayer = _globals._pSelectedSim;

                const FTilePt& simPos = _globals._pSelectedSim->GetLocation();
                EVec3 newInteractorPos;
                newInteractorPos.x = simPos.y.whole / (float)kFracsPerTile;
                newInteractorPos.y = simPos.x.whole / (float)kFracsPerTile;
                newInteractorPos.z = 0.0f;

                SnapToPos(newInteractorPos);
                StartCancelTimer();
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

    if (!m_posInited && !InitPlayerPos())
    {
        return;
    }

    if (m_pPlumbBob)
    {
        m_pPlumbBob->ClearFrameUpdateCount();
    }

    if (!IsSimulatorPaused())
    {
        if (!m_bAutonomy && CheckCancelTimer())
        {
            ClearCancelTimer();
            CancelQueuedActions();
        }

        if (!m_swapControlModes &&
            m_idleTime <= (_globals.m_pOptionsRecon->m_nDelayInitiateFreeWill * kSecondsPerMinute))
        {
            UpdateControlStatus();
            switch (m_controlStatus)
            {
                case kDCStatusSnapTo:
                    m_bSnapTo = false;
                    m_pos = m_snapPos;
                    SendNeutralFreeMoveInput();
                    break;
                case kDCStatusFreeMove:
                    UpdateInteractorPos();
                    InterpretFreeMoveInput();
                    SetVelocityModifiers();
                    break;
                case kDCStatusNoFreeMove:
                    UpdateInteractorPos();
                    SendNeutralFreeMoveInput();
                    break;
                case kDCStatusCameraDirectorInControl:
                    break;
            }
        }
    }

    if (m_pISimAdvanceRight && m_actionProximity > 1)
    {
        if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionMenuFlashReady() && _gd.m_pHUDTarget)
        {
            if (_gd.m_pHUDTarget->IsMenuAvailable())
            {
                NLIteratorPtrType* it = m_lastObjList.Head();
                ISimInstance* pNextISim = NULL;
                while (it && !pNextISim)
                {
                    if (m_pISimAdvanceRight == TNodeList<ISimInstance*>::GetData(it))
                    {
                        it = ENodeList::Next(it);
                        if (it)
                        {
                            pNextISim = TNodeList<ISimInstance*>::GetData(it);
                        }
                    }
                    else
                    {
                        it = ENodeList::Next(it);
                    }
                }

                if (!pNextISim)
                {
                    it = m_lastObjList.Tail();
                    if (it)
                    {
                        pNextISim = TNodeList<ISimInstance*>::GetData(it);
                    }
                }

                ResetDisplayArrows(m_lastObjList, it);
                if (pNextISim)
                {
                    TNodeList<ISimInstance*> objList(true);
                    objList.AddHead(pNextISim);
                    if (pPiMenu)
                    {
                        pPiMenu->DirectControlCreateObjectMenuFromObjList(objList, true, m_playerMoveOccured, true);
                    }
                }

                m_pISimAdvanceRight = NULL;
            }
            else if (_gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->IsMenuActive())
            {
                _gd.m_pHUDTarget->CloseMenu(false);
            }
        }
    }
    else if (m_pISimAdvanceLeft && m_actionProximity > 1)
    {
        if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionMenuFlashReady() && _gd.m_pHUDTarget)
        {
            if (_gd.m_pHUDTarget->IsMenuAvailable())
            {
                NLIteratorPtrType* it = m_lastObjList.Head();
                NLIteratorPtrType* itp = it;
                ISimInstance* pPrevISim = NULL;
                ISimInstance* pPossPrevISim = TNodeList<ISimInstance*>::GetData(it);
                while (it && !pPrevISim)
                {
                    if (m_pISimAdvanceLeft == TNodeList<ISimInstance*>::GetData(it))
                    {
                        pPrevISim = pPossPrevISim;
                    }
                    else
                    {
                        pPossPrevISim = TNodeList<ISimInstance*>::GetData(it);
                        itp = it;
                        it = ENodeList::Next(it);
                    }
                }

                if (!pPrevISim)
                {
                    itp = m_lastObjList.Head();
                    pPrevISim = TNodeList<ISimInstance*>::GetData(itp);
                }

                ResetDisplayArrows(m_lastObjList, itp);
                if (pPrevISim)
                {
                    TNodeList<ISimInstance*> objList(true);
                    objList.AddHead(pPrevISim);
                    if (pPiMenu)
                    {
                        pPiMenu->DirectControlCreateObjectMenuFromObjList(objList, true, m_playerMoveOccured, true);
                    }
                }

                m_pISimAdvanceLeft = NULL;
            }
            else if (_gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->IsMenuActive())
            {
                _gd.m_pHUDTarget->CloseMenu(false);
            }
        }
    }
    else if (m_pISimExpandMenu)
    {
        if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionMenuFlashReady() && _gd.m_pHUDTarget)
        {
            if (_gd.m_pHUDTarget->IsMenuAvailable())
            {
                NLIteratorPtrType* it = m_lastObjList.Head();
                ISimInstance* pCurrISim = NULL;
                for (; it; it = ENodeList::Next(it))
                {
                    if (m_pISimExpandMenu == TNodeList<ISimInstance*>::GetData(it))
                    {
                        pCurrISim = TNodeList<ISimInstance*>::GetData(it);
                        break;
                    }
                }

                if (!pCurrISim)
                {
                    it = m_lastObjList.Head();
                    if (it)
                    {
                        pCurrISim = TNodeList<ISimInstance*>::GetData(it);
                    }
                }

                ResetDisplayArrows(m_lastObjList, it);
                if (pCurrISim)
                {
                    TNodeList<ISimInstance*> objList(true);
                    objList.AddHead(pCurrISim);
                    if (pPiMenu)
                    {
                        pPiMenu->DirectControlCreateObjectMenuFromObjList(objList, false, m_playerMoveOccured, false);
                    }
                }

                m_pISimExpandMenu = NULL;
            }
            else if (_gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->IsMenuActive())
            {
                _gd.m_pHUDTarget->CloseMenu(false);
            }
        }
    }
    else
    {
        m_playerMoveOccured = false;
        if (m_stickMovementOccured)
        {
            static EVec3 last_pos = EVec3(0.0f);
            if (m_pos != last_pos)
            {
                m_playerMoveOccured = true;
                last_pos = m_pos;
            }
        }

        bool bCarryFlag = false;
        if (m_pPlayer->IsCarrying() || m_pPlayer->IsCarryingDCObject())
        {
            signed short m_carryObjectID = m_pPlayer->GetObjectSlot(0)->GetObjectID();
            if (m_carryObjectID)
            {
                cXObject* pObj = GetObjectModule()->GetObjectFromID(m_carryObjectID);
                ISimInstance* instance = pObj->GetISimInstance();
                if (instance && instance->HasInteractions())
                {
                    bCarryFlag = true;
                }
            }
        }

        if (!GetSimulator()->IsPaused() && _gd.m_pH2DTarget && _gd.m_pH2DTarget->IsActionMenuFlashReady() &&
            _gd.m_pH2DTarget->m_pActionMenu && _gd.m_pHUDTarget && !m_usingEdithMenu && pPiMenu)
        {
            TNodeList<ISimInstance*> objList(true);
            GetInteractionMenuObjectList(objList);

            if (m_actionProximity && objList.GetCount() && !pPiMenu->IsExpandedMenuLocked())
            {
                SetLeftArrow(false);
                SetRightArrow(objList.GetCount() > 1);

                if (_gd.m_pHUDTarget->IsMenuAvailable())
                {
                    m_bAction = true;
                }
                else if (_gd.m_pH2DTarget->m_pActionMenu->IsMenuActive())
                {
                    bool objectsToSelectFromHasChanged = false;
                    int objListCount = objList.GetCount();
                    int lastObjListCount = m_lastObjList.GetCount();
                    if (objListCount == lastObjListCount)
                    {
                        bool same = true;
                        NLIteratorPtrType* it = objList.Head();
                        NLIteratorPtrType* it2 = m_lastObjList.Head();
                        while (it && it2 && same)
                        {
                            if (TNodeList<ISimInstance*>::GetData(it) != TNodeList<ISimInstance*>::GetData(it2))
                            {
                                same = false;
                            }

                            it = ENodeList::Next(it);
                            it2 = ENodeList::Next(it2);
                        }

                        if (!same)
                        {
                            objectsToSelectFromHasChanged = true;
                        }
                    }
                    else
                    {
                        objectsToSelectFromHasChanged = true;
                    }

                    if (objectsToSelectFromHasChanged)
                    {
                        m_dcObjectChange = true;
                        _gd.m_pHUDTarget->CloseMenu(true);
                    }
                }
            }
            else if (bCarryFlag && !pPiMenu->IsExpandedMenuLocked())
            {
                if (_gd.m_pHUDTarget->IsMenuAvailable())
                {
                    m_bAction = true;
                }
            }
            else if (_gd.m_pH2DTarget->m_pActionMenu &&
                     (_gd.m_pH2DTarget->m_pActionMenu->IsMenuActive() ||
                      _gd.m_pH2DTarget->m_pActionMenu->IsGhostDisplay() || pPiMenu->IsExpandedMenuLocked()) &&
                     !m_usingEdithMenu && (!pPiMenu->IsExpandedMenuLocked() || m_playerMoveOccured))
            {
                pPiMenu->ResetDirectControlData();
                _gd.m_pHUDTarget->CloseMenu(false);
            }

            if (m_bAction)
            {
                m_lastObjList = objList;
                if (_gd.m_pHUDTarget->IsMenuAvailable())
                {
                    ExecuteActionMenu();
                }
            }
        }
    }

    if (m_pPlumbBob)
    {
        UpdatePlumbBob();
    }

    if (m_pCamera && m_pCamera->GetMode() == ESimsCam::CAM_MODE_RAY_INTERACTOR)
    {
        m_pCamera->SetMode(ESimsCam::CAM_MODE_TRACK_SIM);
    }

    m_stickMovementOccured = false;
}

void InteractorModule::DirectInteractor::SetAdvanceRightISim(cXObject* obj)
{
    if (obj)
    {
        m_pISimAdvanceRight = obj->GetISimInstance();
    }
}

void InteractorModule::DirectInteractor::SetAdvanceLeftISim(cXObject* obj)
{
    if (obj)
    {
        m_pISimAdvanceLeft = obj->GetISimInstance();
    }
}

void InteractorModule::DirectInteractor::SetExpandedMenuISim(cXObject* obj)
{
    if (obj)
    {
        m_pISimExpandMenu = obj->GetISimInstance();
    }
}

void InteractorModule::DirectInteractor::SetLeftArrow(bool b)
{
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        _gd.m_pH2DTarget->m_pActionMenu->SetLeftArrowEnable(b);
    }
}

void InteractorModule::DirectInteractor::SetRightArrow(bool b)
{
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        _gd.m_pH2DTarget->m_pActionMenu->SetRightArrowEnable(b);
    }
}

void InteractorModule::DirectInteractor::ResetDisplayArrows(TNodeList<ISimInstance*>& objList, NLIteratorPtrType*& it)
{
    SetLeftArrow(objList.Head() != it);
    SetRightArrow(objList.Tail() != it);
}

void InteractorModule::DirectInteractor::GetInteractionMenuObjectList(TNodeList<ISimInstance*>& objList)
{
    _globals._pCurHouse->m_pObjectMan->GetObjectsWithCursorHighlight(kCursFlagHighlightPlayer2, objList);

    ObjectSlot* os = _globals._pSelectedSim->GetObjectSlot(0);
    if (os && os->GetObjectID() != 0)
    {
        cXObject* pObj = GetObjectModule()->GetObjectFromID(os->GetObjectID());

        ISimInstance* handSimInstance = pObj->GetISimInstance();
        for (NLIteratorPtrType* nli = objList.Head(); nli; nli = ENodeList::Next(nli))
        {
            ISimInstance* pIobject = TNodeList<ISimInstance*>::GetData(nli);
            if (pIobject == handSimInstance)
            {
                objList.Remove(nli);
                break;
            }
        }

        ISimInstance* pISimInstance = pObj->GetISimInstance();
        if (pISimInstance->HasInteractions())
        {
            objList.AddHead(pISimInstance);
        }
    }
}

bool InteractorModule::DirectInteractor::IsSimulatorPaused() { return GetSimulator()->GetSpeedMultiplier() == 0.0f; }

static const float kPetHighlightDistanceFactor = 2.0f;

bool InteractorModule::DirectInteractor::ShouldHighlightObject(cXObject* obj, float maxDist)
{
    bool shouldHighlight = false;
    cXPerson* selectedSim = _globals._pSelectedSim;
    if (!selectedSim)
    {
        return false;
    }

    float final_max_distance = maxDist;
    ISimInstance* inst = obj->GetISimInstance();

    bool is_person = inst->GetXOb()->IsPerson();
    bool is_pet = false;
    if (is_person)
    {
        is_pet = ((ESim*)inst)->IsPet();
        if (is_pet)
        {
            final_max_distance = kPetHighlightDistanceFactor * maxDist;
        }
    }

    FTilePt objCenterLocation = obj->GetAverageLocation();
    EVec3 centerVec(objCenterLocation.y.whole / (float)kFracsPerTile, objCenterLocation.x.whole / (float)kFracsPerTile,
                    0.0f);
    EVec3 delta = centerVec - m_pos;
    if (delta.MagSq() < final_max_distance * final_max_distance)
    {
        ISimInstance* instance = obj->GetISimInstance();
        EBound3 objBound(instance->GetBounds());

        if (is_pet)
        {
            EVec3 pet_pos;
            instance->GetPos(pet_pos);
            EVec3 min_corner(pet_pos.x - kSimPickHalfSize, pet_pos.y - kSimPickHalfSize, pet_pos.z - kSimPickHalfSize);
            EVec3 max_corner(kSimPickHalfSize + pet_pos.x, kSimPickHalfSize + pet_pos.y, kSimPickHalfSize + pet_pos.z);
            objBound.vMin = min_corner;
            objBound.vMax = max_corner;
        }

        float facingDir = selectedSim->GetSAnimator()->GetRealDir();
        facingDir += HALF_PI;
        EVec2 facingVec(cosf(facingDir), sinf(facingDir));
        if (IsRectTouchingArc((EVec2&)m_pos, facingVec, m_normalConeRadians, (EVec2&)objBound.vMin,
                              (EVec2&)objBound.vMax))
        {
            shouldHighlight = instance->HasInteractions();
        }
    }
    else
    {
        shouldHighlight = false;
    }

    return shouldHighlight;
}

void InteractorModule::DirectInteractor::GetInteractorInfo(InteractorModule::InteractorInfo& info)
{
    if (m_pPlumbBob)
    {
        const EVec3& physPos = m_pPlumbBob->PhysicsGetPos();
        info.m_floorPos.x = physPos.x;
        info.m_floorPos.y = physPos.y;
    }

    info.m_extents = m_extents;
}

void InteractorModule::DirectInteractor::StartCancelTimer()
{
    m_bCancelTimerActive = true;
    m_fCancelTimer = 0.0f;
}

void InteractorModule::DirectInteractor::ClearCancelTimer()
{
    m_fCancelTimer = 0.0f;
    m_bCancelTimerActive = false;
}

void InteractorModule::DirectInteractor::CancelQueuedActions()
{
    if (!m_pPlayer)
    {
        return;
    }

    SAnimator2* animator = m_pPlayer->GetSAnimator();
    if (animator && animator->IsRouting())
    {
        m_pPlayer->CancelAllActions();
        m_usingEdithMenu = false;
    }
    else
    {
        m_pPlayer->CancelAllButLastActions();
    }
}

static const float kCancelTimeout = 100000.0f; // in seconds

bool InteractorModule::DirectInteractor::CheckCancelTimer()
{
    if (m_bCancelTimerActive == true)
    {
        m_fCancelTimer += _dt;
        if (m_fCancelTimer > kCancelTimeout)
        {
            return true;
        }
    }

    return false;
}

void InteractorModule::DirectInteractor::PreDraw(InteractorModule::InteractorVisualizer& vis) { vis.PreDraw(*this); }

void InteractorModule::DirectInteractor::Draw(InteractorModule::InteractorVisualizer& vis) { vis.Draw(*this); }

void InteractorModule::DirectInteractor::OnCommandRepeated(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    cXPerson* player = _globals._pSelectedSim;
    if (!player || StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    if (player && player->IsInSocialMode() && !player->IsPet() &&
        cmd == InteractorModule::InteractorInputManager::EICMD_ACCEPT_1)
    {
        return;
    }

    if (cmd == InteractorModule::InteractorInputManager::EICMD_SWITCH_SIM_PREV &&
        m_simSwitcherCountDown < kSimSwitcherRepeatFrames)
    {
        m_simSwitcherCountDown = kSimSwitcherRepeatFrames;
        E_ASSERT(_gd.m_pH2DTarget);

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

        // POTENTIAL RETAIL BUG: null check after use
        if (doSwitch && !m_simSwitcherMode && _globals._pSelectedSim && !_gd.m_SimSwitcherLockout &&
            _gd.m_pH2DTarget->m_pSWSTarget && _gd.m_pH2DTarget)
        {
            _gd.m_pH2DTarget->ActivateSimSwitcher();
            m_simSwitcherMode = true;
        }
    }
}

void InteractorModule::DirectInteractor::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    cXPerson* player = _globals._pSelectedSim;
    if (!player || StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    if (player->IsInSocialMode() && cmd == InteractorModule::InteractorInputManager::EICMD_ACCEPT_1)
    {
        return;
    }

    if (cmd == InteractorModule::InteractorInputManager::EICMD_ACCEPT_1 &&
        (!player->IsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        m_bAction = true;
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_SHOW_CATALOG)
    {
        if (_gd.m_pH2DTarget)
        {
            _gd.m_pH2DTarget->ToggleHutObjectTransparency();
        }
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_SWITCH_SIM_PREV)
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

        if (doSwitch && !_gd.m_SimSwitcherLockout && _gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pSWSTarget &&
            !m_simSwitcherMode)
        {
            m_simSwitcherMode = true;
            m_simSwitcherCountDown = kSimSwitcherPressFrames;
            _gd.m_pH2DTarget->ActivateSimSwitcher();
        }
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_CANCEL)
    {
        player->CancelAllActions();
        m_usingEdithMenu = false;
    }
#if !defined(EA_PLATFORM_REVOLUTION)
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_CHANGE_TOOL)
    {
        if (_gd.m_pH2DTarget && !_gd.m_pH2DTarget->ShouldH2DBeVisible())
        {
            return;
        }
        if (_globals.m_pG2DTarget->HasPendingTransition() || _globals.m_pG2DTarget->IsG2DSpawned())
        {
            return;
        }

        if (!StateMachineFlow::IsFlowRequestPending())
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_FASTTOOLS_INVENTORY);
        }
    }
#endif

    if (cmd != InteractorModule::InteractorInputManager::EICMD_SWITCH_SIM_PREV && m_bCancelTimerActive &&
        (!player->IsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        ClearCancelTimer();
        CancelQueuedActions();
    }
}

void InteractorModule::DirectInteractor::OnCommandReleased(
    InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    if (cmd == InteractorInputManager::EICMD_ACCEPT_1)
    {
        m_bAction = false;
    }
    else if (cmd == InteractorInputManager::EICMD_PLAYER_MOVE_X)
    {
        m_StickInputValueRead[kMoveStick].x = 0.0f;
    }
    else if (cmd == InteractorInputManager::EICMD_PLAYER_MOVE_Y)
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
        if (m_simSwitcherMode && _gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pSWSTarget)
        {
            m_simSwitcherMode = false;
            m_simSwitcherCountDown = 0;
            _gd.m_pH2DTarget->DeactivateSimSwitcher();
        }
    }
}

void InteractorModule::DirectInteractor::OnCommandUpdate(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float value)
{
    if (cmd == InteractorInputManager::EICMD_PLAYER_MOVE_X &&
        (!UISimulatorSupport::SelectedSimIsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        m_StickInputValueRead[kMoveStick].x = value;
        m_stickMovementOccured = true;
    }
    else if (cmd == InteractorInputManager::EICMD_PLAYER_MOVE_Y &&
             (!UISimulatorSupport::SelectedSimIsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
    {
        m_StickInputValueRead[kMoveStick].y = value;
        m_stickMovementOccured = true;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_X)
    {
        m_StickInputValueRead[kCameraStick].x = value;
    }
    else if (cmd == InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y)
    {
        m_StickInputValueRead[kCameraStick].y = value;
    }
}

void InteractorModule::DirectInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    m_bAction = false;
}

float InteractorModule::DirectInteractor::GetSelectionRadius() { return 1.0f; }

void InteractorModule::DirectInteractor::ExecuteActionMenu()
{
    if (!_gd.m_pHUDTarget || !_gd.m_pHUDTarget->IsMenuAvailable() ||
        (m_pPlayer && m_pPlayer->GetIdleState() == cXPerson::kIdleStateImpatient))
    {
        if (_globals.m_pCameraDirector)
        {
            E_ASSERT(_globals.m_pCameraDirector->GetLetterBox());
        }

        m_bAction = false;
        return;
    }

    if (m_pPlayer && m_pPlayer->CountActions(true) > 0)
    {
        m_bAction = false;
        return;
    }

    TNodeList<ISimInstance*> objList(true);
    _globals._pCurHouse->m_pObjectMan->GetObjectsWithCursorHighlight(kCursFlagHighlightPlayer2, objList);

    ObjectSlot* os = _globals._pSelectedSim->GetObjectSlot(0);
    if (os && os->GetObjectID())
    {
        cXObject* pObj = GetObjectModule()->GetObjectFromID(os->GetObjectID());
        ISimInstance* instance = pObj->GetISimInstance();
        if (instance && instance->HasInteractions())
        {
            ISimInstance* handSimInstance = pObj->GetISimInstance();
            for (NLIteratorPtrType* nli = objList.Head(); nli; nli = ENodeList::Next(nli))
            {
                if (TNodeList<ISimInstance*>::GetData(nli) == handSimInstance)
                {
                    objList.Remove(nli);
                    break;
                }
            }

            ISimInstance* pIobject = pObj->GetISimInstance();
            objList.AddHead(pIobject);
        }
    }

    if (!objList.IsEmpty() && objList.Head() != objList.Tail())
    {
        ISimInstance* pS = _globals._pSelectedSim->GetISimInstance();
        EVec3 vPos0;
        pS->GetPos(vPos0);

        bool changeOccurred;
        do
        {
            changeOccurred = false;
            NLIteratorPtrType* nli1 = objList.Head();
            NLIteratorPtrType* nli2 = ENodeList::Next(nli1);
            while (nli1 && nli2 && nli1 != nli2)
            {
                ISimInstance* p1 = TNodeList<ISimInstance*>::GetData(nli1);
                ISimInstance* p2 = TNodeList<ISimInstance*>::GetData(nli2);
                EVec3 vPos1;
                EVec3 vPos2;
                p1->GetPos(vPos1);
                p2->GetPos(vPos2);

                EVec3 t = vPos0 - vPos1;
                float ds1 = t.MagSq();
                t = vPos0 - vPos2;
                float ds2 = t.MagSq();

                if (ds2 < ds1)
                {
                    ISimInstance* temp = TNodeList<ISimInstance*>::GetData(nli1);
                    objList.Remove(nli1);
                    objList.InsertAfter(nli2, temp);
                    nli1 = nli2;
                    changeOccurred = true;
                }

                nli1 = ENodeList::Next(nli1);
                if (nli1)
                {
                    nli2 = ENodeList::Next(nli1);
                }
            }
        } while (changeOccurred);
    }

    if (!objList.IsEmpty())
    {
        FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
        if (pPiMenu)
        {
            pPiMenu->DirectControlCreateObjectMenuFromObjList(objList, true, m_playerMoveOccured, m_dcObjectChange);
        }

        m_dcObjectChange = false;
    }

    ResetInputState();
}

void InteractorModule::DirectInteractor::ExecuteObjectActionMenu(cXObject* pObj)
{
    if (m_bAutonomy || !_gd.m_pHUDTarget || !_gd.m_pHUDTarget->IsMenuAvailable())
    {
        return;
    }

    TNodeList<ISimInstance*> objList(true);
    ISimInstance* pData = pObj->GetISimInstance();
    E_ASSERT(pData);
    objList.AddTail(pData);

    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    if (pPiMenu && pPiMenu->CreateObjectMenuFromObjList(objList))
    {
        m_usingEdithMenu = true;
    }

    objList.RemoveAll();
    ResetInputState();
}

void InteractorModule::DirectInteractor::StopInObjectMenu()
{
    m_usingEdithMenu = false;
    if (_gd.m_pHUDTarget)
    {
        _gd.m_pHUDTarget->CloseMenu(false);
    }
}

bool InteractorModule::DirectInteractor::ChooseAction(Interaction* pAction)
{
    m_usingEdithMenu = false;
    if (!pAction)
    {
        return false;
    }

    return pAction->GetPerson()->AddAction(pAction);
}

void InteractorModule::DirectInteractor::SetupCamera()
{
    m_pCamera = CameraManager::GetSingleton()->GetCamera();
    if (m_pCamera)
    {
        m_pCamera->SetMode(ESimsCam::CAM_MODE_TRACK_SIM);
    }
}

static const float kObjectHighlightDistance = 5.0f;
static const float kPersonHighlightDistance = 1.5f;
static const float kPersonCollisionRadius = 0.0625f;

void InteractorModule::DirectInteractor::UpdateObjectHighlights(EIObjectMan* objMan)
{
    objMan->TurnOffAllHighlights(0);
    objMan->TurnOffAllHighlights(1);

    if (!_globals._pSelectedSim)
    {
        return;
    }

    if (m_pPlayer != _globals._pSelectedSim)
    {
        m_pPlayer = _globals._pSelectedSim;
    }

    if ((m_pPlayer && m_pPlayer->CountActions(true) > 0) || GetSimulator()->IsPaused())
    {
        return;
    }

    const eastl::vector<cXObject*, eastl::allocator>* objects =
        GetFixedWorld()->GetInfluenceMap()->GetObjectList(m_pos.y, m_pos.x);
    if (!objects)
    {
        return;
    }

    cXObject* pSelectedObject = NULL;
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        pSelectedObject = _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject();
    }

    if (pSelectedObject)
    {
        int numberOfItemsHighlighted = 0;
        for (cXObject* const* iter = objects->begin(); iter != objects->end(); ++iter)
        {
            cXObject* currentObj = *iter;
            ISimInstance* instance = currentObj->GetISimInstance();
            if (ShouldHighlightObject(currentObj, kObjectHighlightDistance))
            {
                instance->SetHighlight(kCursFlagHighlightPlayer2, true);
                ++numberOfItemsHighlighted;
            }

            instance->PropigateFlagsToSubModels();
        }

        signed short carryId = _globals._pSelectedSim->GetObjectSlot(0)->GetObjectID();
        cXObject* pCarryObject = GetObjectModule()->GetObjectFromID(carryId);
        ISimInstance* pSelectedInstance = pSelectedObject->GetISimInstance();

        if (pSelectedInstance &&
            (!pCarryObject || pSelectedInstance != pCarryObject->GetISimInstance() || numberOfItemsHighlighted) &&
            pSelectedInstance->HasInteractions())
        {
            pSelectedInstance->SetHighlight(kCursFlagHighlightPlayer1, true);
        }
    }

    for (cXObject* const* iter = objects->begin(); iter != objects->end(); ++iter)
    {
        cXObject* currentObj = *iter;
        if (ShouldHighlightObject(currentObj, kObjectHighlightDistance))
        {
            // POTENTIAL RETAIL BUG: never reset
            ++m_actionProximity;
            ISimInstance* instance = currentObj->GetISimInstance();
            instance->SetHighlight(kCursFlagHighlightPlayer2, true);
            instance->PropigateFlagsToSubModels();
        }
    }

    int numPeople = GetObjectModule()->GetNumPeople();
    for (int i = 0; i < numPeople; ++i)
    {
        cXPerson* curPerson = GetObjectModule()->GetPeople(i);
        if (curPerson)
        {
            ISimInstance* instance = curPerson->GetISimInstance();
            instance->SetHighlight(kCursFlagHighlightPlayer2, false);
        }

        // POTENTIAL RETAIL BUG: curPerson may be NULL
        if (!ShouldHighlightObject(curPerson, kPersonHighlightDistance))
        {
            continue;
        }

        EVec2 personWorldCoord;
        personWorldCoord.x = curPerson->GetLocation().y.whole / (float)kFracsPerTile;
        personWorldCoord.y = curPerson->GetLocation().x.whole / (float)kFracsPerTile;

        cXPerson* selectedSim = _globals._pSelectedSim;
        EVec2 myWorldCoord;
        myWorldCoord.x = selectedSim->GetLocation().y.whole / (float)kFracsPerTile;
        myWorldCoord.y = selectedSim->GetLocation().x.whole / (float)kFracsPerTile;

        EVec2 resultPos;
        if (!CollisionMap::DoesCollideEnvironment(myWorldCoord, personWorldCoord, kPersonCollisionRadius, false, false,
                                                  false, resultPos, NULL))
        {
            ++m_actionProximity;
            ISimInstance* instance = curPerson->GetISimInstance();
            instance->SetHighlight(kCursFlagHighlightPlayer2, true);
            instance->PropigateFlagsToSubModels();
        }
    }
}

void InteractorModule::DirectInteractor::SetAutonomous()
{
    m_bAutonomy = true;
    if (_gd.m_pHUDTarget)
    {
        _gd.m_pHUDTarget->CloseMenu(false);
    }
}

void InteractorModule::DirectInteractor::ResetIdleTime()
{
    if (_globals._pSelectedSim && _globals._pSelectedSim->IsPet() && !_globals.Cheats.m_enablePlayerSelectablePets)
    {
        return;
    }

    m_idleTime = 0.0f;
    if (m_bAutonomy)
    {
        m_bAutonomy = false;
    }

    if (_globals._pSelectedSim)
    {
        SAnimator2* pAnimator = _globals._pSelectedSim->GetSAnimator();
        if (pAnimator && pAnimator->GetAnimState() == SAnimator2::kAnimStateFMImpatientIdle)
        {
            pAnimator->SetDesiredAnimState(SAnimator2::kAnimStateFMIdle);
        }
    }
}

void InteractorModule::DirectInteractor::SetPlumbBobPos(const EVec3& pos) { m_pPlumbBob->PhysicsSetPos(pos); }

static const float kMaxWallDistance = 10000.0f;

float InteractorModule::DirectInteractor::GetDistanceToClosestWall()
{
    float closestDistance = kMaxWallDistance;
    ERLevel* pLevel = _globals._pCurHouse->GetRLevel();
    int numInstances = pLevel->GetNumInstances();
    for (int i = 0; i < numInstances; ++i)
    {
        EInstance* pInstance = pLevel->GetInstance(i);
        if (!pInstance->IsWall() || ((EIWallPart*)pInstance)->IsDown())
        {
            continue;
        }

        EBound3 wallBound(pInstance->GetBounds());
        EVec3 bboxMin(wallBound.vMin);
        EVec3 bboxMax(wallBound.vMax);
        EVec3 delta = (bboxMin + bboxMax) * 0.5f - m_pos;
        delta.z = 0.0f;
        closestDistance = EMIN(closestDistance, delta.Mag());
    }

    return closestDistance;
}

void InteractorModule::DirectInteractor::RunObjectTree(cXObject* pObj, short treeID)
{
    short params[kNumNodeParams] = { 0, 0, 0, 0 };
    if (m_pPlayer && pObj)
    {
        m_pPlayer->RunCheckTree(pObj->GetBehavior(), pObj->GetID(), treeID, params);
    }
}

void InteractorModule::DirectInteractor::ClearUsingEdithMenu()
{
    m_usingEdithMenu = false;
    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    if (pPiMenu)
    {
        pPiMenu->ResetDirectControlData();
    }
}
