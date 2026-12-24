#include "common/base/core/e_mat4.h"
#include "common/engine/core/e_app.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/engine/resource/reffects_attachment.h"
#include "target/game/level/e_instance.h"
#include "common/engine/resource/rparticle.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/animation/awarenessmanager.h"
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/sanimator.h"
#include "target/game/animation/blending_tweak_tool.h"
#include "target/game/animation/misc_tweak_tool.h"
#include "target/game/animation/directcontrol_tweak_tool.h"
#include "target/game/animation/smooth_route_interpolator.h"
#include "target/game/animation/ik/ik_data.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/animation/sanimator2.h"
#include "common/engine/resource/rumbledataelement.h"
#include "target/game/optionsrecon.h"
#include "target/game/global.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/slots.h"
#include "common/base/core/e_redblacktree.h"
#include <EASTL/vector.h>
#include <EASTL/allocator.h>
#include "common/base/core/e_vec2.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/bitflags.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/esim.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/level/e_istaticsubmodel.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/boneparticle.h"
#include "common/engine/manager/effects_attachmentman.h"
#include <EASTL/algorithm.h>
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/xprimitives.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/utility/e_rptr.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/manager/e_resourceman.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/qdata/animref.h"
#include "target/game/simulator/qdata/propref.h"
#include "common/base/core/e_math.h"
#include <math.h>
#include "common/base/core/e_array.h"
#include "common/engine/manager/e_animman.h"
#include "target/game/isiminstance.h"
#include "common/engine/effects/effect.h"
#include "common/base/core/e_linkedlist.h"
#include "target/game/simulator/core/neighbor.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_boundsphere.h"
#include "common/base/core/e_bound3.h"
#include "target/game/pictureinpicture.h"
#include "common/base/core/e_quat.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/resource/resfile.h"
#include "common/base/core/e_string.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/utility/qtimer.h"
#include "target/game/simulator/core/queue.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/findgoodlocationparams.h"
#include "target/game/interactor/raypicker.h"
#include "target/game/eroom.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eorhouse.h"
#include "common/engine/graphics/e_3dwindow.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "target/game/simulator/core/xrouting.h"
#include "target/game/e_simsdataman.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/core/e_engine.h"
#include "target/game/camera.h"
#include "target/game/simulator/core/rooms.h"
#include "common/base/core/e_vec3decomp.h"
#include "common/engine/graphics/e_animnodedatapos.h"
#include "common/engine/graphics/eactracknodestreams.h"
#include "common/engine/effects/fastparticleemitter.h"
#include "target/game/collisionmap.h"
#include "common/engine/manager/effects_emitterman.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/stdio/ea_printf.h"
#include <float.h>
#include <limits.h>
#include "target/game/assets/animations.h"
#include "target/game/simulator/core/bomb.h"
#include "target/game/simulator/core/skilllookup.h"
#include "target/game/statemachine/statemachine.h"
#include "target/game/animeventhandlersupport.h"

#define PERSON_ERROR_IF(condition, error) \
    do                                    \
    {                                     \
        if (condition)                    \
        {                                 \
            g_bTreeAssert = true;         \
            m_pPerson->SetError(error);   \
            m_pPerson->Error(error);      \
            return kError;                \
        }                                 \
    } while (0)

eastl::vector<EIWallPart*, eastl::allocator> SAnimator2::s_wallPartArray;
float SAnimator2::s_censor_rect_Z_offset = -0.5f;
float SAnimator2::s_censor_rect_Y_offset = 0.0f;
float SAnimator2::kMinWalkAnimDistance = 0.2f;
bool SAnimator2::s_bwallArrayDirty = true;
const float SAnimator2::s_unknown0 = 0.0f;
const float SAnimator2::s_unknown1 = 0.0f;
const float SAnimator2::s_minIntensity = 0.0001f;
const float SAnimator2::kSimSphereRadius = 3.0f;

static const float kWaterStartElevation = -1.75f;
static const float kWaterEndElevation = -1.55f;

static const float kSimTurnRate = 1.1f * TWO_PI;
static const float kAnimalTurnRate = 0.6f * TWO_PI;
static const float kPetStandingTurnRate = 3.0f * kAnimalTurnRate;
static const float kChimpTurnRate = 0.8f * kAnimalTurnRate;
static const float kNearTargetTurnRate = 100.0f * TWO_PI;

static const float kMinMoveDistance = 0.0001f;
static const float kPausedRampUpTime = 1000000000000.0f;
static const int kNumLongIdles = 3;
static const int kMinCensorNodeCount = 51;

#define IS_TRACK_EXECUTING(trackFlags) ((m_pSim->m_AC.ExecutingFlags() & (trackFlags)) ? true : false)

namespace
{
    int GetSimIndex(cXPerson* pPerson) { return _globals._pSelectedSim == pPerson ? 0 : -1; }
} // namespace

namespace
{
    void HandleEffectNote(cXPerson* pPerson, const EAnimNote& event, anim::PropKind noteType)
    {
        if (!pPerson)
        {
            return;
        }

        int playerId = GetSimIndex(pPerson);
        if (playerId < 0)
        {
            return;
        }
        if (!_globals._pSelectedSim)
        {
            return;
        }
        if (!_globals._pSelectedSim->IsInSocialMode())
        {
            return;
        }

        if (noteType == anim::kFrameEffectsBloom)
        {
            HandleBloomEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
        }
        else if (noteType == anim::kFrameEffectsMotionBlur)
        {
            HandleMotionBlurEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
        }
        else if (noteType == anim::kFrameEffectsDepthOfField)
        {
            HandleDepthOfFieldEvent(event, _globals.m_pCameraDirector->GetFrameEffectsManager());
        }
    }
} // namespace

SAnimator2::SAnimator2()
{
    m_pPerson = NULL;
    m_pSim = NULL;
    m_pDestList = NULL;
    m_FollowState = kNotFollowingDestListState;
    m_CurrentDestNode = 0;
    m_FollowMode = kFollowModeNone;

    m_Pos.x = 0.0f;
    m_Pos.y = 0.0f;
    m_Pos.z = 0.0f;
    m_ResetPos = false;
    m_Dir = 0.0f;
    m_LastDir = 0.0f;
    m_RenderPosX = 0.0f;
    m_RenderPosY = 0.0f;
    m_RenderPosZ = 0.0f;

    m_iAnimDuration = 0;
    m_iFXAnimDuration = 0;
    m_fAnimInterval = 0.0f;
    m_skillName = NULL;
    m_FXSkillName = NULL;
    m_bAnimatePrimitiveEntered = false;
    m_iAnimatePrimitiveEventCount = 0;

    m_ContinueDestination.x = 0.0f;
    m_ContinueDestination.y = 0.0f;

    m_TimeMultiplier = 0.0f;
    m_LastTimeMultiplier = -1.0f;
    m_pauseMultiplier = 0.0f;

    m_WalkRunStyle = kWalkingStyle;
    m_LastWalkRunStyle = kWalkingStyle;
    m_MotionBlendingFactor = 0.0f;
    m_LastSpeed = -1.0f;
    m_ShuffleDir = 0;

    m_IdleCount = 0;
    m_IdleInitialized = false;
    m_IdleState = cXPerson::kIdleStateStanding;
    m_ImpatientTiming = 0.0f;
    m_CustomIdleSkill = NULL;
    m_LastCostume = 0;

    m_CarryPos.x = 0.0f;
    m_CarryPos.y = 0.0f;
    m_CarryPos.z = 0.0f;
    m_CarryDir.x = 0.0f;
    m_CarryDir.y = 0.0f;
    m_CarryDir.z = 0.0f;
    m_HeadPos.x = 0.0f;
    m_HeadPos.y = 0.0f;
    m_HeadPos.z = 0.0f;
    m_PelvisPos.x = 0.0f;
    m_PelvisPos.y = 0.0f;
    m_PelvisPos.z = 0.0f;

    m_LastHappySadAnimId = 0;
    m_DrawCensor = false;
    m_mHeadOrient.Id();
    m_Orient.Id();

    m_FootprintTiming = 0.0f;
    m_UpdateFootprints = false;
    m_MinMovementIndex = 0;
    m_bFirstFollowRoute = 0;

    m_SpecialOverrideAnimId = 0;
    m_bSpecialAnimOverride = false;
    m_lastRotation = kNoDesiredFacing;

    m_AnimPending = 0;
    m_AnimLowMotivePending = 0;
    m_StateFlags = 0;
    m_PendingStateFlags = 0;
    m_pMonitoredTrack = NULL;
    m_pSim = NULL;

    m_PortalWalkMode = kPortalWalkNone;
    m_PortalModeSet = false;

    m_lowMotiveWalk = 0;
    m_lowMotiveIdle = 0;
    m_pendingLongIdle = kAnimBlank;
    m_pendingIdleOverlay = kAnimBlank;

    m_DesiredAnimState = kAnimStateFMIdle;
    m_fDesiredFacing = kNoDesiredFacing;
    m_CameraZoomRatio = 0.0f;
    m_carryObjectID = 0;
    m_CurrentAnimationId = 0;
    m_bCheckDrawCurtain = false;

    for (int i = 0; i < kBoneIDMax; i++)
    {
        SetBoneIndex(i, -1);
    }

    m_MotionFlags = 0;
    for (int i = 0; i < kNumTurnTypes; i++)
    {
        for (int j = 0; j < kNumShuffleDirs; j++)
        {
            m_TurnDurations[i][j] = 0.7f;
        }
    }

    m_RoutingWalkVelocity = 19.84f;
    m_RoutingRunVelocity = 64.96f;
    m_RoutingTreadVelocity = 19.84f;
    m_RoutingFreeStyleSwimVelocity = 32.0f;
    m_RoutingSidestepVelocity = DirectControlTweakTool::kRoutingSidestepVelocity;
    m_TiredWalkVelocity = 9.92f;
    m_BladderLowWalkVelocity = 9.92f;
    m_RoutingTurnRate = TWO_PI;

    m_pNonCostumedSimDesc = NULL;
    m_pRouteInterpolator = NULL;
    m_movingTurnRate = TWO_PI;

    m_bFollowingDCSim = false;
    m_pPathFindingGoalObject = NULL;
    m_bNoDirectRouteAvailable = false;
    m_bFollowingNewRoute = false;
    m_bWaitingForNewRoute = false;
    m_GoHereObject = NULL;
    m_bTerminateCurrentRoute = false;

    m_pAwarenessManager = NULL;
    m_pendingCount = 0;
    m_bMustComputeAnimationThisFrame = true;

    m_locomotion_state = SANIMATOR2_LOCOMOTION_LAND;
    m_terrain_swim_height = 0.0f;
    m_pWaterEffect = NULL;

    for (unsigned int i = 0; i < kTotalIKBones; i++)
    {
        m_pikData[i] = NULL;
    }

    for (unsigned int i = 0; i < kRaycastTotal; i++)
    {
        m_raycast_elevation[i] = 0.0f;
    }

    m_LastRaycastSimPosition = EVec2(0.0f);
    m_LastRaycastSimDir = 0.0f;
}

SAnimator2::~SAnimator2()
{
    if (GetSim() && GetSim()->HasQueuedOperation())
    {
        _simsdataman.FlushCommands();
    }

    m_pSim->m_AC.UnsetAllTrackCleanup(kTrackCleanupWalkToTurn);
    if (m_AnimPending)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount--;
    }

    removeCostume();
    removeAllProps();
    cleanupParticlesImmediate(&m_activeParticles);
    cleanupParticlesImmediate(&m_activeRelationshipParticles);
    clearImpatientIdleAnimation();
    stopIdleOverlay();
    UnloadPendingLongIdleAnim();
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    ClearLowMotivePendingAnim();

    if (m_pNonCostumedSimDesc)
    {
        if (m_pPerson && m_pPerson->GetSimDescription())
        {
            CasSimDescription& currentSimDesc = *m_pPerson->GetSimDescription();
            currentSimDesc.CopyFrom(*m_pNonCostumedSimDesc);
        }

        SAFE_DELETE(m_pNonCostumedSimDesc);
    }

    SAFE_DELETE(m_pRouteInterpolator);
    SAFE_DELETE(m_pAwarenessManager);
    if (m_pWaterEffect)
    {
        EndWaterParticleEffect();
    }
}

bool SAnimator2::Initialize(cXPerson* pPerson)
{
    m_pPerson = pPerson;
    m_StateFlags &= ~kStateFlagPlayerControl;
    m_PendingStateFlags = 0;
    m_pSim = pPerson->GetESimPerson();
    m_pDestList = m_pPerson->GetDestList();
    m_pRouteInterpolator = new SmoothRouteInterpolator(this);

    m_lastRotation = kNoDesiredFacing;
    m_Dir = 0.0f;
    m_TimeMultiplier = 1.0f;
    m_pauseMultiplier = 1.0f;
    m_MotionBlendingFactor = 0.0f;
    m_LastSpeed = 0.0f;
    m_ShuffleDir = 2;
    m_IdleCount = 0;

    SetIdleInitialized(false);
    m_carryObjectID = 0;
    m_LastHappySadAnimId = 0;
    m_CurrentAnimationId = 0;
    m_SpecialOverrideAnimId = 0;
    m_bSpecialAnimOverride = false;
    m_lowMotiveWalk = 0;
    m_lowMotiveIdle = 0;
    m_ResetPos = false;
    m_AnimPending = 0;

    m_pAwarenessManager->Init(this, &m_pSim->m_AC);
    return true;
}

void SAnimator2::SetIsRaining(bool newVal) { AwarenessManager::SetIsRaining(newVal); }

void SAnimator2::Render(int) {}

TreeReturnCode SAnimator2::TryChangeSuit()
{
    if (!m_pSim->GetIsModelLoaded())
    {
        return kEngaged;
    }

    const Sim::NPC* pServiceNPC = m_pPerson->GetServiceNPC();
    if (pServiceNPC)
    {
        m_pSim->m_bCurrentlyChangingOutfit = false;
        return kTrueComplete;
    }

    if (m_LastCostume == m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit) && !m_pSim->HasQueuedOperation() &&
        m_pSim->m_SkinChangeStage == ESim::kSIM_SKINCHANGE_STATE_NONE)
    {
        m_pSim->m_bCurrentlyChangingOutfit = false;
        return kTrueComplete;
    }

    m_pSim->m_bCurrentlyChangingOutfit = true;
    return kEngaged;
}

void SAnimator2::checkParticleCleanup()
{
    if (m_StateFlags & kStateFlagCleanupParticles)
    {
        cleanupParticlesDelayed(&m_activeParticles);
        m_StateFlags &= ~kStateFlagCleanupParticles;
    }
    if (m_StateFlags & kStateFlagCleanupRelationshipParticles)
    {
        cleanupParticlesDelayed(&m_activeRelationshipParticles);
        m_StateFlags &= ~kStateFlagCleanupRelationshipParticles;
    }
}

void SAnimator2::updateFreeMoveState()
{
    float DeltaTime = _dt * m_TimeMultiplier * m_pauseMultiplier;

    if (m_fDesiredFacing != kNoDesiredFacing)
    {
        float fDeltaDir = getDeltaDirFromDesiredDir(m_fDesiredFacing);
        if (fDeltaDir != 0.0f)
        {
            if (m_lastRotation == kNoDesiredFacing)
            {
                m_lastRotation = m_Dir;
            }

            if (m_AnimState == kAnimStateFMIdle || m_AnimState == kAnimStateFMRunStop)
            {
                if (m_AnimState == kAnimStateFMIdle)
                {
                    cSoundPlayer* sndPlayer = GetSoundPlayer();
                    sndPlayer->QuietBySourceID(m_pPerson->GetID());
                }

                initShuffleRotation(fDeltaDir);
                LoadDCOptionalMotionAnims();
                UnloadOptionalIdleAnim();
                UnloadPendingLongIdleAnim();
                m_AnimState = kAnimStateFMTurning;
                if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
                {
                    m_LastDir = m_Dir;
                }
            }

            if (rotateAnimation(DeltaTime, m_fDesiredFacing, fDeltaDir))
            {
                m_fDesiredFacing = kNoDesiredFacing;
                m_lastRotation = kNoDesiredFacing;
                SetNextStateFromCompletedTurn();
            }
        }
        else
        {
            SetNextStateFromCompletedTurn();
        }

        setPersonDirection(m_Dir);
        return;
    }

    if (m_AnimState == kAnimStateFMImpatientIdle)
    {
        if (m_DesiredAnimState == kAnimStateFMImpatientIdle)
        {
            if ((m_StateFlags & kStateFlagImpatientIdleStarted) && m_pSim->m_AC.IsTrackAnimComplete(E_AC_IDLE_TRACK))
            {
                m_DesiredAnimState = kAnimStateFMIdle;
                m_AnimState = kAnimStateFMIdle;
                m_StateFlags &= ~kStateFlagImpatientIdleStarted;
                UnloadDCOptionalMotionAnims();
                UnloadOptionalIdleAnim();
                UnloadPendingLongIdleAnim();
                m_pPerson->SetIdlePlayerSimAutonomous();
            }

            return;
        }

        m_StateFlags &= ~kStateFlagImpatientIdleStarted;
        clearImpatientIdleAnimation();
    }

    EACTrack* pOutgoingTrack = m_pSim->m_AC.GetFirstOutgoingTrack();
    bool bOutgoing = false;
    if (pOutgoingTrack && (pOutgoingTrack->flags & E_AC_WALK_TRACK))
    {
        bOutgoing = true;
    }

    if (m_DesiredAnimState == kAnimStateFMIdle &&
        (m_AnimState == kAnimStateFMRunning || (m_AnimState == kAnimStateFMWalking && bOutgoing)))
    {
        m_StateFlags &= ~kStateFlagRunStopStarted;
        m_AnimState = kAnimStateFMRunStop;
        UnloadDCOptionalMotionAnims();
        return;
    }

    if (m_DesiredAnimState == kAnimStateFMIdle && m_AnimState == kAnimStateFMRunStop)
    {
        if (m_pSim->m_AC.IsTrackAnimComplete(E_AC_IDLE_TRACK))
        {
            m_StateFlags &= ~kStateFlagRunStopStarted;
            m_AnimState = kAnimStateFMIdle;
            UnloadDCOptionalMotionAnims();
        }

        return;
    }

    if (m_DesiredAnimState == kAnimStateFMRunning && (m_pPerson->IsCarryingDCObject() || shouldUseLowMotiveWalk()))
    {
        LoadDCOptionalMotionAnims();
        m_AnimState = kAnimStateFMWalking;
        return;
    }

    if (m_DesiredAnimState != m_AnimState)
    {
        CheckOptionalMotionAnimStatusOnStateChange(m_DesiredAnimState);
        m_AnimState = m_DesiredAnimState;
    }
}

SAnimator2::eLocomotionState SAnimator2::GetCurrentLocomotionState()
{
    if (m_Pos.MagSq() == 0.0f)
    {
        return m_locomotion_state;
    }
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return m_locomotion_state;
    }

    if (_globals.Cheats.m_enableUnevenTerrain)
    {
        switch (m_locomotion_state)
        {
            case SANIMATOR2_LOCOMOTION_LAND:
                if (m_pSim->m_lastElevationHit.lastPos.z < kWaterStartElevation)
                {
                    m_terrain_swim_height = 0.0f;
                    SpawnWaterParticleEffect();
                    return SANIMATOR2_LOCOMOTION_WATER;
                }
                break;
            case SANIMATOR2_LOCOMOTION_WATER:
                if (m_pSim->m_lastElevationHit.lastPos.z > kWaterEndElevation)
                {
                    EndWaterParticleEffect();
                    return SANIMATOR2_LOCOMOTION_LAND;
                }
                break;
        }
    }

    m_pPerson->SetPersonData(cXPerson::kPersonDataLocomotionState, m_locomotion_state);
    return m_locomotion_state;
}

void SAnimator2::EndWaterParticleEffect()
{
    m_pWaterEffect->SetStopImmediate(false);
    SAFE_DELETE(m_pWaterEffect);
}

void SAnimator2::SpawnWaterParticleEffect()
{
    REffectsAttachment* pParticleInfo = g_effectsAttachmentMan.AddRef("isWaterWake", NULL, 0);
    if (pParticleInfo == NULL)
    {
        return;
    }
    if (pParticleInfo->m_attachmentNodes.size() == 0)
    {
        return;
    }

    const AttachmentNode& node = pParticleInfo->m_attachmentNodes[0];
    if (node.GetBoneId() >= 0)
    {
        AnimParticleData data;
        data.m_boneId = node.GetBoneId();
        data.m_effectId = node.effectId;
        data.m_effectTypeAndFlags = node.effectAttachmentTypeAndFlags;

        data.m_effectTypeAndFlags |=
            (m_pPerson->IsSelected() || m_pPerson->IsInSocialMode()) ? AttachmentNode::kSendEmitterPosToForeground : 0;

        m_pWaterEffect = new EBoneParticle(m_pPerson, &data, true);
        m_pWaterEffect->m_effectClientParams.m_bForegroundEffect =
            m_pPerson->IsSelected() || m_pPerson->IsInSocialMode();
    }

    pParticleInfo->DelRef();
}

void SAnimator2::updateMovementState()
{
    eLocomotionState curState = GetCurrentLocomotionState();
    UpdateLocomotionState(curState);

    if (m_FollowMode >= kFirstAwarenessFollowMode)
    {
        awarenessMove();
    }
    else if (m_FollowState == kFollowDestListState)
    {
        if (m_pDestList->size() == 0)
        {
            m_pDestList->clear();
            m_FollowState = kNotFollowingDestListState;
            m_FollowMode = kFollowModeNone;
            m_CurrentDestNode = 0;
        }
        else if (m_AnimState != kAnimStateSMSitIdle)
        {
            moveAnimation();
        }
    }
    else if (m_StateFlags & kStateFlagPlayerControl)
    {
        updateFreeMoveState();
    }
}

void SAnimator2::Update()
{
    UpdateCheckDrawCurtain();
    UpdateSetTimeMultiplier();
    adjustAnimationPlayRates();
    m_pAwarenessManager->AwarenessCheck(m_AnimState);
    updateMovementState();
    checkParticleCleanup();
    UpdateProcessSkillEvents();

    if (m_FollowState == kNotFollowingDestListState)
    {
        m_MotionBlendingFactor = 0.0f;
    }

    updateCarryAnimation();
    updateRenderAnimation();
    updateIKAnimation();
    updateRenderModels();
    updateCensor();
    UpdateAnimationValidity();
}

void SAnimator2::UpdateCheckDrawCurtain()
{
    if (m_bCheckDrawCurtain != true)
    {
        return;
    }

    m_bCheckDrawCurtain = false;
    if (m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit) != SAnimator::kOutfitNormal)
    {
        m_pSim->m_bDontDrawCurtainWhenChangingSkin = true;
    }
}

void SAnimator2::UpdateSetTimeMultiplier()
{
    bool bWaitingForAnim = false;
    if (m_pendingCount > 0 && m_FollowState != kFollowDestListState)
    {
        bWaitingForAnim = true;
    }

    if (!GetSimulator()->IsPausedAtAll() && !GetSimulator()->IsStopped() && !GetSimulator()->IsStalled() &&
        !bWaitingForAnim)
    {
        m_TimeMultiplier = GetSimulator()->GetSpeedMultiplier();
    }
    else
    {
        m_TimeMultiplier = 0.0f;
    }

    m_pAwarenessManager->SetTimeMultiplier(m_TimeMultiplier);
}

void SAnimator2::UpdateProcessSkillEvents()
{
    if (!m_skillName && !m_FXSkillName)
    {
        return;
    }

    float fTickUpdateTime = 1000.0f * _dt * m_pauseMultiplier * EABS(m_pSim->m_AC.GetTrackSpeed(E_AC_MAIN_TRACK));

    if (m_skillName)
    {
        ERAnim* pAnim = (ERAnim*)_animman.GetRef(m_skillName->id);
        int duration = 0;
        if (pAnim)
        {
            duration = pAnim->m_duration;
        }

        m_fAnimInterval += fTickUpdateTime;
        int interval = m_fAnimInterval;
        m_fAnimInterval -= interval;
        if (interval != 0)
        {
            processEvents(*m_skillName, m_iAnimDuration, interval, (m_StateFlags & kStateFlagSkillBackwards) != 0,
                          false);
            m_iAnimDuration += interval;
        }

        if (m_pSim->m_AC.ExecutingTrackIsLooping() && m_iAnimDuration > duration)
        {
            interval = m_iAnimDuration + interval - duration;
            m_iAnimDuration = 0;
            m_fAnimInterval = interval;
            processEvents(*m_skillName, 0, interval, (m_StateFlags & kStateFlagSkillBackwards) != 0, false);
        }
    }

    if (m_FXSkillName)
    {
        if (m_pSim->m_AC.IsTrackValid(E_AC_FX_TRACK))
        {
            int interval = fTickUpdateTime;
            if (interval != 0)
            {
                processEvents(*m_FXSkillName, m_iFXAnimDuration, interval, (m_StateFlags & kStateFlagFXBackwards) != 0,
                              true);
                m_iFXAnimDuration += interval;
            }
        }
        else
        {
            MakeSureAllAnimEventsAreDone(m_FXSkillName, m_iFXAnimDuration);
            cleanupParticlesDelayed(&m_activeRelationshipParticles);
            m_StateFlags &= ~kStateFlagCleanupRelationshipParticles;
            m_FXSkillName = NULL;
        }
    }
}

bool SAnimator2::IsSkillTrackExecuting() { return IS_TRACK_EXECUTING(E_AC_IS_SKILL_TRACK); }

void SAnimator2::ClearAnimationNames()
{
    for (int i = 0; i < kNumAnimationNames; i++)
    {
        strcpy(m_AnimationName[i], "");
    }
}

void SAnimator2::adjustAnimationPlayRates()
{
    if (m_LastTimeMultiplier != m_TimeMultiplier)
    {
        m_pSim->m_AC.SetAllTrackSpeed(m_TimeMultiplier);
    }
    m_LastTimeMultiplier = m_TimeMultiplier;
}

void SAnimator2::Reset()
{
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    UnloadPendingLongIdleAnim();
    removeAllProps();
    clearImpatientIdleAnimation();

    m_bAnimatePrimitiveEntered = false;
    m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.end());
    m_iAnimDuration = 0;
    m_iFXAnimDuration = 0;

    if (m_skillName != NULL)
    {
        MakeSureAllAnimEventsAreDone(m_skillName, m_iAnimDuration);
    }
    m_skillName = NULL;
    m_FXSkillName = NULL;

    m_StateFlags &= kStateFlagPlayerControl;
    m_Dir = 0.0f;
    m_LastCostume = 0;
    m_CameraZoomRatio = 0.0f;

    if (m_AnimPending != 0)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount--;
    }

    m_pAwarenessManager->Reset();
}

void SAnimator2::ClearLowMotivePendingAnim()
{
    if ((m_StateFlags & kStateFlagLowMotiveIdlePending) && m_AnimLowMotivePending != 0)
    {
        _animman.DelRefAsync(m_AnimLowMotivePending, EResourceManager::ENABLE_CACHING);
        m_AnimLowMotivePending = 0;
        m_StateFlags &= ~kStateFlagLowMotiveIdlePending;
    }
}

void SAnimator2::ResetSuits() {}

void SAnimator2::SnapToGrid() { m_ResetPos = true; }

void SAnimator2::ForceLocation() { SnapToGrid(); }

