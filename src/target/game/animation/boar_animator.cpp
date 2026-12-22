#include "target/game/animation/boar_animator.h"
#include "target/game/animation/ik/ik_data_boar.h"
#include "common/base/e_standard_macros.h"
#include "target/game/assets/animations.h"

const unsigned int BoarAnimator::s_lRequiredAnimations[] = {
    kAnimation_h_idle_loop1,        kAnimation_h_idle_to_walk_cw135, kAnimation_h_idle_to_walk_cw180,
    kAnimation_h_idle_to_walk_cw45, kAnimation_h_idle_to_walk_cw90,  kAnimation_h_run_base,
    kAnimation_h_turn_cw135,        kAnimation_h_turn_cw180,         kAnimation_h_turn_cw22half,
    kAnimation_h_turn_cw45,         kAnimation_h_turn_cw90,          kAnimation_h_walk_base
};
float BoarAnimator::s_RightArmCarryIndexArray[kBoarNode_Count];
const unsigned int BoarAnimator::s_nNumRequiredAnimations =
    sizeof(s_lRequiredAnimations) / sizeof(s_lRequiredAnimations[0]);

BoarAnimator::BoarAnimator() {}

BoarAnimator::~BoarAnimator()
{
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i])
        {
            SAFE_DELETE(m_pikData[i]);
        }
    }
}

void BoarAnimator::GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                       unsigned int& outRoot,
                                       unsigned int& outMid,
                                       unsigned int& outEnd)
{
    SAnimator2::GetAllIKBoneIndices(eBone, outRoot, outMid, outEnd);
    switch (eBone)
    {
        case SAnimator2::kIKLeftHandBone:
            outRoot = kBoarNode_l_shoulder;
            outMid = kBoarNode_l_elbow;
            outEnd = kBoarNode_l_forearm;
            break;
        case SAnimator2::kIKLeftFootBone:
            outRoot = kBoarNode_l_leg_hind;
            outMid = kBoarNode_l_knee_hind;
            outEnd = kBoarNode_l_foot_hind;
            break;
        case SAnimator2::kIKRightHandBone:
            outRoot = kBoarNode_r_shoulder;
            outMid = kBoarNode_r_elbow;
            outEnd = kBoarNode_r_forearm;
            break;
        case SAnimator2::kIKRightFootBone:
            outRoot = kBoarNode_r_leg_hind;
            outMid = kBoarNode_r_knee_hind;
            outEnd = kBoarNode_r_foot_hind;
            break;
    }
}

bool BoarAnimator::Initialize(cXPerson* person)
{
    m_pAwarenessManager = new AwarenessManager;
    SAnimator2::Initialize(person);

    GetAnimController().SetRootTransBone(kBoarNode_root);
    GetAnimController().SetRootRotBone(kBoarNode_root);

    SetBoneIndex(kRightHandBoneID, kBoarNode_r_front_hoof);
    SetBoneIndex(kLeftHandBoneID, kBoarNode_l_front_hoof);
    SetBoneIndex(kHeadBoneID, kBoarNode_head);
    SetBoneIndex(kPelvisBoneID, kBoarNode_spine0);
    SetBoneIndex(kTorsoBoneID, kBoarNode_spine1);
    SetBoneIndex(kRightFootBoneID, kBoarNode_r_foot_hind);
    SetBoneIndex(kLeftFootBoneID, kBoarNode_l_foot_hind);

    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        m_pikData[i] = new IKDataBoar;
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

    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        unsigned int rootBoneIdx;
        unsigned int midBoneIdx;
        unsigned int endBoneIdx;
        GetAllIKBoneIndices((SAnimator2::eIKBones)i, rootBoneIdx, midBoneIdx, endBoneIdx);
        GetIKData((SAnimator2::eIKBones)i)->Init(rootBoneIdx, midBoneIdx, endBoneIdx);
    }

    GetAnimController().SetMirrorAxis(E_AC_X_AXIS);
    GetAnimController().AddMirrorBonePair(kBoarNode_root, kBoarNode_root);
    GetAnimController().AddMirrorBonePair(kBoarNode_face_jaw, kBoarNode_face_jaw);
    GetAnimController().AddMirrorBonePair(kBoarNode_spine0, kBoarNode_spine0);
    GetAnimController().AddMirrorBonePair(kBoarNode_spine1, kBoarNode_spine1);
    GetAnimController().AddMirrorBonePair(kBoarNode_spine2, kBoarNode_spine2);
    GetAnimController().AddMirrorBonePair(kBoarNode_neck0, kBoarNode_neck0);
    GetAnimController().AddMirrorBonePair(kBoarNode_neck1, kBoarNode_neck1);
    GetAnimController().AddMirrorBonePair(kBoarNode_head, kBoarNode_head);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_hip_hind, kBoarNode_l_hip_hind);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_knee_hind, kBoarNode_l_knee_hind);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_foot_hind, kBoarNode_l_foot_hind);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_toe_hind, kBoarNode_l_toe_hind);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_hind_hoof, kBoarNode_l_hind_hoof);
    GetAnimController().AddMirrorBonePair(kBoarNode_ear_r, kBoarNode_ear_l);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_shoulder, kBoarNode_l_shoulder);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_forearm, kBoarNode_l_forearm);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_elbow, kBoarNode_l_elbow);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_finger, kBoarNode_l_finger);
    GetAnimController().AddMirrorBonePair(kBoarNode_r_front_hoof, kBoarNode_l_front_hoof);
    GetAnimController().AddMirrorBonePair(kBoarNode_face_mouth_corner_r, kBoarNode_face_mouth_corner_l);
    GetAnimController().AddMirrorBonePair(kBoarNode_face_mouth_upper_r, kBoarNode_face_mouth_upper_l);

    m_pAwarenessManager->Init(this, &GetAnimController());
    return true;
}

