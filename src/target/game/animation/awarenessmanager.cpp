#include "target/game/animation/awarenessmanager.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/fvec3.h"
#include "target/game/simulator/core/passiveinfluencemap.h"
#include "target/game/simulator/core/world.h"
#include "target/game/animation/autorun_tweak_tool.h"
#include "target/game/animation/awareness_tweak_tool.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_resourceman.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/object.h"
#include "target/game/esim.h"
#include "target/game/animation/sanimator2.h"
#include "common/engine/core/e_engine.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/icongroup.h"
#include "target/game/assets/models.h"

float AwarenessManager::kMaxDistance = 100000.0f;
float AwarenessManager::kAwarenessSmallEpsilon = 0.0001f;
const char* g_szAutoCarry = "Auto Carry";

AwarenessManager::AwarenessManager()
{
    m_faceRot = EVec3(0.0f);
    m_timeFromLastAwarenessCheck = 0.0f;
    m_activeMemoryCategory = ObjectModule::kSimMemoryNone;
    m_awarenessAction = kAwarenessNone;
    m_pAwareOfObject = NULL;
    m_GoalAwarenessDirection = EVec3(0.0f);
    m_PassiveInfluenceSkill = NULL;
    m_HungerTimer = 0.0f;
    m_headBoneIndex = 0;
    m_torsoBoneIndex = 0;
    m_timeMultiplier = 0.0f;
    m_pauseMultiplier = 0.0f;
    m_pPerson = NULL;
    m_pSim = NULL;
    m_pendingAnim = 0;
    m_pendingMemoryAwarenessAnim = 0;
    m_PropId = -1;
    m_stateFlags = 0;
}

void AwarenessManager::Init(SAnimator2* pSAnimator, EAnimController* pAC)
{
    m_pSAnimator = pSAnimator;
    m_pAC = pAC;
    m_headBoneIndex = pSAnimator->GetBoneIndex(SAnimator::kHeadBoneID);
    m_torsoBoneIndex = pSAnimator->GetBoneIndex(SAnimator::kTorsoBoneID);
    m_timeMultiplier = pSAnimator->GetTimeMultiplier();
    m_pauseMultiplier = pSAnimator->GetPauseMultiplier();
    m_pPerson = pSAnimator->GetPerson();
    m_pSim = pSAnimator->GetSim();

    m_faceRot = EVec3(0.0f);
    m_timeFromLastAwarenessCheck = (rand() / (float)RAND_MAX) * AwarenessTweakTool::kAwarenessLookupDelay;
    m_activeMemoryCategory = ObjectModule::kSimMemoryNone;
    m_awarenessAction = kAwarenessNone;
    m_pAwareOfObject = NULL;
    m_GoalAwarenessDirection = EVec3(0.0f);
    m_PassiveInfluenceSkill = NULL;
    m_HungerTimer = 0.0f;
    m_pendingAnim = 0;
    m_pendingMemoryAwarenessAnim = 0;
    m_PropId = -1;
    m_stateFlags &= ~kStateFlagAwareOfObjectKilled;
}

void AwarenessManager::Reset()
{
    ClearPendingCarryAnim();
    MemoryAwarenessClearAction();
    StopPassiveInfluenceAnimation();
    if (m_stateFlags & kStateFlagAutoCarryActive)
    {
        endAutoCarry();
    }

    m_faceRot = EVec3(0.0f);
    m_timeFromLastAwarenessCheck = (rand() / (float)RAND_MAX) * AwarenessTweakTool::kAwarenessLookupDelay;
    m_activeMemoryCategory = ObjectModule::kSimMemoryNone;
    m_awarenessAction = kAwarenessNone;
    m_pAwareOfObject = NULL;
    m_GoalAwarenessDirection = EVec3(0.0f);
    m_PassiveInfluenceSkill = NULL;
    m_HungerTimer = 0.0f;
    m_stateFlags &= kStateFlagPlayerControl;
}

void AwarenessManager::ClearPendingCarryAnim()
{
    if (m_pendingAnim)
    {
        _animman.DelRefAsync(m_pendingAnim, EResourceManager::ENABLE_CACHING);
        m_pendingAnim = 0;
        m_stateFlags &= ~kStateFlagAutoCarryAnimPending;
        m_PropId = -1;
    }
}

AwarenessManager::~AwarenessManager()
{
    ClearPendingCarryAnim();
    MemoryAwarenessClearAction();
    StopPassiveInfluenceAnimation();
    if (m_stateFlags & kStateFlagAutoCarryActive)
    {
        endAutoCarry();
    }
}

void AwarenessManager::AwarenessCheck(unsigned int animState)
{
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return;
    }

    bool isPaused = (0.0f == GetSimulator()->GetSpeedMultiplier());
    if (!m_pPerson->IsInWorld())
    {
        return;
    }
    if (!m_pSim->GetIsModelLoaded())
    {
        return;
    }

    if (!isPaused)
    {
        if (!(m_stateFlags & kStateFlagPlayerControl))
        {
            RelationshipAwarenessCheck(animState);
        }
        PassiveInfluenceAwarenessCheck(animState);
        RainAwarenessCheck();
    }

    UpdateAwarenessAngle(animState);
}

void AwarenessManager::handleAwarenessAnimations(unsigned int animState)
{
    handleMemoryAwarenessAnimation(animState);
    handleAwarenessTurningAnimation();
    handlePassiveInfluenceAnimation(animState);
}

void AwarenessManager::SetIsRaining(bool newVal)
{
    if (GetSimulator())
    {
        GetSimulator()->SetGlobal(cSimulator::kSimGlobalIsRaining, newVal);
    }
}

bool AwarenessManager::AwarenessAutoRunCheck(float fRouteDistance) const
{
    float autoRunTestDistance;
    bool bRetVal = false;
    if (m_stateFlags & kStateFlagPlayerControl)
    {
        autoRunTestDistance = AutorunTweakTool::kPlayerAutoRunDistance;
        if (fRouteDistance >= autoRunTestDistance)
        {
            bRetVal = true;
        }
    }
    else if (GetSimulator()->GetGlobal(cSimulator::kSimGlobalIsRaining))
    {
        autoRunTestDistance = AutorunTweakTool::kNpcAutoRunDistance;
        if (fRouteDistance >= autoRunTestDistance)
        {
            bRetVal = true;
        }
    }

    return bRetVal;
}

void AwarenessManager::SetPlayerControl(bool isPlayerControlled)
{
    if (isPlayerControlled == true)
    {
        m_stateFlags |= kStateFlagPlayerControl;
    }
    else
    {
        m_stateFlags &= ~kStateFlagPlayerControl;
    }
}

