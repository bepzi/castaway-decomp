#include "target/game/animation/chimp_animator.h"
#include "target/game/animation/sanimator2_enums.h"
#include "common/base/core/e_debug.h"
#include "target/game/animation/ik/ik_data_chimp.h"
#include "target/game/animation/awarenessmanager.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/interaction.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/resource/e_ranim.h"
#include "common/base/e_standard_macros.h"
#include "target/game/assets/animations.h"

const unsigned int ChimpAnimator::s_lRequiredAnimations[] = {
    kAnimation_s_idle_loop1,         kAnimation_s_idle_loop2,        kAnimation_s_idle_to_walk_cw135,
    kAnimation_s_idle_to_walk_cw180, kAnimation_s_idle_to_walk_cw45, kAnimation_s_idle_to_walk_cw90,
    kAnimation_s_run_base,           kAnimation_s_turn_cw135,        kAnimation_s_turn_cw180,
    kAnimation_s_turn_cw22half,      kAnimation_s_turn_cw45,         kAnimation_s_turn_cw90,
    kAnimation_s_walk_base,          kAnimation_s_idle_scratch_neck, kAnimation_s_idle_to_sit,
    kAnimation_s_sit_to_idle,        kAnimation_s_idle_sit_loop1,    kAnimation_s_idle_sit_loop2,
    kAnimation_s_idle_sit_loop3,     kAnimation_s_idle_sit_loop4
};
float ChimpAnimator::s_RightArmCarryIndexArray[kChimpNode_Count];
const unsigned int ChimpAnimator::s_nNumRequiredAnimations =
    sizeof(s_lRequiredAnimations) / sizeof(s_lRequiredAnimations[0]);

ChimpAnimator::ChimpAnimator() {}

ChimpAnimator::~ChimpAnimator()
{
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i])
        {
            SAFE_DELETE(m_pikData[i]);
        }
    }
}

void ChimpAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                        unsigned int& outRoot,
                                        unsigned int& outMid,
                                        unsigned int& outEnd)
{
    SAnimator2::GetAllIKBoneIndices(eBone, outRoot, outMid, outEnd);
    switch (eBone)
    {
        case SAnimator2::kIKLeftHandBone:
            outRoot = kChimpNode_l_shoulder;
            outMid = kChimpNode_l_elbow;
            outEnd = kChimpNode_l_wrist;
            break;
        case SAnimator2::kIKLeftFootBone:
            outRoot = kChimpNode_l_hip;
            outMid = kChimpNode_l_knee;
            outEnd = kChimpNode_l_ankle;
            break;
        case SAnimator2::kIKRightHandBone:
            outRoot = kChimpNode_r_shoulder;
            outMid = kChimpNode_r_elbow;
            outEnd = kChimpNode_r_wrist;
            break;
        case SAnimator2::kIKRightFootBone:
            outRoot = kChimpNode_r_hip;
            outMid = kChimpNode_r_knee;
            outEnd = kChimpNode_r_ankle;
            break;
    }
}