TreeReturnCode SAnimator2::resolveSkillForPrimitive(StackElem* elem,
                                                    const IdleAnimateParam* param,
                                                    const AnimRef*& theSkill,
                                                    bool& scale)
{
    cXObject* obj;
    scale = false;
    theSkill = NULL;
    short animID = param->animID;

    if (param->GetUsesStackVarForAnimID())
    {
        PERSON_ERROR_IF(animID < 0 || animID >= elem->fNumParams, kTreeErrorBadParam);

        animID = elem->GetParams()[animID];
        obj = m_pPerson->GetObjectFromID(elem->fObjectID);
    }
    else
    {
        obj = m_pPerson->GetControllingObject();
    }

    switch (param->source)
    {
        case kAnimSourceObject:
            PERSON_ERROR_IF(obj == NULL, kTreeErrorUnknown23);

            if (GetObjectAnimRef(obj, m_pPerson, animID, param->GetAnimTableIndex() == kSocialAnimTableID, theSkill,
                                 scale) == kError)
            {
                return kError;
            }
            break;

        case kAnimSourcePersonStock:
            if (GetPersonStockAnimRef(m_pPerson, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceGlobal:
            if (GetGlobalAnimRef(m_pPerson, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceMisc:
            if (GetMiscAnimRef(m_pPerson, animID, theSkill, scale) == kError)
            {
                return kError;
            }
            break;
    }

    return kTrueComplete;
}

TreeReturnCode SAnimator2::resolveSkillForPrimitive(StackElem* elem,
                                                    const AnimateNewParam* param,
                                                    const AnimRef*& theSkill,
                                                    bool& scale)
{
    cXObject* obj;
    scale = false;
    theSkill = NULL;
    short animID = param->animID;

    if (param->GetUsesStackVar())
    {
        PERSON_ERROR_IF(animID < 0 || animID >= elem->fNumParams, kTreeErrorBadParam);

        animID = elem->GetParams()[animID];
        obj = m_pPerson->GetObjectFromID(elem->fObjectID);
    }
    else
    {
        obj = m_pPerson->GetControllingObject();
    }

    switch (param->source)
    {
        case kAnimSourceObject:
            PERSON_ERROR_IF(obj == NULL, kTreeErrorUnknown23);

            if (GetObjectAnimRef(obj, m_pPerson, animID, param->animTableIndex == kSocialAnimTableID, theSkill,
                                 scale) == kError)
            {
                return kError;
            }
            break;

        case kAnimSourcePersonStock:
            if (GetPersonStockAnimRef(m_pPerson, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceGlobal:
            if (GetGlobalAnimRef(m_pPerson, animID, theSkill) == kError)
            {
                return kError;
            }
            break;
        case kAnimSourceMisc:
            if (GetMiscAnimRef(m_pPerson, animID, theSkill, scale) == kError)
            {
                return kError;
            }
            break;
    }

    return kTrueComplete;
}

TreeReturnCode SAnimator2::loadSkillAnim(const AnimRef* skill)
{
    if (skill == NULL)
    {
        return kTrueComplete;
    }

    unsigned int animID = skill->id;
    if (animID != 0 && !_animman.IsLoaded(animID))
    {
        m_AnimPending = animID;
        PreloadEvents(skill);
        _animman.AddRefAsync(animID);
        m_pendingCount++;
        return kEngaged;
    }

    return kTrueComplete;
}

inline void SAnimator2::clearSuspendedCarry()
{
    if (m_StateFlags & kStateFlagCarrySuspended)
    {
        m_StateFlags &= ~kStateFlagCarrySuspended;
        m_pSim->m_AC.ResumeTrack(E_AC_CARRY_TRACK);
        m_pSim->m_AC.SetTrackBlendSmooth(E_AC_CARRY_TRACK, 1.0f, BlendingTweakTool::kDefaultBlendTime,
                                         kBlendSmoothThreshold);
    }
}

inline void SAnimator2::SetIdleAnimPlaybackParameters(EACTrack* pTrack)
{
    if (!pTrack)
    {
        return;
    }

    m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier);
    if (pTrack->pRAnim->GetResId() != kAnimation_s_idle_to_sit)
    {
        pTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
    }
}

TreeReturnCode SAnimator2::TryIdleAnimate(StackElem* elem, IdleAnimateParam* param)
{
    signed short animID = param->animID;
    TreeReturnCode code;
    const AnimRef* skill;

    if (m_AnimPending)
    {
        if (!_animman.GetRef(m_AnimPending))
        {
            return kEngaged;
        }

        _animman.DelRef(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount--;
    }

    bool scale = false;
    if (animID == 0 && !param->GetUsesStackVarForAnimID() && !param->GetUseAlgorithmicSelection())
    {
        EACTrack* pTrack = m_pSim->m_AC.GetExecutingTrack();
        if (pTrack)
        {
            pTrack->flags = (pTrack->flags & ~E_AC_RUNS_ON_MAIN_TRACK) | E_AC_MAIN_TRACK | E_AC_SKILL_IDLE_TRACK;
        }

        code = kTrueComplete;
        m_StateFlags |= kStateFlagKeepCurrentIdle;
    }
    else
    {
        m_StateFlags &= ~kStateFlagKeepCurrentIdle;
        if (param->GetUseAlgorithmicSelection())
        {
            if (!m_pSim->m_AC.IsTrackAnimComplete(E_AC_MAIN_TRACK))
            {
                return kTrueComplete;
            }

            code = SelectAlgorithmicIdle(skill, scale);
        }
        else
        {
            code = resolveSkillForPrimitive(elem, param, skill, scale);
            if (code == kTrueComplete)
            {
                if (skill->id == m_pSim->m_AC.GetTrackAnimId(E_AC_MAIN_TRACK))
                {
                    return kTrueComplete;
                }

                code = loadSkillAnim(skill);
            }
        }

        float animPosOverride = 0.0f;
        if (param->GetSyncObject() > 0)
        {
            code = m_pPerson->SyncObjectIsReady(param->GetSyncObject(), &animPosOverride);
        }

        if (code == kTrueComplete)
        {
            bool bResetEventCount = true;
            if (m_bSpecialAnimOverride == true && m_SpecialOverrideAnimId == skill->id)
            {
                bResetEventCount = false;
            }

            stopCurAnim(true);
            if (!startSkill(skill, param->GetBackwards() != 0, E_AC_SKILL_IDLE_TRACK, scale, animPosOverride, false))
            {
                return kEngaged;
            }

            if (param->GetBehavior() == kIdleAnimateCountLoops || param->GetBehavior() == kIdleAnimateDontWait)
            {
                EACTrack* pTrack = m_pSim->m_AC.GetExecutingTrack();
                if (pTrack)
                {
                    pTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
                }
            }

            if (bResetEventCount)
            {
                m_iAnimatePrimitiveEventCount = 0;
            }
        }
    }

    if (code == kTrueComplete)
    {
        if (param->GetUseIdleOverlays() && m_pPerson->IsIdling())
        {
            m_StateFlags &= ~kStateFlagIdleOverlaysDisabled;
            selectIdleOverlay();
        }
        else
        {
            stopIdleOverlay();
            m_StateFlags |= kStateFlagIdleOverlaysDisabled;
        }
    }

    return code;
}

TreeReturnCode SAnimator2::SelectAlgorithmicIdle(const AnimRef*& skill, bool& scale)
{
    int desiredAnim = -1;

    if (m_AnimPending != 0)
    {
        if (_animman.GetRef(m_AnimPending) == NULL)
        {
            return kEngaged;
        }

        _animman.DelRef(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount--;
    }

    switch (m_IdleState = m_pPerson->GetIdleState())
    {
        case cXPerson::kIdleStateNone:
            break;
        case cXPerson::kIdleStateStanding:
        case cXPerson::kIdleStateImpatient:
            desiredAnim = selectRandomIdle();
            m_ImpatientTiming = 0.0f;
            break;
        case cXPerson::kIdleStateChairSitting:
            desiredAnim = GetLocomotionAnimIndex(kAnimSittingLoop);
            m_ImpatientTiming = 0.0f;
            break;
        case cXPerson::kIdleStateGroundSitting:
            desiredAnim = GetLocomotionAnimIndex(kAnimSittingFloorLoop);
            m_ImpatientTiming = 0.0f;
            break;
        case cXPerson::kIdleStateLyingDead:
            desiredAnim = GetLocomotionAnimIndex(kAnimDead);
            m_ImpatientTiming = 0.0f;
            break;
    }

    if (desiredAnim == -1)
    {
        return kFalseComplete;
    }

    TreeReturnCode code;
    if (!m_lowMotiveIdle)
    {
        GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, skill, scale);
        code = loadSkillAnim(skill);
    }
    else
    {
        skill = LoadOptionalIdleAnim(scale);
        if (_animman.GetRef(skill->id) != NULL)
        {
            code = kTrueComplete;
        }
        else
        {
            code = (m_StateFlags & kStateFlagLowMotiveIdlePending) ? kEngaged : kTrueComplete;
        }
    }

    return code;
}

TreeReturnCode SAnimator2::TryAnimate(StackElem* elem, const AnimateNewParam* param)
{
    TreeReturnCode result = kError;
    int eventNumber = 0;
    bool overrideCarry = false;
    const AnimRef* skill = NULL;
    bool shouldReturn;
    int behavior = param->GetBehavior();

    if (!m_pSim->GetIsModelLoaded())
    {
        return kEngaged;
    }
    if (!PendingAnimationLoaded(result, param))
    {
        return result;
    }

    result = PreloadOnly(shouldReturn, param, skill, elem);
    if (shouldReturn)
    {
        return result;
    }

    signed short animID = param->animID;

    if (m_pSim->HasQueuedOperation() || m_pSim->m_SkinChangeStage != ESim::kSIM_SKINCHANGE_STATE_NONE)
    {
        result = kEngaged;
        UpdateAnimationValidity();
        return result;
    }

    m_StateFlags &= ~kStateFlagIdleOverlaysDisabled;
    if (param->GetUsesStackVar())
    {
        animID = *elem->GetParams();
    }

    m_pSim->DrawSim(true);
    switch (behavior)
    {
        case kAnimateBehaviorBackground:
            return BackgroundBehavior(param, animID, skill);
        case kAnimateBehaviorFX:
            return FXAnimationBehavior(param, animID, skill, elem);
        case kAnimateBehaviorBlendedCarry:
        case kAnimateBehaviorCarry:
            return CarryBehavior(param, animID, skill, elem);
        case kAnimateBehaviorOverrideCarry:
            overrideCarry = true;

        default:
            if (animID == 0)
            {
                return TurnOffAnim();
            }

            m_bFirstFollowRoute = 1;
            if (ProcessAnimatePrimitiveNotEntered(result, param, skill, elem, overrideCarry, param->GetMirrored()))
            {
                return result;
            }

            if (DequeueAnimEvent(&eventNumber))
            {
                return ProcessDequeueEvent(param, eventNumber, elem);
            }

            return ProcessNoDequeueEvent(param, eventNumber, elem);
    }
}

void SAnimator2::SetAnimDisplacements(float, float, float) {}

inline SAnimator2::eFollowMode SAnimator2::determineFirstFollowMode(const TileList*)
{
    UpdatePortalMode();
    return kFollowStart;
}

inline void SAnimator2::determineWalkRunStyle(float routeDistance)
{
    eWalkRunStyle runWalkStyle;
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    LoadSMOptionalMotionAnims();

    if (m_lowMotiveWalk && !m_pPerson->IsPet())
    {
        switch (m_lowMotiveWalk)
        {
            case kMotiveEnergy:
                runWalkStyle = kTiredWalkStyle;
                break;
            case kMotiveBladder:
                runWalkStyle = kBladderLowWalkStyle;
                break;
            default:
                runWalkStyle = kWalkingStyle;
                break;
        }
    }
    else
    {
        runWalkStyle = (eWalkRunStyle)m_pPerson->GetData(cXObject::kObjDataWalkRunStyle);
    }

    if (runWalkStyle == kWalkingStyle)
    {
        if (m_FollowMode == kFollowSidestep)
        {
            runWalkStyle = kPreSidestepStyle;
        }
        else
        {
            runWalkStyle = StartAutoRun(routeDistance);
        }
    }

    if (runWalkStyle != m_WalkRunStyle)
    {
        m_LastWalkRunStyle = m_WalkRunStyle;
        m_WalkRunStyle = runWalkStyle;
    }
}

void SAnimator2::BeginFollow(float routeDistance)
{
    if (m_AnimPending)
    {
        _animman.DelRefAsync(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount--;
    }

    m_pSim->DrawSim(true);
    eFollowMode followMode = determineFirstFollowMode(m_pDestList);
    m_Dir = getPersonDirection();
    setFirstFollowMode(followMode);
    determineWalkRunStyle(routeDistance);

    int x = getPersonX();
    int y = getPersonY();
    float z = getPersonZ();
    m_Pos.x = x;
    m_Pos.z = z;
    m_Pos.y = y;

    m_ResetPos = false;
    m_CurrentDestNode = 0;
    if ((*m_pDestList)[0].x.whole == (*m_pDestList)[1].x.whole &&
        (*m_pDestList)[0].y.whole == (*m_pDestList)[1].y.whole)
    {
        m_MinMovementIndex = 1;
    }
    else
    {
        m_MinMovementIndex = 0;
    }

    if (IsSmoothRouteEnabled())
    {
        m_pRouteInterpolator->SmoothRouteList(m_pDestList);
    }
}

TreeReturnCode SAnimator2::FollowOneStep()
{
    TreeReturnCode result = kEngaged;
    m_pSim->DrawSim(true);
    if (m_pSim->HasQueuedOperation())
    {
        return kEngaged;
    }

    switch (m_FollowState)
    {
        case kNotFollowingDestListState:
            result = kFalseComplete;
            break;
        case kFollowDestListState:
            result = kEngaged;
            break;

        case kCompletedDestListState:
        {
            result = kTrueComplete;

            FTilePt goal;
            goal.x.whole = 0.5f + m_Pos.x;
            goal.y.whole = 0.5f + m_Pos.y;
            m_pDestList->FindNearestPoint(&goal, -1);

            int oldX = getPersonX();
            int oldY = getPersonY();
            int level = m_pPerson->GetLevel();
            if (!m_pPerson->CanPlace(goal, level, NULL, 0))
            {
                goal.x.whole = oldX;
                goal.y.whole = oldY;
                SnapToGrid();
                result = kFalseComplete;
            }

            m_pPerson->Place(goal, level, NULL, 0);
            setPersonDirection(m_Dir);
            break;
        }

        case kErrorFollowingListState:
        default:
            result = kFalseComplete;
            break;
    }

    return result;
}

inline void SAnimator2::StartDefaultIdle()
{
    EACTrack* pTrack;
    const AnimRef* SkillId;
    bool scale;

    int desiredAnim = selectRandomIdle();
    int lowMotive = shouldUseLowMotiveIdle();
    if (m_lowMotiveIdle && lowMotive != m_lowMotiveIdle)
    {
        UnloadOptionalIdleAnim();
    }

    m_lowMotiveIdle = lowMotive;
    if (m_lowMotiveIdle)
    {
        if (m_pendingLongIdle)
        {
            UnloadPendingLongIdleAnim();
        }

        LoadOptionalIdleAnim(scale);
        if ((m_StateFlags & kStateFlagLowMotiveIdlePending) && !_animman.GetRef(m_AnimLowMotivePending))
        {
            return;
        }
    }

    GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
    pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT,
                                       BlendingTweakTool::kBlendToDefaultIdle, NULL);

    if (m_StateFlags & kStateFlagLowMotiveIdlePending)
    {
        if (m_AnimLowMotivePending == SkillId->id)
        {
            m_StateFlags |= kStateFlagLowMotiveIdlePlayed;
        }
        ClearLowMotivePendingAnim();
    }

    UpdateTrackScale(pTrack, scale);
    SetIdleAnimPlaybackParameters(pTrack);
    SetSkillName(SkillId);
    selectIdleOverlay();
}

bool SAnimator2::EndFollow()
{
    bool bRetVal = true;
    m_bFirstFollowRoute = 0;
    m_PortalModeSet = false;
    m_PortalWalkMode = kPortalWalkNone;

    if (!(m_pSim->m_AC.ExecutingFlags() & E_AC_IS_IDLE_TRACK))
    {
        StartDefaultIdle();
    }

    if (!(m_StateFlags & kStateFlagWalkToTurn) && m_pMonitoredTrack)
    {
        DetachMonitoredTrack();
    }

    if (m_FollowState == kFollowDestListState)
    {
        bRetVal = false;
    }

    if (m_FollowMode != kFollowDone)
    {
        setFollowDone();
    }

    m_FollowState = kNotFollowingDestListState;
    m_pSim->m_AC.BlendAllOutgoingTracks(0.0f, 0.1f, false);
    UnloadSMOptionalMotionAnims();
    EndAutoRun();
    return bRetVal;
}

int SAnimator2::IsFollowing() { return m_FollowState != kNotFollowingDestListState; }

int SAnimator2::IsInterruptable() { return 1; }

int SAnimator2::DequeueAnimEvent(int* number)
{
    int result = 0;
    int qsize = m_eventQueue.size();
    if (qsize != 0)
    {
        *number = m_eventQueue[0];
        m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.begin() + 1);
        result = 1;
    }
    return result;
}

void SAnimator2::ReconStream(ReconBuffer* r, int version)
{
    if (r->IsReading())
    {
        short count;
        r->Recon16(&count, 1);
        for (int i = 0; i < count; i++)
        {
            EPropItem* pNew = new EPropItem;
            r->ReconBool(&pNew->DrawInWindow);
            r->Recon32((int*)&pNew->Id, 1);

            if (_modelman.IsValid(pNew->Id))
            {
                m_PropItemArray.push_back(pNew);
                pNew->m_model = (ERModel*)_modelman.AddRefAsync(pNew->Id);
            }
            else
            {
                delete pNew;
            }
        }

        bool WasAnimating = false;
        float AnimInterval;
        int AnimDuration;
        int EventCount;

        r->ReconBool(&WasAnimating);
        r->ReconFloat(&AnimInterval, 1);
        r->ReconInt(&AnimDuration, 1);
        r->Recon32((int*)&m_SpecialOverrideAnimId, 1);
        r->ReconInt(&EventCount, 1);

        if (WasAnimating)
        {
            m_fAnimInterval = AnimInterval;
            m_iAnimDuration = AnimDuration;
            m_bSpecialAnimOverride = true;
            m_iAnimatePrimitiveEventCount = EventCount;
        }
        else
        {
            m_SpecialOverrideAnimId = 0;
        }

        if (version >= 97)
        {
            bool bStreamNonCostumedSimDesc = m_pNonCostumedSimDesc != NULL;
            r->ReconBool(&bStreamNonCostumedSimDesc);
            if (bStreamNonCostumedSimDesc)
            {
                if (m_pNonCostumedSimDesc)
                {
                    SAFE_DELETE(m_pNonCostumedSimDesc);
                }

                m_pNonCostumedSimDesc = new CasSimDescription(false);
                m_pNonCostumedSimDesc->DoStream(r, 7, true);
            }
        }

        m_bCheckDrawCurtain = true;
    }
    else
    {
        short count = m_PropItemArray.size();
        r->Recon16(&count, 1);
        for (int i = 0; i < count; i++)
        {
            EPropItem* pItem = m_PropItemArray[i];
            r->ReconBool(&pItem->DrawInWindow);
            r->Recon32((int*)&pItem->Id, 1);
        }

        r->ReconBool(&m_bAnimatePrimitiveEntered);
        r->ReconFloat(&m_fAnimInterval, 1);
        r->ReconInt(&m_iAnimDuration, 1);
        r->Recon32((int*)&m_CurrentAnimationId, 1);
        r->ReconInt(&m_iAnimatePrimitiveEventCount, 1);

        bool bStreamNonCostumedSimDesc = m_pNonCostumedSimDesc != NULL;
        r->ReconBool(&bStreamNonCostumedSimDesc);
        if (bStreamNonCostumedSimDesc)
        {
            m_pNonCostumedSimDesc->DoStream(r, 7, true);
        }
    }
}

void SAnimator2::Dress(const PropRef* pProp)
{
    unsigned int id = pProp->GetCorrectID(m_pPerson->IsAdult());
    if (id)
    {
        Undress(pProp);
        AddProp(id, pProp->showInWindow);
    }
}

void SAnimator2::AddProp(unsigned int id, bool bShowInWindow)
{
    EPropItem* Prop = new EPropItem;
    Prop->Id = id;
    Prop->m_model = (ERModel*)_modelman.AddRefAsync(id);
    Prop->DrawInWindow = bShowInWindow;
    m_PropItemArray.push_back(Prop);
}

void SAnimator2::RemoveProp(unsigned int id)
{
    _modelman.DelRefAsync(m_PropItemArray[id]->Id, EResourceManager::ENABLE_CACHING);
    delete m_PropItemArray[id];
    m_PropItemArray.erase(m_PropItemArray.begin() + id);
}

bool SAnimator2::PreloadDress(const PropRef* pProp)
{
    unsigned int id = pProp->GetCorrectID(m_pPerson->IsAdult());
    if (id == 0)
    {
        return false;
    }
    if (_modelman.PreloadResource(id))
    {
        return true;
    }
    return false;
}

void SAnimator2::Undress(const PropRef* pProp)
{
    unsigned int id = pProp->GetCorrectID(m_pPerson->IsAdult());
    int index = getIndexOfPropID(id);
    if (index >= 0)
    {
        RemoveProp(index);
    }
}

int SAnimator2::getPersonX() { return m_pPerson->GetLocation().x.whole; }

int SAnimator2::getPersonY() { return m_pPerson->GetLocation().y.whole; }

float SAnimator2::getPersonZ()
{
    float zOffset = 0.0f;
    cXObject* pContainer = m_pPerson->GetContainer();
    if (pContainer)
    {
        ObjectSlot* pSlot = pContainer->GetObjectSlot(m_pPerson->GetContainedSlotNum());
        zOffset = pSlot->GetAltOffset();
    }
    return zOffset;
}

inline void SAnimator2::DetachMonitoredTrack()
{
    m_pSim->m_AC.SetTrackBlendSmooth(m_pMonitoredTrack, 0.0f, BlendingTweakTool::kFastRemoveBlendTime,
                                     kBlendSmoothThreshold);
    m_pMonitoredTrack = NULL;
}

inline void SAnimator2::updateDesiredAndDeltaDir(float& DesiredDir, float& DeltaDir)
{
    DesiredDir = getDesiredDir();
    DeltaDir = getDeltaDirFromDesiredDir(DesiredDir);
}

inline void SAnimator2::setFirstFollowMode(SAnimator2::eFollowMode mode)
{
    m_FollowState = kFollowDestListState;
    if (m_FollowMode < kFirstAwarenessFollowMode)
    {
        m_FollowMode = mode;
        m_StateFlags &= ~(kStateFollowMask | kStateFlagFollowDone);
        m_pSim->m_AC.BlendAllOutgoingTracks(0.0f, 0.1f, true);
        m_pMonitoredTrack = NULL;
    }
}

inline void SAnimator2::setFollowMiddle()
{
    m_FollowMode = kFollowMiddle;
    m_StateFlags &= ~kStateFollowMask;
    setMovementVelocityFromAnimation();
}

inline void SAnimator2::setFollowEnd()
{
    m_LastDir = m_Dir;
    m_FollowMode = kFollowEnd;
    m_StateFlags &= ~kStateFollowMask;
    m_LastSpeed = 0.0f;
    if (m_pMonitoredTrack)
    {
        DetachMonitoredTrack();
    }
}

inline void SAnimator2::setFollowDone()
{
    m_FollowMode = kFollowDone;
    m_bMustComputeAnimationThisFrame = true;
    m_LastSpeed = 0.0f;
    m_StateFlags = (m_StateFlags & ~kStateFollowMask) | kStateFlagFollowDone;
    if (m_pMonitoredTrack)
    {
        DetachMonitoredTrack();
    }
}

bool SAnimator2::endFollowDone()
{
    int size = m_pDestList->size();

    if (m_PortalWalkMode == kPortalWalkNone && !m_pSim->m_AC.IsTrackValid(E_AC_IDLE_TRACK))
    {
        m_IdleCount = 0;
        int desiredAnim = selectRandomIdle();
        bool scale;

        if (m_lowMotiveIdle)
        {
            LoadOptionalIdleAnim(scale);
        }

        if (!(m_StateFlags & kStateFlagLowMotiveIdlePending))
        {
            const AnimRef* SkillId;
            GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);

            float blendtime = BlendingTweakTool::kDefaultBlendTime;
            EACTrack* pOldTrack = NULL;
            if (m_pPerson->IsChimp() || m_pPerson->IsBoar() || m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
            {
                blendtime = 0.0f;
                m_StateFlags &= ~kStateFlagWalkToTurn;
            }

            EACTrack* pTrack =
                m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, blendtime, &pOldTrack);
            UpdateTrackScale(pTrack, scale);

            if (m_pMonitoredTrack)
            {
                DetachMonitoredTrack();
            }
            m_pMonitoredTrack = pOldTrack;

            SetSkillName(SkillId);
            SetIdleAnimPlaybackParameters(pTrack);
        }

        selectIdleOverlay();
    }

    m_FollowState = kCompletedDestListState;
    m_StateFlags &= ~(kStateFlagFollowDone | kStateFlagShuffleRotationStarted);

    if (size >= 2)
    {
        m_Pos.x = (*m_pDestList)[size - 2].x.whole;
        m_Pos.y = (*m_pDestList)[size - 2].y.whole;
    }
    else
    {
        m_Pos.x = getPersonX();
        m_Pos.y = getPersonY();
    }

    return false;
}

bool SAnimator2::followStandToTurnUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime)
{
    bool bRetVal = true;
    if (DeltaDir != 0.0f)
    {
        if (!(m_StateFlags & kStateFlagShuffleRotationStarted))
        {
            initShuffleRotation(DeltaDir);
        }
        bRetVal = rotateAnimation(DeltaTime, DesiredDir, DeltaDir);
    }
    return bRetVal;
}

bool SAnimator2::followSidestepUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime)
{
    bool bRetVal = false;
    int size = m_pDestList->size();

    if (m_StateFlags & kStateFlagMotionStarted)
    {
        if (m_TimeMultiplier * m_pauseMultiplier >= kFastTimeMultiplier)
        {
            m_WalkRunStyle = kSidestepStyle;
        }
        else if (m_WalkRunStyle == kPreSidestepStyle &&
                 m_pSim->m_AC.GetTrackPos(E_AC_MAIN_TRACK) > DirectControlTweakTool::kSidestepStartMotionTrackPos)
        {
            m_WalkRunStyle = kSidestepStyle;
        }
        else if (m_WalkRunStyle == kSidestepStyle &&
                 m_pSim->m_AC.GetTrackPos(E_AC_MAIN_TRACK) > DirectControlTweakTool::kSidestepStopMotionTrackPos)
        {
            m_WalkRunStyle = kPostSidestepStyle;
        }
        else if (m_WalkRunStyle == kPostSidestepStyle &&
                 m_pSim->m_AC.GetTrackPos(E_AC_MAIN_TRACK) <= DirectControlTweakTool::kSidestepStartMotionTrackPos)
        {
            m_WalkRunStyle = kPreSidestepStyle;
        }
    }

    if (m_CurrentDestNode == 0)
    {
        m_CurrentDestNode = 1;
    }

    while (DeltaTime > 0.0f && m_CurrentDestNode < size - 1)
    {
        if (m_CurrentDestNode > m_MinMovementIndex)
        {
            sidestepAlongNode(DeltaTime);
        }

        if (DeltaTime > 0.0f)
        {
            m_CurrentDestNode++;
            DesiredDir = getDesiredDir();
            DeltaDir = getDeltaDirFromDesiredDir(DesiredDir);
        }
    }

    if (m_CurrentDestNode >= size - 1)
    {
        bRetVal = true;
        m_MotionBlendingFactor = 0.0f;
    }
    else
    {
        m_MotionBlendingFactor = DeltaDir;
    }

    return bRetVal;
}

void SAnimator2::SetMovingTurnRate(int, float deltaDir)
{
    if (fabsf(deltaDir) < 0.05f)
    {
        return;
    }

    EVec2 dist(0.0f, 0.0f);
    dist.x = (*m_pDestList)[m_CurrentDestNode].x.whole - m_Pos.x;
    dist.y = (*m_pDestList)[m_CurrentDestNode].y.whole - m_Pos.y;
    if (dist.MagSq() < 4.0f)
    {
        m_movingTurnRate = kNearTargetTurnRate;
        m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, s_minIntensity);
        return;
    }

    float cos2Theta = 1.0f - cosf(2.0f * deltaDir);
    float maxRadiusToTarget;
    if (cos2Theta > 0.01f)
    {
        maxRadiusToTarget = dist.Mag() / fastsqrtf(2.0f * cos2Theta);
    }
    else
    {
        m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, s_minIntensity);
        m_movingTurnRate = TWO_PI;
        return;
    }

    bool mirror = deltaDir > 0.0f;
    m_pSim->m_AC.UpdateMirrorForTrack(E_AC_MOVE_CURVE_TRACK, mirror);

    if (m_pSim->m_AC.ExecutingFlags() & E_AC_IS_MIRRORED)
    {
        if (!mirror)
        {
            m_pSim->m_AC.UpdateTrackPhaseLockOffset(E_AC_MOVE_CURVE_TRACK, 0.5f);
        }
        else
        {
            m_pSim->m_AC.UpdateTrackPhaseLockOffset(E_AC_MOVE_CURVE_TRACK, 0.0f);
        }
    }
    else if (mirror)
    {
        m_pSim->m_AC.UpdateTrackPhaseLockOffset(E_AC_MOVE_CURVE_TRACK, 0.5f);
    }
    else
    {
        m_pSim->m_AC.UpdateTrackPhaseLockOffset(E_AC_MOVE_CURVE_TRACK, 0.0f);
    }

    float movementVel = GetMovementVelocityFromStyle(m_WalkRunStyle);
    float minActualVelocity = m_LastSpeed;
    float blendFactor;
    if (minActualVelocity > movementVel)
    {
        blendFactor = minActualVelocity / maxRadiusToTarget;
    }
    else
    {
        blendFactor = movementVel / maxRadiusToTarget;
    }

    blendFactor = blendFactor * GetTrackScaleVelocityFactor();
    float minAngularVelocity = PI;
    if (blendFactor > TWO_PI)
    {
        m_movingTurnRate = 100.0f * blendFactor;
    }
    else if (blendFactor < minAngularVelocity)
    {
        m_movingTurnRate = 1.25f * minAngularVelocity;
    }
    else
    {
        m_movingTurnRate = minAngularVelocity + 2.0f * blendFactor;
    }

    float newRadius = GetMovementVelocityFromStyle(m_WalkRunStyle) / m_movingTurnRate;
    float intensity = kTileMultipleFactor * GetMinWalkTurnRadius() / (TWO_PI * newRadius);
    m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, intensity);
}

bool SAnimator2::followMiddleUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime)
{
    bool bRetVal = false;
    int size = m_pDestList->size();
    while (DeltaTime > 0.0f && m_CurrentDestNode < size - 1)
    {
        if (m_CurrentDestNode > m_MinMovementIndex)
        {
            advanceAlongNode(DeltaTime);
        }

        if (fabsf(DeltaDir) < PI / 8.0f)
        {
            m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, s_minIntensity);
        }

        if (DeltaTime > 0.0f)
        {
            m_CurrentDestNode++;
            DesiredDir = getDesiredDir();
            DeltaDir = getDeltaDirFromDesiredDir(DesiredDir);
            SetMovingTurnRate(size, DeltaDir);
        }
    }

    if (m_CurrentDestNode >= size - 1)
    {
        bRetVal = true;
    }

    return bRetVal;
}