EQuat AwarenessManager::GetFirstNodeRotation(float deltaTime, const EVec3& maxFirstNodeRotation)
{
    EVec3 maxRotation;
    EQuat q;
    EVec3 faceRot;
    q.Id();

    for (int i = 0; i <= 2; i++)
    {
        if (m_faceRot[i] != m_GoalAwarenessDirection[i])
        {
            float mulFactor = deltaTime * AwarenessTweakTool::kAwarenessAngleTurnRate;
            if (m_GoalAwarenessDirection[i] - m_faceRot[i] < 0.0f)
            {
                mulFactor = -mulFactor;
            }

            maxRotation[i] = m_faceRot[i] + mulFactor;
            if ((m_faceRot[i] < m_GoalAwarenessDirection[i] && maxRotation[i] >= m_GoalAwarenessDirection[i]) ||
                (m_faceRot[i] > m_GoalAwarenessDirection[i] && maxRotation[i] <= m_GoalAwarenessDirection[i]))
            {
                m_faceRot[i] = m_GoalAwarenessDirection[i];
            }
            else
            {
                m_faceRot[i] = maxRotation[i];
            }
        }

        faceRot[i] = m_faceRot[i];
        if (faceRot[i] > maxFirstNodeRotation[i])
        {
            faceRot[i] = maxFirstNodeRotation[i];
        }
        else if (faceRot[i] < -maxFirstNodeRotation[i])
        {
            faceRot[i] = -maxFirstNodeRotation[i];
        }
    }

    q.Set(faceRot[0], faceRot[1], faceRot[2]);
    return q;
}

EQuat AwarenessManager::GetSecondNodeRotation(const EVec3& maxFirstNodeRotation) const
{
    EQuat q;
    q.Id();

    EVec3 torsoRot;
    for (int i = 0; i <= 2; i++)
    {
        torsoRot[i] = 0.0f;
        if (m_faceRot[i] > maxFirstNodeRotation[i])
        {
            torsoRot[i] = m_faceRot[i] - maxFirstNodeRotation[i];
        }
        else if (m_faceRot[i] < -maxFirstNodeRotation[i])
        {
            torsoRot[i] = m_faceRot[i] + maxFirstNodeRotation[i];
        }
    }

    q.Set(torsoRot[0], torsoRot[1], torsoRot[2]);
    return q;
}

void AwarenessManager::AwarenessAnimateHeadLeadsMotion(unsigned int userParam,
                                                       EACTrack* track,
                                                       const EMat4& mat,
                                                       ERCharacter* ch,
                                                       EACNodeState* nodes)
{
    if (!userParam || !track)
    {
        return;
    }

    AwarenessManager* pAwarenessManager = (AwarenessManager*)userParam;
    if (!(pAwarenessManager->m_stateFlags & kStateFlagTurning))
    {
        return;
    }

    float deltaTime = _dt * pAwarenessManager->m_timeMultiplier * pAwarenessManager->m_pauseMultiplier;

    EACNodeState* pNodeState = &nodes[pAwarenessManager->m_headBoneIndex];
    EACNodeState newNodeState;
    newNodeState.qRot = pAwarenessManager->GetFirstNodeRotation(
        deltaTime,
        EVec3(AwarenessTweakTool::kMaxLookupAngle, 0.0f, AwarenessTweakTool::kMaxHeadNodeAwarenessAngle()[2]));
    newNodeState.vTrans = EVec3(0.0f);
    newNodeState.vScale = EVec3(1.0f);
    newNodeState.flags |= E_ACNS_ANIMATED;
    EAnimController::Blend(1.0f, *pNodeState, newNodeState);

    pNodeState = &nodes[pAwarenessManager->m_torsoBoneIndex];
    newNodeState.qRot = pAwarenessManager->GetSecondNodeRotation(
        EVec3(AwarenessTweakTool::kMaxLookupAngle, 0.0f, AwarenessTweakTool::kMaxHeadNodeAwarenessAngle()[2]));
    newNodeState.vTrans = EVec3(0.0f);
    newNodeState.vScale = EVec3(1.0f);
    newNodeState.flags |= E_ACNS_ANIMATED;
    EAnimController::Layer(1.0f, *pNodeState, newNodeState);

    if (pAwarenessManager->m_faceRot == pAwarenessManager->m_GoalAwarenessDirection &&
        (pAwarenessManager->m_stateFlags & kStateFlagTurnEnding))
    {
        pAwarenessManager->m_stateFlags &= ~kStateFlagTurning;
    }
}

void AwarenessManager::AwarenessAnimateTorsoLeadsMotion(unsigned int userParam,
                                                        EACTrack* track,
                                                        const EMat4& mat,
                                                        ERCharacter* ch,
                                                        EACNodeState* nodes)
{
    if (!userParam || !track)
    {
        return;
    }

    AwarenessManager* pAwarenessManager = (AwarenessManager*)userParam;
    if (!(pAwarenessManager->m_stateFlags & kStateFlagTurning))
    {
        return;
    }

    float deltaTime = _dt * pAwarenessManager->m_timeMultiplier * pAwarenessManager->m_pauseMultiplier;

    EACNodeState* pNodeState = &nodes[pAwarenessManager->m_torsoBoneIndex];
    EACNodeState newNodeState;
    newNodeState.qRot =
        pAwarenessManager->GetFirstNodeRotation(deltaTime, AwarenessTweakTool::kMaxTorsoNodeAwarenessAngle());
    newNodeState.vTrans = EVec3(0.0f);
    newNodeState.vScale = EVec3(1.0f);
    newNodeState.flags |= E_ACNS_ANIMATED;
    EAnimController::Layer(1.0f, *pNodeState, newNodeState);

    pNodeState = &nodes[pAwarenessManager->m_headBoneIndex];
    newNodeState.qRot = pAwarenessManager->GetSecondNodeRotation(AwarenessTweakTool::kMaxTorsoNodeAwarenessAngle());
    newNodeState.vTrans = EVec3(0.0f);
    newNodeState.vScale = EVec3(1.0f);
    newNodeState.flags |= E_ACNS_ANIMATED;
    EAnimController::Blend(1.0f, *pNodeState, newNodeState);

    if (pAwarenessManager->m_faceRot == pAwarenessManager->m_GoalAwarenessDirection &&
        (pAwarenessManager->m_stateFlags & kStateFlagTurnEnding))
    {
        pAwarenessManager->m_stateFlags &= ~kStateFlagTurning;
    }
}