bool ChimpAnimator::Initialize(cXPerson* person)
{
    m_pAwarenessManager = new AwarenessManager();
    SAnimator2::Initialize(person);

    GetAnimController().SetRootTransBone(kChimpNode_root);
    GetAnimController().SetRootRotBone(kChimpNode_root);

    SetBoneIndex(kRightHandBoneID, kChimpNode_r_index);
    SetBoneIndex(kLeftHandBoneID, kChimpNode_l_index);
    SetBoneIndex(kHeadBoneID, kChimpNode_head);
    SetBoneIndex(kPelvisBoneID, kChimpNode_spine0);
    SetBoneIndex(kTorsoBoneID, kChimpNode_spine1);
    SetBoneIndex(kRightFootBoneID, kChimpNode_r_foot);
    SetBoneIndex(kLeftFootBoneID, kChimpNode_l_foot);

    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        m_pikData[i] = new IKDataChimp();
        if (i == kIKLeftHandBone || i == kIKRightHandBone)
        {
            m_pikData[i]->SetIsArm(true);
        }
        if (i <= kIKLeftFootBone)
        {
            m_pikData[i]->SetIsLeft(true);
        }
        else
        {
            m_pikData[i]->SetIsLeft(false);
        }
    }

    unsigned int rootBoneIdx;
    unsigned int midBoneIdx;
    unsigned int endBoneIdx;
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        GetAllIKBoneIndices((SAnimator2::eIKBones)i, rootBoneIdx, midBoneIdx, endBoneIdx);
        GetIKData((SAnimator2::eIKBones)i)->Init(rootBoneIdx, midBoneIdx, endBoneIdx);
    }

    GetAnimController().SetMirrorAxis(E_AC_X_AXIS);
    GetAnimController().AddMirrorBonePair(kChimpNode_root, kChimpNode_root);
    GetAnimController().AddMirrorBonePair(kChimpNode_face_jaw, kChimpNode_face_jaw);
    GetAnimController().AddMirrorBonePair(kChimpNode_spine0, kChimpNode_spine0);
    GetAnimController().AddMirrorBonePair(kChimpNode_spine1, kChimpNode_spine1);
    GetAnimController().AddMirrorBonePair(kChimpNode_spine3, kChimpNode_spine3);
    GetAnimController().AddMirrorBonePair(kChimpNode_neck0, kChimpNode_neck0);
    GetAnimController().AddMirrorBonePair(kChimpNode_neck1, kChimpNode_neck1);
    GetAnimController().AddMirrorBonePair(kChimpNode_head, kChimpNode_head);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_hip, kChimpNode_r_hip);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_knee, kChimpNode_r_knee);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_ankle, kChimpNode_r_ankle);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_foot, kChimpNode_r_foot);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_foot_ball, kChimpNode_r_foot_ball);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_clavicle, kChimpNode_r_clavicle);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_shoulder, kChimpNode_r_shoulder);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_elbow, kChimpNode_r_elbow);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_wrist, kChimpNode_r_wrist);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_index, kChimpNode_r_index);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_index_knuckle, kChimpNode_r_index_knuckle);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_mitten, kChimpNode_r_mitten);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_mitten_knuckle, kChimpNode_r_mitten_knuckle);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_thumb, kChimpNode_r_thumb);
    GetAnimController().AddMirrorBonePair(kChimpNode_l_thumb_knuckle, kChimpNode_r_thumb_knuckle);

    m_pAwarenessManager->Init(this, &GetAnimController());
    return true;
}

void ChimpAnimator::setMovementVelocityFromAnimation()
{
    EVec3 vTrans;
    EACTrack tempTrack;
    const AnimRef* SkillId;
    EACTrackNodeStreams* pStreams;
    ERAnim* animPointer;
    float* pVelocity;
    unsigned int valueFlag;
    bool scale;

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

    if (!(m_MotionFlags & valueFlag))
    {
        getWalkRunSkillID(SkillId, scale);
        animPointer = _animman.AddRef(SkillId->id, NULL, 0);
        if (animPointer)
        {
            float duration = getAnimDuration(animPointer);
            duration *= (float)(animPointer->m_nFrames - 2) / (float)(animPointer->m_nFrames - 1);
            if (duration != 0.0f)
            {
                tempTrack.pRAnim = animPointer;
                GetAnimController().CreateStreams(&tempTrack);

                EAnimNodeDataPos* pNodeDataPos = animPointer->m_nodes;
                pStreams = tempTrack.nodeStreams;
                for (int i = 0; i < kChimpNode_root; i++)
                {
                    pNodeDataPos++;
                    pStreams++;
                }

                int trans = pNodeDataPos->trans;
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
                        distance *= kFracsPerTile;
                        *pVelocity = distance / duration;
                    }
                }

                GetAnimController().DestroyStreams(&tempTrack);
            }
            else
            {
                _animman.DelRef(animPointer, EResourceManager::ENABLE_CACHING);
                tempTrack.pRAnim = NULL;
            }

            m_MotionFlags |= valueFlag;
        }
    }
}

void ChimpAnimator::Update() { SAnimator2::Update(); }

void ChimpAnimator::lockCarryArmNodes(float* pNodeList, int eTrkFlag)
{
    int nNodes = GetAnimController().GetNodeCount();
    if (nNodes > kChimpNode_Count)
    {
        nNodes = kChimpNode_Count;
    }

    GetAnimController().SetTrackBlendFactors((eTrackFlags)eTrkFlag, pNodeList);
}

void ChimpAnimator::lockCarryArmNodes(float* pNodeList, EACTrack* pTrack)
{
    int nNodes = GetAnimController().GetNodeCount();
    if (nNodes > kChimpNode_Count)
    {
        nNodes = kChimpNode_Count;
    }

    GetAnimController().SetTrackBlendFactors(pTrack, pNodeList);
}