bool SAnimator2::followMoveToTurnUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime)
{
    if (!(m_StateFlags & kStateFlagShuffleRotationStarted))
    {
        initShuffleRotation(DeltaDir);
        if (fabsf(DeltaDir) > 0.1f)
        {
            setAnimationState();
        }
    }

    bool bRetVal = rotateAnimation(DeltaTime, DesiredDir, DeltaDir);
    return bRetVal;
}

bool SAnimator2::followDoneUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime)
{
    bool bRetVal;
    if (DeltaDir > 0.01f)
    {
        if (!(m_StateFlags & kStateFlagShuffleRotationStarted))
        {
            initShuffleRotation(DeltaDir);
        }
        bRetVal = rotateAnimation(DeltaTime, DesiredDir, DeltaDir);
    }
    else
    {
        m_Dir = DesiredDir;
        bRetVal = true;
    }

    return bRetVal;
}

void SAnimator2::endMoveAnimation()
{
    FTilePt goal;
    int level = m_pPerson->GetLevel();
    int size = m_pDestList->size();

    if (m_CurrentDestNode >= size - 1)
    {
        goal.x.whole = (*m_pDestList)[size - 2].x.whole;
        goal.y.whole = (*m_pDestList)[size - 2].y.whole;
    }
    else
    {
        goal.x.whole = 0.5f + m_Pos.x;
        goal.y.whole = 0.5f + m_Pos.y;
        m_pDestList->FindNearestPoint(&goal, m_CurrentDestNode);
    }

    bool bCanPlace = m_pPerson->CanPlace(goal, level, NULL, 0);
    if (!bCanPlace)
    {
        m_FollowState = kErrorFollowingListState;
    }
    else
    {
        m_pPerson->Place(goal, level, NULL, 0);
    }

    setPersonDirection(m_Dir);
}

void SAnimator2::UpdatePortalMode()
{
    if (m_PortalModeSet)
    {
        return;
    }

    int rsSize = m_pPerson->GetRouteStackSize();
    int size = m_pDestList->size();
    if (rsSize >= 2 && size > 2)
    {
        FTilePt ptLast((*m_pDestList)[size - 2]);
        CTilePt cptLast(ptLast, m_pPerson->GetLevel());
        int curRoomID = m_pPerson->GetCurrentRoom();
        Room* curRoom = GetRoomManager()->GetRoom(curRoomID);
        if (curRoom)
        {
            if (!curRoom->IsTileInRoom(cptLast))
            {
                m_PortalWalkMode = kPortalWalkCrossing;
            }
            else
            {
                switch (m_PortalWalkMode)
                {
                    case kPortalWalkNone:
                        break;
                    case kPortalWalkCrossing:
                        m_PortalWalkMode = kPortalWalkContinuing;
                        if (!(m_StateFlags & kStateFlagPlayerControl))
                        {
                            UpdateNPCAutoRun();
                        }
                        break;
                    default:
                        m_PortalWalkMode = kPortalWalkNone;
                        break;
                }
            }
        }
    }
    else
    {
        switch (m_PortalWalkMode)
        {
            case kPortalWalkNone:
                break;
            case kPortalWalkCrossing:
                m_PortalWalkMode = kPortalWalkContinuing;
                if (!(m_StateFlags & kStateFlagPlayerControl))
                {
                    UpdateNPCAutoRun();
                }
                break;
            default:
                m_PortalWalkMode = kPortalWalkNone;
                break;
        }
    }

    m_PortalModeSet = true;
}

void SAnimator2::moveAnimation()
{
    float DesiredDir;
    float DeltaDir;
    bool bContinueMove = false;
    bool ShuffleRotationDone = false;
    float DeltaTime = _dt * m_TimeMultiplier * m_pauseMultiplier;
    int size = m_pDestList->size();

    if (m_CurrentDestNode == 0 && m_MinMovementIndex > 0 && m_PortalWalkMode == kPortalWalkNone && size == 3)
    {
        m_CurrentDestNode = 2;
        setFollowEnd();
    }

    updateDesiredAndDeltaDir(DesiredDir, DeltaDir);

    do
    {
        switch (m_FollowMode)
        {
            case kFollowStart:
                UpdatePortalMode();
                if (m_PortalWalkMode == kPortalWalkContinuing)
                {
                    bContinueMove = true;
                }
                else if (DeltaDir == 0.0f)
                {
                    bContinueMove = true;
                    m_Dir = DesiredDir;
                }
                else
                {
                    bContinueMove = followStandToTurnUpdate(DesiredDir, DeltaDir, DeltaTime);
                    ShuffleRotationDone = true;
                }

                if (bContinueMove == true)
                {
                    updateDesiredAndDeltaDir(DesiredDir, DeltaDir);
                    setFollowMiddle();
                }
                break;

            case kFollowSidestep:
                bContinueMove = followSidestepUpdate(DesiredDir, DeltaDir, DeltaTime);
                if (bContinueMove == true)
                {
                    updateDesiredAndDeltaDir(DesiredDir, DeltaDir);
                    setFollowEnd();
                }
                break;

            case kFollowMiddle:
                m_PortalModeSet = false;
                if (m_PortalWalkMode == kPortalWalkContinuing)
                {
                    m_PortalWalkMode = kPortalWalkNone;
                }

                bContinueMove = followMiddleUpdate(DesiredDir, DeltaDir, DeltaTime);
                if (!ShuffleRotationDone)
                {
                    if (DeltaDir != 0.0f)
                    {
                        rotateAnimation(DeltaTime, DesiredDir, DeltaDir);
                    }
                    else
                    {
                        m_Dir = DesiredDir;
                    }

                    updateDesiredAndDeltaDir(DesiredDir, DeltaDir);
                }

                if (ShuffleRotationDone == true)
                {
                    bContinueMove = false;
                }

                if (bContinueMove == true)
                {
                    setFollowEnd();
                    updateDesiredAndDeltaDir(DesiredDir, DeltaDir);
                }
                break;

            case kFollowEnd:
                if (DeltaDir == 0.0f)
                {
                    bContinueMove = true;
                    m_Dir = DesiredDir;
                }
                else
                {
                    bContinueMove = followMoveToTurnUpdate(DesiredDir, DeltaDir, DeltaTime);
                }

                if (bContinueMove == true)
                {
                    setFollowDone();
                }
                break;

            case kFollowDone:
                DesiredDir = getPersonDirection();
                DeltaDir = getDeltaDirFromDesiredDir(DesiredDir);
                if (DeltaDir == 0.0f)
                {
                    bContinueMove = true;
                    m_Dir = DesiredDir;
                }
                else
                {
                    bContinueMove = followDoneUpdate(DesiredDir, DeltaDir, DeltaTime);
                }

                if (bContinueMove == true)
                {
                    bContinueMove = endFollowDone();
                }
                break;
        }
    } while (bContinueMove == true);

    endMoveAnimation();
}

void SAnimator2::awarenessMove()
{
    float DeltaDir;
    bool bContinueMove = false;
    float DeltaTime = _dt * m_TimeMultiplier * m_pauseMultiplier;

    do
    {
        switch (m_FollowMode)
        {
            case kAwarenessFollowStart:
                DeltaDir = getDeltaDirFromDesiredDir(m_fDesiredFacing);
                if (DeltaDir == 0.0f)
                {
                    bContinueMove = true;
                    m_Dir = m_fDesiredFacing;
                }
                else
                {
                    bContinueMove = followMoveToTurnUpdate(m_fDesiredFacing, DeltaDir, DeltaTime);
                }

                if (bContinueMove == true)
                {
                    setAwarenessFollowMiddle();
                }
                break;

            case kAwarenessFollowMiddle:
                bContinueMove = false;
                if (m_pAwarenessManager->GetAwarenessAction() != AwarenessManager::kAwarenessWholeBodyAction)
                {
                    setAwarenessFollowEnd();
                    bContinueMove = true;
                }
                else if (m_pAwarenessManager->IsMemoryAwarenessAnimPending())
                {
                    StartDefaultIdle();
                }
                else if (m_pAwarenessManager->IsMemoryAwarenessAnimDone())
                {
                    setAwarenessFollowEnd();
                    bContinueMove = true;
                }
                break;

            case kAwarenessFollowEnd:
                DeltaDir = getDeltaDirFromDesiredDir(m_fDesiredFacing);
                if (DeltaDir == 0.0f)
                {
                    bContinueMove = true;
                    m_Dir = m_fDesiredFacing;
                }
                else
                {
                    bContinueMove = followStandToTurnUpdate(m_fDesiredFacing, DeltaDir, DeltaTime);
                }

                if (bContinueMove == true)
                {
                    exitAwarenessFollow();
                    bContinueMove = false;
                }
                break;
        }
    } while (bContinueMove == true);

    FTilePt goal;
    int level = m_pPerson->GetLevel();
    goal.x.whole = 0.5f + m_Pos.x;
    goal.y.whole = 0.5f + m_Pos.y;
    if (m_pPerson->CanPlace(goal, level, NULL, 0))
    {
        m_pPerson->Place(goal, level, NULL, 0);
    }

    setPersonDirection(m_Dir);
}

inline float SAnimator2::getAnimDuration(ERAnim* anim)
{
    float duration = 0.0f;
    if (anim)
    {
        duration = anim->m_nFrames - 1;
        duration /= anim->m_def.fps;
    }
    return duration;
}

inline void SAnimator2::setSideStepSpeedFromAnimation(const AnimRef* SkillId)
{
    EVec3 vTrans;
    EACTrack tempTrack;

    if (!(m_MotionFlags & kMotionFlagSidestepVelocity))
    {
        ERAnim* animPointer = _animman.AddRef(SkillId->id, NULL, 0);
        if (animPointer)
        {
            float duration = getAnimDuration(animPointer) * (DirectControlTweakTool::kSidestepStopMotionTrackPos -
                                                             DirectControlTweakTool::kSidestepStartMotionTrackPos);
            duration *= 0.5f;
            if (duration != 0.0f)
            {
                tempTrack.pRAnim = animPointer;
                m_pSim->m_AC.CreateStreams(&tempTrack);

                EAnimNodeDataPos* pNodeDataPos = animPointer->m_nodes;
                EACTrackNodeStreams* pStreams = tempTrack.nodeStreams;
                pNodeDataPos++;
                pStreams++;
                int trans = pNodeDataPos->trans;
                if (trans != 0)
                {
                    if (trans > 0)
                    {
                        vTrans = (EVec3&)animPointer->m_constantData[trans];
                    }
                    else
                    {
                        vTrans = pStreams->pTransDecomp->GetFrame((animPointer->m_nFrames - 1) / 2.0f);
                    }

                    float distance = fabsf(vTrans.y);
                    if (distance > kMinWalkAnimDistance)
                    {
                        distance *= kTileMultipleFactor;
                        m_RoutingSidestepVelocity = distance / duration;
                    }
                }

                m_pSim->m_AC.DestroyStreams(&tempTrack);
                tempTrack.pRAnim = NULL;
            }
            else
            {
                _animman.DelRef(animPointer, EResourceManager::ENABLE_CACHING);
            }

            m_MotionFlags |= kMotionFlagSidestepVelocity;
        }
    }
}

void SAnimator2::setMovementVelocityFromAnimation()
{
    EVec3 vTrans;
    EACTrack tempTrack;
    const AnimRef* SkillId;
    EACTrackNodeStreams* pStreams;
    float* pVelocity;
    unsigned int valueFlag;
    bool scale;

    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_LAND)
    {
        if (m_WalkRunStyle == kTiredWalkStyle)
        {
            pVelocity = &m_TiredWalkVelocity;
            valueFlag = kMotionFlagTiredWalkVelocity;
        }
        else if (m_WalkRunStyle == kBladderLowWalkStyle)
        {
            pVelocity = &m_BladderLowWalkVelocity;
            valueFlag = kMotionFlagBladderLowWalkVelocity;
        }
        else if (m_WalkRunStyle == kRunningStyle || m_WalkRunStyle == kFreeMoveRunStyle ||
                 m_WalkRunStyle == kImmediateRunStyle)
        {
            pVelocity = &m_RoutingRunVelocity;
            valueFlag = kMotionFlagRunVelocity;
        }
        else
        {
            pVelocity = &m_RoutingWalkVelocity;
            valueFlag = kMotionFlagWalkVelocity;
        }
    }
    else if (m_WalkRunStyle == kRunningStyle || m_WalkRunStyle == kFreeMoveRunStyle ||
             m_WalkRunStyle == kImmediateRunStyle)
    {
        pVelocity = &m_RoutingFreeStyleSwimVelocity;
        valueFlag = kMotionFlagFreeStyleSwimVelocity;
    }
    else
    {
        pVelocity = &m_RoutingTreadVelocity;
        valueFlag = kMotionFlagTreadVelocity;
    }

    if (!(m_MotionFlags & valueFlag))
    {
        getWalkRunSkillID(SkillId, scale);
        ERAnim* animPointer = _animman.AddRef(SkillId->id, NULL, 0);
        if (animPointer)
        {
            float duration = getAnimDuration(animPointer);
            duration *= ((float)(animPointer->m_nFrames - 2) / (float)(animPointer->m_nFrames - 1));
            if (duration != 0.0f)
            {
                tempTrack.pRAnim = animPointer;
                m_pSim->m_AC.CreateStreams(&tempTrack);

                EAnimNodeDataPos* pNodeDataPos = animPointer->m_nodes;
                pStreams = tempTrack.nodeStreams;
                pStreams++;
                int trans = pNodeDataPos[1].trans;
                if (trans != 0)
                {
                    if (trans > 0)
                    {
                        vTrans = (EVec3&)animPointer->m_constantData[trans];
                    }
                    else
                    {
                        vTrans = pStreams->pTransDecomp->GetFrame(animPointer->m_nFrames - 2);
                    }

                    float distance = vTrans.y;
                    if (distance > kMinWalkAnimDistance)
                    {
                        distance *= kTileMultipleFactor;
                        *pVelocity = distance / duration;
                    }
                }

                m_pSim->m_AC.DestroyStreams(&tempTrack);
                tempTrack.pRAnim = NULL;
            }
            else
            {
                _animman.DelRef(animPointer, EResourceManager::ENABLE_CACHING);
            }

            m_MotionFlags |= valueFlag;
        }
    }
}

inline float SAnimator2::setRotationRateFromShuffleDir(int ShuffleDir, float DeltaDir)
{
    bool bStationary;
    unsigned int valueFlag;
    unsigned int turnVelocityIndex;
    unsigned int turnStartEndIndex = kTurnStationary;
    float fAngle = fabsf(DeltaDir);
    bStationary = false;

    if (m_AnimState != kAnimStateSMWalkRun)
    {
        if ((IS_TRACK_EXECUTING(E_AC_IS_IDLE_TRACK) || IS_TRACK_EXECUTING(E_AC_STANDING_START_SHUFFLE_TRACK)) != false)
        {
            bStationary = true;
        }
    }

    // POTENTIAL RETAIL BUG: stationary turns of -5 and -4 use the bladder-low walk and sidestep velocity bits
    valueFlag = 1 << (ShuffleDir + (bStationary == false) * kNumShuffleDirs + kMotionTurnDurationShift);
    turnVelocityIndex = ShuffleDir + kMaxShuffleDir;
    if (!bStationary)
    {
        turnStartEndIndex = kTurnMoving;
    }

    if (!(m_MotionFlags & valueFlag))
    {
        const AnimRef* SkillId;
        bool isMirrored;
        bool scale;
        getTurnSkillID(SkillId, ShuffleDir, isMirrored, scale);

        ERAnim* animPointer = _animman.AddRef(SkillId->id, NULL, 0);
        if (animPointer)
        {
            float animDuration = getAnimDuration(animPointer);
            if (animDuration != 0.0f)
            {
                m_TurnDurations[turnStartEndIndex][-ShuffleDir + kMaxShuffleDir] =
                    m_TurnDurations[turnStartEndIndex][turnVelocityIndex] = animDuration;
            }

            _animman.DelRef(animPointer, EResourceManager::ENABLE_CACHING);
        }

        m_MotionFlags |= valueFlag;
        m_MotionFlags |= 1 << (-ShuffleDir + kMotionTurnDurationShift +
                               (!bStationary ? kTurnMoving : kTurnStationary) * kNumShuffleDirs);
    }

    m_RoutingTurnRate = fAngle / m_TurnDurations[turnStartEndIndex][turnVelocityIndex];

    if (turnStartEndIndex == kTurnMoving && m_pPerson->IsPet())
    {
        m_RoutingTurnRate = TWO_PI;
    }
    if (m_RoutingTurnRate < PI / 8.0f)
    {
        m_RoutingTurnRate = PI / 8.0f;
    }

    return m_TurnDurations[turnStartEndIndex][turnVelocityIndex];
}

inline void SAnimator2::initShuffleRotation(float DeltaDir)
{
    m_StateFlags |= kStateFlagShuffleRotationStarted;
    m_ShuffleDir = getShuffleDirFromDeltaDir(DeltaDir);
    float animDurationInSeconds = setRotationRateFromShuffleDir(m_ShuffleDir, DeltaDir);

    m_DirCompensation = 0.0f;
    if (animDurationInSeconds > 0.0f)
    {
        m_DirCompensation = (DeltaDir - GetAnimationTurnAngle(m_ShuffleDir)) / animDurationInSeconds;
    }

    m_StateFlags &= ~kStateFlagTurnStarted;
    m_LastDir = m_Dir;
}

inline bool SAnimator2::getIsLeftFootUp()
{
    float trackPos = m_pSim->m_AC.GetTrackPos(E_AC_MAIN_TRACK);
    if (trackPos >= 0.25f && trackPos < 0.75f)
    {
        return false;
    }
    return true;
}

inline int SAnimator2::getShuffleDirFromDeltaDir(float DeltaDir)
{
    int ShuffleDir = DeltaDir / -(PI / 4.0f);
    if (ShuffleDir == 4 || ShuffleDir == -4)
    {
        if (DeltaDir < 0.0f)
        {
            ShuffleDir++;
        }
        else
        {
            ShuffleDir--;
        }
    }
    else if (DeltaDir != 0.0f)
    {
        int tmpDir = DeltaDir / -(PI / 8.0f);
        if (tmpDir != 0)
        {
            ShuffleDir += (tmpDir > 0) ? 1 : -1;
        }

        if (DeltaDir < 0.0f)
        {
            ShuffleDir++;
        }
        else
        {
            ShuffleDir--;
        }
    }

    return ShuffleDir;
}

inline float SAnimator2::getDeltaDirFromDesiredDir(float DesiredDir)
{
    float DeltaDir = DesiredDir - m_Dir;
    while (DeltaDir > PI)
    {
        DeltaDir -= TWO_PI;
    }
    while (DeltaDir < -PI)
    {
        DeltaDir += TWO_PI;
    }

    if (fabsf(DeltaDir) < 0.0001f)
    {
        DeltaDir = 0.0f;
    }
    return DeltaDir;
}

inline float SAnimator2::getDesiredDir()
{
    EVec2 TempVec;
    if (m_CurrentDestNode == 0)
    {
        TempVec.x = (*m_pDestList)[m_CurrentDestNode + 1].x.whole - (*m_pDestList)[m_CurrentDestNode].x.whole;
        TempVec.y = (*m_pDestList)[m_CurrentDestNode + 1].y.whole - (*m_pDestList)[m_CurrentDestNode].y.whole;
        m_StateFlags |= kStateFlagStraightSegment;
    }
    else
    {
        TempVec.x = (*m_pDestList)[m_CurrentDestNode].x.whole - (*m_pDestList)[m_CurrentDestNode - 1].x.whole;
        TempVec.y = (*m_pDestList)[m_CurrentDestNode].y.whole - (*m_pDestList)[m_CurrentDestNode - 1].y.whole;

        if (IsSmoothRouteEnabled())
        {
            if (TempVec.Mag() > 5.0f)
            {
                TempVec.x = (*m_pDestList)[m_CurrentDestNode].x.whole - m_Pos.x;
                TempVec.y = (*m_pDestList)[m_CurrentDestNode].y.whole - m_Pos.y;
                m_StateFlags &= ~kStateFlagStraightSegment;
            }
            else
            {
                m_StateFlags |= kStateFlagStraightSegment;
            }
        }
    }

    float DesiredDir;
    if (TempVec.x > -0.001f && TempVec.x < 0.001f && TempVec.y > -0.001f && TempVec.y < 0.001f)
    {
        DesiredDir = m_Dir;
    }
    else
    {
        DesiredDir = atan2f(-TempVec.y, TempVec.x);
        if (m_FollowMode == kFollowEnd)
        {
            DesiredDir += PI / 8.0f;
            DesiredDir = floorf(DesiredDir / (PI / 4.0f));
            DesiredDir *= PI / 4.0f;
        }
    }

    return DesiredDir;
}

float SAnimator2::GetTurnRate()
{
    float TurnRate = TWO_PI;
    if (m_FollowMode == kFollowMiddle || m_PortalWalkMode == kPortalWalkContinuing)
    {
        return IsSmoothRouteEnabled() ? m_movingTurnRate : TWO_PI;
    }
    else if (m_AnimState == kAnimStateFMTurning)
    {
        TurnRate = DirectControlTweakTool::kFreeMoveStandingTurnRate;
    }
    else if (m_AnimState >= kAnimStateFMWalking && m_AnimState <= kAnimStateFMRunning)
    {
        TurnRate = DirectControlTweakTool::kFreeMoveMovingTurnRate;
    }
    else if (m_pPerson->IsPet())
    {
        if (!IsSmoothRouteEnabled() && m_FollowMode == kFollowStart)
        {
            TurnRate = kPetStandingTurnRate;
        }
        else
        {
            TurnRate = kAnimalTurnRate;
        }
    }
    else if (m_pPerson->IsChimp())
    {
        TurnRate = kChimpTurnRate;
    }
    else if (m_pPerson->IsBoar())
    {
        TurnRate = kAnimalTurnRate;
    }
    else
    {
        TurnRate = kSimTurnRate;
    }

    return TurnRate;
}

bool SAnimator2::rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir)
{
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_LAND)
    {
        bool bRetVal = false;
        float DeltaMovement = DeltaTime * GetTurnRate();
        if (DeltaMovement >= fabsf(DeltaDir))
        {
            m_Dir = DesiredDir;
            setPersonDirection(m_Dir);
            bRetVal = true;
        }
        else
        {
            float RotateDirection = DeltaDir != 0.0f ? (DeltaDir < 0.0f ? -1.0f : 1.0f) : 0.0f;

            m_Dir += RotateDirection * DeltaMovement;
            while (m_Dir > PI)
            {
                m_Dir -= TWO_PI;
            }
            while (m_Dir <= -PI)
            {
                m_Dir += TWO_PI;
            }
        }

        if (m_TimeMultiplier * m_pauseMultiplier >= kFastTimeMultiplier)
        {
            m_Dir = DesiredDir;
            setPersonDirection(m_Dir);
            bRetVal = true;
        }

        return bRetVal;
    }

    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        bool bRetVal = false;

        if (!(m_AnimState == kAnimStateSMStartShuffle || m_AnimState == kAnimStateSMEndShuffle) ||
            m_PortalWalkMode != kPortalWalkNone)
        {
            float DeltaMovement = DeltaTime * GetTurnRate();
            if (DeltaMovement >= fabsf(DeltaDir))
            {
                m_Dir = DesiredDir;
                setPersonDirection(m_Dir);
                bRetVal = true;
            }
            else
            {
                float RotateDirection = DeltaDir != 0.0f ? (DeltaDir < 0.0f ? -1.0f : 1.0f) : 0.0f;

                m_Dir += RotateDirection * DeltaMovement;
                while (m_Dir > PI)
                {
                    m_Dir -= TWO_PI;
                }
                while (m_Dir <= -PI)
                {
                    m_Dir += TWO_PI;
                }
            }
        }
        else if (GetAnimController().ExecutingFlags() & E_AC_SHUFFLE_TRACK)
        {
            if (GetAnimController().IsTrackAnimComplete(E_AC_SHUFFLE_TRACK))
            {
                bRetVal = true;
                m_Dir = DesiredDir;
                if (m_AnimState == kAnimStateSMEndShuffle)
                {
                    setPersonDirection(m_Dir);
                }
            }

            m_bMustComputeAnimationThisFrame = true;
        }

        if (m_TimeMultiplier * m_pauseMultiplier >= kFastTimeMultiplier)
        {
            m_Dir = DesiredDir;
            setPersonDirection(m_Dir);
            bRetVal = true;
        }

        return bRetVal;
    }

    return false;
}

void SAnimator2::sidestepAlongNode(float& DeltaTime)
{
    EVec2 Target;
    float Velocity = GetMovementVelocityFromStyle(m_WalkRunStyle);
    Velocity = Velocity * GetTrackScaleVelocityFactor();

    EVec2 DirectionVec;
    Target.x = (*m_pDestList)[m_CurrentDestNode].x.whole;
    Target.y = (*m_pDestList)[m_CurrentDestNode].y.whole;
    DirectionVec.x = Target.x - m_Pos.x;
    DirectionVec.y = Target.y - m_Pos.y;

    float Dist = fastsqrtf(DirectionVec.x * DirectionVec.x + DirectionVec.y * DirectionVec.y);
    if (Dist < kMinMoveDistance)
    {
        m_Pos.x = Target.x;
        m_Pos.y = Target.y;
        return;
    }

    DirectionVec /= Dist;
    float TempY = Velocity * DeltaTime;
    if (TempY > Dist && TempY > 0.0f)
    {
        DeltaTime = DeltaTime * ((TempY - Dist) / TempY);
        m_Pos.x = Target.x;
        m_Pos.y = Target.y;
    }
    else
    {
        DeltaTime = 0.0f;
        EVec2 tmp(0.0f, 0.0f);
        tmp = DirectionVec * TempY;
        m_Pos.x += tmp.x;
        m_Pos.y += tmp.y;
    }
}

void SAnimator2::advanceAlongNode(float& DeltaTime)
{
    EVec2 Target;
    int x = (*m_pDestList)[m_CurrentDestNode].x.whole - (*m_pDestList)[m_CurrentDestNode - 1].x.whole;
    int y = (*m_pDestList)[m_CurrentDestNode].y.whole - (*m_pDestList)[m_CurrentDestNode - 1].y.whole;
    if (x * x + y * y < 4)
    {
        return;
    }

    if (IsSmoothRouteEnabled())
    {
        UpdateWalkRunStyleForMovingTurns();
    }

    Target.x = (*m_pDestList)[m_CurrentDestNode].x.whole;
    Target.y = (*m_pDestList)[m_CurrentDestNode].y.whole;
    moveTowardsDestination(DeltaTime, Target);
}

float SAnimator2::GetWalkRunIntensityRatio()
{
    float runVel = GetMovementVelocityFromStyle(kRunningStyle) * GetTrackScaleVelocityFactor();
    float walkVel = GetMovementVelocityFromStyle(kWalkingStyle) * GetTrackScaleVelocityFactor();
    float deltaVel = runVel - walkVel;
    float intensity = (m_LastSpeed - walkVel) / deltaVel;
    return intensity;
}

void SAnimator2::UpdateWalkRunStyleForMovingTurns()
{
    if (m_pMonitoredTrack && (m_pMonitoredTrack->flags & E_AC_WALK_TRACK))
    {
        float intensity = GetWalkRunIntensityRatio();
        switch (m_WalkRunStyle)
        {
            case kWalkingStyle:
                UpdateWalkRunMonitoredTrack(intensity);
                break;
            case kRunningStyle:
                UpdateWalkRunMonitoredTrack(1.0f - intensity);
                break;
        }
    }

    if (m_WalkRunStyle == kWalkingStyle || m_WalkRunStyle == kRunningStyle)
    {
        UpdateWalkRunAnimation();
    }
}

void SAnimator2::UpdateWalkRunMonitoredTrack(float intensity)
{
    if (intensity >= s_minIntensity)
    {
        m_pSim->m_AC.SetTrackIntensity(m_pMonitoredTrack, intensity, false);
    }
    else
    {
        m_pSim->m_AC.SetTrackIntensity(m_pMonitoredTrack, 0.0f, false);
        m_pMonitoredTrack = NULL;
    }
}

float SAnimator2::GetWalkToRunDistance() { return 16.0f; }

float SAnimator2::GetRunToWalkDistance() { return 32.0f; }