bool AwarenessManager::SetAwarenessTargetAngle(cXObject* awarenessTargetObject)
{
    float thresholdAngle;
    bool bRetVal = false;
    m_GoalAwarenessDirection = EVec3(0.0f);

    if (awarenessTargetObject && awarenessTargetObject->IsInWorld())
    {
        float distance = m_pPerson->CalcShortDistance(awarenessTargetObject);
        if (distance < AwarenessTweakTool::kInfluenceTileDistance)
        {
            float deltaDir = GetDeltaAngleToTargetObject(m_pAwareOfObject);
            thresholdAngle = AwarenessTweakTool::kAwarenessMaxAllowableAngle;
            if (fabsf(deltaDir) <= thresholdAngle)
            {
                m_GoalAwarenessDirection[2] = deltaDir;
                bRetVal = true;
            }

            cXPerson* pPerson = awarenessTargetObject->GetPerson();
            EVec3 awareLookAtPos(0.0f);
            if (pPerson)
            {
                pPerson->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, awareLookAtPos);
            }
            else
            {
                ISimInstance* pInstance = awarenessTargetObject->GetISimInstance();
                if (pInstance)
                {
                    awareLookAtPos = pInstance->GetBounds().vMax;
                }
            }

            EVec3 lookerHeadPos;
            m_pPerson->GetSAnimator()->GetBonePos(SAnimator::kHeadBoneID, lookerHeadPos);
            float deltaElevation = atan2f(awareLookAtPos[2], distance); // POTENTIAL RETAIL BUG: uses absolute height
            awareLookAtPos[2] = lookerHeadPos[2] - awareLookAtPos[2];

            if (fabsf(deltaElevation) <= AwarenessTweakTool::kAwarenessMaxAllowableLookupAngle)
            {
                m_GoalAwarenessDirection[0] = deltaElevation;
            }
        }
    }

    return bRetVal;
}

inline bool AwarenessManager::ShouldAwarenessBeActive(unsigned int animState)
{
    bool bRetVal = true;
    if (animState == SAnimator2::kAnimStateSMSkill)
    {
        bRetVal = false;
    }
    else if (m_pPerson->IsInSocialMode() == true)
    {
        bRetVal = false;
    }
    else if (m_pPerson->GetCurrentInteractionStackObject() != NULL && !m_pSAnimator->IsRouting())
    {
        bRetVal = false;
    }
    else if (m_pPerson->GetPersonData(cXPerson::kPersonDataLocomotionState) > SAnimator2::SANIMATOR2_LOCOMOTION_LAND)
    {
        bRetVal = false;
    }
    else
    {
        EACTrack* pTrack = m_pAC->GetExecutingTrack();
        if (pTrack == NULL || (pTrack->animDef.flags & E_ANIMDEF_NO_AWARENESS))
        {
            bRetVal = false;
        }
    }

    return bRetVal;
}

void AwarenessManager::handlePassiveInfluenceAnimation(unsigned int animState)
{
    if (!(m_stateFlags & kStateFlagPassiveInfluenceAnimStarted))
    {
        return;
    }

    switch (animState)
    {
        case SAnimator2::kAnimStateSMIdle:
        case SAnimator2::kAnimStateSMSkillIdle:
        case SAnimator2::kAnimStateFMContainedIdle:
        case SAnimator2::kAnimStateFMIdle:
            if (m_pPerson->GetData(cXObject::kObjDataContainerID) == 0)
            {
                m_pAC->SetTrackBlendFactors(E_AC_PASSIVE_INFLUENCE_TRACK, NULL);
                m_pAC->SetTrackBlendSmooth(E_AC_PASSIVE_INFLUENCE_TRACK, 1.0f, BlendingTweakTool::kAwarenessBlendTime,
                                           kBlendSmoothThreshold);
            }
            else if (m_pPerson->GetIdleState() == cXPerson::kIdleStateStanding)
            {
                m_pAC->SetTrackBlendFactors(E_AC_PASSIVE_INFLUENCE_TRACK, AdultSimAnimator::s_UpperBodyIndexArray);
                m_pAC->SetTrackBlendSmooth(E_AC_PASSIVE_INFLUENCE_TRACK, 1.0f, BlendingTweakTool::kAwarenessBlendTime,
                                           kBlendSmoothThreshold);
            }
            else
            {
                StopPassiveInfluenceAnimation();
            }
            break;

        case SAnimator2::kAnimStateSMWalkRun:
        case SAnimator2::kAnimStateSMStartShuffle:
        case SAnimator2::kAnimStateSMEndShuffle:
        case SAnimator2::kAnimStateSMSidestep:
        case SAnimator2::kAnimStateFMTurning:
        case SAnimator2::kAnimStateFMWalking:
        case SAnimator2::kAnimStateFMRunning:
        case SAnimator2::kAnimStateAWStartShuffle:
        case SAnimator2::kAnimStateAWEndShuffle:
            m_pAC->SetTrackBlendFactors(E_AC_PASSIVE_INFLUENCE_TRACK, AdultSimAnimator::s_UpperBodyIndexArray);
            m_pAC->SetTrackBlendSmooth(E_AC_PASSIVE_INFLUENCE_TRACK, 1.0f, BlendingTweakTool::kAwarenessBlendTime,
                                       kBlendSmoothThreshold);
            break;

        case SAnimator2::kAnimStateSMSkill:
        case SAnimator2::kAnimStateSocialModeStance:
        case SAnimator2::kAnimStateFMImpatientIdle:
        case SAnimator2::kAnimStateAWMiddle:
            StopPassiveInfluenceAnimation();
            break;
    }
}

void AwarenessManager::handleMemoryAwarenessAnimation(unsigned int animState)
{
    switch (animState)
    {
        case SAnimator2::kAnimStateSMWalkRun:
        case SAnimator2::kAnimStateSMStartShuffle:
        case SAnimator2::kAnimStateSMEndShuffle:
        case SAnimator2::kAnimStateSMSidestep:
        case SAnimator2::kAnimStateSMSkillIdle:
        case SAnimator2::kAnimStateAWMiddle:
            if (m_stateFlags & kStateFlagMemoryAwarenessAnimPending)
            {
                StartMemoryAwarenessAnimation(m_awarenessAction, m_activeMemoryCategory);
            }
            break;

        case SAnimator2::kAnimStateSMIdle:
        case SAnimator2::kAnimStateSMSkill:
        case SAnimator2::kAnimStateSocialModeStance:
        case SAnimator2::kAnimStateFMContainedIdle:
        case SAnimator2::kAnimStateFMIdle:
        case SAnimator2::kAnimStateFMImpatientIdle:
        case SAnimator2::kAnimStateFMRunStop:
        case SAnimator2::kAnimStateFMTurning:
        case SAnimator2::kAnimStateFMWalking:
        case SAnimator2::kAnimStateFMRunning:
        case SAnimator2::kAnimStateAWStartShuffle:
        case SAnimator2::kAnimStateAWEndShuffle:
            break;
    }
}

void AwarenessManager::handleAwarenessTurningAnimation()
{
    unsigned int animatorParam = (unsigned int)this;
    if (m_stateFlags & kStateFlagTurning)
    {
        if (m_stateFlags & kStateFlagTurnStartPending)
        {
            if (m_awarenessAction == kAwarenessHeadTurn)
            {
                m_pAC->SetProceduralTrack(E_AC_AWARENESS_PROCEDURAL_TRACK, NULL, AwarenessAnimateHeadLeadsMotion,
                                          animatorParam);
            }
            else
            {
                m_pAC->SetProceduralTrack(E_AC_AWARENESS_PROCEDURAL_TRACK, NULL, AwarenessAnimateTorsoLeadsMotion,
                                          animatorParam);
            }
            m_stateFlags &= ~kStateFlagTurnStartPending;
        }
    }
    else if (m_stateFlags & kStateFlagTurnEnding)
    {
        m_pAC->StopTrack(E_AC_AWARENESS_PROCEDURAL_TRACK);
        m_stateFlags &= ~kStateFlagTurnEnding;
    }
}