TreeReturnCode ChimpAnimator::CarryBehavior(const AnimateNewParam* param,
                                            short animID,
                                            const AnimRef*& skill,
                                            StackElem* elem)
{
    bool scale;
    float fBlendTime = 0.0f;
    if (param->GetBehavior() == kAnimateBehaviorBlendedCarry)
    {
        fBlendTime = BlendingTweakTool::kCarryBlendTime;
    }

    if (animID == 0)
    {
        if (GetAnimController().IsTrackValid(E_AC_CARRY_TRACK))
        {
            GetAnimController().SetTrackBlendSmooth(E_AC_CARRY_TRACK, 0.0f, fBlendTime, kBlendSmoothThreshold);
        }

        if (m_StateFlags & kStateFlagDefaultCarry)
        {
            m_StateFlags |= kStateFlagDefaultCarryReplaced;
            m_StateFlags &= ~kStateFlagDefaultCarry;
        }
        else
        {
            m_StateFlags &= ~kStateFlagCustomCarry;
        }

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

    EACTrack* pTrack = GetAnimController().SetTrackAnim(E_AC_CARRY_TRACK, skill->id, E_AC_BLEND_DEFAULT, -1.0f, NULL);
    UpdateTrackScale(pTrack, scale);
    GetAnimController().SetTrackIntensity(pTrack, s_minIntensity, true);
    GetAnimController().SetTrackBlendSmooth(pTrack, 1.0f, fBlendTime, kBlendSmoothThreshold);
    lockCarryArmNodes(s_RightArmCarryIndexArray, pTrack);

    if (param->GetBackwards() == true)
    {
        GetAnimController().SetTrackSpeed(pTrack, -m_TimeMultiplier);
        GetAnimController().SetTrackPos(pTrack, 1.0f, true);
    }
    else
    {
        GetAnimController().SetTrackSpeed(pTrack, m_TimeMultiplier);
    }

    m_StateFlags |= kStateFlagCustomCarry;
    m_StateFlags &= ~kStateFlagDefaultCarry;
    UpdateAnimationValidity();
    return kTrueComplete;
}

void ChimpAnimator::handleMoodAnimations() {}

void ChimpAnimator::InitStaticAnimationElements()
{
    memset(s_RightArmCarryIndexArray, 0, sizeof(s_RightArmCarryIndexArray));
    s_RightArmCarryIndexArray[kChimpNode_r_clavicle] = 1.0f;
    s_RightArmCarryIndexArray[kChimpNode_r_shoulder] = 1.0f;
    s_RightArmCarryIndexArray[kChimpNode_r_elbow] = 1.0f;
    s_RightArmCarryIndexArray[kChimpNode_r_index] = 1.0f;
    s_RightArmCarryIndexArray[kChimpNode_r_wrist] = 1.0f;
}

float ChimpAnimator::GetZRotation()
{
    float rot;
    if (m_AnimState == SAnimator2::kAnimStateSMStartShuffle || m_AnimState == SAnimator2::kAnimStateSMEndShuffle)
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
            EACTrack* pTrack = m_pMonitoredTrack;
            if (pTrack && (pTrack->flags & E_AC_SHUFFLE_TRACK))
            {
                blendinfactor = 1.0f - pTrack->intensity;
                lastDir += m_DirCompensation * pTrack->pos / pTrack->animDef.fps;
            }
        }
        else
        {
            blendinfactor = m_MotionBlendingFactor;
        }

        float difference = lastDir - m_Dir;
        difference = EABS(difference);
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

static const float kChimpMoveWalkVelocity = 16.0f;
static const float kChimpMoveRunVelocity = 72.0f;

float ChimpAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    float fVelocity = kChimpMoveWalkVelocity;
    switch (style)
    {
        case kWalkingStyle:
            fVelocity = kChimpMoveWalkVelocity;
            break;
        case kFreeMoveWalkStyle:
            fVelocity = kChimpMoveWalkVelocity;
            break;
        case kTiredWalkStyle:
            fVelocity = m_TiredWalkVelocity;
            break;
        case kBladderLowWalkStyle:
            fVelocity = m_BladderLowWalkVelocity;
            break;
        case kRunningStyle:
        case kImmediateRunStyle:
            fVelocity = kChimpMoveRunVelocity;
            break;
        case kFreeMoveRunStyle:
            fVelocity = kChimpMoveRunVelocity;
            break;
        case kPreSidestepStyle:
        case kPostSidestepStyle:
            fVelocity = 0.0f;
            break;
        case kSidestepStyle:
            fVelocity = DirectControlTweakTool::kRoutingSidestepVelocity;
            break;
    }
    return fVelocity;
}

void ChimpAnimator::UpdateSimDirection(float dir)
{
    m_Dir = dir;
    while (m_Dir > PI)
    {
        m_Dir -= TWO_PI;
    }
    while (m_Dir <= -PI)
    {
        m_Dir += TWO_PI;
    }
}