void SAnimator2::UpdateWalkRunAnimation()
{
    int dx1 = (int)m_Pos.x - (*m_pDestList)[m_CurrentDestNode - 1].x.whole;
    int dy1 = (int)m_Pos.y - (*m_pDestList)[m_CurrentDestNode - 1].y.whole;
    int dx2 = (int)m_Pos.x - (*m_pDestList)[m_CurrentDestNode].x.whole;
    int dy2 = (int)m_Pos.y - (*m_pDestList)[m_CurrentDestNode].y.whole;

    float distanceFromOrigin = fastsqrtf((dx1 * dx1) + (float)(dy1 * dy1));
    float distanceFromTarget = fastsqrtf((float)(dx2 * dx2) + (float)(dy2 * dy2));

    float runDistance = GetWalkToRunDistance();
    if (distanceFromOrigin > runDistance)
    {
        float runToWalkDistance = GetRunToWalkDistance();
        if (distanceFromTarget > runToWalkDistance)
        {
            m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, s_minIntensity);
            eWalkRunStyle style = (eWalkRunStyle)m_pPerson->GetData(cXObject::kObjDataWalkRunStyle);
            if (m_WalkRunStyle != style)
            {
                m_WalkRunStyle = style;
                m_StateFlags = (m_StateFlags & ~kStateFlagMotionStarted) | kStateFlagWalkRunStyleChanged;
            }
        }

        int destListSize = m_pDestList->size();
        bool switchToWalk;
        if (m_CurrentDestNode >= destListSize - 2)
        {
            switchToWalk = true;
        }
        else
        {
            switchToWalk = !m_pRouteInterpolator->SmoothThisSegment(m_CurrentDestNode - 1);
        }

        if (!switchToWalk)
        {
            int dx = (*m_pDestList)[m_CurrentDestNode + 1].x.whole - (*m_pDestList)[m_CurrentDestNode].x.whole;
            int dy = (*m_pDestList)[m_CurrentDestNode + 1].y.whole - (*m_pDestList)[m_CurrentDestNode].y.whole;
            float distanceOfLastSegment = fastsqrtf((float)(dx * dx) + (float)(dy * dy));
            if (distanceOfLastSegment < runToWalkDistance)
            {
                switchToWalk = true;
            }
        }

        if (switchToWalk && distanceFromTarget < runToWalkDistance && m_WalkRunStyle != kWalkingStyle)
        {
            m_WalkRunStyle = kWalkingStyle;
            m_StateFlags = (m_StateFlags & ~kStateFlagMotionStarted) | kStateFlagWalkRunStyleChanged;
        }
    }
}

static const float kMinArrivalSpeedRatio = 0.3f;
static const float kOverspeedDecelerationFactor = 0.5f;

float SAnimator2::getUseSpeed(float maxSpeed, float rampUpTime, float dist, float deltaTime)
{
    float acc = -maxSpeed / rampUpTime;
    float ThresholdDist = 0.5f * acc * rampUpTime * rampUpTime + maxSpeed * rampUpTime;
    float UseSpeed = m_LastSpeed;

    if (dist < ThresholdDist && m_CurrentDestNode >= (int)m_pDestList->size() - 2)
    {
        if (m_pPerson->GetData(cXObject::kObjDataLooseArrival) == 0)
        {
            float tempnum = maxSpeed * maxSpeed + 2.0f * acc * (ThresholdDist - dist);
            UseSpeed = maxSpeed + (-maxSpeed + fastsqrtf(tempnum));
            UseSpeed *= 1.001f;
        }
        else
        {
            float ratio = fastsqrtf(dist / ThresholdDist);
            if (ratio < kMinArrivalSpeedRatio)
            {
                ratio = kMinArrivalSpeedRatio;
            }

            if (m_PortalWalkMode == kPortalWalkCrossing)
            {
                UseSpeed = maxSpeed;
            }
            else
            {
                UseSpeed = ratio * maxSpeed;
            }
        }
    }
    else if (UseSpeed > maxSpeed)
    {
        UseSpeed = m_LastSpeed;
        UseSpeed += kOverspeedDecelerationFactor * acc * deltaTime;
        if (UseSpeed < maxSpeed)
        {
            UseSpeed = maxSpeed;
        }

        return UseSpeed;
    }
    else
    {
        UseSpeed = m_LastSpeed;
        UseSpeed += -acc * deltaTime;
    }

    if (UseSpeed > maxSpeed)
    {
        UseSpeed = maxSpeed;
    }

    return UseSpeed;
}

void SAnimator2::EnableWalkFade(unsigned int& uFlags, float dist, float maxSpeed, float rampUpTime)
{
    int size = m_pDestList->size();
    if (m_CurrentDestNode < size - 2)
    {
        uFlags &= ~kStateFlagWalkRunFadeOut;
    }
    else if (m_CurrentDestNode > size - 2)
    {
        if (m_PortalWalkMode != kPortalWalkCrossing && IsSmoothRouteEnabled())
        {
            uFlags |= kStateFlagWalkRunFadeOut;
        }
    }
    else
    {
        float acc = -maxSpeed / rampUpTime;
        float thresholdDist = rampUpTime * rampUpTime;
        thresholdDist *= acc;
        thresholdDist *= 0.5f;
        thresholdDist += maxSpeed * rampUpTime;

        float actualRatio = dist / thresholdDist;
        if (actualRatio < 1.0f)
        {
            if (m_PortalWalkMode != kPortalWalkCrossing && IsSmoothRouteEnabled())
            {
                uFlags |= kStateFlagWalkRunFadeOut;
            }
        }
        else
        {
            uFlags &= ~kStateFlagWalkRunFadeOut;
        }
    }
}

void SAnimator2::moveTowardsDestination(float& DeltaTime, EVec2& Target)
{
    float MaxVelocity = GetMovementVelocityFromStyle(m_WalkRunStyle);
    MaxVelocity = MaxVelocity * GetTrackScaleVelocityFactor();

    EVec2 DirectionVec;
    DirectionVec.x = Target.x - m_Pos.x;
    DirectionVec.y = Target.y - m_Pos.y;

    float Dist = fastsqrtf(DirectionVec.x * DirectionVec.x + DirectionVec.y * DirectionVec.y);
    if (Dist < kMinMoveDistance)
    {
        if (m_pMonitoredTrack)
        {
            DetachMonitoredTrack();
        }

        m_StateFlags &= ~kStateFlagWalkRunFadeOut;
        m_MotionBlendingFactor = 0.0f;
        return;
    }

    DirectionVec /= Dist;

    float rampupFactor;
    if (m_WalkRunStyle == kRunningStyle)
    {
        rampupFactor = 1.0f;
    }
    else if (m_WalkRunStyle == kImmediateRunStyle)
    {
        rampupFactor = 0.3f;
    }
    else
    {
        rampupFactor = 0.1f;
    }

    float RampupTime;
    float FadeTime;
    if (m_TimeMultiplier != 0.0f)
    {
        RampupTime = rampupFactor / (m_TimeMultiplier * m_pauseMultiplier);
        FadeTime = 0.1f / (m_TimeMultiplier * m_pauseMultiplier);
    }
    else
    {
        RampupTime = kPausedRampUpTime;
        FadeTime = RampupTime;
    }

    float UseSpeed = getUseSpeed(MaxVelocity, RampupTime, Dist, DeltaTime);
    EnableWalkFade(m_StateFlags, Dist, MaxVelocity, FadeTime);
    m_LastSpeed = UseSpeed;

    float TempY = UseSpeed * DeltaTime;
    if (TempY > Dist && TempY > 0.0f)
    {
        DeltaTime = DeltaTime * ((TempY - Dist) / TempY);
        m_Pos.x = Target.x;
        m_Pos.y = Target.y;
    }
    else
    {
        DeltaTime = 0.0f;
        EVec2 tmp(0.0f, 0.0f);

        if (!IsSmoothRouteEnabled() || (m_StateFlags & kStateFlagStraightSegment))
        {
            tmp = DirectionVec * TempY;
        }
        else
        {
            tmp.x = cosf(m_Dir) * TempY;
            tmp.y = sinf(-m_Dir) * TempY;
        }

        m_Pos.x += tmp.x;
        m_Pos.y += tmp.y;
    }

    m_MotionBlendingFactor = UseSpeed / MaxVelocity;
    if (m_FollowMode != kFollowMiddle)
    {
        m_MotionBlendingFactor = 0.0f;
    }
}

inline void SAnimator2::setAnimationState()
{
    eAnimState newAnimState = m_AnimState;

    if (m_FollowMode >= kAwarenessFollowStart)
    {
        switch (m_FollowMode)
        {
            case kAwarenessFollowStart:
                newAnimState = kAnimStateAWStartShuffle;
                break;
            case kAwarenessFollowMiddle:
                newAnimState = kAnimStateAWMiddle;
                break;
            case kAwarenessFollowEnd:
                newAnimState = kAnimStateAWEndShuffle;
                break;
        }
    }
    else if (m_FollowState == kFollowDestListState)
    {
        if (m_pPerson->IsChimp() && IsPlayingSittingAnim())
        {
            m_DesiredAnimState = kAnimStateSMSitIdle;
            newAnimState = kAnimStateSMSitIdle;
        }
        else if (m_FollowMode == kFollowMiddle)
        {
            newAnimState = kAnimStateSMWalkRun;
        }
        else if (m_FollowMode == kFollowStart)
        {
            newAnimState = kAnimStateSMStartShuffle;
        }
        else if (m_FollowMode == kFollowSidestep)
        {
            newAnimState = kAnimStateSMSidestep;
        }
        else if (m_FollowMode == kFollowEnd || (m_FollowMode == kFollowDone && m_Dir != getPersonDirection()))
        {
            newAnimState = kAnimStateSMEndShuffle;
        }
    }
    else if (newAnimState == kAnimStateFMImpatientIdle)
    {
        int iCurrIdleState = m_pPerson->GetIdleState();
        if (iCurrIdleState == cXPerson::kIdleStateChairSitting || iCurrIdleState == cXPerson::kIdleStateGroundSitting)
        {
            m_DesiredAnimState = kAnimStateFMIdle;
            m_AnimState = kAnimStateFMIdle;
            m_pPerson->SetIdlePlayerSimAutonomous();
        }
    }
    else if (!IsSimulatorControlled())
    {
        if (m_pPerson->GetData(cXObject::kObjDataContainerID) == 0)
        {
            if (newAnimState < kAnimStateFMIdle)
            {
                newAnimState = kAnimStateFMIdle;
            }
        }
        else
        {
            newAnimState = kAnimStateFMContainedIdle;
        }
    }
    else if (!IS_TRACK_EXECUTING(E_AC_MAIN_TRACK) || IS_TRACK_EXECUTING(E_AC_IDLE_TRACK))
    {
        if (m_pPerson->IsInSocialMode())
        {
            newAnimState = kAnimStateSocialModeStance;
        }
        else
        {
            newAnimState = kAnimStateSMIdle;
        }
    }
    else if (IS_TRACK_EXECUTING(E_AC_SKILL_IDLE_TRACK))
    {
        if (m_pPerson->IsInSocialMode())
        {
            newAnimState = kAnimStateSocialModeStance;
        }
        else
        {
            newAnimState = kAnimStateSMSkillIdle;
        }
    }
    else
    {
        newAnimState = kAnimStateSMSkill;
    }

    if (m_AnimState != newAnimState)
    {
        CheckOptionalMotionAnimStatusOnStateChange(newAnimState);
        m_AnimState = newAnimState;
    }
}

void SAnimator2::updateRenderAnimation()
{
    setAnimationState();

    switch (m_AnimState)
    {
        case kAnimStateSMSitIdle:
            handleSitToIdleAnimation();
            break;
        case kAnimStateSMIdle:
            handleIdleAnimation();
            break;
        case kAnimStateFMContainedIdle:
            handleIdleAnimation();
            break;
        case kAnimStateSMWalkRun:
            stopIdleOverlay();
            handleWalkRunAnimation();
            break;
        case kAnimStateSMStartShuffle:
        case kAnimStateSMEndShuffle:
        case kAnimStateAWStartShuffle:
        case kAnimStateAWEndShuffle:
            stopIdleOverlay();
            handleTurnAnimation();
            break;
        case kAnimStateSMSidestep:
            stopIdleOverlay();
            handleSidestepAnimation();
            break;
        case kAnimStateSMSkill:
        case kAnimStateSocialModeStance:
            stopIdleOverlay();
            break;
        case kAnimStateSMSkillIdle:
            handleSkillIdleAnimation();
            break;
        case kAnimStateFMIdle:
            handleIdleAnimation();
            break;
        case kAnimStateFMImpatientIdle:
            stopIdleOverlay();
            handleImpatientIdleAnimation();
            break;
        case kAnimStateFMRunStop:
            stopIdleOverlay();
            handleRunStopAnimation();
            break;
        case kAnimStateFMTurning:
            stopIdleOverlay();
            handleTurnAnimation();
            break;
        case kAnimStateFMWalking:
        case kAnimStateFMRunning:
            stopIdleOverlay();
            handleFreeMoveWalkRunAnimation();
            break;
        case kAnimStateAWMiddle:
            stopIdleOverlay();
            break;
    }

    handleMoodAnimations();
    if (m_AnimPending != 0)
    {
        return;
    }

    if (m_ResetPos)
    {
        m_ResetPos = false;

        int x = getPersonX();
        int y = getPersonY();
        float z = getPersonZ();
        m_Pos.x = x;
        m_Pos.z = z;
        m_Pos.y = y;
    }

    float fTerrainOffset = 0.0f;
    if (_globals.Cheats.m_enableUnevenTerrain)
    {
        float elevation;
        UpdateRaycastElevations();

        EVec3 vPos;
        convertAnimationFormatToEngineFormat(m_Pos, vPos);
        vPos.z = m_RenderPosZ / kTileMultipleFactor;
        if (ERLevel::FindOuterLotIntersectionDown(vPos, kOuterLotRayStartHeight, elevation,
                                                  &m_pSim->m_lastElevationHit))
        {
            if (!_globals.Cheats.m_disableAdditionalRayCasting && _globals.Cheats.m_enableIK)
            {
                fTerrainOffset = GetSimTerrainOffset();
            }
            else
            {
                fTerrainOffset = kTileMultipleFactor * elevation;
            }

            m_pSim->GetXOb()->SetElevation(fTerrainOffset);
        }
    }

    m_RenderPosX = m_Pos.x;
    m_RenderPosY = m_Pos.y;
    m_RenderPosZ = m_Pos.z + fTerrainOffset;

    cXObject* pContainer = m_pPerson->GetContainer();
    if (pContainer && pContainer->WaterSurfacePlacement())
    {
        m_RenderPosZ = 0.0f;
    }

    m_pAwarenessManager->handleAwarenessAnimations(m_AnimState);
    if (m_pSim->GetIsModelLoaded())
    {
        positionCharacter(NULL);
    }

    updateParticles();
}

void SAnimator2::updateParticles()
{
    RBIteratorPtrType* i = m_activeParticles.Head();

    // POTENTIAL RETAIL BUG: bForeground is not used
    bool bForeground = m_pPerson->IsSelected() || m_pPerson->IsInSocialMode();

    while (i)
    {
        ParticleTree* pList = ParticleTreeMap::GetValue(i);
        RBIteratorPtrType* i2 = pList->Head();
        while (i2)
        {
            EBoneParticle* pValue = ParticleTree::GetValue(i2);

            // POTENTIAL RETAIL BUG: both branches pick the same particle
            EBoneParticle* pParticle;
            if (pValue->m_pEmit && pValue->m_pType)
            {
                pParticle = pValue;
            }
            else
            {
                pParticle = pValue;
            }

            pParticle->Update();
            i2 = ParticleTree::Next(i2);

            if (pParticle->m_pFastParticleEmitter)
            {
                Effects::Effect::ClientParams& params =
                    ((Effects::Effect*)pParticle->m_pFastParticleEmitter)->GetClientParams();
                params.SetForegroundEffect(false);
            }
            else
            {
                pParticle->m_effectClientParams.m_bForegroundEffect = false;
            }
        }

        i = ParticleTreeMap::Next(i);
    }

    i = m_activeRelationshipParticles.Head();
    while (i)
    {
        ParticleTree* pList = ParticleTreeMap::GetValue(i);
        RBIteratorPtrType* i2 = pList->Head();
        while (i2)
        {
            EBoneParticle* pValue = ParticleTree::GetValue(i2);

            // POTENTIAL RETAIL BUG: both branches pick the same particle
            EBoneParticle* pParticle;
            if (pValue->m_pEmit && pValue->m_pType)
            {
                pParticle = pValue;
            }
            else
            {
                pParticle = pValue;
            }

            pParticle->Update();
            i2 = ParticleTree::Next(i2);

            if (pParticle->m_pFastParticleEmitter)
            {
                Effects::Effect::ClientParams& params =
                    ((Effects::Effect*)pParticle->m_pFastParticleEmitter)->GetClientParams();
                params.SetForegroundEffect(false);
            }
            else
            {
                pParticle->m_effectClientParams.m_bForegroundEffect = false;
            }
        }

        i = ParticleTreeMap::Next(i);
    }

    if (m_pWaterEffect)
    {
        m_pWaterEffect->Update();

        if (m_pWaterEffect->m_pFastParticleEmitter)
        {
            Effects::Effect::ClientParams& params =
                ((Effects::Effect*)m_pWaterEffect->m_pFastParticleEmitter)->GetClientParams();
            params.SetForegroundEffect(false);
        }
        else
        {
            m_pWaterEffect->m_effectClientParams.m_bForegroundEffect = false;
        }
    }
}

float SAnimator2::GetMotiveMag(float val)
{
    val += 100.0f;
    float mag = val / 200.0f;
    return ECLAMP(mag, 0.0f, 1.0f);
}

char* SAnimator2::m_shoeTypeTable[kNumShoeType] = { "bare", "shoe", "paw", "hoof" };
char* SAnimator2::m_surfaceTypeTable[kNumSurfaceType] = { "wood", "sand",    "dirt",  "grass",  "leaves",
                                                          "mud",  "pebbles", "stone", "puddle", "slosh" };

SurfaceType SAnimator2::GetSurfaceType()
{
    switch (m_pSim->m_lastElevationHit.polyFlags & RaycastLastHit::kPolyTerrainMask)
    {
        case RaycastLastHit::kPolyTerrainShallowWater:
            return kPuddle;
        case RaycastLastHit::kPolyTerrainShallowToDeepWater:
            return kSlosh;
        default:
        case RaycastLastHit::kPolyTerrainDirt:
        case RaycastLastHit::kPolyTerrainUnknown2:
        case RaycastLastHit::kPolyTerrainDeepWater:
            return kDirt;
        case RaycastLastHit::kPolyTerrainGrass:
            return kGrass;
        case RaycastLastHit::kPolyTerrainLeaves:
            return kLeaves;
        case RaycastLastHit::kPolyTerrainMud:
            return kMud;
        case RaycastLastHit::kPolyTerrainPebbles:
            return kPebbles;
        case RaycastLastHit::kPolyTerrainSand:
            return kSand;
        case RaycastLastHit::kPolyTerrainStone:
            return kStone;
        case RaycastLastHit::kPolyTerrainWood:
            return kWood;
    }
}

void SAnimator2::playFootprint(const char* anim_event)
{
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        return;
    }

    SurfaceType surfaceType = GetSurfaceType();

    if (strcmp(anim_event, "1") == 0 || strcmp(anim_event, "2") == 0)
    {
        anim_event = "step";
    }

    ShoeType shoeType;
    if (m_pPerson->IsChimp())
    {
        shoeType = kPaw;
    }
    else if (m_pPerson->IsBoar())
    {
        shoeType = kHoof;
    }
    else if (m_pPerson->GetServiceNPC())
    {
        shoeType = kShoe;
    }
    else if (m_pPerson->GetSimDescription())
    {
        SimBodyPart* pShoes = m_pPerson->GetSimDescription()->GetBodyPart(Character::kSIM_SHOES_TSC6);
        if (pShoes->GetClothingSetIndex() == pShoes->GetNudeClothingSetIndex(!m_pPerson->IsFemale()))
        {
            shoeType = kBare;
        }
        else
        {
            shoeType = kShoe;
        }
    }
    else
    {
        return;
    }

    char footstepId[mkFootprintSoundNameLength];
    Sprintf(footstepId, "footstep_%s_%s_%s", m_surfaceTypeTable[surfaceType], m_shoeTypeTable[shoeType], anim_event);
    GetSoundPlayer()->PerhapsPlayFootstep(footstepId, m_pPerson->GetID());
}

float SAnimator2::GetAnimationTurnAngle(int m_ShuffleDir)
{
    if (m_ShuffleDir == 0)
    {
        return 0.0f;
    }
    if (fabsf(m_ShuffleDir) > 1.0f)
    {
        int d = m_ShuffleDir > 0 ? m_ShuffleDir - 1 : m_ShuffleDir + 1;
        return -PI * (0.25f * d);
    }

    return -PI * (0.25f * (0.5f * m_ShuffleDir));
}

inline void SAnimator2::getTurnSkillID(const AnimRef*& SkillId, int ShuffleDir, bool& isMirrored, bool& scale)
{
    isMirrored = false;
    scale = false;

    if (m_FollowMode == kFollowStart || m_FollowMode == kAwarenessFollowEnd || IsDirectControlEnabled())
    {
        switch (ShuffleDir)
        {
            case -2:
            case -1:
                isMirrored = true;
            case 1:
            case 2:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandToWalkTurn45CW), SkillId, scale);
                break;
            case -3:
                isMirrored = true;
            case 3:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandToWalkTurn90CW), SkillId, scale);
                break;
            case -4:
                isMirrored = true;
            case 4:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandToWalkTurn135CW), SkillId, scale);
                break;
            case -5:
                isMirrored = true;
            case 5:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandToWalkTurn180CW), SkillId, scale);
                break;
        }
    }
    else
    {
        switch (ShuffleDir)
        {
            case -1:
                isMirrored = true;
            case 1:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingTurn22halfCW), SkillId, scale);
                break;
            case -2:
                isMirrored = true;
            case 2:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingTurn45CW), SkillId, scale);
                break;
            case -3:
                isMirrored = true;
            case 3:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingTurn90CW), SkillId, scale);
                break;
            case -4:
                isMirrored = true;
            case 4:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingTurn135CW), SkillId, scale);
                break;
            case -5:
                isMirrored = true;
            case 5:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingTurn180CW), SkillId, scale);
                break;
        }
    }
}

inline void SAnimator2::getSidestepSkillIDs(const AnimRef*& ForwardSkillID,
                                            const AnimRef*& SideSkillID,
                                            float angle,
                                            bool& fwdScale,
                                            bool& sideScale)
{
    bool bForward = true;
    bool bRight = true;
    fwdScale = false;
    sideScale = false;
    if (angle < -HALF_PI || angle > HALF_PI)
    {
        bForward = false;
    }
    if (angle > 0.0f)
    {
        bRight = false;
    }

    if (bRight == true)
    {
        GetStdAnimRef(m_pPerson, kAnimStepRight, SideSkillID, sideScale);
        if (bForward == true)
        {
            GetStdAnimRef(m_pPerson, kAnimStepForwardRightFoot, ForwardSkillID, fwdScale);
        }
        else
        {
            GetStdAnimRef(m_pPerson, kAnimStepBackwardRightFoot, ForwardSkillID, fwdScale);
        }
    }
    else
    {
        GetStdAnimRef(m_pPerson, kAnimStepLeft, SideSkillID, sideScale);
        if (bForward == true)
        {
            GetStdAnimRef(m_pPerson, kAnimStepForwardLeftFoot, ForwardSkillID, fwdScale);
        }
        else
        {
            GetStdAnimRef(m_pPerson, kAnimStepBackwardLeftFoot, ForwardSkillID, fwdScale);
        }
    }
}

inline void SAnimator2::getMotionCurveSkillID(const AnimRef*& SkillId, bool& scale)
{
    if (m_WalkRunStyle == kWalkingStyle)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkCurve), SkillId, scale);
    }
    else if (m_WalkRunStyle == kRunningStyle)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimRunCurve), SkillId, scale);
    }
    else
    {
        SkillId = NULL;
    }
}

inline void SAnimator2::getWalkRunSkillID(const AnimRef*& SkillId, bool& scale)
{
    scale = false;

    if (m_WalkRunStyle == kTiredWalkStyle)
    {
        if (m_pPerson->IsGhost())
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkGhost), SkillId, scale);
        }
        else
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
            if (_animman.GetRef(SkillId->id) == NULL)
            {
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkingLoop), SkillId, scale);
            }
        }
    }
    else if (m_WalkRunStyle == kBladderLowWalkStyle)
    {
        if (m_pPerson->IsGhost())
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkGhost), SkillId, scale);
        }
        else
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
            if (_animman.GetRef(SkillId->id) == NULL)
            {
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkingLoop), SkillId, scale);
            }
        }
    }
    else if (m_WalkRunStyle == kRunningStyle || m_WalkRunStyle == kFreeMoveRunStyle ||
             m_WalkRunStyle == kImmediateRunStyle)
    {
        if (m_pPerson->IsGhost())
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimRunGhost), SkillId, scale);
        }
        else
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimRunningLoop), SkillId, scale);
        }
    }
    else if (m_pPerson->IsGhost())
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkGhost), SkillId, scale);
    }
    else
    {
        switch (m_lowMotiveWalk)
        {
            case kMotiveEnergy:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
                if (_animman.GetRef(SkillId->id) == NULL)
                {
                    GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkingLoop), SkillId, scale);
                }
                break;
            case kMotiveBladder:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
                if (_animman.GetRef(SkillId->id) == NULL)
                {
                    GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkingLoop), SkillId, scale);
                }
                break;
            default:
                GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkingLoop), SkillId, scale);
                break;
        }
    }
}

inline bool SAnimator2::UpdateNPCAutoRunState()
{
    bool bRetVal = false;
    if (m_autoRunSet && m_lowMotiveWalk == 0)
    {
        if (m_pPerson->GetCurrentRoom() == Room::kOutsideRoomID)
        {
            if (m_WalkRunStyle != kRunningStyle && m_WalkRunStyle != kImmediateRunStyle)
            {
                m_WalkRunStyle = kRunningStyle;
                bRetVal = true;
            }
        }
        else if (m_WalkRunStyle != kWalkingStyle)
        {
            m_WalkRunStyle = kWalkingStyle;
            bRetVal = true;
        }
    }

    return bRetVal;
}

inline void SAnimator2::UpdateNPCAutoRun()
{
    if (UpdateNPCAutoRunState() != true)
    {
        return;
    }

    setMovementVelocityFromAnimation();

    const AnimRef* SkillId;
    bool scale;
    getWalkRunSkillID(SkillId, scale);

    float pos = m_pSim->m_AC.GetTrackPos(E_AC_MAIN_TRACK);
    EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, SkillId->id, E_ANIMDEF_BLEND_SMOOTH,
                                                 BlendingTweakTool::kWalkRunBlendTime, NULL);

    UpdateTrackScale(pTrack, scale);
    m_pSim->m_AC.SetTrackPos(E_AC_MAIN_TRACK, pos, true);
    SetSkillName(SkillId);
}

inline float SAnimator2::getSidestepIntensity()
{
    float intensity = sinf(m_MotionBlendingFactor);
    intensity = intensity * intensity;
    if (intensity < s_minIntensity)
    {
        intensity = 0.0f;
    }
    else if (intensity > 0.9999f)
    {
        intensity = 1.0f;
    }

    return intensity;
}

inline void SAnimator2::initSidestep()
{
    const AnimRef* ForwardSkillID;
    const AnimRef* SideSkillID;
    bool fwdScale;
    bool sideScale;
    EACTrack* pTrack;

    if (m_pMonitoredTrack != NULL)
    {
        DetachMonitoredTrack();
    }

    getSidestepSkillIDs(ForwardSkillID, SideSkillID, m_MotionBlendingFactor, fwdScale, sideScale);
    setSideStepSpeedFromAnimation(ForwardSkillID);

    float intensity = getSidestepIntensity();
    if (intensity == 1.0f)
    {
        pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_SIDESTEP_TRACK, SideSkillID->id, E_ANIMDEF_BLEND_SMOOTH,
                                           BlendingTweakTool::kSidestepBlendTime, NULL);
        pTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
        UpdateTrackScale(pTrack, sideScale);
    }
    else
    {
        m_pMonitoredTrack = m_pSim->m_AC.SetTrackAnim(E_AC_SIDESTEP_TRACK, SideSkillID->id, E_ANIMDEF_BLEND_SMOOTH,
                                                      BlendingTweakTool::kSidestepBlendTime, NULL);
        UpdateTrackScale(m_pMonitoredTrack, sideScale);
        m_pMonitoredTrack->flags &= ~E_AC_TRACK_NEWLY_STARTED;
        m_pMonitoredTrack->animDef.endAction = E_ANIMDEF_END_LOOP;

        pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, ForwardSkillID->id, E_AC_BLEND_STATIC, -1.0f, NULL);
        pTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
        UpdateTrackScale(pTrack, fwdScale);

        m_pSim->m_AC.SetTrackPhaseLock(m_pMonitoredTrack, pTrack, 0.0f);
        m_pSim->m_AC.SetTrackIntensity(m_pMonitoredTrack, intensity, false);
    }

    m_pSim->m_AC.SetTrackSpeed(E_AC_MAIN_TRACK, m_TimeMultiplier * DirectControlTweakTool::kRoutingSidestepVelocity /
                                                    m_RoutingSidestepVelocity);
    m_StateFlags |= kStateFlagMotionStarted;
}

void SAnimator2::SetupWalkRunCurveBlendTrack(EACTrack* pTrack)
{
    float trackPos = m_pSim->m_AC.GetTrackPos(m_pMonitoredTrack);
    if (trackPos > 0.0f)
    {
        m_pSim->m_AC.SetTrackPos(pTrack, trackPos, false);
    }
}