bool AwarenessManager::SetAwareOfObject(cXObject* obj)
{
    if (m_pAwareOfObject == NULL && obj != NULL)
    {
        m_pAwareOfObject = obj;
        m_awarenessAction = kAwarenessHeadTurn;
        m_stateFlags |= kStateFlagToldAwareOfObject;
        m_stateFlags &= ~kStateFlagAwareOfObjectKilled;
        return true;
    }
    return false;
}

bool AwarenessManager::SetAwareOfObjectKilled(cXObject* obj)
{
    if (m_pAwareOfObject != NULL && m_pAwareOfObject == obj)
    {
        m_stateFlags |= kStateFlagAwareOfObjectKilled;
        return true;
    }
    return false;
}

bool AwarenessManager::ClearAwareOfObject(cXObject* obj)
{
    if (obj == m_pAwareOfObject)
    {
        if (m_stateFlags & kStateFlagToldAwareOfObject)
        {
            m_pAwareOfObject = NULL;
            m_GoalAwarenessDirection = EVec3(0.0f);
            m_stateFlags |= kStateFlagTurnEnding;
            m_stateFlags &= ~kStateFlagToldAwareOfObject;
        }
        return true;
    }
    return false;
}

bool AwarenessManager::IsTimeToCheckMemoryAwareness(unsigned int animState)
{
    float deltaTime = _dt * m_timeMultiplier * m_pauseMultiplier;
    bool bRetVal = false;
    if (0.0f != deltaTime && m_pAwareOfObject == NULL)
    {
        m_timeFromLastAwarenessCheck += deltaTime;
        if (m_timeFromLastAwarenessCheck > AwarenessTweakTool::kAwarenessLookupDelay)
        {
            m_timeFromLastAwarenessCheck = 0.0f;
            if (ShouldAwarenessBeActive(animState) == true)
            {
                bRetVal = true;
            }
        }
    }

    return bRetVal;
}

int AwarenessManager::CanSeePlayer()
{
    int playerID = -1;
    cXPerson* pPlayer = _globals._pSelectedSim;
    if (pPlayer && m_pPerson->GetCurrentRoom() == pPlayer->GetCurrentRoom())
    {
        float distance = m_pPerson->CalcShortDistance(pPlayer);
        if (distance < AwarenessTweakTool::kInfluenceTileDistance)
        {
            float deltaDir = GetDeltaAngleToTargetObject(pPlayer);
            float thresholdAngle = AwarenessTweakTool::kAwarenessMaxAllowableAngle;
            if (fabsf(deltaDir) <= thresholdAngle)
            {
                playerID = 0;
            }
        }
    }

    return playerID;
}

static const int kMinAwareMemoryValue = 2;
static const int kStrongMemoryValue = 6;

void AwarenessManager::GetActiveMemoryCategory(cXObject* obj, int& outputMemoryCategory, int& outputMemoryCategoryValue)
{
    outputMemoryCategoryValue = -1;
    outputMemoryCategory = ObjectModule::kSimMemoryNone;

    cXPerson* personToTry = obj->GetPerson();
    if (!personToTry)
    {
        return;
    }

    outputMemoryCategory = m_pPerson->GetDominantMemory(personToTry, kStrongMemoryValue);
    if (outputMemoryCategory == ObjectModule::kSimMemoryNone)
    {
        outputMemoryCategory = m_pPerson->GetDominantMemory(personToTry, kMinAwareMemoryValue);
    }
    if (outputMemoryCategory != ObjectModule::kSimMemoryNone)
    {
        outputMemoryCategoryValue = m_pPerson->GetSimMemory(personToTry, outputMemoryCategory);
    }
}

void AwarenessManager::StartMemoryAwarenessSprite()
{
    if (!m_pPerson || m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return;
    }

    SpriteSlot& slot = m_pPerson->GetSpriteSlot(0u);
    if (slot.IsActive())
    {
        return;
    }

    int index = 0;
    switch (m_activeMemoryCategory)
    {
        case ObjectModule::kSimMemoryNone:
            index = 0;
            break;
        case ObjectModule::kSimMemoryFear:
            index = kSpriteEmotionsFear;
            break;
        case ObjectModule::kSimMemoryHate:
            index = kSpriteEmotionsHate;
            break;
        case ObjectModule::kSimMemoryJealousy:
            index = kSpriteEmotionsJealousy;
            break;
        case ObjectModule::kSimMemoryPissedOff:
            index = kSpriteEmotionsPissedOff;
            break;
        case ObjectModule::kSimMemoryDisgust:
            index = kSpriteEmotionsDisgust;
            break;
        case ObjectModule::kSimMemoryLove:
            index = kSpriteEmotionsLove;
            break;
        case ObjectModule::kSimMemoryCrush:
            index = kSpriteEmotionsCrush;
            break;
        case ObjectModule::kSimMemoryFriendship:
            index = kSpriteEmotionsFriend;
            break;
    }
    if (index == 0)
    {
        return;
    }

    slot.SetPriority(kSpritePriorityRelationship);
    slot.Reset();
    slot.SetOptions(kSpriteOptionPop);
    slot.SetPopSize(1.2f);
    slot.SetSprite(index, 1, false);
    slot.UseBalloonSprite(IconGroup::GetBalloonSpriteID(IconGroup::kBalloonThought));
    slot.UseOverlaySprite(0);
    slot.ActivateForever();
    m_pPerson->ClearIdleStatus();
}

bool AwarenessManager::SetPendingMemoryAwarenessAnim(AwarenessManager::eAwarenessAction action, int category)
{
    const AnimRef* SkillId;
    bool bRetVal = false;
    getAwarenessSkillID(action, category, SkillId);
    if (SkillId)
    {
        if (m_pendingMemoryAwarenessAnim != 0 && m_pendingMemoryAwarenessAnim != SkillId->id)
        {
            ClearPendingMemoryAwarenessAnim();
        }
        else if (m_stateFlags & kStateFlagMemoryAwarenessAnimPending)
        {
            return true;
        }

        _animman.AddRefAsync(SkillId->id);
        m_stateFlags |= kStateFlagMemoryAwarenessAnimPending;
        bRetVal = true;
        m_pendingMemoryAwarenessAnim = SkillId->id;
    }

    return bRetVal;
}