void BoarAnimator::setMovementVelocityFromAnimation()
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
            duration = duration * ((float)(animPointer->m_nFrames - 2) / (float)(animPointer->m_nFrames - 1));
            if (duration != 0.0f)
            {
                tempTrack.pRAnim = animPointer;
                GetAnimController().CreateStreams(&tempTrack);

                EAnimNodeDataPos* pNodeDataPos = animPointer->m_nodes;
                int trans = ((EAnimNodeDataPos*)animPointer->m_nodes)[kBoarNode_root].trans;
                pStreams = tempTrack.nodeStreams;
                if (trans != 0)
                {
                    if (trans > 0)
                    {
                        vTrans = *(EVec3*)&animPointer->m_constantData[trans];
                    }
                    else
                    {
                        vTrans = pStreams[kBoarNode_root].pTransDecomp->GetFrame(animPointer->m_nFrames - 2);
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

void BoarAnimator::Update() { SAnimator2::Update(); }

TreeReturnCode BoarAnimator::CarryBehavior(const AnimateNewParam* param,
                                           short animID,
                                           const AnimRef*& skill,
                                           StackElem* elem)
{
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
            m_StateFlags = (m_StateFlags | kStateFlagDefaultCarryReplaced) & ~kStateFlagDefaultCarry;
        }
        else
        {
            m_StateFlags &= ~kStateFlagCustomCarry;
        }

        UpdateAnimationValidity();
        return kTrueComplete;
    }

    bool scale;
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

    m_StateFlags = (m_StateFlags | kStateFlagCustomCarry) & ~kStateFlagDefaultCarry;
    UpdateAnimationValidity();
    return kTrueComplete;
}

void BoarAnimator::handleMoodAnimations() {}

void BoarAnimator::InitStaticAnimationElements()
{
    memset(s_RightArmCarryIndexArray, 0, sizeof(s_RightArmCarryIndexArray));
    s_RightArmCarryIndexArray[kBoarNode_r_shoulder] = 1.0f;
    s_RightArmCarryIndexArray[kBoarNode_r_front_hoof] = 1.0f;
    s_RightArmCarryIndexArray[kBoarNode_r_elbow] = 1.0f;
    s_RightArmCarryIndexArray[kBoarNode_r_forearm] = 1.0f;
    s_RightArmCarryIndexArray[kBoarNode_r_finger] = 1.0f;
}

float BoarAnimator::GetZRotation()
{
    float lastDir;
    if (m_AnimState == SAnimator2::kAnimStateSMStartShuffle || m_AnimState == SAnimator2::kAnimStateSMEndShuffle)
    {
        if (GetAnimController().ExecutingFlags() & E_AC_SHUFFLE_TRACK)
        {
            float trackFrames = GetAnimController().GetTrackFrame(E_AC_SHUFFLE_TRACK);
            return m_LastDir + trackFrames * (0.03333333f * m_DirCompensation);
        }

        m_StateFlags &= ~kStateFlagTurnStarted;
        return m_LastDir;
    }

    if ((m_StateFlags & kStateFlagWalkRunFadeIn) || (m_StateFlags & kStateFlagWalkToTurn))
    {
        float blendinfactor = 0.0f;
        lastDir = m_LastDir;
        if (m_StateFlags & kStateFlagWalkToTurn)
        {
            if (m_pMonitoredTrack && (m_pMonitoredTrack->flags & E_AC_SHUFFLE_TRACK))
            {
                blendinfactor = 1.0f - m_pMonitoredTrack->intensity;
                lastDir += m_DirCompensation * m_pMonitoredTrack->pos / m_pMonitoredTrack->animDef.fps;
            }
        }
        else
        {
            blendinfactor = m_MotionBlendingFactor;
        }

        float rot = lastDir - m_Dir;
        rot = EABS(rot);
        if (rot > PI)
        {
            if (lastDir < 0.0f)
            {
                rot = lastDir * (1.0f - blendinfactor) + blendinfactor * (-TWO_PI + m_Dir);
            }
            else
            {
                rot = lastDir * (1.0f - blendinfactor) + blendinfactor * (TWO_PI + m_Dir);
            }
        }
        else
        {
            rot = lastDir * (1.0f - blendinfactor) + m_Dir * blendinfactor;
        }

        while (rot < -PI)
        {
            rot += TWO_PI;
        }
        while (rot > PI)
        {
            rot -= TWO_PI;
        }

        return rot;
    }

    return m_Dir;
}

static const float kBoarMoveWalkVelocity = 28.8f;
static const float kBoarMoveRunVelocity = 64.0f;

float BoarAnimator::GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style)
{
    float fVelocity = kBoarMoveWalkVelocity;
    switch (style)
    {
        case kWalkingStyle:
            return fVelocity;
        case kFreeMoveWalkStyle:
            return fVelocity;
        case kTiredWalkStyle:
            return m_TiredWalkVelocity;
        case kBladderLowWalkStyle:
            return m_BladderLowWalkVelocity;
        case kRunningStyle:
        case kImmediateRunStyle:
            return kBoarMoveRunVelocity;
        case kFreeMoveRunStyle:
            return fVelocity;
        case kPreSidestepStyle:
        case kPostSidestepStyle:
            return 0.0f;
        case kSidestepStyle:
            return DirectControlTweakTool::kRoutingSidestepVelocity;
    }
    return fVelocity;
}