inline void SAnimator2::initWalkRun()
{
    const AnimRef* SkillId;
    EACTrack* pTrack = NULL;
    bool scale;
    const AnimRef* name;
    bool motionScale;
    EACTrack* pNewTrack;

    if (!(m_StateFlags & kStateFlagPlayerControl) && !(m_StateFlags & kStateFlagWalkRunStyleChanged))
    {
        UpdateNPCAutoRunState();
    }

    if (IsSmoothRouteEnabled() && m_CurrentDestNode <= m_MinMovementIndex + 1 &&
        !(m_StateFlags & kStateFlagWalkRunStyleChanged))
    {
        m_WalkRunStyle = kWalkingStyle;
    }

    getWalkRunSkillID(SkillId, scale);
    getMotionCurveSkillID(name, motionScale);

    EACTrack* pSlaveTrack = NULL;
    if (!IsSmoothRouteEnabled())
    {
        float blendDuration = -1.0f;
        if (m_pPerson->IsPet() || m_pPerson->IsChimp() || m_pPerson->IsBoar())
        {
            blendDuration = 0.0f;
        }

        pNewTrack =
            m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, SkillId->id, E_ANIMDEF_BLEND_SMOOTH, blendDuration, &pTrack);
    }
    else if (name != NULL)
    {
        pSlaveTrack = m_pSim->m_AC.SetTrackAnim(E_AC_MOVE_CURVE_TRACK, name->id, E_ANIMDEF_BLEND_SMOOTH,
                                                BlendingTweakTool::kDefaultBlendTime, NULL);
        pSlaveTrack->flags &= ~E_AC_TRACK_NEWLY_STARTED;
        pSlaveTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
        pSlaveTrack->flags |= E_AC_STATIC_BLEND_TRACK;
        UpdateTrackScale(pSlaveTrack, motionScale);

        pNewTrack = m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, SkillId->id, E_AC_BLEND_EXTERNAL, -1.0f, &pTrack);
    }
    else
    {
        pNewTrack = m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, SkillId->id, E_AC_BLEND_EXTERNAL, -1.0f, &pTrack);
    }

    if (pSlaveTrack != NULL && pNewTrack != NULL)
    {
        m_pSim->m_AC.SetTrackIntensity(pSlaveTrack, s_minIntensity, false);
        m_pSim->m_AC.SetTrackPhaseLock(pSlaveTrack, pNewTrack, 0.0f);
    }

    UpdateTrackScale(pNewTrack, scale);
    SetSkillName(SkillId);

    if (pTrack != NULL)
    {
        if (m_pMonitoredTrack != NULL)
        {
            DetachMonitoredTrack();
        }
        m_pMonitoredTrack = pTrack;

        if (m_pMonitoredTrack->flags & E_AC_IS_MIRRORED)
        {
            pNewTrack->flags |= E_AC_IS_MIRRORED;
        }

        if (m_StateFlags & kStateFlagWalkRunStyleChanged)
        {
            SetupWalkRunCurveBlendTrack(pNewTrack);
        }
        else if (!IsSmoothRouteEnabled())
        {
            DetachMonitoredTrack();
        }
        else
        {
            m_StateFlags |= kStateFlagWalkRunFadeIn;
        }

        if (!(m_StateFlags & kStateFlagWalkRunStyleChanged) && m_pPerson->IsPet())
        {
            m_MotionBlendingFactor = 1.0f;
        }
    }

    m_StateFlags |= kStateFlagMotionStarted;
    m_StateFlags &= ~kStateFlagWalkRunStyleChanged;
}

inline void SAnimator2::initWalkRunFadeOut()
{
    const AnimRef* SkillId;
    EACTrack* pTrack = NULL;
    bool scale;
    GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimStandingLoop), SkillId, scale);
    EACTrack* pNewTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_EXTERNAL, -1.0f, &pTrack);
    UpdateTrackScale(pNewTrack, scale);
    SetSkillName(SkillId);

    if (pTrack != NULL)
    {
        if (m_pMonitoredTrack != NULL)
        {
            DetachMonitoredTrack();
        }
        m_pMonitoredTrack = pTrack;
    }
}

void SAnimator2::handleSidestepAnimation()
{
    if (m_FollowMode == kFollowSidestep && !(m_StateFlags & kStateFlagMotionStarted))
    {
        initSidestep();
    }
}

void SAnimator2::handleWalkRunAnimation()
{
    float intensity;
    float fVelocityRatio;
    if (m_FollowMode == kFollowMiddle)
    {
        if (!IS_TRACK_EXECUTING(E_AC_WALK_TRACK))
        {
            m_StateFlags &= ~kStateFlagMotionStarted;
        }

        if (!(m_StateFlags & kStateFlagMotionStarted))
        {
            initWalkRun();
        }

        if (m_StateFlags & kStateFlagWalkRunFadeIn)
        {
            if (m_pMonitoredTrack != NULL)
            {
                intensity = 1.0f - m_MotionBlendingFactor;
                if (intensity < s_minIntensity)
                {
                    intensity = 0.0f;
                }

                m_pSim->m_AC.SetTrackIntensity(m_pMonitoredTrack, intensity, false);
                if (intensity == 0.0f)
                {
                    m_pMonitoredTrack = NULL;
                    m_StateFlags &= ~kStateFlagWalkRunFadeIn;
                }
            }
        }
        else if (m_StateFlags & kStateFlagWalkRunFadeOut)
        {
            if (!IS_TRACK_EXECUTING(E_AC_IDLE_TRACK))
            {
                initWalkRunFadeOut();
            }

            if (m_pMonitoredTrack != NULL)
            {
                intensity = m_MotionBlendingFactor;
                if (intensity < s_minIntensity)
                {
                    intensity = 0.0f;
                }

                m_pSim->m_AC.SetTrackIntensity(m_pMonitoredTrack, intensity, false);
                if (intensity == 0.0f)
                {
                    m_pMonitoredTrack = NULL;
                    m_StateFlags &= ~kStateFlagWalkRunFadeOut;
                }
            }
        }

        if (m_pMonitoredTrack != NULL && (m_pMonitoredTrack->flags & E_AC_WALK_TRACK))
        {
            if (m_WalkRunStyle == kRunningStyle || m_WalkRunStyle == kImmediateRunStyle)
            {
                fVelocityRatio =
                    GetMovementVelocityFromStyle(m_WalkRunStyle) / m_RoutingRunVelocity * GetTrackScaleVelocityFactor();
            }
            else
            {
                fVelocityRatio = GetTrackScaleVelocityFactor();
            }
        }
        else if (m_WalkRunStyle == kWalkingStyle)
        {
            fVelocityRatio = GetMovementVelocityFromStyle(m_WalkRunStyle) / m_RoutingWalkVelocity *
                             m_MotionBlendingFactor * GetTrackScaleVelocityFactor();
        }
        else if (m_WalkRunStyle == kRunningStyle || m_WalkRunStyle == kImmediateRunStyle)
        {
            fVelocityRatio = GetMovementVelocityFromStyle(m_WalkRunStyle) / m_RoutingRunVelocity *
                             m_MotionBlendingFactor * GetTrackScaleVelocityFactor();
        }
        else
        {
            fVelocityRatio = GetTrackScaleVelocityFactor() * m_MotionBlendingFactor;
        }

        m_pSim->m_AC.SetTrackSpeed(E_AC_MAIN_TRACK, m_TimeMultiplier * m_pauseMultiplier * fVelocityRatio);
        m_UpdateFootprints = true;
    }
    else
    {
        m_FootprintTiming = 0.0f;
        m_UpdateFootprints = false;
    }
}

void SAnimator2::CheckCollision(EVec2& startPosSimCoords, EVec2& endPosSimCoords)
{
    EVec2 stopPos;
    EVec2 startPosWorldCoords(startPosSimCoords.y / kTileMultipleFactor, startPosSimCoords.x / kTileMultipleFactor);
    EVec2 endPosWorldCoords(endPosSimCoords.y / kTileMultipleFactor, endPosSimCoords.x / kTileMultipleFactor);

    bool bGhost = m_pPerson->IsGhost();
    float simCollisionRadius = DirectControlTweakTool::s_simRadius;

    if (CollisionMap::DoesCollideEnvironment(startPosWorldCoords, endPosWorldCoords, simCollisionRadius, true, bGhost,
                                             m_pSim->m_AC.GetPlayerControl(), stopPos, &m_pSim->m_lastElevationHit))
    {
        endPosWorldCoords = stopPos;
        if (CollisionMap::DoesCollideEnvironment(startPosWorldCoords, endPosWorldCoords, simCollisionRadius, false,
                                                 bGhost, m_pSim->m_AC.GetPlayerControl(), stopPos,
                                                 &m_pSim->m_lastElevationHit))
        {
            endPosWorldCoords = stopPos;
        }
    }

    if (!m_pPerson->IsGhost() &&
        CollisionMap::DoesCollideObject(startPosWorldCoords, endPosWorldCoords, simCollisionRadius, true, stopPos))
    {
        endPosWorldCoords = stopPos;
        if (CollisionMap::DoesCollideEnvironment(startPosWorldCoords, endPosWorldCoords, simCollisionRadius, false,
                                                 bGhost, m_pSim->m_AC.GetPlayerControl(), stopPos,
                                                 &m_pSim->m_lastElevationHit))
        {
            endPosWorldCoords = stopPos;
        }

        if (CollisionMap::DoesCollideObject(startPosWorldCoords, endPosWorldCoords, simCollisionRadius, false, stopPos))
        {
            endPosWorldCoords = stopPos;
        }
    }

    endPosSimCoords.x = kTileMultipleFactor * endPosWorldCoords.y;
    endPosSimCoords.y = kTileMultipleFactor * endPosWorldCoords.x;
}

void SAnimator2::handleFreeMoveWalkRunAnimation()
{
    EVec3 lastPosition;
    EVec2 DirectionVec;
    const AnimRef* SkillId;
    unsigned int uMainTrackAnimID = m_pSim->m_AC.GetTrackAnimId(E_AC_MAIN_TRACK);
    bool scale;
    eWalkRunStyle runWalkStyle = kFreeMoveRunStyle;
    float DeltaTime = _dt * m_TimeMultiplier * m_pauseMultiplier;

    if (m_AnimState == kAnimStateFMWalking)
    {
        runWalkStyle = kFreeMoveWalkStyle;
    }
    else if (m_AnimState == kAnimStateFMRunning && m_lowMotiveWalk != 0)
    {
        SkillId = NULL;
        if (m_lowMotiveWalk == kMotiveEnergy)
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
        }
        else if (m_lowMotiveWalk == kMotiveBladder)
        {
            GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
        }

        if (SkillId != NULL && _animman.GetRef(SkillId->id) != NULL)
        {
            runWalkStyle = kFreeMoveWalkStyle;
        }
    }

    if (runWalkStyle != m_WalkRunStyle)
    {
        m_LastWalkRunStyle = m_WalkRunStyle;
        m_WalkRunStyle = runWalkStyle;
    }

    lastPosition = m_Pos;
    stopIdleOverlay();
    getWalkRunSkillID(SkillId, scale);
    if (SkillId->id != uMainTrackAnimID)
    {
        if (m_pMonitoredTrack != NULL && !(m_pMonitoredTrack->flags & E_AC_STATIC_BLEND_TRACK))
        {
            DetachMonitoredTrack();
        }

        setMovementVelocityFromAnimation();
        EACTrack* pOldTrack = NULL;
        EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_WALK_TRACK, SkillId->id, E_ANIMDEF_BLEND_SMOOTH,
                                                     BlendingTweakTool::kWalkRunBlendTime, &pOldTrack);
        UpdateTrackScale(pTrack, scale);
        SetSkillName(SkillId);

        if (pOldTrack != NULL && (pOldTrack->flags & E_AC_IS_MIRRORED))
        {
            pTrack->flags |= E_AC_IS_MIRRORED;
        }
    }

    float fVelocity = GetMovementVelocityFromStyle(m_WalkRunStyle);
    fVelocity += fVelocity * m_CameraZoomRatio * DirectControlTweakTool::kCameraZoomVelocityFactor;
    fVelocity *= GetTrackScaleVelocityFactor();

    if (m_WalkRunStyle == kFreeMoveWalkStyle)
    {
        m_pSim->m_AC.SetTrackSpeed(E_AC_MAIN_TRACK, m_TimeMultiplier * fVelocity / m_RoutingWalkVelocity);
    }
    else if (m_WalkRunStyle == kFreeMoveRunStyle)
    {
        m_pSim->m_AC.SetTrackSpeed(E_AC_MAIN_TRACK, m_TimeMultiplier * fVelocity / m_RoutingRunVelocity);
    }

    m_MotionBlendingFactor = 0.0f;
    EACTrack* pOutgoingTrack = m_pSim->m_AC.GetFirstOutgoingTrack();
    if (pOutgoingTrack != NULL)
    {
        float fOutgoingVelocity = 0.0f;
        m_MotionBlendingFactor = 1.0f - pOutgoingTrack->intensity;

        if (pOutgoingTrack->flags & E_AC_WALK_TRACK)
        {
            fOutgoingVelocity = GetMovementVelocityFromStyle(m_LastWalkRunStyle);
            fOutgoingVelocity +=
                fOutgoingVelocity * m_CameraZoomRatio * DirectControlTweakTool::kCameraZoomVelocityFactor;
            fOutgoingVelocity *= GetTrackScaleVelocityFactor();
        }

        fVelocity = fOutgoingVelocity + (fVelocity - fOutgoingVelocity) * m_MotionBlendingFactor;
    }

    DirectionVec.x = cosf(-m_Dir);
    DirectionVec.y = sinf(-m_Dir);
    EVec2 tmp(0.0f, 0.0f);
    tmp = DirectionVec * DeltaTime * fVelocity;
    m_Pos.x += tmp.x;
    m_Pos.y += tmp.y;

    m_pPerson->SetDirectControl(true);
    CheckCollision(lastPosition, m_Pos);

    FTilePt tilePos;
    tilePos.x.whole = 0.5f + m_Pos.x;
    tilePos.y.whole = 0.5f + m_Pos.y;
    if (!m_pPerson->CanPlace(tilePos, m_pPerson->GetLevel(), NULL, 0))
    {
        m_Pos = lastPosition;
    }
    else
    {
        m_pPerson->Place(tilePos, m_pPerson->GetLevel(), NULL, 0);
    }

    m_pPerson->SetDirectControl(false);
}

void SAnimator2::handleRunStopAnimation()
{
    bool scale;
    const AnimRef* SkillId;
    if (m_StateFlags & kStateFlagRunStopStarted)
    {
        return;
    }

    bool bIsLeftFoot = getIsLeftFootUp();
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimSwimIdle), SkillId, scale);
    }
    else if (bIsLeftFoot)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimRunStopLeft), SkillId, scale);
    }
    else
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimRunStopRight), SkillId, scale);
    }

    unsigned char endAction = E_ANIMDEF_END_HOLD;
    float blendDuration = BlendingTweakTool::kDefaultBlendTime;
    SetSkillName(SkillId);
    EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, blendDuration, NULL);
    pTrack->animDef.endAction = endAction;
    m_pSim->m_AC.SetTrackPos(pTrack, 0.0f, true);
    m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier * m_pauseMultiplier);
    UpdateTrackScale(pTrack, scale);
    m_StateFlags |= kStateFlagRunStopStarted;
}

void SAnimator2::SetNextStateFromCompletedTurn()
{
    m_LastDir = m_Dir;
    if (m_DesiredAnimState == kAnimStateFMTurning || m_DesiredAnimState == kAnimStateFMIdle)
    {
        UnloadDCOptionalMotionAnims();
        m_AnimState = kAnimStateFMIdle;
    }
    else if (m_DesiredAnimState == kAnimStateFMRunning && (m_pPerson->IsCarryingDCObject() || shouldUseLowMotiveWalk()))
    {
        LoadDCOptionalMotionAnims();
        m_AnimState = kAnimStateFMWalking;
    }
    else if (m_AnimState != m_DesiredAnimState)
    {
        CheckOptionalMotionAnimStatusOnStateChange(m_DesiredAnimState);
        m_AnimState = m_DesiredAnimState;
    }
}

inline void SAnimator2::stopIdleOverlay()
{
    if (m_PendingStateFlags & kPendingStateFlagIdleOverlay)
    {
        bool scale;
        const AnimRef* skillId;
        GetStdAnimRef(m_pPerson, (StdAnimIdx)m_pendingIdleOverlay, skillId, scale);
        if (_animman.GetRef(skillId->id) == NULL)
        {
            _animman.DelRefAsync(skillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRef(skillId->id, EResourceManager::ENABLE_CACHING);
        }

        m_PendingStateFlags &= ~kPendingStateFlagIdleOverlay;
        m_pendingIdleOverlay = kAnimBlank;
        m_StateFlags &= ~kStateFlagIdleOverlayActive;
    }
    else if (m_StateFlags & kStateFlagIdleOverlayActive)
    {
        m_StateFlags &= ~kStateFlagIdleOverlayActive;
        m_pSim->m_AC.SetTrackBlendSmooth(E_AC_IDLE_OVERLAY_TRACK, 0.0f, BlendingTweakTool::kExitIdleOverlayBlend,
                                         kBlendSmoothThreshold);
    }
}

int SAnimator2::selectRandomIdle()
{
    unsigned char desiredAnim = GetLocomotionAnimIndex(kAnimIdleBase);
    int lowMotive = shouldUseLowMotiveIdle();
    bool scale;

    if (lowMotive)
    {
        if (m_pendingLongIdle)
        {
            UnloadPendingLongIdleAnim();
        }
        if (m_lowMotiveIdle && m_lowMotiveIdle != lowMotive)
        {
            UnloadOptionalIdleAnim();
        }

        m_lowMotiveIdle = lowMotive;
        switch (m_lowMotiveIdle)
        {
            case kMotiveEnergy:
                desiredAnim = kAnimMotiveLowEnergyIdle;
                break;
            case kMotiveBladder:
                desiredAnim = kAnimMotiveLowBladderIdle;
                break;
            case kMotiveHunger:
                desiredAnim = kAnimMotiveHungerLowIdle;
                break;
            case kMotiveHygiene:
                desiredAnim = kAnimMotiveHygieneLowIdle;
                break;
            case kMotiveSocial:
                desiredAnim = kAnimMotiveSocialLowTalktoselfIdle;
                break;
            case kMotiveFun:
                desiredAnim = kAnimMotiveFunLowBoredIdle;
                break;
            default:
                desiredAnim = kAnimStandingLoop;
                break;
        }
    }
    else
    {
        UnloadOptionalIdleAnim();
        m_StateFlags &= ~kStateFlagLongIdleStarted;

        bool bExec = IS_TRACK_EXECUTING(E_AC_IS_IDLE_TRACK);
        if (!bExec)
        {
            UnloadPendingLongIdleAnim();
        }
        else
        {
            if (m_pendingLongIdle)
            {
                const AnimRef* SkillId;
                GetStdAnimRef(m_pPerson, (StdAnimIdx)m_pendingLongIdle, SkillId, scale);
                if (_animman.GetRef(SkillId->id))
                {
                    if (m_StateFlags & kStateFlagLongIdleLoading)
                    {
                        _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
                    }

                    desiredAnim = m_pendingLongIdle;
                    m_pendingLongIdle = kAnimBlank;
                    m_IdleCount = 0;
                    m_StateFlags = (m_StateFlags | kStateFlagLongIdleStarted) & ~kStateFlagLongIdleLoading;
                    return desiredAnim;
                }

                if (!(m_StateFlags & kStateFlagLongIdleLoading))
                {
                    _animman.AddRefAsync(SkillId->id);
                    m_StateFlags |= kStateFlagLongIdleLoading;
                }
            }
            else if (m_IdleCount >= MiscTweakTool::kReselectIdleCount - 1)
            {
                m_pendingLongIdle = (unsigned char)rand() % kNumLongIdles;
                if (m_pendingLongIdle == 1 || (m_pendingLongIdle == 0 && m_pPerson->IsMale() &&
                                               (m_pPerson->IsCarrying() || (m_StateFlags & kStateFlagDefaultCarry) ||
                                                m_pAwarenessManager->IsAutoCarryActive())))
                {
                    m_pendingLongIdle = GetLocomotionAnimIndex(kAnimIdleFidget2);
                }
                else if (m_pendingLongIdle == 0)
                {
                    m_pendingLongIdle = GetLocomotionAnimIndex(kAnimIdleFidget1);
                }
                else
                {
                    m_pendingLongIdle = GetLocomotionAnimIndex(kAnimIdleFidget3);
                }

                const AnimRef* SkillId;
                GetStdAnimRef(m_pPerson, (StdAnimIdx)m_pendingLongIdle, SkillId, scale);
                if (_animman.GetRef(SkillId->id) == NULL)
                {
                    _animman.AddRefAsync(SkillId->id);
                    m_StateFlags |= kStateFlagLongIdleLoading;
                }
            }

            m_IdleCount++;
        }
    }

    return desiredAnim;
}

void SAnimator2::handleSkillIdleAnimation()
{
    const AnimRef* skill;
    int desiredAnim;
    m_pSim->DrawSim(true);
    bool scale = false;

    if (m_PendingStateFlags & kPendingStateFlagIdleOverlay)
    {
        selectIdleOverlay();
    }

    if ((m_StateFlags & kStateFlagIdleOverlayActive) && m_pSim->m_AC.IsTrackAnimComplete(E_AC_IDLE_OVERLAY_TRACK))
    {
        stopIdleOverlay();
    }
    else
    {
        selectIdleOverlay();
    }

    if (m_StateFlags & kStateFlagKeepCurrentIdle)
    {
        return;
    }
    if (!(m_StateFlags & kStateFlagLowMotiveIdlePending))
    {
        return;
    }

    switch (m_lowMotiveIdle)
    {
        case kMotiveEnergy:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowEnergyIdle);
            break;
        case kMotiveBladder:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowBladderIdle);
            break;
        case kMotiveHunger:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHungerLowIdle);
            break;
        case kMotiveHygiene:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHygieneLowIdle);
            break;
        case kMotiveSocial:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveSocialLowTalktoselfIdle);
            break;
        case kMotiveFun:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveFunLowBoredIdle);
            break;
        default:
            desiredAnim = GetLocomotionAnimIndex(kAnimStandingLoop);
            break;
    }

    GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, skill, scale);
    SetPendingLowMotiveAnim(skill);
    if (!_animman.GetRef(skill->id))
    {
        return;
    }

    m_StateFlags |= kStateFlagLowMotiveIdlePlayed;
    EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_SKILL_IDLE_TRACK, skill->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
    UpdateTrackScale(pTrack, scale);
    SetSkillName(skill);
    SetIdleAnimPlaybackParameters(pTrack);
    ClearLowMotivePendingAnim();
}

void SAnimator2::SetPendingLowMotiveAnim(const AnimRef*& skill)
{
    if (m_StateFlags & kStateFlagLowMotiveIdlePending)
    {
        if (m_AnimLowMotivePending != 0 && m_AnimLowMotivePending != skill->id)
        {
            ClearLowMotivePendingAnim();
            SetPendingLowMotiveAnim(skill);
        }

        return;
    }

    _animman.AddRefAsync(skill->id);
    m_AnimLowMotivePending = skill->id;
    m_StateFlags |= kStateFlagLowMotiveIdlePending;
}

void SAnimator2::handleIdleAnimation()
{
    bool scale = false;
    int iCurrentIdleState = m_pPerson->GetIdleState();
    m_pSim->DrawSim(true);
    m_StateFlags &= ~kStateFlagIdleOverlaysDisabled;

    if (!m_IdleInitialized || m_IdleState != iCurrentIdleState)
    {
        SetIdleInitialized(true);
    }

    if (m_PendingStateFlags & kPendingStateFlagIdleOverlay)
    {
        selectIdleOverlay();
    }
    else if ((m_StateFlags & kStateFlagIdleOverlayActive) && m_pSim->m_AC.IsTrackAnimComplete(E_AC_IDLE_OVERLAY_TRACK))
    {
        stopIdleOverlay();
    }

    m_IdleState = m_pPerson->GetIdleState();
    bool bIsIdleTrackComplete = m_pSim->m_AC.IsTrackAnimComplete(E_AC_IS_IDLE_TRACK);
    bool bJustSwitchedToImpatient = false;

    if (m_IdleState == cXPerson::kIdleStateImpatient)
    {
        m_ImpatientTiming += _dt;
        if (m_ImpatientTiming > MiscTweakTool::kImpatientWaitTime &&
            m_ImpatientTiming - _dt <= MiscTweakTool::kImpatientWaitTime)
        {
            bJustSwitchedToImpatient = true;
            stopIdleOverlay();
        }
    }

    if (m_StateFlags & kStateFlagLowMotiveIdlePending)
    {
        EACTrack* pTrack;
        int desiredAnim;
        const AnimRef* SkillId;
        EACTrack* pShuffleTrack;

        switch (m_lowMotiveIdle)
        {
            case kMotiveEnergy:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowEnergyIdle);
                break;
            case kMotiveBladder:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowBladderIdle);
                break;
            case kMotiveHunger:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHungerLowIdle);
                break;
            case kMotiveHygiene:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHygieneLowIdle);
                break;
            case kMotiveSocial:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveSocialLowTalktoselfIdle);
                break;
            case kMotiveFun:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveFunLowBoredIdle);
                break;
            default:
                desiredAnim = GetLocomotionAnimIndex(kAnimStandingLoop);
                break;
        }

        GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
        SetPendingLowMotiveAnim(SkillId);
        if (!_animman.GetRef(SkillId->id))
        {
            return;
        }

        m_StateFlags |= kStateFlagLowMotiveIdlePlayed;
        SetSkillName(SkillId);

        bool bExec = IS_TRACK_EXECUTING(E_AC_SHUFFLE_TRACK);
        if (bExec)
        {
            pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT,
                                               BlendingTweakTool::kTurnToIdleBlendTime, &pShuffleTrack);
            UpdateTrackScale(pTrack, scale);
            if (m_pMonitoredTrack)
            {
                DetachMonitoredTrack();
            }
            m_pMonitoredTrack = pShuffleTrack;
        }
        else
        {
            pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
            UpdateTrackScale(pTrack, scale);
        }

        SetIdleAnimPlaybackParameters(pTrack);
        ClearLowMotivePendingAnim();
        return;
    }

    if (!bIsIdleTrackComplete && !bJustSwitchedToImpatient)
    {
        return;
    }

    int desiredAnim = -1;
    switch (m_IdleState)
    {
        case cXPerson::kIdleStateNone:
            break;
        case cXPerson::kIdleStateStanding:
            desiredAnim = selectRandomIdle();
            selectIdleOverlay();
            m_ImpatientTiming = 0.0f;
            break;
        case cXPerson::kIdleStateChairSitting:
            desiredAnim = kAnimSittingLoop;
            m_ImpatientTiming = 0.0f;
            break;
        case cXPerson::kIdleStateGroundSitting:
            desiredAnim = kAnimSittingFloorLoop;
            m_ImpatientTiming = 0.0f;
            break;

        case cXPerson::kIdleStateImpatient:
            if (m_ImpatientTiming > MiscTweakTool::kImpatientWaitTime)
            {
                desiredAnim = kAnimImpatientSocial;
            }
            else if (bIsIdleTrackComplete)
            {
                desiredAnim = selectRandomIdle();
                selectIdleOverlay();
            }
            break;

        case cXPerson::kIdleStateLyingDead:
            desiredAnim = kAnimDead;
            m_ImpatientTiming = 0.0f;
            break;
    }

    if (desiredAnim == -1)
    {
        return;
    }

    EACTrack* pTrack;
    const AnimRef* SkillId;
    EACTrack* pShuffleTrack;

    if (m_lowMotiveIdle)
    {
        LoadOptionalIdleAnim(scale);
        if ((m_StateFlags & kStateFlagLowMotiveIdlePending) && !_animman.GetRef(m_AnimLowMotivePending))
        {
            return;
        }
    }

    GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
    SetSkillName(SkillId);

    bool bExec = IS_TRACK_EXECUTING(E_AC_SHUFFLE_TRACK);
    if (bExec)
    {
        pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT,
                                           BlendingTweakTool::kTurnToIdleBlendTime, &pShuffleTrack);
        UpdateTrackScale(pTrack, scale);
        if (m_pMonitoredTrack)
        {
            DetachMonitoredTrack();
        }
        m_pMonitoredTrack = pShuffleTrack;
    }
    else
    {
        pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
        UpdateTrackScale(pTrack, scale);
    }

    SetIdleAnimPlaybackParameters(pTrack);
    if (m_StateFlags & kStateFlagLowMotiveIdlePending)
    {
        if (m_AnimLowMotivePending == SkillId->id)
        {
            m_StateFlags |= kStateFlagLowMotiveIdlePlayed;
        }
        ClearLowMotivePendingAnim();
    }
}

void SAnimator2::handleImpatientIdleAnimation()
{
    if (m_StateFlags & kStateFlagImpatientIdleStarted)
    {
        return;
    }

    const AnimRef* SkillId;
    bool scale = false;
    GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimImpatientIdle), SkillId, scale);
    if (!SkillId)
    {
        return;
    }

    if (_animman.GetRef(SkillId->id))
    {
        if (m_StateFlags & kStateFlagImpatientIdleLoading)
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }

        EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT,
                                                     BlendingTweakTool::kDefaultBlendTime, NULL);
        UpdateTrackScale(pTrack, scale);
        m_StateFlags = (m_StateFlags | kStateFlagImpatientIdleStarted) & ~kStateFlagImpatientIdleLoading;
        m_pSim->m_AC.SetTrackPos(pTrack, 0.0f, true);
    }
    else if (!(m_StateFlags & kStateFlagImpatientIdleLoading))
    {
        _animman.AddRefAsync(SkillId->id);
        m_StateFlags |= kStateFlagImpatientIdleLoading;
    }

    ClearLowMotivePendingAnim();
}