bool ChimpAnimator::rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir)
{
    bool bRetVal = false;
    if (!(m_AnimState == SAnimator2::kAnimStateSMStartShuffle || m_AnimState == SAnimator2::kAnimStateSMEndShuffle) ||
        m_PortalWalkMode != kPortalWalkNone)
    {
        float TurnRate = GetTurnRate();
        float DeltaMovement = DeltaTime * TurnRate;
        if (DeltaMovement >= fabsf(DeltaDir))
        {
            m_Dir = DesiredDir;
            setPersonDirection(m_Dir);
            bRetVal = true;
        }
        else
        {
            float RotateDirection = 0.0f;
            if (DeltaDir != 0.0f)
            {
                RotateDirection = DeltaDir < 0.0f ? -1.0f : 1.0f;
            }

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
            if (m_AnimState == SAnimator2::kAnimStateSMEndShuffle)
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

float ChimpAnimator::GetWalkToRunDistance() { return 8.0f; }

float ChimpAnimator::GetRunToWalkDistance() { return 64.0f; }

static const unsigned int kMaxSitIdles = 4;
static const unsigned int kMaxStandIdles = 3;

int ChimpAnimator::selectRandomIdle()
{
    bool bCurSitting = IsCurrentlySitting();
    if (m_bIsSitting != bCurSitting)
    {
        m_bIsSitting = bCurSitting;
    }

    E_ASSERT(m_pPerson);
    cXObject* pObj = m_pPerson->GetCurrentAction().GetIconObject();
    cXPerson* pSocialPerson = NULL;
    if (pObj)
    {
        pSocialPerson = pObj->GetPerson();
    }

    int desiredAnim = 0;
    if (m_bIsSitting)
    {
        if (m_nStandOrSitCount > kMaxSitIdles || pSocialPerson)
        {
            m_nStandOrSitCount = 0;
            desiredAnim = SelectRandomIdleStand(true);
            m_bIsSitting = false;
        }
        else
        {
            desiredAnim = SelectRandomIdleSit(false);
        }
    }
    else if (m_nStandOrSitCount > kMaxStandIdles && !pSocialPerson)
    {
        m_nStandOrSitCount = 0;
        desiredAnim = SelectRandomIdleSit(true);
        m_bIsSitting = true;
    }
    else
    {
        desiredAnim = SelectRandomIdleStand(false);
    }

    m_nStandOrSitCount++;
    return desiredAnim;
}

int ChimpAnimator::SelectRandomIdleSit(bool bForce)
{
    int desiredAnim;
    if (bForce)
    {
        desiredAnim = kChimpAnimIdleToSit;
    }
    else
    {
        int animOffset = rand() % (kChimpAnimIdleSitLoop4 - kChimpAnimIdleSitLoop1 + 1);
        desiredAnim = kChimpAnimIdleSitLoop1 + animOffset;
    }
    return desiredAnim;
}

int ChimpAnimator::SelectRandomIdleStand(bool bForce)
{
    int desiredAnim;
    if (bForce)
    {
        desiredAnim = kChimpAnimSitToIdle;
    }
    else
    {
        int animOffset = rand() % (kChimpAnimIdleScratchNeck - kChimpAnimIdleLoop1 + 1);
        desiredAnim = kChimpAnimIdleLoop1 + animOffset;
    }
    return desiredAnim;
}

bool ChimpAnimator::IsCurrentlySitting()
{
    if (!(m_pSim->GetAnimController()->ExecutingFlags() & E_AC_IS_IDLE_TRACK))
    {
        return false;
    }

    EACTrack* pCurTrack = m_pSim->GetAnimController()->GetExecutingTrack();
    unsigned int curResId = pCurTrack->pRAnim->GetResId();
    const AnimRef* skillId;
    bool scale;
    for (unsigned int i = kAnimMotiveFunLowBoredIdle; i < kAnimMotiveSocialLowTalktoselfIdle + 1; i++)
    {
        GetStdAnimRef(m_pPerson, (StdAnimIdx)i, skillId, scale);
        if (curResId == skillId->id)
        {
            return true;
        }
    }

    GetStdAnimRef(m_pPerson, kAnimImpatientIdle, skillId, scale);
    return curResId == skillId->id;
}

static const float kSitToIdleBlendTime = 0.3f;

TreeReturnCode ChimpAnimator::TryAnimate(StackElem* elem, const AnimateNewParam* param)
{
    const AnimRef* skillId;
    bool scale;
    bool transComplete;
    if (IsCurrentlySitting())
    {
        GetStdAnimRef(m_pPerson, kAnimImpatientSocial, skillId, scale);
        m_pSim->GetAnimController()->SetTrackAnim(E_AC_IDLE_TRACK, skillId->id, E_AC_BLEND_DEFAULT, kSitToIdleBlendTime,
                                                  NULL);
        return kEngaged;
    }

    if (IsInSitToStandTransition(transComplete) && !transComplete)
    {
        return kEngaged;
    }
    return SAnimator2::TryAnimate(elem, param);
}

bool ChimpAnimator::IsInSitToStandTransition(bool& transComplete)
{
    transComplete = false;
    EACTrack* pCurTrack = m_pSim->GetAnimController()->GetExecutingTrack();
    if (!pCurTrack)
    {
        return false;
    }

    unsigned int curResId = pCurTrack->pRAnim->GetResId();
    const AnimRef* skillId;
    bool scale;
    GetStdAnimRef(m_pPerson, kAnimImpatientSocial, skillId, scale);
    if (skillId->id == curResId)
    {
        transComplete = m_pSim->GetAnimController()->IsTrackAnimComplete(E_AC_IS_IDLE_TRACK);
        return true;
    }
    return false;
}

bool ChimpAnimator::IsPlayingSittingAnim()
{
    bool transAnimComplete;
    if (IsInSitToStandTransition(transAnimComplete))
    {
        return transAnimComplete == false;
    }
    return IsCurrentlySitting();
}

void ChimpAnimator::handleSitToIdleAnimation()
{
    if (IsCurrentlySitting())
    {
        const AnimRef* skillId;
        bool scale;
        GetStdAnimRef(m_pPerson, kAnimImpatientSocial, skillId, scale);
        m_pSim->GetAnimController()->SetTrackAnim(E_AC_IDLE_TRACK, skillId->id, E_AC_BLEND_DEFAULT, kSitToIdleBlendTime,
                                                  NULL);
    }
}

void ChimpAnimator::AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient)
{
    float socialModeDelta = GetSocialModeDelta();
    bool isFrontBackLower = IsFrontBackLower();
    float deltaOffset = GetIKLeftRightDelta();
    float deltaFrontBackOffset = GetIKFrontBackDelta();

    if (pIKData->IsLeft())
    {
        if (!IsLeftBoneLower())
        {
            if (pIKData->IsArm())
            {
                float totalDelta = socialModeDelta + deltaOffset;
                if (isFrontBackLower && !IsFrontBoneLower())
                {
                    totalDelta += deltaFrontBackOffset;
                }
                totalDelta *= 1.0f / kFracsPerTile;
                pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
            }
            else
            {
                float totalDelta = socialModeDelta + deltaOffset;
                if (isFrontBackLower && IsFrontBoneLower())
                {
                    totalDelta += deltaFrontBackOffset;
                }
                totalDelta *= 1.0f / kFracsPerTile;
                pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
            }
        }
        else if (pIKData->IsArm())
        {
            float totalDelta = socialModeDelta;
            if (isFrontBackLower && !IsFrontBoneLower())
            {
                totalDelta += deltaFrontBackOffset;
            }
            totalDelta *= 1.0f / kFracsPerTile;
            pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
        }
        else
        {
            float totalDelta = socialModeDelta;
            if (isFrontBackLower && IsFrontBoneLower())
            {
                totalDelta += deltaFrontBackOffset;
            }
            totalDelta *= 1.0f / kFracsPerTile;
            pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
        }
    }
    else if (IsLeftBoneLower())
    {
        if (pIKData->IsArm())
        {
            float totalDelta = socialModeDelta + deltaOffset;
            if (isFrontBackLower && !IsFrontBoneLower())
            {
                totalDelta += deltaFrontBackOffset;
            }
            totalDelta *= 1.0f / kFracsPerTile;
            pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
        }
        else
        {
            float totalDelta = socialModeDelta + deltaOffset;
            if (isFrontBackLower && IsFrontBoneLower())
            {
                totalDelta += deltaFrontBackOffset;
            }
            totalDelta *= 1.0f / kFracsPerTile;
            pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
        }
    }
    else if (pIKData->IsArm())
    {
        float totalDelta = socialModeDelta;
        if (isFrontBackLower && !IsFrontBoneLower())
        {
            totalDelta += deltaFrontBackOffset;
        }
        totalDelta *= 1.0f / kFracsPerTile;
        pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
    }
    else
    {
        float totalDelta = socialModeDelta;
        if (isFrontBackLower && IsFrontBoneLower())
        {
            totalDelta += deltaFrontBackOffset;
        }
        totalDelta *= 1.0f / kFracsPerTile;
        pIKData->AdjustTargetHeight(endBoneOrient[3], totalDelta);
    }
}