void BoarAnimator::UpdateSimDirection(float dir)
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

bool BoarAnimator::rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir)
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
                if (DeltaDir < 0.0f)
                {
                    RotateDirection = -1.0f;
                }
                else
                {
                    RotateDirection = 1.0f;
                }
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

    if (m_TimeMultiplier * m_pauseMultiplier >= 2.0f)
    {
        m_Dir = DesiredDir;
        setPersonDirection(m_Dir);
        bRetVal = true;
    }

    return bRetVal;
}

float BoarAnimator::GetWalkToRunDistance() { return 8.0f; }

float BoarAnimator::GetRunToWalkDistance() { return 64.0f; }

float BoarAnimator::GetXRotation()
{
    if (m_pPerson->IsInSocialMode())
    {
        return 0.0f;
    }
    return GetFootOrientation();
}

float BoarAnimator::ComputeOffset()
{
    float retOffset;
    if (m_pPerson->IsInSocialMode())
    {
        if (IsFrontBackLower())
        {
            retOffset = m_raycast_elevation[kRaycast_Front];
            float o = m_raycast_elevation[kRaycast_Back];
            return retOffset < o ? retOffset : o;
        }

        retOffset = m_raycast_elevation[kRaycast_Left];
        float o = m_raycast_elevation[kRaycast_Right];
        return retOffset < o ? retOffset : o;
    }

    if (IsFrontBackLower())
    {
        retOffset = 0.5f * (m_raycast_elevation[kRaycast_Front] + m_raycast_elevation[kRaycast_Back]);
    }
    else
    {
        retOffset = m_raycast_elevation[kRaycast_Left];
        float o = m_raycast_elevation[kRaycast_Right];
        return retOffset < o ? retOffset : o;
    }

    return retOffset;
}

void BoarAnimator::AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient)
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