void SAnimator2::clearImpatientIdleAnimation()
{
    if (!(m_StateFlags & kStateFlagImpatientIdleLoading))
    {
        return;
    }

    const AnimRef* SkillId;
    m_StateFlags &= ~kStateFlagImpatientIdleLoading;
    bool scale = false;
    GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimImpatientIdle), SkillId, scale);
    if (_animman.GetRef(SkillId->id))
    {
        _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
    }
    else
    {
        _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
    }
}

void SAnimator2::LoadSMOptionalMotionAnims()
{
    bool scale = false;
    const AnimRef* SkillId;
    if (m_StateFlags & kStateFlagDCMotionAnimsLoaded)
    {
        UnloadDCOptionalMotionAnims();
    }

    if (m_StateFlags & kStateFlagSMMotionAnimsLoaded)
    {
        return;
    }

    m_lowMotiveWalk = shouldUseLowMotiveWalk();
    if (!m_lowMotiveWalk)
    {
        return;
    }

    m_StateFlags |= kStateFlagSMMotionAnimsLoaded;
    if (m_lowMotiveWalk == kMotiveEnergy)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
        _animman.AddRefAsync(SkillId->id);
    }
    else if (m_lowMotiveWalk == kMotiveBladder)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
        _animman.AddRefAsync(SkillId->id);
    }
}

void SAnimator2::LoadDCOptionalMotionAnims()
{
    bool scale = false;
    const AnimRef* SkillId;
    if (m_StateFlags & kStateFlagSMMotionAnimsLoaded)
    {
        UnloadSMOptionalMotionAnims();
    }

    if (m_StateFlags & kStateFlagDCMotionAnimsLoaded)
    {
        return;
    }

    m_lowMotiveWalk = shouldUseLowMotiveWalk();
    if (!m_lowMotiveWalk)
    {
        return;
    }

    m_StateFlags |= kStateFlagDCMotionAnimsLoaded;
    if (m_lowMotiveWalk == kMotiveEnergy)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
        _animman.AddRefAsync(SkillId->id);
    }
    else if (m_lowMotiveWalk == kMotiveBladder)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
        _animman.AddRefAsync(SkillId->id);
    }
}

const AnimRef* SAnimator2::LoadOptionalIdleAnim(bool& scale)
{
    int desiredAnim;
    const AnimRef* SkillId;
    switch (m_lowMotiveIdle)
    {
        case kMotiveEnergy:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowEnergyIdle);
            break;
        case kMotiveBladder:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowBladderIdle);
            break;
        case kMotiveHunger:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHungerLowIdle);
            break;
        case kMotiveHygiene:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHygieneLowIdle);
            break;
        case kMotiveSocial:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveSocialLowTalktoselfIdle);
            break;
        case kMotiveFun:
            desiredAnim = GetLocomotionAnimIndex(kAnimMotiveFunLowBoredIdle);
            break;
        default:
            return NULL;
    }

    GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
    SetPendingLowMotiveAnim(SkillId);
    return SkillId;
}

void SAnimator2::UnloadPendingLongIdleAnim()
{
    int desiredAnim = -1;
    const AnimRef* SkillId;
    bool scale = false;
    m_IdleCount = 0;

    if (m_StateFlags & kStateFlagLongIdleLoading)
    {
        if (m_pendingLongIdle)
        {
            desiredAnim = m_pendingLongIdle;
        }
        if (desiredAnim == -1)
        {
            return;
        }

        GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
        if (_animman.GetRef(SkillId->id))
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
        }

        m_pendingLongIdle = kAnimBlank;
        m_StateFlags &= ~kStateFlagLongIdleLoading;
    }
    else
    {
        m_pendingLongIdle = kAnimBlank;
    }
}

void SAnimator2::UnloadOptionalIdleAnim()
{
    int desiredAnim = -1;
    const AnimRef* SkillId;
    bool scale = false;

    if (m_StateFlags & kStateFlagLowMotiveIdlePending)
    {
        switch (m_lowMotiveIdle)
        {
            case kMotiveEnergy:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowEnergyIdle);
                break;
            case kMotiveBladder:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveLowBladderIdle);
                break;
            case kMotiveHunger:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHungerLowIdle);
                break;
            case kMotiveHygiene:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveHygieneLowIdle);
                break;
            case kMotiveSocial:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveSocialLowTalktoselfIdle);
                break;
            case kMotiveFun:
                desiredAnim = GetLocomotionAnimIndex(kAnimMotiveFunLowBoredIdle);
                break;
        }

        if (desiredAnim != -1)
        {
            GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, SkillId, scale);
            SetPendingLowMotiveAnim(SkillId);
        }

        if (m_StateFlags & kStateFlagLowMotiveIdlePending)
        {
            ClearLowMotivePendingAnim();
        }
    }

    m_lowMotiveIdle = 0;
}

void SAnimator2::UnloadDCOptionalMotionAnims()
{
    bool scale = false;
    const AnimRef* SkillId;
    if (!(m_StateFlags & kStateFlagDCMotionAnimsLoaded))
    {
        return;
    }

    m_StateFlags &= ~kStateFlagDCMotionAnimsLoaded;
    if (m_lowMotiveWalk == kMotiveEnergy)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
        if (_animman.GetRef(SkillId->id))
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
    }
    else if (m_lowMotiveWalk == kMotiveBladder)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
        if (_animman.GetRef(SkillId->id))
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
    }

    m_lowMotiveWalk = 0;
}

void SAnimator2::UnloadSMOptionalMotionAnims()
{
    bool scale = false;
    const AnimRef* SkillId;
    if (!(m_StateFlags & kStateFlagSMMotionAnimsLoaded))
    {
        return;
    }

    m_StateFlags &= ~kStateFlagSMMotionAnimsLoaded;
    if (m_lowMotiveWalk == kMotiveEnergy)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimWalkLowEnergy), SkillId, scale);
        if (_animman.GetRef(SkillId->id))
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
    }
    else if (m_lowMotiveWalk == kMotiveBladder)
    {
        GetStdAnimRef(m_pPerson, GetLocomotionAnimIndex(kAnimMotiveLowBladderWalk), SkillId, scale);
        if (_animman.GetRef(SkillId->id))
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
        }
    }

    m_lowMotiveWalk = 0;
}

void SAnimator2::CheckOptionalMotionAnimStatusOnStateChange(SAnimator2::eAnimState nextAnimState)
{
    if (nextAnimState >= kAnimStateFMTurning && nextAnimState < kAnimStateAWStartShuffle)
    {
        LoadDCOptionalMotionAnims();
    }
    else
    {
        UnloadDCOptionalMotionAnims();
    }

    if ((m_AnimState == kAnimStateFMIdle || m_AnimState == kAnimStateSMIdle) && nextAnimState != kAnimStateFMIdle)
    {
        UnloadOptionalIdleAnim();
    }
}

void SAnimator2::handleTurnAnimation()
{
    if (!IS_TRACK_EXECUTING(E_AC_SHUFFLE_TRACK))
    {
        m_StateFlags &= ~kStateFlagTurnStarted;
    }

    if (m_StateFlags & kStateFlagTurnStarted)
    {
        return;
    }
    if (m_PortalWalkMode == kPortalWalkContinuing)
    {
        return;
    }
    if (m_PortalWalkMode == kPortalWalkCrossing && m_AnimState == kAnimStateSMEndShuffle)
    {
        return;
    }

    const AnimRef* SkillId;
    bool isMirrored;
    bool scale;
    getTurnSkillID(SkillId, m_ShuffleDir, isMirrored, scale);

    eTrackFlags trkFlag = E_AC_NO_TRACK;
    float blendDuration;
    if (m_AnimState == kAnimStateSMStartShuffle || m_AnimState == kAnimStateAWEndShuffle)
    {
        trkFlag = E_AC_STANDING_START_SHUFFLE_TRACK;
    }
    else if (m_AnimState == kAnimStateSMEndShuffle || m_AnimState == kAnimStateAWStartShuffle)
    {
        trkFlag = E_AC_MOVING_START_SHUFFLE_TRACK;
        if (m_AnimState & kAnimStateSMEndShuffle)
        {
            m_StateFlags |= kStateFlagWalkToTurn;
        }
    }
    else if (IsDirectControlEnabled())
    {
        trkFlag =
            IS_TRACK_EXECUTING(E_AC_WALK_TRACK) ? E_AC_MOVING_START_SHUFFLE_TRACK : E_AC_STANDING_START_SHUFFLE_TRACK;
    }

    if (IS_TRACK_EXECUTING(trkFlag))
    {
        blendDuration = BlendingTweakTool::kTurnToTurnBlendTime;
    }
    else
    {
        blendDuration = BlendingTweakTool::kOtherToTurnBlendTime;
    }

    SetSkillName(SkillId);
    EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(trkFlag, SkillId->id, E_AC_BLEND_DEFAULT, blendDuration, NULL);
    UpdateTrackScale(pTrack, scale);
    if (m_StateFlags & kStateFlagWalkToTurn)
    {
        m_pSim->m_AC.SetTrackCleanup(pTrack, &SAnimator2::TrackCleanup, (unsigned int)this, kTrackCleanupWalkToTurn);
    }

    m_pSim->m_AC.SetTrackPos(pTrack, 0.0f, true);
    if (isMirrored)
    {
        pTrack->flags |= E_AC_IS_MIRRORED;
    }

    pTrack->animDef.endAction = E_ANIMDEF_END_HOLD;
    m_StateFlags |= kStateFlagTurnStarted;

    if (m_AnimState == kAnimStateFMTurning)
    {
        float fVelocityFactor = DirectControlTweakTool::kFreeMoveStandingTurnRate / m_RoutingTurnRate;
        m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier * m_pauseMultiplier * fVelocityFactor);
        return;
    }

    float fVelocityFactor;
    if (m_pPerson->IsPet())
    {
        float turnrate;
        if (!IsSmoothRouteEnabled() && m_FollowMode == kFollowStart)
        {
            turnrate = kPetStandingTurnRate;
        }
        else
        {
            turnrate = kAnimalTurnRate;
        }

        fVelocityFactor = turnrate / m_RoutingTurnRate;
    }
    else if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        float turnrate = kChimpTurnRate;
        fVelocityFactor = turnrate / m_RoutingTurnRate;
        if (m_FollowMode != kFollowStart)
        {
            fVelocityFactor = m_RoutingTurnRate;
        }
    }
    else
    {
        fVelocityFactor = kSimTurnRate / m_RoutingTurnRate;
    }

    m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier * m_pauseMultiplier * fVelocityFactor);
}

static const double kShadowRadiusFactor = 3.0;