void AwarenessManager::StartMemoryAwarenessAnimation(AwarenessManager::eAwarenessAction awarenessAction, int category)
{
    const AnimRef* SkillId;
    EACTrack* pTrack;

    getAwarenessSkillID(awarenessAction, category, SkillId);
    if (!SkillId)
    {
        return;
    }

    if (m_pendingMemoryAwarenessAnim != 0 && m_pendingMemoryAwarenessAnim != SkillId->id)
    {
        ClearPendingMemoryAwarenessAnim();
    }

    if (_animman.GetRef(SkillId->id))
    {
        if (m_stateFlags & kStateFlagMemoryAwarenessAnimPending)
        {
            _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
        }

        StartMemoryAwarenessSprite();
        m_stateFlags &= ~kStateFlagMemoryAwarenessAnimPending;

        if (awarenessAction == kAwarenessWholeBodyAction)
        {
            pTrack = m_pAC->SetTrackAnim(E_AC_FULL_BODY_AWARENESS_TRACK, SkillId->id, E_ANIMDEF_BLEND_SMOOTH,
                                         BlendingTweakTool::kAwarenessBlendTime, NULL);
            m_pAC->SetTrackSpeed(pTrack, m_timeMultiplier);
            pTrack->animDef.endAction = E_ANIMDEF_END_HOLD;
        }
        else if (awarenessAction == kAwarenessUpperBodyAction)
        {
            pTrack = m_pAC->SetTrackAnim(E_AC_AWARENESS_ANIM_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
            m_pAC->SetTrackSpeed(pTrack, m_timeMultiplier);
            pTrack->animDef.endAction = E_ANIMDEF_END_HOLD;
            m_pAC->SetTrackIntensity(pTrack, kAwarenessSmallEpsilon, true);
            m_pAC->SetTrackBlendSmooth(pTrack, 1.0f, BlendingTweakTool::kAwarenessBlendTime, kBlendSmoothThreshold);
            m_pAC->SetTrackBlendFactors(pTrack, AdultSimAnimator::s_UpperBodyIndexArray);
        }
        else
        {
            pTrack = m_pAC->SetTrackAnim(E_AC_AWARENESS_ANIM_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
            m_pAC->SetTrackSpeed(pTrack, m_timeMultiplier);
            pTrack->animDef.endAction = E_ANIMDEF_END_HOLD;
            m_pAC->SetTrackIntensity(pTrack, kAwarenessSmallEpsilon, true);
            m_pAC->SetTrackBlendSmooth(pTrack, 1.0f, BlendingTweakTool::kAwarenessBlendTime, kBlendSmoothThreshold);
            m_pAC->SetTrackBlendFactors(pTrack, AdultSimAnimator::s_UpperBodyIndexArray);
        }
    }
    else if (!(m_stateFlags & kStateFlagMemoryAwarenessAnimPending))
    {
        _animman.AddRefAsync(SkillId->id);
        m_stateFlags |= kStateFlagMemoryAwarenessAnimPending;
        m_pendingMemoryAwarenessAnim = SkillId->id;
    }
}

void AwarenessManager::SetMemoryAwarenessActionToTry(cXObject* obj)
{
    int activeMemoryCategoryValue = 0;
    GetActiveMemoryCategory(obj, m_activeMemoryCategory, activeMemoryCategoryValue);
    if (activeMemoryCategoryValue < kMinAwareMemoryValue)
    {
        return;
    }
    if (m_activeMemoryCategory == ObjectModule::kSimMemoryNone)
    {
        return;
    }

    switch (activeMemoryCategoryValue)
    {
        default:
            m_awarenessAction = kAwarenessNone;
            break;
        case kMinAwareMemoryValue:
        case 3:
            m_awarenessAction = kAwarenessHeadTurn;
            break;

        case 4:
        case 5:
            if (m_pSAnimator->shouldUseLowMotiveIdle() || m_pSAnimator->shouldUseLowMotiveWalk())
            {
                m_awarenessAction = kAwarenessHeadTurn;
            }
            else
            {
                m_awarenessAction = kAwarenessUpperBodyAction;
            }
            break;

        case kStrongMemoryValue:
        case ObjectModule::kMaxSimMemoryValue:
            if (m_pSAnimator->shouldUseLowMotiveIdle() || m_pSAnimator->shouldUseLowMotiveWalk())
            {
                m_awarenessAction = kAwarenessHeadTurn;
            }
            else if (m_pSAnimator->IsRouting() || m_pPerson->IsIdling())
            {
                m_awarenessAction = kAwarenessWholeBodyAction;
            }
            else
            {
                m_awarenessAction = kAwarenessUpperBodyAction;
            }
            break;
    }
}

void AwarenessManager::ClearPendingMemoryAwarenessAnim()
{
    if (m_stateFlags & kStateFlagMemoryAwarenessAnimPending)
    {
        if (m_pendingMemoryAwarenessAnim != 0)
        {
            _animman.DelRefAsync(m_pendingMemoryAwarenessAnim, EResourceManager::ENABLE_CACHING);
        }
        m_stateFlags &= ~kStateFlagMemoryAwarenessAnimPending;
        m_pendingMemoryAwarenessAnim = 0;
    }
}

void AwarenessManager::MemoryAwarenessClearAction()
{
    cXPerson* pPerson;
    ClearPendingMemoryAwarenessAnim();

    // POTENTIAL RETAIL BUG: null check bypassed
    if ((m_pSAnimator && m_pSAnimator->GetFollowMode() == SAnimator2::kFirstAwarenessFollowMode) ||
        m_pSAnimator->GetFollowMode() == SAnimator2::kAwarenessFollowMiddle)
    {
        m_pSAnimator->setAwarenessFollowEnd();
    }

    if (m_pAC && m_pAC->m_pTracks && m_pAC->IsTrackValid(E_AC_AWARENESS_ANIM_TRACK))
    {
        m_pAC->SetTrackBlendSmooth(E_AC_AWARENESS_ANIM_TRACK, 0.0f, BlendingTweakTool::kAwarenessBlendTime,
                                   kBlendSmoothThreshold);
    }

    if (m_stateFlags & kStateFlagTurning)
    {
        m_GoalAwarenessDirection = EVec3(0.0f);
        m_stateFlags |= kStateFlagTurnEnding;
    }

    if ((m_pPerson->GetMiscFlag(cXObject::kMF_Dead) || m_pPerson->GetMiscFlag(cXObject::kMF_InCleanup)) &&
        !(m_stateFlags & kStateFlagPassiveInfluenceTarget) && !(m_stateFlags & kStateFlagAwareOfObjectKilled) &&
        m_pAwareOfObject)
    {
        pPerson = m_pAwareOfObject->GetPerson();
        if (pPerson)
        {
            pPerson->SetAwareOfObjectKilled(m_pPerson);
        }
    }

    if (m_pAwareOfObject && !(m_stateFlags & kStateFlagPassiveInfluenceTarget) &&
        !(m_stateFlags & kStateFlagToldAwareOfObject) && !(m_stateFlags & kStateFlagAwareOfObjectKilled))
    {
        pPerson = m_pAwareOfObject->GetPerson();
        if (pPerson)
        {
            pPerson->ClearAwareOfObject(m_pPerson);
        }
    }

    m_pAwareOfObject = NULL;
    m_stateFlags &= ~kStateFlagToldAwareOfObject;
    m_stateFlags &= ~kStateFlagPassiveInfluenceTarget;
    m_activeMemoryCategory = ObjectModule::kSimMemoryNone;
    m_awarenessAction = kAwarenessNone;
    m_GoalAwarenessDirection = EVec3(0.0f);

    if (!m_pPerson)
    {
        return;
    }

    SpriteSlot& slot = m_pPerson->GetSpriteSlot(0);
    if (!slot.IsActive())
    {
        return;
    }

    bool isBalloon = false;
    if (slot.GetSpriteID() >= kSpriteEmotionsFear && slot.GetSpriteID() <= kSpriteEmotionsFriend)
    {
        isBalloon = true;
    }
    if (isBalloon || slot.IsWantIcon())
    {
        slot.SetOptions(slot.GetOptions() | kSpriteOptionFadeOut | kSpriteOptionDeactivateWhenFaded);
    }
}

inline bool AwarenessManager::IsMemoryAwarenessAnimDone()
{
    eTrackFlags trkFlags = E_AC_AWARENESS_ANIM_TRACK;
    bool bRetVal = false;
    if (m_awarenessAction == kAwarenessWholeBodyAction)
    {
        trkFlags = E_AC_FULL_BODY_AWARENESS_TRACK;
    }
    if (m_awarenessAction > kAwarenessHeadTurn && !(m_stateFlags & kStateFlagMemoryAwarenessAnimPending) &&
        m_pAC->IsTrackAnimComplete(trkFlags))
    {
        bRetVal = true;
    }
    return bRetVal;
}

void AwarenessManager::UpdateAwarenessAngle(unsigned int animState)
{
    if (m_pAwareOfObject)
    {
        if (!(m_stateFlags & kStateFlagAwareOfObjectKilled) && ShouldAwarenessBeActive(animState) &&
            !IsMemoryAwarenessAnimDone() && SetAwarenessTargetAngle(m_pAwareOfObject))
        {
            if (!(m_stateFlags & kStateFlagTurning))
            {
                m_stateFlags |= kStateFlagTurning | kStateFlagTurnStartPending;
            }
        }
        else
        {
            MemoryAwarenessClearAction();
            StopPassiveInfluenceAnimation();
        }
    }
    else
    {
        m_GoalAwarenessDirection = EVec3(0.0f);
    }
}

void AwarenessManager::RelationshipAwarenessCheck(unsigned int animState) { MemoryAwarenessCheck(animState); }

void AwarenessManager::MemoryAwarenessCheck(unsigned int animState)
{
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return;
    }
    if (!IsTimeToCheckMemoryAwareness(animState))
    {
        return;
    }

    int playerID = CanSeePlayer();
    if (playerID == -1)
    {
        return;
    }

    m_pAwareOfObject = GetPlayerObject(playerID);
    m_stateFlags &= ~kStateFlagAwareOfObjectKilled;
    SetMemoryAwarenessActionToTry(m_pAwareOfObject);

    if (m_awarenessAction == kAwarenessNone)
    {
        MemoryAwarenessClearAction();
    }
    else if (SetAwarenessTargetAngle(m_pAwareOfObject))
    {
        _globals._pSelectedSim->SetAwareOfObject(m_pPerson);
        if (m_awarenessAction == kAwarenessUpperBodyAction)
        {
            StartMemoryAwarenessAnimation(m_awarenessAction, m_activeMemoryCategory);
        }
        else if (m_awarenessAction == kAwarenessWholeBodyAction)
        {
            if (SetPendingMemoryAwarenessAnim(m_awarenessAction, m_activeMemoryCategory))
            {
                m_pSAnimator->setAwarenessFollowStart(m_GoalAwarenessDirection[2]);
            }
            else
            {
                MemoryAwarenessClearAction();
            }
        }
        else if (m_awarenessAction == kAwarenessHeadTurn)
        {
            StartMemoryAwarenessSprite();
        }
    }
    else
    {
        MemoryAwarenessClearAction();
    }
}

void AwarenessManager::StopPassiveInfluenceAnimation()
{
    if (m_stateFlags & kStateFlagPassiveInfluenceAnimLoading)
    {
        const AnimRef* SkillId = m_PassiveInfluenceSkill;
        m_stateFlags &= ~kStateFlagPassiveInfluenceAnimLoading;
        if (SkillId)
        {
            if (_animman.GetRef(SkillId->id))
            {
                _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
            }
            else
            {
                _animman.DelRefAsync(SkillId->id, EResourceManager::ENABLE_CACHING);
            }
        }
    }

    if ((m_stateFlags & kStateFlagPassiveInfluenceAnimStarted) && m_pAC->IsTrackValid(E_AC_PASSIVE_INFLUENCE_TRACK))
    {
        m_pAC->SetTrackBlendSmooth(E_AC_PASSIVE_INFLUENCE_TRACK, 0.0f, BlendingTweakTool::kAwarenessBlendTime,
                                   kBlendSmoothThreshold);
    }
    m_stateFlags &= ~kStateFlagPassiveInfluenceAnimStarted;
    m_PassiveInfluenceSkill = NULL;

    if (m_stateFlags & kStateFlagPassiveInfluenceTarget)
    {
        m_pAwareOfObject = NULL;
        m_GoalAwarenessDirection = EVec3(0.0f);
        m_stateFlags |= kStateFlagTurnEnding;
        m_stateFlags &= ~kStateFlagPassiveInfluenceTarget;
    }
}

bool AwarenessManager::StartPassiveInfluenceAnimation(const AnimRef* SkillId)
{
    bool bRetVal = false;
    if (!(m_stateFlags & kStateFlagPassiveInfluenceAnimStarted) && !m_pAC->IsTrackValid(E_AC_PASSIVE_INFLUENCE_TRACK) &&
        SkillId)
    {
        if (_animman.GetRef(SkillId->id))
        {
            EACTrack* pTrack =
                m_pAC->SetTrackAnim(E_AC_PASSIVE_INFLUENCE_TRACK, SkillId->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
            if (m_stateFlags & kStateFlagPassiveInfluenceAnimLoading)
            {
                _animman.DelRef(SkillId->id, EResourceManager::ENABLE_CACHING);
            }

            pTrack->animDef.endAction = E_ANIMDEF_END_LOOP;
            m_pAC->SetTrackIntensity(pTrack, kAwarenessSmallEpsilon, true);
            m_pAC->SetTrackBlendSmooth(pTrack, 1.0f, BlendingTweakTool::kAwarenessBlendTime, kBlendSmoothThreshold);
            m_pAC->SetTrackBlendFactors(pTrack, AdultSimAnimator::s_UpperBodyIndexArray);

            bRetVal = true;
            m_HungerTimer = 0.0f;
            m_stateFlags =
                (m_stateFlags & ~kStateFlagPassiveInfluenceAnimLoading) | kStateFlagPassiveInfluenceAnimStarted;
        }
        else if (!(m_stateFlags & kStateFlagPassiveInfluenceAnimLoading))
        {
            _animman.AddRefAsync(SkillId->id);
            m_stateFlags |= kStateFlagPassiveInfluenceAnimLoading;
        }
    }

    return bRetVal;
}

void AwarenessManager::RainAwarenessCheck()
{
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return;
    }

    if (shouldAutoCarry())
    {
        if (!(m_stateFlags & kStateFlagAutoCarryActive))
        {
            startAutoCarry();
        }
    }
    else
    {
        ClearPendingCarryAnim();
        if (m_stateFlags & kStateFlagAutoCarryActive)
        {
            endAutoCarry();
        }
    }
}

void AwarenessManager::PassiveInfluenceAwarenessCheck(unsigned int animState)
{
    if (m_pPerson->IsChimp() || m_pPerson->IsBoar())
    {
        return;
    }

    PassiveInfluenceMap* pInfluenceMap = GetFixedWorld()->GetPassiveInfluenceMap();
    if (pInfluenceMap)
    {
        int x = m_pPerson->GetLocation().x.whole >> kTileFracBits;
        int y = m_pPerson->GetLocation().y.whole >> kTileFracBits;

        E_ASSERT(x >= 0 && x < GetFixedWorld()->GetXSize());
        E_ASSERT(y >= 0 && y < GetFixedWorld()->GetYSize());

        PassiveInfluencePerson* influenceItem = pInfluenceMap->NotifySimulator(m_pPerson, x, y);
        if (animState == SAnimator2::kAnimStateAWMiddle)
        {
            return;
        }

        if (influenceItem)
        {
            unsigned char animType = influenceItem->GetAnimation();
            const AnimRef* animName = influenceItem->GetSkillName();
            if (animName == NULL)
            {
                getPassiveInfluenceSkillID(animType, animName);
                if (animType == kPassiveInfluenceTypeHunger && animName != NULL)
                {
                    if (animName->id != m_pAC->GetTrackAnimId(E_AC_PASSIVE_INFLUENCE_TRACK))
                    {
                        m_HungerTimer += _dt;
                        if (m_HungerTimer < AwarenessTweakTool::kTimeBetweenHungerAnims)
                        {
                            return;
                        }
                    }
                    else if (m_pAC->IsTrackAnimComplete(E_AC_PASSIVE_INFLUENCE_TRACK))
                    {
                        StopPassiveInfluenceAnimation();
                        return;
                    }
                }
            }

            if (animType == kPassiveInfluenceTypeNone || animType == kPassiveInfluenceTypeUnknown1 ||
                m_pPerson->IsCarryingDCObject() || m_pSAnimator->shouldUseLowMotiveIdle())
            {
                StopPassiveInfluenceAnimation();
            }
            else if (m_stateFlags & kStateFlagPassiveInfluenceAnimLoading)
            {
                if (animName != NULL && m_PassiveInfluenceSkill != animName)
                {
                    StopPassiveInfluenceAnimation();
                }
                else
                {
                    StartPassiveInfluenceAnimation(animName);
                }
            }
            else
            {
                m_PassiveInfluenceSkill = animName;
                StartPassiveInfluenceAnimation(animName);
            }

            if (m_pAwareOfObject == NULL || m_pAwareOfObject != influenceItem->GetObject())
            {
                m_pAwareOfObject = influenceItem->GetObject();
                m_awarenessAction = kAwarenessHeadTurn;
                m_stateFlags = (m_stateFlags | kStateFlagPassiveInfluenceTarget) & ~kStateFlagAwareOfObjectKilled;
            }
        }
        else
        {
            StopPassiveInfluenceAnimation();
        }
    }
    else
    {
        StopPassiveInfluenceAnimation();
    }

    if (m_pAwareOfObject != NULL && (m_stateFlags & kStateFlagPassiveInfluenceTarget))
    {
        ObjectModule* pModule = GetObjectModule();
        if (!pModule->IsValidObject(m_pAwareOfObject))
        {
            StopPassiveInfluenceAnimation();
        }
    }
}

inline cXObject* AwarenessManager::GetPlayerObject(int) const { return _globals._pSelectedSim; }

float AwarenessManager::GetDeltaAngleToTargetObject(cXObject* awarenessTargetObject)
{
    float deltaDir;
    EVec2 TempVec;
    EVec2 pos;
    pos = (EVec2&)m_pSAnimator->GetPos();

    if (awarenessTargetObject->IsContained() && awarenessTargetObject->GetContainerID() == m_pPerson->GetID())
    {
        EVec3 BonePos;
        m_pSAnimator->GetBonePos(SAnimator::kRightHandBoneID, BonePos);
        deltaDir = atan2f(-BonePos.x, BonePos.y);
    }
    else
    {
        TempVec.x = awarenessTargetObject->GetLocation().x.whole - pos.x;
        TempVec.y = awarenessTargetObject->GetLocation().y.whole - pos.y;
        float testTargetAngle = atan2f(-TempVec.y, TempVec.x);
        deltaDir = m_pSAnimator->getDeltaDirFromDesiredDir(testTargetAngle);
    }

    if (fabsf(deltaDir) < kAwarenessSmallEpsilon)
    {
        deltaDir = 0.0f;
    }
    return deltaDir;
}

inline void AwarenessManager::getPassiveInfluenceSkillID(signed char skillType, const AnimRef*& skill)
{
    int animID = 0;
    switch (skillType)
    {
        case kPassiveInfluenceTypeNone:
        case kPassiveInfluenceTypeUnknown1:
            skill = NULL;
            return;
        case kPassiveInfluenceTypeDance:
            animID = kMiscAnimPassiveStereo;
            break;
        case kPassiveInfluenceTypeTrash:
            animID = kMiscAnimPassiveTrash;
            break;
        case kPassiveInfluenceTypeHunger:
            animID = kMiscAnimPassiveFood;
            break;
        default:
            break;
    }

    bool scale = false;
    GetMiscAnimRef(m_pPerson, animID, skill, scale);
}

inline void AwarenessManager::getAwarenessSkillID(int action, int category, const AnimRef*& skill)
{
    int animID = 0;
    skill = NULL;

    if (action == kAwarenessUpperBodyAction)
    {
        switch (category)
        {
            case ObjectModule::kSimMemoryNone:
                animID = 0;
                break;
            case ObjectModule::kSimMemoryFear:
                animID = kMiscAnimAwareFearCower;
                break;
            case ObjectModule::kSimMemoryHate:
                animID = kMiscAnimAwareHateFist;
                break;
            case ObjectModule::kSimMemoryJealousy:
                animID = kMiscAnimAwareJealousySigh;
                break;
            case ObjectModule::kSimMemoryPissedOff:
                animID = kMiscAnimAwarePissedOffScoff;
                break;
            case ObjectModule::kSimMemoryDisgust:
                animID = kMiscAnimAwareDisgustStink;
                break;
            case ObjectModule::kSimMemoryLove:
                animID = kMiscAnimAwareLoveSigh;
                break;
            case ObjectModule::kSimMemoryCrush:
                animID = kMiscAnimAwareCrushBlowKiss;
                break;
            case ObjectModule::kSimMemoryFriendship:
                animID = kMiscAnimAwareFriendshipWave;
                break;
        }

        bool scale = false;
        GetMiscAnimRef(m_pPerson, animID, skill, scale);
    }
    else if (action == kAwarenessWholeBodyAction)
    {
        switch (category)
        {
            case ObjectModule::kSimMemoryNone:
                animID = 0;
                break;
            case ObjectModule::kSimMemoryFear:
                animID = kMiscAnimAwareFearCower;
                break;
            case ObjectModule::kSimMemoryHate:
                animID = kMiscAnimAwareHateFist;
                break;
            case ObjectModule::kSimMemoryJealousy:
                animID = kMiscAnimAwareJealousySigh;
                break;
            case ObjectModule::kSimMemoryPissedOff:
                animID = kMiscAnimAwarePissedOffScoff;
                break;
            case ObjectModule::kSimMemoryDisgust:
                animID = kMiscAnimAwareDisgustStink;
                break;
            case ObjectModule::kSimMemoryLove:
                animID = kMiscAnimAwareLoveSigh;
                break;
            case ObjectModule::kSimMemoryCrush:
                animID = kMiscAnimAwareCrushBlowKiss;
                break;
            case ObjectModule::kSimMemoryFriendship:
                animID = kMiscAnimAwareFriendshipWave;
                break;
        }

        bool scale = false;
        GetMiscAnimRef(m_pPerson, animID, skill, scale);
    }
}

inline bool AwarenessManager::shouldAutoCarry()
{
    bool bRetVal = false;
    if (m_pPerson->GetMotive(kMotiveRain) > 0.0f && m_pSAnimator->GetPortalMode() != SAnimator2::kPortalWalkCrossing &&
        !(m_pAC->ExecutingFlags() & E_AC_SKILL_TRACK) && m_pSim->IsAdult() == true && !m_pPerson->IsGhost() &&
        !m_pPerson->IsInSocialMode() &&
        (!m_pPerson->GetCurrentInteractionStackObject() || m_pPerson->IsRouting() == true))
    {
        bRetVal = true;
    }
    return bRetVal;
}

void AwarenessManager::startAutoCarry()
{
    EACTrack* pTrack = NULL;
    const AnimRef* skill = NULL;
    StdAnimIdx animIndex = kAnimBlank;
    int propID = 0;
    int index = -1;
    bool scale;

    if (m_stateFlags & kStateFlagAutoCarryAnimPending)
    {
        if (_animman.GetRef(m_pendingAnim))
        {
            pTrack = m_pAC->SetTrackAnim(E_AC_AUTO_CARRY_TRACK, m_pendingAnim, E_AC_BLEND_DEFAULT, -1.0f, NULL);
            if (m_PropId != -1)
            {
                m_pSAnimator->AddProp(m_PropId, true);
            }
            ClearPendingCarryAnim();
        }
        else
        {
            return;
        }
    }
    else
    {
        index = m_pSAnimator->getIndexOfPropID(kModel_prop_newspaper);
        if (index != -1)
        {
            animIndex = kAnimOverlayHoldPaperLeftHand;
            propID = kModel_prop_newspaper;
        }

        if (index == -1)
        {
            index = m_pSAnimator->getIndexOfPropID(kModel_prop_umbrella_open);
            if (index != -1)
            {
                animIndex = kAnimOverlayHoldUmbrellaLeftHand;
                propID = kModel_prop_umbrella_open;
            }
        }

        if (index == -1)
        {
            InventoryItems* pInventory = m_pPerson->GetNeighbor()->GetFamily()->GetInventory();
            if (pInventory->GetTokenItemCount(kTokenUmbrella))
            {
                index = m_pSAnimator->getIndexOfPropID(kModel_prop_umbrella_open);
                animIndex = kAnimOverlayHoldUmbrellaLeftHand;
                propID = kModel_prop_umbrella_open;
                m_pPerson->SetRainCarry(cXPerson::kRainItemUmbrella);
            }
            else if (pInventory->GetTokenItemCount(kTokenBananaLeaf))
            {
                index = m_pSAnimator->getIndexOfPropID(kModel_prop_newspaper);
                animIndex = kAnimOverlayHoldPaperLeftHand;
                propID = kModel_prop_newspaper;
                m_pPerson->SetRainCarry(cXPerson::kRainItemBananaLeaf);
            }
        }

        if (animIndex != kAnimBlank)
        {
            GetStdAnimRef(m_pPerson, animIndex, skill, scale);
            if (skill)
            {
                _animman.AddRefAsync(skill->id);
                m_stateFlags |= kStateFlagAutoCarryAnimPending;
                m_pendingAnim = skill->id;
                m_PropId = propID;
                return;
            }
        }
        else
        {
            return;
        }
    }

    if (pTrack)
    {
        m_pAC->SetTrackIntensity(pTrack, kAwarenessSmallEpsilon, true);
        m_pAC->SetTrackSpeed(pTrack, m_timeMultiplier);
        m_pAC->SetTrackBlendSmooth(pTrack, 1.0f, BlendingTweakTool::kCarryBlendTime, kBlendSmoothThreshold);
        m_pSAnimator->lockCarryArmNodes(AdultSimAnimator::s_LeftArmCarryIndexArray, pTrack);
    }

    m_stateFlags |= kStateFlagAutoCarryActive;
    if (m_pSAnimator->getIndexOfPropID(kModel_prop_umbrella_open) >= 0)
    {
        m_stateFlags |= kStateFlagAutoCarryUmbrella;
    }
}

inline void AwarenessManager::endAutoCarry()
{
    int index = 0;
    while (index != -1)
    {
        if (m_stateFlags & kStateFlagAutoCarryUmbrella)
        {
            index = m_pSAnimator->getIndexOfPropID(kModel_prop_umbrella_open);
        }
        else
        {
            index = m_pSAnimator->getIndexOfPropID(kModel_prop_newspaper);
        }

        if (index >= 0)
        {
            m_pSAnimator->RemoveProp(index);
            m_pPerson->SetRainCarry(cXPerson::kRainItemNone);
            m_stateFlags &= ~kStateFlagAutoCarryActive;
        }
    }

    m_stateFlags &= ~kStateFlagAutoCarryUmbrella;
    if (m_pAC->IsTrackValid(E_AC_AUTO_CARRY_TRACK))
    {
        m_pAC->SetTrackBlendSmooth(E_AC_AUTO_CARRY_TRACK, 0.0f, BlendingTweakTool::kCarryBlendTime,
                                   kBlendSmoothThreshold);
    }
}