#if defined(EA_PLATFORM_PS2)
__attribute__((section(".text.animation")))
#endif
void SAnimator2::positionCharacter(EMat4* mOrient)
{
    int bone;
    if (mOrient == NULL)
    {
        mOrient = &m_Orient;
        EVec3 vTempVec(m_RenderPosX, m_RenderPosY, m_RenderPosZ);
        EVec3 vPos;
        convertAnimationFormatToEngineFormat(vTempVec, vPos);

        mOrient->Id();
        float zRot = GetZRotation();
        float xRot = GetXRotation();
        EQuat rotQ(xRot, 0.0f, zRot);
        rotQ.ToMat4(*mOrient);

        if (_globals.Cheats.m_enableUnevenTerrain && m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
        {
            vPos.z = m_terrain_swim_height;
        }
        (*mOrient)[3] = vPos;
    }

    m_pSim->m_AC.Update(NULL, NULL, EVec3(1.0f));
    if (!m_bMustComputeAnimationThisFrame && _globals._pSelectedSim != m_pPerson)
    {
        bool simVisible = false;
        E3DWindow* pWin = _globals.GetWin();
        EBoundSphere sphere;
        EBoundSphere animsphere;
        GetCurrentSimSphere(sphere);
        GetAnimSimSphere(animsphere);

        if (pWin && m_pSim->m_AC.VisibilityTestNoCompute(animsphere, pWin) != E_VIS_CULLED)
        {
            simVisible = true;
        }
        else if (pWin && m_FollowMode == kFollowMiddle &&
                 m_pSim->m_AC.VisibilityTestNoCompute(sphere, pWin) != E_VIS_CULLED)
        {
            simVisible = true;
        }
        else if (_globals.m_pPiP->IsPipActive())
        {
            pWin = _globals.m_pPiP->GetWin();
            if (pWin && m_pSim->m_AC.VisibilityTestNoCompute(animsphere, pWin) != E_VIS_CULLED)
            {
                simVisible = true;
            }
            else if (pWin && m_FollowMode == kFollowMiddle &&
                     m_pSim->m_AC.VisibilityTestNoCompute(sphere, pWin) != E_VIS_CULLED)
            {
                simVisible = true;
            }
        }

        if (simVisible)
        {
            bool isSimOccluded;
            if (m_FollowMode == kFollowMiddle)
            {
                isSimOccluded = false;
            }
            else
            {
                isSimOccluded = IsSimOccluded(pWin, sphere.vCenter);
            }

            if (!isSimOccluded)
            {
                m_pSim->m_AC.Compute(*mOrient);
            }
            else
            {
                m_pSim->m_AC.IgnoreComputeThisFrame();
            }
        }
        else
        {
            m_pSim->m_AC.IgnoreComputeThisFrame();
        }
    }
    else
    {
        m_pSim->m_AC.Compute(*mOrient);
        m_bMustComputeAnimationThisFrame = false;
    }

    m_pSim->m_AC.CalcVisibilitySphere(*mOrient, m_pSim->m_instanceData.m_boundSphere);
    m_pSim->SetBounds(EBound3(m_pSim->m_instanceData.m_boundSphere));

    EIStaticModel* shadow = m_pSim->GetShadow();
    if (shadow && !m_pPerson->IsInvisible())
    {
        EBoundSphere shadowSphere(m_pSim->m_instanceData.m_boundSphere);
        shadowSphere.radius *= kShadowRadiusFactor;
        EBound3 shadowBound(shadowSphere);
        shadowBound.vMin.z = 0.0f;
        shadowBound.vMax.z = 1.0f;
        shadow->SetBounds(shadowBound);
    }

    m_pSim->SetOrient(*mOrient);
    EMat4 TempMat;

    bone = GetBoneIndex(kRightHandBoneID);
    if (bone >= 0)
    {
        m_pSim->m_AC.CalcNodeOrient(bone, TempMat);
        m_CarryPos = (EVec3&)TempMat[3];
    }

    bone = GetBoneIndex(kHeadBoneID);
    if (bone >= 0)
    {
        m_pSim->m_AC.CalcNodeOrient(bone, m_mHeadOrient);
        m_HeadPos = (EVec3&)m_mHeadOrient[3];
    }

    bone = GetBoneIndex(kPelvisBoneID);
    if (bone >= 0)
    {
        m_pSim->m_AC.CalcNodeOrient(bone, TempMat);
        m_PelvisPos = (EVec3&)TempMat[3];
    }

    if (m_AnimState == kAnimStateSMStartShuffle || m_AnimState == kAnimStateSMEndShuffle)
    {
        float rotDir = 0.0f;
        bone = m_pSim->m_AC.m_RootRotBone;
        EVec3 zAxis(0.0f, 0.0f, 1.0f);

        if (bone >= 0 || m_pPerson->IsChimp() || m_pPerson->IsBoar() ||
            m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
        {
            m_pSim->m_AC.CalcNodeOrient(bone, TempMat);
            rotDir = TempMat.ExtractAxisRotation(zAxis);
        }

        UpdateSimDirection(rotDir);
    }

    TempMat[3][0] = TempMat[3][1] = TempMat[3][2] = 0.0f;
    m_CarryDir.x = 0.0f;
    m_CarryDir.y = 0.0f;
    m_CarryDir.z = 1.0f;
    m_CarryDir = m_CarryDir * TempMat;
    m_CarryDir.z = 0.0f;
    m_CarryDir.Normalize();
}

void SAnimator2::UpdateSimDirection(float fDir)
{
    if (m_locomotion_state != SANIMATOR2_LOCOMOTION_WATER)
    {
        return;
    }

    m_Dir = fDir;
    while (m_Dir > PI)
    {
        m_Dir -= TWO_PI;
    }
    while (m_Dir <= -PI)
    {
        m_Dir += TWO_PI;
    }
}

void SAnimator2::GetBonePosAndDirForParticle(unsigned int bone, EMat4& mat) { m_pSim->m_AC.CalcNodeOrient(bone, mat); }

void SAnimator2::AttachParticleEffect(unsigned int bone, unsigned int effectId, int effectTypeAndFlags)
{
    if (!effectId)
    {
        return;
    }

    ParticleTree* pTree = NULL;
    RBIteratorPtrType* rbi = m_activeParticles.Find(bone, &pTree);
    if (rbi)
    {
        return;
    }

    AnimParticleData data;
    data.m_boneId = bone;
    data.m_effectId = effectId;
    data.m_effectTypeAndFlags = effectTypeAndFlags;
    data.m_effectTypeAndFlags |=
        (m_pPerson->IsSelected() || m_pPerson->IsInSocialMode()) ? AttachmentNode::kSendEmitterPosToForeground : 0;

    procBoneParticleEvt(&data, anim::kParticleContinualOn);
}

void SAnimator2::DetachParticleEffect(unsigned int bone, unsigned int effectId, int effectTypeAndFlags)
{
    if (!effectId)
    {
        return;
    }

    AnimParticleData data;
    data.m_boneId = bone;
    data.m_effectId = effectId;
    data.m_effectTypeAndFlags = effectTypeAndFlags;
    data.m_effectTypeAndFlags |=
        (m_pPerson->IsSelected() || m_pPerson->IsInSocialMode()) ? AttachmentNode::kSendEmitterPosToForeground : 0;

    procBoneParticleEvt(&data, anim::kParticleContinualOff);
}

bool SAnimator2::StartParticleEffectFromEdithPrimitive(unsigned int, unsigned int) { return false; }

void SAnimator2::convertAnimationFormatToEngineFormat(const EVec3& in, EVec3& out)
{
    out.x = in.y / kTileMultipleFactor;
    out.y = in.x / kTileMultipleFactor;
    out.z = in.z / kTileMultipleFactor;
}

EVec3 SAnimator2::GetEngineFormatPos()
{
    EVec3 vWorldPos;
    EVec3 vEnginePos;
    vWorldPos = m_Pos;
    convertAnimationFormatToEngineFormat(vWorldPos, vEnginePos);
    return vEnginePos;
}

void SAnimator2::processEvents(const AnimRef& anim,
                               int iStartTime,
                               int interval,
                               bool bBackward,
                               bool bUseRelationshipList)
{
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(anim.id);
    int size = 0;
    int delay;
    const TArray<EAnimNote, TArrayERAnimAllocator>* notes = NULL;
    if (pAnim)
    {
        size = pAnim->m_notes.GetSize();
        notes = &pAnim->m_notes;
    }

    if (bUseRelationshipList == true)
    {
        m_StateFlags |= kStateFlagRelationshipEvents;
    }
    else
    {
        m_StateFlags &= ~kStateFlagRelationshipEvents;
    }

    if (!bBackward)
    {
        for (int i = 0; i < size; i++)
        {
            delay = 0;
            if ((*notes)[i].m_kind == anim::kSound)
            {
                delay = cSoundPlayer::kPreLoadTimeMS;
            }

            int modTime = (*notes)[i].m_time - delay;
            int negTime = 0;
            if (modTime < 0)
            {
                negTime = modTime;
                modTime = 0;
            }

            if (modTime >= iStartTime && (interval < 0 || modTime < iStartTime + interval))
            {
                eventHandler((*notes)[i], i, negTime);
            }
        }
    }
    else
    {
        int i;
        int duration = 0;
        if (pAnim)
        {
            duration = pAnim->m_duration;
        }

        int rStartTime = duration - iStartTime;
        for (i = size - 1; i >= 0; i--)
        {
            delay = 0;
            if ((*notes)[i].m_kind == anim::kSound)
            {
                delay = cSoundPlayer::kPreLoadTimeMS;
            }

            int modTime = (*notes)[i].m_time - delay;
            int negTime = 0;
            if (modTime < 0)
            {
                negTime = modTime;
                modTime = 0;
            }

            if (modTime <= rStartTime && (interval < 0 || modTime > rStartTime - interval))
            {
                eventHandler((*notes)[i], i, negTime);
            }
        }
    }
}

void SAnimator2::PlayBySource(const char* eventID, short sourceID, int preLoadMod)
{ GetSoundPlayer()->PlayBySource(eventID, sourceID, preLoadMod, false); }

void SAnimator2::eventHandler(const EAnimNote& event, int, int preLoadMod)
{
    int number = 0;
    ERQuickdata* pObjectData = GetObjectFolder()->GetObjectsDatabase();
    switch (event.m_kind)
    {
        case anim::kAnchor:
            break;
        case anim::kFootstep:
            footstepEvent((const char*)event.m_value);
            break;
        case anim::kSound:
            PlayBySource((const char*)event.m_value, m_pPerson->GetID(), preLoadMod);
            break;
        case anim::kXEvt:
            number = AtoI((const char*)event.m_value);
            m_eventQueue.push_back(number);
            break;

        case anim::kRumble:
        {
            const ERQTable<RumbleDataElement>* pTable;
            const RumbleDataElement* rumble;
            pObjectData->GetTable<RumbleDataElement>("RumbleDataElement", &pTable);
            pObjectData->GetRow<RumbleDataElement>(pTable, (const char*)event.m_value, &rumble);
            if (rumble)
            {
                playRumble(rumble);
            }
            break;
        }

        case anim::kSplash:
        {
            cXObject* pXob = m_pPerson->GetCurrentAction().GetStackObject();
            E_ASSERT(pXob->GetISimInstance());
            break;
        }

        case anim::kParticle:
        case anim::kParticleContinual:
        case anim::kParticleContinualOn:
        case anim::kParticleContinualOff:
        {
            REffectsAttachment* pParticleInfo = g_effectsAttachmentMan.AddRef((const char*)event.m_value, NULL, 0);
            if (pParticleInfo)
            {
                if (pParticleInfo->m_attachmentNodes.size())
                {
                    _handleParticleEvent(pParticleInfo, (anim::PropKind)event.m_kind);
                }
                pParticleInfo->DelRef();
            }
            break;
        }

        case anim::kFrameEffectsMotionBlur:
            HandleEffectNote(m_pPerson, event, anim::kFrameEffectsMotionBlur);
            break;
        case anim::kFrameEffectsBloom:
            HandleEffectNote(m_pPerson, event, anim::kFrameEffectsBloom);
            break;
        case anim::kFrameEffectsDepthOfField:
            HandleEffectNote(m_pPerson, event, anim::kFrameEffectsDepthOfField);
            break;
        case anim::kIKLeftHand:
        case anim::kIKRightHand:
        case anim::kIKLeftFoot:
        case anim::kIKRightFoot:
            HandleIKEvent(event);
            break;
    }
}

void SAnimator2::PreloadEvents(const AnimRef* animId)
{
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(animId->id);
    const TArray<EAnimNote, TArrayERAnimAllocator>* notes = NULL;
    int size = 0;
    if (pAnim)
    {
        size = pAnim->m_notes.GetSize();
        notes = &pAnim->m_notes;
    }

    for (int i = 0; i < size; i++)
    {
        switch ((*notes)[i].m_kind)
        {
            case anim::kParticle:
            case anim::kParticleContinual:
            case anim::kParticleContinualOn:
            {
                REffectsAttachment* pParticleInfo =
                    g_effectsAttachmentMan.AddRef((const char*)(*notes)[i].m_value, NULL, 0);
                if (pParticleInfo)
                {
                    PreloadBoneParticleEvent(pParticleInfo);
                    pParticleInfo->DelRef();
                }
                break;
            }

            case anim::kAnchor:
            case anim::kFootstep:
            case anim::kInterruptable:
            case anim::kLeftHand:
            case anim::kRightHand:
            case anim::kSound:
            case anim::kXEvt:
            case anim::kRumble:
            case anim::kShadowEvt:
            case anim::kSplash:
            case anim::kParticleContinualOff:
            case anim::kIKLeftHand:
            case anim::kIKRightHand:
            case anim::kIKLeftFoot:
            case anim::kIKRightFoot:
                break;
            default:
                break;
        }
    }
}

void SAnimator2::PreloadBoneParticleEvent(const REffectsAttachment* particle)
{
    int nEmitters = particle->m_attachmentNodes.size();
    for (int i = 0; i < nEmitters; i++)
    {
        const AttachmentNode& node = particle->m_attachmentNodes[i];
        if (node.effectId)
        {
            g_effectsEmitterMan.PreloadResource(node.effectId);
        }
    }
}

void SAnimator2::_handleParticleEvent(const REffectsAttachment* particle, anim::PropKind kind)
{
    int nEmitters = particle->m_attachmentNodes.size();
    for (int i = 0; i < nEmitters; i++)
    {
        const AttachmentNode& node = particle->m_attachmentNodes[i];
        if (!node.effectId || node.GetBoneId() < 0)
        {
            continue;
        }

        AnimParticleData data;
        data.m_boneId = node.GetBoneId();
        data.m_effectId = node.effectId;
        data.m_effectTypeAndFlags = node.effectAttachmentTypeAndFlags;
        data.m_effectTypeAndFlags |=
            (m_pPerson->IsSelected() || m_pPerson->IsInSocialMode()) ? AttachmentNode::kSendEmitterPosToForeground : 0;

        procBoneParticleEvt(&data, kind);
    }
}

void SAnimator2::procBoneParticleEvt(const AnimParticleData* pParticleData, anim::PropKind kind)
{
    if (!pParticleData)
    {
        return;
    }

    bool bShouldContinueOnSkillStart = kind > anim::kParticle;
    unsigned int type = pParticleData->m_effectId;
    unsigned int bone = pParticleData->m_boneId;

    ParticleTreeMap* pBPTree;
    if (m_StateFlags & kStateFlagRelationshipEvents)
    {
        pBPTree = &m_activeRelationshipParticles;
    }
    else
    {
        pBPTree = &m_activeParticles;
    }

    ParticleTree* pTree = NULL;
    RBIteratorPtrType* rbi = pBPTree->Find(bone, &pTree);
    if (!rbi)
    {
        if (kind == anim::kParticleContinualOff)
        {
            return;
        }

        pTree = new ParticleTree();
        pBPTree->Insert(bone, pTree, false);

        EBoneParticle* pNew = new EBoneParticle(m_pPerson, pParticleData, bShouldContinueOnSkillStart);
        pNew->m_effectClientParams.m_bForegroundEffect = m_pPerson->IsSelected() || m_pPerson->IsInSocialMode();
        pTree->Insert(type, pNew, false);
        return;
    }

    EBoneParticle* pEffect = NULL;
    RBIteratorPtrType* ioldEffect = pTree->Find(type, &pEffect);
    if (ioldEffect)
    {
        if (kind != anim::kParticleContinualOn)
        {
            pTree->Remove(ioldEffect);
            pEffect->SetStopImmediate(false);
            SAFE_DELETE(pEffect);
        }
        else
        {
            pEffect->RestartEffect();
        }
    }
    else if (kind != anim::kParticleContinualOff)
    {
        EBoneParticle* pNew = new EBoneParticle(m_pPerson, pParticleData, bShouldContinueOnSkillStart);
        pNew->m_effectClientParams.m_bForegroundEffect = m_pPerson->IsSelected() || m_pPerson->IsInSocialMode();
        pTree->Insert(type, pNew, false);
    }
}

void SAnimator2::cleanupParticlesDelayed(ParticleTreeMap* pActiveParticleTree)
{
    for (RBIteratorPtrType* i = pActiveParticleTree->Head(); i; i = ERedBlackTree::Next(i))
    {
        ParticleTree* pTree = ParticleTreeMap::GetValue(i);
        for (RBIteratorPtrType* j = pTree->Head(); j; j = ERedBlackTree::Next(j))
        {
            EBoneParticle* pValue = ParticleTree::GetValue(j);
            E_ASSERT(pValue);

            pValue->SetStopImmediate(false);
        }
    }

    cleanupParticles(pActiveParticleTree);
}

void SAnimator2::cleanupParticlesImmediate(ParticleTreeMap* pActiveParticleTree)
{
    for (RBIteratorPtrType* i = pActiveParticleTree->Head(); i; i = ERedBlackTree::Next(i))
    {
        ParticleTree* pTree = ParticleTreeMap::GetValue(i);
        for (RBIteratorPtrType* j = pTree->Head(); j; j = ERedBlackTree::Next(j))
        {
            EBoneParticle* pValue = ParticleTree::GetValue(j);
            pValue->SetStopImmediate(true);
            pValue->SetShouldContinueOnSkillStart(false);
        }
    }

    cleanupParticles(pActiveParticleTree);
}

void SAnimator2::cleanupParticles(ParticleTreeMap* pActiveParticleTree)
{
    RBIteratorPtrType* i = pActiveParticleTree->Head();
    bool bShouldDeleteManagerTree = true;
    while (i)
    {
        ParticleTree* pTree = ParticleTreeMap::GetValue(i);
        bool bShouldDeleteTree = true;
        for (RBIteratorPtrType* j = pTree->Head(); j; j = ERedBlackTree::Next(j))
        {
            EBoneParticle* pValue = ParticleTree::GetValue(j);
            if (pValue->GetShouldContinueOnSkillStart())
            {
                bShouldDeleteTree = false;
                bShouldDeleteManagerTree = false;
            }
        }

        if (bShouldDeleteTree)
        {
            pTree->DeleteAll();
        }

        i = ERedBlackTree::Next(i);
    }

    if (bShouldDeleteManagerTree)
    {
        pActiveParticleTree->DeleteAll();
    }
}

void SAnimator2::cleanupAllParticles()
{
    cleanupParticlesImmediate(&m_activeParticles);
    cleanupParticlesImmediate(&m_activeRelationshipParticles);
}

void SAnimator2::playRumble(const RumbleDataElement* pRumble)
{
    int ControlNum = -1;
    EGlobal* Globals = GetEORGlobals();
    if (Globals->_pSelectedSim && Globals->_pSelectedSim->GetESimPerson() == m_pSim)
    {
        ControlNum = _pCtrlMan->GetPlayerControllerIndex();
    }

    if (ControlNum == -1)
    {
        return;
    }
    if (!_globals.m_pOptionsRecon->m_bRumble)
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    static float rumbleEndTime;
    static float nextRumbleStartTime;

    QTimer timer;
    float realTime = timer.RealTime();
    if (pRumble->Duration > 0.001f && (realTime < rumbleEndTime || realTime > nextRumbleStartTime))
    {
        if (realTime > nextRumbleStartTime)
        {
            rumbleEndTime = 2.0f + realTime;
            nextRumbleStartTime = 5.0f + realTime;
        }

        float Intensity = pRumble->LargeMotorSpeed / 255.0f;
        float duration = pRumble->Duration;
        Globals->m_pVibrate->VibrateAll(ControlNum, Intensity, Intensity, duration, duration);
    }
#else
    if (pRumble->Duration > 0.001f)
    {
        Globals->m_pVibrate->VibrateAll(ControlNum, pRumble->SmallMotorOn, pRumble->LargeMotorSpeed / 255.0f,
                                        pRumble->Duration, pRumble->Duration);
    }
#endif
}

void SAnimator2::footstepEvent(const char* anim_event) { playFootprint(anim_event); }

bool SAnimator2::startSkill(const AnimRef* skill,
                            bool bBackwards,
                            unsigned int skillType,
                            bool scale,
                            float animPosOverride,
                            bool mirrored)
{
    EACTrack* pTrack;
    ERAnim* pAnim;
    if (m_pSim->m_AC.m_pTracks == NULL)
    {
        return false;
    }

    m_StateFlags |= kStateFlagCleanupParticles;
    if (m_bSpecialAnimOverride == true && m_SpecialOverrideAnimId == skill->id)
    {
        pAnim = _animman.AddRef(skill->id, NULL, 0);
    }
    else
    {
        pAnim = (ERAnim*)_animman.GetRef(skill->id);
    }

    int duration = 0;
    if (pAnim)
    {
        duration = pAnim->m_duration;
        E_ASSERT(pAnim->m_notes.GetSize());
    }

    if (m_skillName)
    {
        MakeSureAllAnimEventsAreDone(m_skillName, m_iAnimDuration);
    }

    bool useAnimPosOverride = true;
    m_skillName = skill;
    float animPosF = 0.0f;
    if (m_bSpecialAnimOverride == true && m_SpecialOverrideAnimId == skill->id)
    {
        if (duration != 0)
        {
            animPosF = (float)m_iAnimDuration / (float)duration;
            animPosF = ECLAMP(animPosF, 0.0f, 1.0f);
            useAnimPosOverride = false;
        }

        _animman.DelRef(skill->id, EResourceManager::ENABLE_CACHING);
    }
    else
    {
        m_iAnimDuration = 0;
        m_fAnimInterval = 0.0f;
    }

    m_bSpecialAnimOverride = false;
    m_SpecialOverrideAnimId = 0;
    m_CurrentAnimationId = skill->id;

    bool bBlend = IS_TRACK_EXECUTING(E_AC_IS_IDLE_TRACK);
    if (bBlend)
    {
        pTrack = m_pSim->m_AC.SetTrackAnim((eTrackFlags)skillType, skill->id, E_AC_BLEND_DEFAULT,
                                           BlendingTweakTool::kIdleToSkillBlendTime, NULL);
    }
    else
    {
        pTrack = m_pSim->m_AC.SetTrackAnim((eTrackFlags)skillType, skill->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
    }

    if (mirrored)
    {
        pTrack->flags |= E_AC_IS_MIRRORED;
    }
    UpdateTrackScale(pTrack, scale);

    if (useAnimPosOverride && pTrack && pTrack->pRAnim.Ptr())
    {
        float durationInSeconds = (float)pTrack->pRAnim->m_duration / 1000.0f;
        animPosF = 0.0f;
        animPosF = (GetAnimController().m_globalSpeed * animPosOverride) / durationInSeconds;
        animPosF = ECLAMP(animPosF, 0.0f, 1.0f);
    }

    if (bBackwards == true)
    {
        m_pSim->m_AC.SetTrackSpeed(pTrack, -m_TimeMultiplier);
        m_pSim->m_AC.SetTrackPos(pTrack, 1.0f, true);
        m_StateFlags |= kStateFlagSkillBackwards;
        m_pSim->m_AC.GetExecutingTrack()->flags |= E_AC_BACKWARDS_TRACK;
    }
    else
    {
        m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier);
        m_pSim->m_AC.SetTrackPos(pTrack, animPosF, true);
        m_StateFlags &= ~kStateFlagSkillBackwards;
    }

    if (useAnimPosOverride && animPosOverride != 0.0f)
    {
        int interval = 1000.0f * (GetAnimController().m_globalSpeed * animPosOverride);
        processEvents(*m_skillName, 0, interval, (m_StateFlags & kStateFlagSkillBackwards) != 0, false);
        m_iAnimDuration = interval;
    }

    ClearLowMotivePendingAnim();
    m_Dir = getPersonDirection();
    return true;
}

inline bool SAnimator2::ShouldEndSkillTrack()
{
    bool bRetVal = false;
    if (m_pSim->m_AC.IsTrackAnimComplete(E_AC_IS_SKILL_TRACK))
    {
        bRetVal = true;
    }
    else if ((m_StateFlags & kStateFlagPlayerControl) && IS_TRACK_EXECUTING(E_AC_SKILL_IDLE_TRACK))
    {
        if (m_pPerson->CountActions(false) > 0)
        {
            bRetVal = true;
        }
    }
    return bRetVal;
}

bool SAnimator2::MakeSureAllAnimEventsAreDone(const AnimRef* animId, int& iStartTime)
{
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(animId->id);
    int duration = 0;
    if (pAnim)
    {
        duration = pAnim->m_duration;
    }

    if (m_iAnimDuration <= duration)
    {
        processEvents(*animId, iStartTime, -1, (m_StateFlags & kStateFlagSkillBackwards) != 0, false);
        iStartTime = duration + 1;
    }

    return m_eventQueue.size() == 0;
}

bool SAnimator2::isAnimationDone()
{
    bool result = m_skillName != NULL;
    if (result)
    {
        if (ShouldEndSkillTrack())
        {
            m_CurrentAnimationId = 0;
        }
        else
        {
            result = false;
        }
    }

    return result;
}

void SAnimator2::stopCurAnim(bool bResetEventCount)
{
    if (m_skillName)
    {
        MakeSureAllAnimEventsAreDone(m_skillName, m_iAnimDuration);
    }

    if (bResetEventCount)
    {
        m_iAnimDuration = 0;
        m_fAnimInterval = 0.0f;
    }

    m_skillName = NULL;
    m_StateFlags &= ~kStateFlagSkillBackwards;
    m_eventQueue.erase(m_eventQueue.begin(), m_eventQueue.end());
}

void SAnimator2::setPersonDirection(float dir)
{
    dir = -dir;
    dir += PI / 8.0f;
    dir /= PI / 4.0f;
    dir = floorf(dir);

    int TempDir = dir;
    TempDir += 2;
    while (TempDir < 0)
    {
        TempDir += kTileDirectionCount;
    }

    TempDir = TempDir % kTileDirectionCount;
    m_pPerson->SetData(cXObject::kObjDataDirection, TempDir);
}

inline void SAnimator2::stopCarry()
{
    ObjectModule* module = GetObjectModule();
    const AnimRef* skill;
    bool scale;

    if (m_carryObjectID != 0)
    {
        cXObject* pObj = module->GetObjectFromID(m_carryObjectID);
        if (pObj && pObj->GetISimInstance())
        {
            pObj->GetISimInstance()->ShouldInterestFade(true);
        }

        m_carryObjectID = 0;
    }

    if (m_PendingStateFlags & kPendingStateFlagCarry)
    {
        GetStdAnimRef(m_pPerson, kAnimRightArmCarry, skill, scale);
        if (!_animman.GetRef(skill->id))
        {
            _animman.DelRefAsync(skill->id, EResourceManager::ENABLE_CACHING);
        }
        else
        {
            _animman.DelRef(skill->id, EResourceManager::ENABLE_CACHING);
        }

        m_PendingStateFlags &= ~kPendingStateFlagCarry;
    }
    else
    {
        if (m_StateFlags & kStateFlagCarrySuspended)
        {
            m_pSim->m_AC.SetTrackIntensity(E_AC_CARRY_TRACK, 0.0f);
        }
        else
        {
            m_pSim->m_AC.SetTrackBlendSmooth(E_AC_CARRY_TRACK, 0.0f, BlendingTweakTool::kCarryBlendTime,
                                             kBlendSmoothThreshold);
        }

        clearSuspendedCarry();
        m_StateFlags &= ~kStateFlagDefaultCarry;
    }
}

void SAnimator2::updateCarryAnimation()
{
    if ((m_StateFlags & kStateFlagCarrySuspended) && m_pSim->m_AC.GetTrackIntensity(E_AC_CARRY_TRACK) == s_minIntensity)
    {
        m_pSim->m_AC.SuspendTrack(E_AC_CARRY_TRACK);
    }

    if (!(m_StateFlags & kStateFlagDefaultCarry))
    {
        return;
    }

    if (((m_StateFlags & kStateFlagPlayerControl) ? true : false) && !(m_StateFlags & kStateFlagCustomCarry) &&
        m_pPerson->IsCarryingDCObject())
    {
        unsigned int animID = 0;
        short obj_group = m_pPerson->GetObjectFromID(m_pPerson->GetObjectSlot(0)->GetObjectID())->GetDef()->objectGroup;
        switch (obj_group)
        {
            case kObjGroupFireExtinguisher:
                animID = kAnimation_a_carry_rarm_fire_extinguisher_dc;
                break;
            case kObjGroupMetalDetector:
                animID = kAnimation_a2o_metal_detector_carry;
                break;
            case kObjGroupVacuumCleaner:
                animID = 0;
                break;
        }

        if (animID != 0)
        {
            m_pSim->m_AC.SetTrackAnim(E_AC_CARRY_TRACK, animID, E_ANIMDEF_BLEND_NONE, -1.0f, NULL);
        }

        m_StateFlags |= kStateFlagCustomCarry;
    }

    if (!m_pPerson->IsCarrying())
    {
        stopCarry();
    }
}

void SAnimator2::updateRenderModels()
{
    if (m_pPerson->GetServiceNPC() != NULL)
    {
        return;
    }
    if (m_pPerson->GetSimDescription() == NULL)
    {
        return;
    }

    signed short currentOutfit = m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit);
    if (m_LastCostume == currentOutfit)
    {
        return;
    }

    if (m_pSim != NULL && m_pSim->m_SkinChangeStage != ESim::kSIM_SKINCHANGE_STATE_NONE)
    {
        return;
    }

    if (m_pSim != NULL && m_pSim->HasQueuedOperation())
    {
        return;
    }

    bool bCostumeChanged;
    switch (currentOutfit)
    {
        case SAnimator::kOutfitNormal:
            bCostumeChanged = wearNormal();
            break;
        case SAnimator::kOutfitJob:
            bCostumeChanged = setJobModel();
            break;
        case SAnimator::kOutfitNaked:
        case SAnimator::kOutfitSwimSuit:
        case SAnimator::kOutfitFormal:
        case SAnimator::kOutfitSleep:
        case SAnimator::kOutfitWorkout:
        case SAnimator::kOutfitSciFiJumpsuit:
        case SAnimator::kOutfitYeti:
        case SAnimator::kOutfitPanda:
        case SAnimator::kOutfitRobot:
            bCostumeChanged = setNewModel(GetCostumeName((SAnimator::OutfitS2C)currentOutfit), false, true);
            break;
        default:
            bCostumeChanged = wearNormal();
            break;
    }

    if (bCostumeChanged)
    {
        m_LastCostume = currentOutfit;
    }
}

bool SAnimator2::setJobModel() { return wearNormal(); }

bool SAnimator2::wearNormal()
{
    CasSimDescription& currentSimDesc = *m_pSim->m_pPerson->GetSimDescription();
    if (m_pNonCostumedSimDesc != NULL)
    {
        currentSimDesc.CopyFrom(*m_pNonCostumedSimDesc);
        currentSimDesc.Verify();
        SAFE_DELETE(m_pNonCostumedSimDesc);
    }

    m_pSim->UpdateSimModel();
    return true;
}

bool SAnimator2::setNewModel(const char* rowname, bool, bool)
{
    if (m_pSim->m_pPerson->GetSimDescription() == NULL)
    {
        return false;
    }

    bool bHad;
    CasSimDescription& personSimDesc = *m_pSim->m_pPerson->GetSimDescription();
    bHad = m_pNonCostumedSimDesc != NULL;
    if (!bHad)
    {
        m_pNonCostumedSimDesc = new CasSimDescription(false);
        m_pNonCostumedSimDesc->CopyFrom(personSimDesc);
    }

    if (!personSimDesc.ChangeToCostume(rowname))
    {
        if (!bHad)
        {
            SAFE_DELETE(m_pNonCostumedSimDesc);
        }
        return false;
    }

    m_pSim->UpdateSimModel();
    return true;
}

const char* SAnimator2::GetCostumeName(SAnimator::OutfitS2C outfit)
{
    switch (outfit)
    {
        case SAnimator::kOutfitNaked:
            return "naked";

        case SAnimator::kOutfitSwimSuit:
        {
            int nRandom = rand() % 3;
            switch (nRandom)
            {
                case 0:
                    return "swimsuit";
                case 1:
                    return "swimsuit2";
                case 2:
                    return "swimsuit3";
            }
            break;
        }

        case SAnimator::kOutfitFormal:
            return "marriage";
        case SAnimator::kOutfitSleep:
            return "PJ";
        case SAnimator::kOutfitWorkout:
            return "workout";
        case SAnimator::kOutfitSciFiJumpsuit:
            return "sci_fi_jumpsuit";
        case SAnimator::kOutfitYeti:
            return "yeti";
        case SAnimator::kOutfitPanda:
            return "panda";
        case SAnimator::kOutfitRobot:
            return "robot";
    }
    return NULL;
}

bool SAnimator2::removeCostume() { return true; }

void SAnimator2::GetCarryHandPosAndDir(EVec3& Pos, EVec3& Dir, EMat4& posDirMat, unsigned int slotId)
{
    Pos = m_CarryPos;
    Dir = m_CarryDir;
    if (slotId == 0)
    {
        m_pSim->m_AC.CalcNodeOrient(GetBoneIndex(kRightHandBoneID), posDirMat);
    }
    else
    {
        m_pSim->m_AC.CalcNodeOrient(GetBoneIndex(kLeftHandBoneID), posDirMat);
    }
}

void SAnimator2::GetBonePos(SAnimator::BoneIdx bone, EVec3& pos)
{
    switch (bone)
    {
        case SAnimator::kPelvisBoneID:
            pos = m_PelvisPos;
            break;
        case SAnimator::kHeadBoneID:
            pos = m_HeadPos;
            break;
        case SAnimator::kRightHandBoneID:
            pos = m_CarryPos;
            break;
    }
}

bool SAnimator2::PropsHaveAlpha()
{
    bool bl = false;
    for (int i = 0; i < (int)m_PropItemArray.size(); i++)
    {
        if (m_PropItemArray[i]->m_model)
        {
            bl |= m_PropItemArray[i]->m_model->m_hasAlphaShaders;
        }
    }
    return bl;
}

void SAnimator2::DrawProps(ERC* prc, bool InWindow, EShader*)
{
    if (m_pSim->HasQueuedOperation())
    {
        return;
    }

    for (int i = 0; i < (int)m_PropItemArray.size(); i++)
    {
        if (m_PropItemArray[i]->m_model == NULL)
        {
            m_PropItemArray[i]->m_model = (ERModel*)_modelman.GetRef(m_PropItemArray[i]->Id);
        }

        if ((!InWindow || m_PropItemArray[i]->DrawInWindow) && m_PropItemArray[i]->m_model)
        {
            m_PropItemArray[i]->m_model->Draw(prc);
        }
    }
}

void SAnimator2::DrawPropsShadow(ERC* prc)
{
    if (m_pSim->HasQueuedOperation())
    {
        return;
    }

    for (int i = 0; i < (int)m_PropItemArray.size(); i++)
    {
        if (m_PropItemArray[i]->m_model == NULL)
        {
            m_PropItemArray[i]->m_model = (ERModel*)_modelman.GetRef(m_PropItemArray[i]->Id);
        }

        if (m_PropItemArray[i]->DrawInWindow && m_PropItemArray[i]->m_model)
        {
            m_PropItemArray[i]->m_model->DrawAsShadow(prc);
        }
    }
}

void SAnimator2::removeAllProps()
{
    for (int i = 0; i < (int)m_PropItemArray.size(); i++)
    {
        _modelman.DelRefAsync(m_PropItemArray[i]->Id, EResourceManager::ENABLE_CACHING);
        delete m_PropItemArray[i];
    }
    m_PropItemArray.erase(m_PropItemArray.begin(), m_PropItemArray.end());
}

void SAnimator2::updateCensor()
{
    int censorship = m_pPerson->GetPersonData(cXPerson::kPersonDataCensorship);
    int size = m_pSim->m_AC.GetNodeCount();
    if (size < kMinCensorNodeCount)
    {
        return;
    }

    m_DrawCensor = false;
    m_pSim->m_bSimIsHidden = false;

    if (censorship & cXPerson::kCensorFlagCurtain)
    {
        m_DrawCensor = true;
    }
    if (censorship & cXPerson::kCensorFlagPelvis)
    {
        m_DrawCensor = true;
    }
    if (censorship & cXPerson::kCensorFlagChest)
    {
        m_DrawCensor = true;
    }
    if (censorship & cXPerson::kCensorFlagLap)
    {
        m_DrawCensor = true;
    }
    if (censorship & cXPerson::kCensorFlagRightHand)
    {
        m_DrawCensor = true;
    }
    if (censorship & cXPerson::kCensorFlagLeftHand)
    {
        m_DrawCensor = true;
    }

    if (censorship != 0)
    {
        m_pSim->m_shouldFrontPlaneFade = eFrontPlaneFadeInstant;
    }
    else
    {
        m_pSim->m_shouldFrontPlaneFade = eFrontPlaneFadeSmooth;
    }
}

void SAnimator2::SetIdleInitialized(bool bInitialized)
{
    m_IdleInitialized = bInitialized;
    m_Dir = getPersonDirection();
}

void SAnimator2::UpdateAnimationValidity()
{
    bool shouldUpdate = true;
    if (m_pSim->m_AC.GetExecutingTrack() == NULL)
    {
        shouldUpdate = false;
    }
    m_pSim->m_AC.SetUpdateMatrixesAtAll(shouldUpdate);
}

cXObject* SAnimator2::GetAwareOfObject() { return m_pAwarenessManager->GetAwareOfObject(); }

bool SAnimator2::SetAwareOfObject(cXObject* obj) { return m_pAwarenessManager->SetAwareOfObject(obj); }

bool SAnimator2::SetAwareOfObjectKilled(cXObject* obj) { return m_pAwarenessManager->SetAwareOfObjectKilled(obj); }

bool SAnimator2::ClearAwareOfObject(cXObject* obj) { return m_pAwarenessManager->ClearAwareOfObject(obj); }

void SAnimator2::setAwarenessFollowStart(float deltaDir)
{
    m_FollowMode = kAwarenessFollowStart;
    m_StateFlags &= ~(kStateFollowMask | kStateFlagFollowDone);
    m_pSim->m_AC.BlendAllOutgoingTracks(0.0f, 0.1f, true);
    m_pMonitoredTrack = NULL;

    m_fDesiredFacing = deltaDir + m_Dir;
    while (m_fDesiredFacing < -PI)
    {
        m_fDesiredFacing += TWO_PI;
    }
    while (m_fDesiredFacing > PI)
    {
        m_fDesiredFacing -= TWO_PI;
    }
}

inline void SAnimator2::setAwarenessFollowEnd()
{
    m_FollowMode = kAwarenessFollowEnd;
    m_StateFlags &= ~kStateFollowMask;
    m_LastSpeed = 0.0f;
    if (m_FollowState != kFollowDestListState)
    {
        m_fDesiredFacing = m_Dir;
    }
    else
    {
        m_fDesiredFacing = getDesiredDir();
    }
}

inline void SAnimator2::setAwarenessFollowMiddle()
{
    m_FollowMode = kAwarenessFollowMiddle;
    stopIdleOverlay();
    m_StateFlags &= ~kStateFollowMask;
}

inline void SAnimator2::exitAwarenessFollow()
{
    m_LastSpeed = 0.0f;
    m_StateFlags &= ~kStateFollowMask;
    m_fDesiredFacing = kNoDesiredFacing;
    if (m_FollowState == kFollowDestListState)
    {
        setFollowMiddle();
        determineWalkRunStyle(0.0f);
    }
    else
    {
        m_FollowMode = kFollowModeNone;
        StartDefaultIdle();
    }
}

int SAnimator2::shouldUseLowMotiveIdle()
{
    float motiveValue;
    if (m_pPerson->IsCarryingDCObject())
    {
        return 0;
    }
    if (m_StateFlags & kStateFlagLowMotiveIdlePlayed)
    {
        return 0;
    }
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        return 0;
    }
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return 0;
    }

    float lowMotiveThreshold = MiscTweakTool::kLowMotiveValue;
    int motive = kMotiveEnergy;
    motiveValue = m_pPerson->GetMotive(kMotiveEnergy);

    if (m_pPerson->GetMotive(kMotiveBladder) < motiveValue)
    {
        motive = kMotiveBladder;
        motiveValue = m_pPerson->GetMotive(kMotiveBladder);
    }

    if (m_pPerson->GetMotive(kMotiveHunger) < motiveValue)
    {
        motive = kMotiveHunger;
        motiveValue = m_pPerson->GetMotive(kMotiveHunger);
    }

    if (m_pPerson->GetMotive(kMotiveHygiene) < motiveValue)
    {
        motive = kMotiveHygiene;
        motiveValue = m_pPerson->GetMotive(kMotiveHygiene);
    }

    if (m_pPerson->GetMotive(kMotiveSocial) < motiveValue)
    {
        motive = kMotiveSocial;
        motiveValue = m_pPerson->GetMotive(kMotiveSocial);
    }

    if (m_pPerson->GetMotive(kMotiveFun) < motiveValue)
    {
        motive = kMotiveFun;
        motiveValue = m_pPerson->GetMotive(kMotiveFun);
    }

    if (motiveValue >= lowMotiveThreshold)
    {
        motive = 0;
    }
    return motive;
}

int SAnimator2::shouldUseLowMotiveWalk()
{
    if (m_pPerson->IsCarryingDCObject())
    {
        return 0;
    }
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        return 0;
    }
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return 0;
    }

    float lowMotiveThreshold = MiscTweakTool::kLowMotiveValue;
    int retVal = kMotiveEnergy;
    float motiveValue = m_pPerson->GetMotive(kMotiveEnergy);
    if (m_pPerson->GetMotive(kMotiveBladder) <= motiveValue)
    {
        motiveValue = m_pPerson->GetMotive(kMotiveBladder);
        retVal = kMotiveBladder;
    }

    if (motiveValue >= lowMotiveThreshold)
    {
        retVal = 0;
    }
    return retVal;
}

bool SAnimator2::IsSimulatorControlled()
{
    bool bRetVal = true;
    if ((m_StateFlags & kStateFlagPlayerControl) && !IsRouting() && !m_pPerson->IsInSocialMode() &&
        !m_pPerson->IsInMotiveFailure() && !m_pPerson->GetCurrentInteractionStackObject() &&
        m_pSim->m_AC.IsTrackAnimComplete(E_AC_SKILL_TRACK))
    {
        bRetVal = false;
    }
    return bRetVal;
}

void SAnimator2::SetPlayerControl(bool isPlayerControlled)
{
    if (isPlayerControlled == true)
    {
        m_StateFlags |= kStateFlagPlayerControl;
    }
    else
    {
        m_StateFlags &= ~kStateFlagPlayerControl;
    }

    m_pSim->m_AC.SetPlayerControl(isPlayerControlled);
    m_pAwarenessManager->SetPlayerControl(isPlayerControlled);
}

void SAnimator2::SetAwarenessPauseMultiplier(float pauseMultiplier)
{ m_pAwarenessManager->SetPauseMultiplier(pauseMultiplier); }

inline SAnimator2::eWalkRunStyle SAnimator2::StartAutoRun(float fRouteDistance)
{
    m_autoRunSet = m_pAwarenessManager->AwarenessAutoRunCheck(fRouteDistance);
    if (m_autoRunSet == true)
    {
        m_pPerson->SetData(cXObject::kObjDataWalkRunStyle, kRunningStyle);
        return kRunningStyle;
    }
    return kWalkingStyle;
}

bool SAnimator2::UpdateFollowTarget(cXObject* pTarget, ESim* pTargetSim)
{
    FindGoodLocationParams params;
    FTilePt targetTile(pTarget->GetLocation());
    targetTile.CenterOnTile();
    params.SetStartLocation(targetTile, pTarget->GetLevel());
    params.SetStayInRoom(false);
    params.SetPreferEmptyTiles(false);
    m_bNoDirectRouteAvailable = !m_pPerson->FindGoodLocation(params, &targetTile);
    if (m_bNoDirectRouteAvailable)
    {
        return false;
    }

    m_RoutingInteraction.SetAvailable(true);
    m_RoutingInteraction.SetDebugOverride(true);

    EVec3 targetPos;
    pTargetSim->GetShadow()->GetPos(targetPos);
    if (targetTile != m_LastTileOfTargetSim || targetPos != m_LastPosOfTargetSim)
    {
        m_pPathFindingGoalObject = pTarget;
        m_LastTileOfTargetSim = targetTile;
        m_LastPosOfTargetSim = targetPos;
        m_bFollowingNewRoute = true;
        return true;
    }

    return false;
}

void SAnimator2::StartFollowingDCSim(cXObject* pTarget, ESim* pTargetSim, const RoutingSlot& slot)
{
    m_bFollowingDCSim = true;
    m_pPathFindingGoalObject = pTarget;
    m_LastTileOfTargetSim = pTarget->GetLocation();
    m_LastTileOfTargetSim.CenterOnTile();
    pTargetSim->GetShadow()->GetPos(m_LastPosOfTargetSim);
    m_CurrentRoutingSlot = slot;
    m_bNoDirectRouteAvailable = false;
    m_bFollowingNewRoute = false;
    m_bWaitingForNewRoute = false;
    m_bTerminateCurrentRoute = false;
}

TreeReturnCode SAnimator2::UpdateFollowRoute(cXObject* pTarget, ESim* pTargetSim)
{
    if (UpdateFollowTarget(pTarget, pTargetSim))
    {
        m_CurrentStackElem.fPrimState = cXPerson::RoutingState_ReRoute;
    }
    else if (m_bNoDirectRouteAvailable)
    {
        return kFalseComplete;
    }

    return m_pPerson->GotoRoutingSlot(pTarget, &m_CurrentRoutingSlot, m_CurrentStackElem.fPrimState);
}

void SAnimator2::StopFollowingDCSim()
{
    m_bFollowingDCSim = false;
    m_pPathFindingGoalObject = NULL;
    m_bNoDirectRouteAvailable = false;
    m_bFollowingNewRoute = false;
    m_bWaitingForNewRoute = false;
    m_bTerminateCurrentRoute = false;
    CleanupGoHereObject();
}

bool SAnimator2::CreateGoHereObject(cXObject* pTarget)
{
    short objectID = 0;
    ObjSelector* destSel = GetObjectFolder()->GetSelectorByGUID(kGUID_destination_gohereandshow);
    if (destSel)
    {
        objectID = GetObjectModule()->MakeNewOutOfWorldObject(destSel, NULL);
    }

    if (objectID == 0)
    {
        return false;
    }

    cXObject* pGoHereObject = GetObjectModule()->GetObjectFromID(objectID);
    if (!pGoHereObject)
    {
        return false;
    }

    pGoHereObject->Place(pTarget->GetLocation(), pTarget->GetLevel(), NULL, 0);
    m_GoHereObject = pGoHereObject;
    return true;
}

void SAnimator2::CleanupGoHereObject()
{
    if (m_GoHereObject == NULL)
    {
        return;
    }

    short id = m_GoHereObject->GetID();
    m_GoHereObject = NULL;
    GetObjectModule()->KillObject(id);
}

EAnimController& SAnimator2::GetAnimController() const { return m_pSim->m_AC; }

bool SAnimator2::PendingAnimationLoaded(TreeReturnCode& result, const AnimateNewParam* param)
{
    if (m_AnimPending != 0)
    {
        if (!_animman.GetRef(m_AnimPending))
        {
            E_ASSERT(param->GetPreloadOnly());
            result = kEngaged;
            return false;
        }

        _animman.DelRef(m_AnimPending, EResourceManager::ENABLE_CACHING);
        m_AnimPending = 0;
        m_pendingCount -= 1;
    }

    return true;
}

TreeReturnCode SAnimator2::PreloadOnly(bool& shouldReturn,
                                       const AnimateNewParam* param,
                                       const AnimRef*& skill,
                                       StackElem* elem)
{
    bool scale;
    shouldReturn = false;
    TreeReturnCode result = kError;
    if (param->GetPreloadOnly())
    {
        if (resolveSkillForPrimitive(elem, param, skill, scale) == kError)
        {
            shouldReturn = true;
            return kTrueComplete;
        }

        PreloadEvents(skill);
        result = _animman.PreloadResource(skill->id) ? kTrueComplete : kFalseComplete;
        shouldReturn = true;
    }

    return result;
}

TreeReturnCode SAnimator2::BackgroundBehavior(const AnimateNewParam* param, short animID, const AnimRef*& skill)
{
    bool scale = false;
    if (animID == 0)
    {
        if (m_pSim->m_AC.IsTrackValid(E_AC_IDLE_TRACK))
        {
            SetIdleInitialized(false);
        }

        UpdateAnimationValidity();
        return kTrueComplete;
    }

    if (m_pSim->m_AC.IsTrackAnimComplete(E_AC_MAIN_TRACK))
    {
        int desiredAnim = selectRandomIdle();
        GetStdAnimRef(m_pPerson, (StdAnimIdx)desiredAnim, skill, scale);

        if (!m_lowMotiveIdle)
        {
            TreeReturnCode code = loadSkillAnim(skill);
            if (code != kTrueComplete)
            {
                UpdateAnimationValidity();
                return code;
            }
        }
        else
        {
            skill = LoadOptionalIdleAnim(scale);
            if (m_StateFlags & kStateFlagLowMotiveIdlePending)
            {
                UpdateAnimationValidity();
                return kEngaged;
            }
        }

        SetSkillName(skill);
        EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_IDLE_TRACK, skill->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
        UpdateTrackScale(pTrack, scale);
        SetIdleAnimPlaybackParameters(pTrack);
    }

    UpdateAnimationValidity();
    return kTrueComplete;
}

TreeReturnCode SAnimator2::FXAnimationBehavior(const AnimateNewParam* param,
                                               short eventNumber,
                                               const AnimRef*& skill,
                                               StackElem* elem)
{
    bool scale = false;
    if (eventNumber == 0)
    {
        if (m_pSim->m_AC.IsTrackValid(E_AC_FX_TRACK))
        {
            m_pSim->m_AC.SetTrackIntensity(E_AC_FX_TRACK, 0.0f);
            m_StateFlags |= kStateFlagCleanupRelationshipParticles;
        }

        if (m_FXSkillName)
        {
            MakeSureAllAnimEventsAreDone(m_FXSkillName, m_iFXAnimDuration);
        }

        m_FXSkillName = NULL;
        UpdateAnimationValidity();
        return kTrueComplete;
    }

    TreeReturnCode code = resolveSkillForPrimitive(elem, param, skill, scale);
    if (code == kTrueComplete)
    {
        code = loadSkillAnim(skill);
    }
    if (code != kTrueComplete)
    {
        UpdateAnimationValidity();
        return code;
    }

    if (m_FXSkillName)
    {
        m_StateFlags |= kStateFlagCleanupRelationshipParticles;
        MakeSureAllAnimEventsAreDone(m_FXSkillName, m_iFXAnimDuration);
    }

    EACTrack* pTrack = m_pSim->m_AC.SetTrackAnim(E_AC_FX_TRACK, skill->id, E_ANIMDEF_BLEND_NONE, -1.0f, NULL);
    UpdateTrackScale(pTrack, scale);
    m_pSim->m_AC.SetTrackIntensity(pTrack, 1.0f, true);
    SetFXNodeArrayBlendFactor(pTrack);

    bool bBackwards = param->GetBackwards();
    if (bBackwards == true)
    {
        m_StateFlags |= kStateFlagFXBackwards;
        m_pSim->m_AC.SetTrackSpeed(pTrack, -m_TimeMultiplier);
        m_pSim->m_AC.SetTrackPos(pTrack, 1.0f, true);
        m_pSim->m_AC.GetExecutingTrack()->flags |= E_AC_BACKWARDS_TRACK;
    }
    else
    {
        m_StateFlags &= ~kStateFlagFXBackwards;
        m_pSim->m_AC.SetTrackSpeed(pTrack, m_TimeMultiplier);
    }

    m_FXSkillName = skill;
    m_iFXAnimDuration = 0;
    UpdateAnimationValidity();
    return kTrueComplete;
}

TreeReturnCode SAnimator2::CarryBehavior(const AnimateNewParam* param,
                                         short animID,
                                         const AnimRef*& skill,
                                         StackElem* elem)
{ return kTrueComplete; }

TreeReturnCode SAnimator2::TurnOffAnim()
{
    m_bAnimatePrimitiveEntered = false;
    stopCurAnim(true);
    m_pPerson->SetPersonData(cXPerson::kPersonDataUnknown3, 0);
    clearSuspendedCarry();
    UpdateAnimationValidity();
    return kTrueComplete;
}

TreeReturnCode SAnimator2::ProcessDequeueEvent(const AnimateNewParam* param, int eventNumber, StackElem* elem)
{
    if (param->GetUseLocalForEvents())
    {
        int local = param->localNumForEvent;
        PERSON_ERROR_IF(elem->fNumLocalVars <= local, kTreeErrorBadParam);

        elem->GetLocals()[local] = eventNumber;
    }
    else
    {
        PERSON_ERROR_IF(elem->fNumParams == 0, kTreeErrorBadParam);

        elem->GetParams()[0] = eventNumber;
    }

    UpdateAnimationValidity();
    return kFalseComplete;
}

TreeReturnCode SAnimator2::ProcessNoDequeueEvent(const AnimateNewParam* param, int eventNumber, StackElem* elem)
{
    if (isAnimationDone())
    {
        if (m_iAnimatePrimitiveEventCount < 0)
        {
            if (param->GetBackwards())
            {
                eventNumber = -m_iAnimatePrimitiveEventCount - 1;
            }
            else
            {
                eventNumber = m_iAnimatePrimitiveEventCount;
            }

            if (param->GetUseLocalForEvents())
            {
                int local = param->localNumForEvent;
                PERSON_ERROR_IF(elem->fNumLocalVars <= local, kTreeErrorBadParam);

                elem->GetLocals()[local] = eventNumber;
            }
            else
            {
                PERSON_ERROR_IF(elem->fNumParams == 0, kTreeErrorBadParam);

                elem->GetParams()[0] = eventNumber;
            }

            m_iAnimatePrimitiveEventCount++;
            UpdateAnimationValidity();
            return kFalseComplete;
        }

        m_bAnimatePrimitiveEntered = false;
        clearSuspendedCarry();
        m_pPerson->SetPersonData(cXPerson::kPersonDataUnknown3, 0);
        UpdateAnimationValidity();
        return kTrueComplete;
    }

    UpdateAnimationValidity();
    return kEngaged;
}

bool SAnimator2::ProcessAnimatePrimitiveNotEntered(TreeReturnCode& result,
                                                   const AnimateNewParam* param,
                                                   const AnimRef*& skill,
                                                   StackElem* elem,
                                                   bool overrideCarry,
                                                   bool mirrored)
{
    bool scale = false;
    TreeReturnCode code;
    if (!m_bAnimatePrimitiveEntered)
    {
        int behavior = param->GetBehavior();
        if (behavior == kAnimateBehaviorAlgorithmicIdle)
        {
            code = SelectAlgorithmicIdle(skill, scale);
        }
        else
        {
            code = resolveSkillForPrimitive(elem, param, skill, scale);
            if (code == kTrueComplete)
            {
                code = loadSkillAnim(skill);
            }
        }
        if (code != kTrueComplete)
        {
            result = code;
            UpdateAnimationValidity();
            return true;
        }

        float animPosOverride = 0.0f;
        if (param->syncObj)
        {
            code = m_pPerson->SyncObjectIsReady(param->syncObj, &animPosOverride);
            if (code != kTrueComplete)
            {
                result = code;
                UpdateAnimationValidity();
                return true;
            }
        }

        bool bResetEventCount = true;
        if (m_bSpecialAnimOverride == true && m_SpecialOverrideAnimId == skill->id)
        {
            bResetEventCount = false;
        }

        stopCurAnim(bResetEventCount);
        if (behavior == kAnimateBehaviorAlgorithmicIdle)
        {
            m_StateFlags &= ~kStateFlagKeepCurrentIdle;
            if (!startSkill(skill, param->GetBackwards() != 0, E_AC_SKILL_IDLE_TRACK, scale, animPosOverride, mirrored))
            {
                result = kEngaged;
                return true;
            }

            selectIdleOverlay();
        }
        else if (!startSkill(skill, param->GetBackwards() != 0, E_AC_SKILL_TRACK, scale, animPosOverride, mirrored))
        {
            result = kEngaged;
            return true;
        }

        ProcessOverrideCarry(overrideCarry);
        m_bAnimatePrimitiveEntered = true;
        if (bResetEventCount)
        {
            m_iAnimatePrimitiveEventCount = 0;
        }
    }

    return false;
}

void SAnimator2::ProcessOverrideCarry(bool carry)
{
    if (!carry)
    {
        return;
    }

    m_StateFlags |= kStateFlagCarrySuspended;
    float blendTime = 0.0f;
    if (m_pSim->m_AC.m_numOutgoingTracks)
    {
        blendTime = m_pSim->m_AC.m_pTracks[m_pSim->m_AC.m_outgoingOrder[0]].blendDuration;
        blendTime *= 2.0f;
    }

    m_pSim->m_AC.SetTrackBlendSmooth(E_AC_CARRY_TRACK, s_minIntensity, blendTime, kBlendSmoothThreshold);
}

inline void SAnimator2::UpdateTrackScale(EACTrack* track, bool scale)
{
    if (!scale)
    {
        return;
    }
    m_pSim->m_AC.SetTrackScale(track, MiscTweakTool::kTrackScale);
}

void SAnimator2::TrackCleanup(unsigned int userParam, unsigned int flags)
{
    SAnimator2* pAnimator = (SAnimator2*)userParam;
    if (flags & kTrackCleanupWalkToTurn)
    {
        pAnimator->WalkToTurnTrackEnd();
    }
}

void SAnimator2::WalkToTurnTrackEnd() { m_StateFlags &= ~kStateFlagWalkToTurn; }

float SAnimator2::GetZRotation()
{
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_LAND)
    {
        return m_Dir;
    }

    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        if (m_AnimState == kAnimStateSMStartShuffle || m_AnimState == kAnimStateSMEndShuffle ||
            m_AnimState == kAnimStateFMTurning)
        {
            if (GetAnimController().ExecutingFlags() & E_AC_SHUFFLE_TRACK)
            {
                float trackFrames = GetAnimController().GetTrackFrame(E_AC_SHUFFLE_TRACK);
                return m_LastDir + kAnimFrameDuration * m_DirCompensation * trackFrames;
            }

            m_StateFlags &= ~kStateFlagTurnStarted;
            return m_LastDir;
        }

        if ((m_StateFlags & kStateFlagWalkRunFadeIn) || (m_StateFlags & kStateFlagWalkToTurn))
        {
            float blendinfactor = 0.0f;
            float lastDir = m_LastDir;
            if (m_StateFlags & kStateFlagWalkToTurn)
            {
                if (m_pMonitoredTrack && (m_pMonitoredTrack->flags & E_AC_SHUFFLE_TRACK))
                {
                    blendinfactor = 1.0f - m_pMonitoredTrack->intensity;
                    lastDir += (m_DirCompensation * m_pMonitoredTrack->pos) / m_pMonitoredTrack->animDef.fps;
                }
            }
            else
            {
                blendinfactor = m_MotionBlendingFactor;
            }

            float difference = lastDir - m_Dir;
            difference = EABS(difference);

            float rot;
            if (difference > PI)
            {
                if (lastDir < 0.0f)
                {
                    rot = lastDir * (1.0f - blendinfactor) + (-kFullTurn + m_Dir) * blendinfactor;
                }
                else
                {
                    rot = lastDir * (1.0f - blendinfactor) + (kFullTurn + m_Dir) * blendinfactor;
                }
            }
            else
            {
                rot = lastDir * (1.0f - blendinfactor) + m_Dir * blendinfactor;
            }

            while (rot < -PI)
            {
                rot += kFullTurn;
            }
            while (rot > PI)
            {
                rot -= kFullTurn;
            }

            return rot;
        }

        return m_Dir;
    }

    return m_Dir;
}

bool SAnimator2::IsSmoothRouteEnabled()
{
    if (m_StateFlags & kStateFlagSmoothRouteDisabled)
    {
        return false;
    }

    if (m_WalkRunStyle == kImmediateRunStyle)
    {
        DisableSmoothRoute();
        return false;
    }

    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        DisableSmoothRoute();
        return false;
    }

    return true;
}

void SAnimator2::DisableSmoothRoute()
{
    m_StateFlags = (m_StateFlags | kStateFlagSmoothRouteDisabled) & ~kStateFlagWalkRunStyleChanged;
    m_pSim->m_AC.SetTrackIntensity(E_AC_MOVE_CURVE_TRACK, s_minIntensity);

    if (m_pMonitoredTrack)
    {
        if (m_pMonitoredTrack->flags & E_AC_WALK_TRACK)
        {
            switch (m_WalkRunStyle)
            {
                case kWalkingStyle:
                    m_LastSpeed = GetMovementVelocityFromStyle(kWalkingStyle);
                    UpdateWalkRunMonitoredTrack(1.0f);
                    break;
                case kRunningStyle:
                case kImmediateRunStyle:
                    m_LastSpeed = GetMovementVelocityFromStyle(kRunningStyle);
                    UpdateWalkRunMonitoredTrack(0.0f);
                    break;
            }
        }

        m_pMonitoredTrack = NULL;
    }

    eWalkRunStyle style = (eWalkRunStyle)m_pPerson->GetData(cXObject::kObjDataWalkRunStyle);
    if (m_WalkRunStyle != style)
    {
        m_WalkRunStyle = style;
        m_StateFlags &= ~kStateFlagMotionStarted;
    }
}

void SAnimator2::EnableSmoothRoute() { m_StateFlags &= ~kStateFlagSmoothRouteDisabled; }

EInstance* SAnimator2::FindClosestWall(const EVec3& ray_dir, float& dist, E3DWindow* pWin, float distSq)
{
    EVec3 cam_pos(pWin->m_lookPos);
    ERLevel* level = _globals._pCurHouse->GetRLevel();
    int num_instances = level->GetNumInstances();
    EInstance* closest_instance = NULL;
    float nearest_distance = FLT_MAX;
    dist = FLT_MAX;

    if (ShouldUpdateWallArray())
    {
        s_wallPartArray.clear();
        for (int i = 0; i < num_instances; i++)
        {
            EInstance* instance = level->GetInstance(i);
            if (instance->IsWall() && !instance->IsShadow() && !((EIWallPart*)instance)->IsWindow() &&
                !((EIWallPart*)instance)->IsDiagonal())
            {
                s_wallPartArray.push_back((EIWallPart*)instance);
            }
        }

        s_bwallArrayDirty = false;
    }

    int num_walls = s_wallPartArray.size();
    for (int i = 0; i < num_walls; i++)
    {
        EIWallPart* pWall = s_wallPartArray[i];
        EBound3 mBound(pWall->GetBounds());
        if (!((mBound.vMin - cam_pos).MagSq() < distSq) && !((mBound.vMax - cam_pos).MagSq() < distSq))
        {
            continue;
        }

        float hit_dist = FLT_MAX;
        EVec3 hit_pos;
        EVec3 bbox_max(mBound.vMax);
        EVec3 bbox_min(mBound.vMin);
        EBound3 new_bound(bbox_min, bbox_max);
        bool obj_hit = RayPicker::IntersectRayAABB(cam_pos, ray_dir, new_bound, hit_dist, hit_pos);

        float near_plane = 0.0f;
        if (obj_hit && hit_dist < nearest_distance && near_plane != hit_dist && hit_dist > near_plane &&
            !pWall->IsHidden() && pWall->IsOpaque())
        {
            nearest_distance = hit_dist;
            closest_instance = pWall;
            dist = nearest_distance;
        }
    }

    return closest_instance;
}

void SAnimator2::GetCurrentSimSphere(EBoundSphere& sphere)
{
    EVec3 curSimPos = (1.0f / kFracsPerTile) * m_Pos;
    float tmp = curSimPos[0];
    curSimPos[0] = curSimPos[1];
    curSimPos[1] = tmp;
    sphere.vCenter = curSimPos;
    sphere.radius = kSimSphereRadius;
}

void SAnimator2::GetAnimSimSphere(EBoundSphere& sphere)
{
    sphere = m_PelvisPos;
    sphere.radius = kSimSphereRadius;
}

bool SAnimator2::IsSimOccluded(E3DWindow* pWin, EVec3& simPos)
{
    simPos[2] = 2.0f;
    EVec3 delta = simPos - pWin->GetLookPos();
    float dist = delta.Mag();
    EVec3 rayDir(delta);
    rayDir.Normalize();
    float wallDist;
    FindClosestWall(rayDir, wallDist, pWin, delta.MagSq());
    if (1.0f + wallDist > dist)
    {
        return false;
    }
    return true;
}

void SAnimator2::InitStaticAnimationElements()
{
    s_bwallArrayDirty = true;
    s_wallPartArray.reserve(192);
}

void SAnimator2::DeallocateStaticAnimationElements() { FREE_VECTOR(EIWallPart*, s_wallPartArray); }

void SAnimator2::UpdateLocomotionState(SAnimator2::eLocomotionState state)
{
    if (m_locomotion_state == state)
    {
        return;
    }

    UnloadDCOptionalMotionAnims();
    UnloadOptionalIdleAnim();
    UnloadPendingLongIdleAnim();
    m_locomotion_state = state;

    if (IS_TRACK_EXECUTING(E_AC_WALK_TRACK))
    {
        m_StateFlags &= ~kStateFlagMotionStarted;
    }
}

StdAnimIdx SAnimator2::GetLocomotionAnimIndex(StdAnimIdx idx)
{
    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_LAND)
    {
        return idx;
    }

    if (m_locomotion_state == SANIMATOR2_LOCOMOTION_WATER)
    {
        switch (idx)
        {
            case kAnimStandingTurn22halfCW:
                return kAnimSwimTurnInPlace22halfCW;
            case kAnimStandingTurn45CW:
            case kAnimStandToWalkTurn45CW:
                return kAnimSwimTurnInPlace45CW;
            case kAnimStandingTurn90CW:
            case kAnimStandToWalkTurn90CW:
                return kAnimSwimTurnInPlace90CW;
            case kAnimStandingTurn135CW:
            case kAnimStandToWalkTurn135CW:
                return kAnimSwimTurnInPlace135CW;
            case kAnimStandingTurn180CW:
            case kAnimStandToWalkTurn180CW:
                return kAnimSwimTurnInPlace180CW;
            case kAnimRunStopLeft:
                return kAnimSwimTread2Idle;
            case kAnimRunStopRight:
                return kAnimSwimTread2Idle;
            case kAnimWalkLowEnergy:
            case kAnimWalkingLoop:
            case kAnimMotiveLowBladderWalk:
                return kAnimSwimTread;
            case kAnimRunningLoop:
                return kAnimSwimFreeStyle;
            case kAnimMotiveLowBladderIdle:
            case kAnimMotiveLowEnergyIdle:
            case kAnimMotiveFunLowBoredIdle:
            case kAnimMotiveHungerLowIdle:
            case kAnimMotiveHygieneLowIdle:
            case kAnimMotiveSocialLowTalktoselfIdle:
            case kAnimImpatientIdle:
            case kAnimIdleFidget1:
            case kAnimIdleFidget2:
            case kAnimIdleFidget3:
            case kAnimIdleBase:
                return kAnimSwimIdle;
            default:
                return kAnimSwimIdle;
        }
    }

    return idx;
}

void SAnimator2::HandleIKEvent(const EAnimNote& event)
{
    const char* strOne = "1";
    bool bTurnOn = event.m_value.Compare(strOne) == 0;

    IKData* pIKData = NULL;
    switch (event.m_kind)
    {
        case anim::kIKLeftHand:
            pIKData = GetIKData(kIKLeftHandBone);
            break;
        case anim::kIKLeftFoot:
            pIKData = GetIKData(kIKLeftFootBone);
            break;
        case anim::kIKRightHand:
            pIKData = GetIKData(kIKRightHandBone);
            break;
        case anim::kIKRightFoot:
            pIKData = GetIKData(kIKRightFootBone);
            break;
    }

    pIKData->SetEnableIK(bTurnOn);
}

float SAnimator2::GetLowestRaycastElevation()
{
    float minOffset = 30.0f;
    for (unsigned int i = 0; i < kRaycastTotal; i++)
    {
        if (m_raycast_elevation[i] < minOffset)
        {
            minOffset = m_raycast_elevation[i];
        }
    }
    return minOffset;
}

float SAnimator2::GetIKLeftRightDelta()
{
    float retVal = m_raycast_elevation[kRaycast_Left] - m_raycast_elevation[kRaycast_Right];
    return EABS(retVal);
}

float SAnimator2::GetIKFrontBackDelta()
{
    float retVal = m_raycast_elevation[kRaycast_Front] - m_raycast_elevation[kRaycast_Back];
    return EABS(retVal);
}

bool SAnimator2::IsFrontBackLower()
{
    float minOffset = 30.0f;
    eRaycastLocation lowestLoc = kRaycast_Front;
    for (unsigned int i = 0; i < kRaycastTotal; i++)
    {
        if (m_raycast_elevation[i] < minOffset)
        {
            minOffset = m_raycast_elevation[i];
            lowestLoc = (eRaycastLocation)i;
        }
    }

    switch (lowestLoc)
    {
        case kRaycast_Front:
        case kRaycast_Back:
            return true;
        case kRaycast_Left:
        case kRaycast_Right:
            return false;
        default:
            return false;
    }
}

float SAnimator2::GetSocialModeDelta()
{
    float socialModeDelta = 0.0f;
    if (!IsIKEnabled())
    {
        return socialModeDelta;
    }

    cXObject* pObj = m_pPerson->GetCurrentAction().GetIconObject();
    if (pObj && pObj->GetPerson())
    {
        float curSimOffset = ComputeOffset();
        cXPerson* pSocialPerson = pObj->GetPerson();
        if (pSocialPerson)
        {
            SAnimator2* pSocialPersonAnimator = pSocialPerson->GetSAnimator();
            float offset = pSocialPersonAnimator->ComputeOffset();
            if (offset < curSimOffset)
            {
                socialModeDelta = curSimOffset - offset;
            }
        }
    }

    return socialModeDelta;
}

void SAnimator2::AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient)
{
    float socialModeDelta = GetSocialModeDelta();
    if (pIKData->IsArm())
    {
        return;
    }

    if ((pIKData->IsLeft() && !IsLeftBoneLower()) || (!pIKData->IsLeft() && IsLeftBoneLower()))
    {
        pIKData->AdjustTargetHeight(endBoneOrient[3], (GetIKLeftRightDelta() + socialModeDelta) / kTileMultipleFactor);
    }
}

float SAnimator2::GetFootOrientation()
{
    float zDelta = m_raycast_elevation[kRaycast_Front] - m_raycast_elevation[kRaycast_Back];
    float distMag = 2.0f * GetFrontBackMulFactorForRaycast();
    float xAngle = atan2f(zDelta, distMag);
    return xAngle;
}

bool SAnimator2::IsIKEnabled()
{
    for (unsigned char i = 0; i < kTotalIKBones; i++)
    {
        if (m_pikData[i]->IsIKEnabled())
        {
            return true;
        }
    }
    return false;
}

void SAnimator2::updateIKAnimation()
{
    for (unsigned char i = 0; i < kTotalIKBones; i++)
    {
        IKData* pIKData = m_pikData[i];
        if (pIKData->IsTargetPosUpdateNeeded())
        {
            if (m_pSim->m_AC.GetNumOutgoingTracks() != 0)
            {
                continue;
            }

            unsigned int boneToUpdateId = pIKData->GetIKBoneIdx(IKData::kEndBone);
            EACTrack* pTrack = m_pSim->m_AC.GetExecutingTrack();
            if (!pTrack || !pTrack->pRAnim)
            {
                continue;
            }

            EMat4 endBoneOrient;
            m_pSim->m_AC.CalcNodeOrient(boneToUpdateId, endBoneOrient);
            if (_globals.Cheats.m_enableIK)
            {
                AdjustIKTargetHeight(pIKData, endBoneOrient);
            }

            pIKData->SetTargetLockPos(endBoneOrient);
            if (_globals.Cheats.m_enableIK)
            {
                float angle = GetFootOrientation();
                pIKData->SetTargetAngle(angle);
            }

            pIKData->SetAnimationResID(pTrack->pRAnim->GetResId());
            continue;
        }

        if (!pIKData->IsIKEnabled())
        {
            continue;
        }

        EACTrack* pTrack = m_pSim->m_AC.GetExecutingTrack();
        if (!pTrack || pIKData->GetAnimationResID() != pTrack->pRAnim->GetResId())
        {
            pIKData->SetEnableIK(false);
        }
        else if (_globals.Cheats.m_enableIK)
        {
            pIKData->SetOriginalBonesPosOrient(&m_pSim->m_AC);
            pIKData->ComputeIK(&m_pSim->m_AC, m_Orient);
        }
    }
}

void SAnimator2::GetAllIKBoneIndices(SAnimator2::eIKBones,
                                     unsigned int& rootBoneIdx,
                                     unsigned int& midBoneIdx,
                                     unsigned int& endBoneIdx)
{
    rootBoneIdx = 0;
    midBoneIdx = 0;
    endBoneIdx = 0;
}

EVec2 SAnimator2::GetRaycastPosition(SAnimator2::eRaycastLocation eLoc)
{
    float mulFac = eLoc;
    float angleToSim = m_Dir + PI * (0.5f * mulFac);
    while (angleToSim > PI)
    {
        angleToSim -= TWO_PI;
    }
    while (angleToSim <= -PI)
    {
        angleToSim += TWO_PI;
    }

    EVec2 direction;
    direction.x = cosf(-angleToSim);
    direction.y = sinf(-angleToSim);

    float kMulFactor = 1.0f;
    switch (eLoc)
    {
        case kRaycast_Front:
        case kRaycast_Back:
            kMulFactor = GetFrontBackMulFactorForRaycast();
            break;
        case kRaycast_Left:
        case kRaycast_Right:
            kMulFactor = GetLeftRightMulFactorForRaycast();
            break;
        default:
            break;
    }

    EVec2 raycastPos = m_Pos + EVec3(kMulFactor * direction);
    return raycastPos;
}

bool SAnimator2::IsFrontBoneLower()
{
    if (m_raycast_elevation[kRaycast_Front] < m_raycast_elevation[kRaycast_Back])
    {
        return true;
    }
    return false;
}

bool SAnimator2::IsLeftBoneLower()
{
    if (m_raycast_elevation[kRaycast_Left] < m_raycast_elevation[kRaycast_Right])
    {
        return true;
    }
    return false;
}

bool SAnimator2::GetOffSetForSocialMode(float& offset)
{
    bool isMinOffsetChanged = false;
    offset = 0.0f;
    if (!IsIKEnabled())
    {
        return isMinOffsetChanged;
    }

    cXObject* pObj = m_pPerson->GetCurrentAction().GetIconObject();
    if (pObj)
    {
        cXPerson* pSocialPerson = pObj->GetPerson();
        if (pSocialPerson)
        {
            SAnimator2* pSocialPersonAnimator = pSocialPerson->GetSAnimator();
            pSocialPersonAnimator->UpdateRaycastElevations();
            offset = pSocialPersonAnimator->ComputeOffset();
            isMinOffsetChanged = true;
        }
    }

    return isMinOffsetChanged;
}

float SAnimator2::ComputeOffset()
{
    if (m_raycast_elevation[kRaycast_Left] < m_raycast_elevation[kRaycast_Right])
    {
        return m_raycast_elevation[kRaycast_Left];
    }
    return m_raycast_elevation[kRaycast_Right];
}

float SAnimator2::GetSimTerrainOffset()
{
    float socialOffset = 0.0f;
    float simOffset = ComputeOffset();
    if (GetOffSetForSocialMode(socialOffset))
    {
        return (socialOffset < simOffset) ? socialOffset : simOffset;
    }

    return simOffset;
}

void SAnimator2::UpdateRaycastElevations()
{
    if (_globals.Cheats.m_disableAdditionalRayCasting)
    {
        return;
    }

    EVec2 curPos = (EVec2&)m_Pos;
    if (m_LastRaycastSimPosition == curPos && m_LastRaycastSimDir == m_Dir)
    {
        return;
    }

    for (unsigned int i = 0; i < kRaycastTotal; i++)
    {
        if (!_globals.Cheats.m_enableUnevenTerrain)
        {
            continue;
        }

        EVec3 vPos;
        EVec3 simPos = EVec3(GetRaycastPosition((eRaycastLocation)i));
        convertAnimationFormatToEngineFormat(simPos, vPos);
        vPos.z = m_RenderPosZ;
        vPos.z *= 1.0f / kFracsPerTile;
        if (ERLevel::FindOuterLotIntersectionDown(vPos, kOuterLotRayStartHeight, m_raycast_elevation[i],
                                                  &m_raycast_elevation_cache[i]))
        {
            m_raycast_elevation[i] = kTileMultipleFactor * m_raycast_elevation[i];
        }
    }

    m_LastRaycastSimPosition = curPos;
    m_LastRaycastSimDir = m_Dir;
}
