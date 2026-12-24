#include "target/game/animation/ik/ik_manager.h"
#include "target/game/animation/ik/ik_data.h"

IKManager::IKManager()
{
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        m_pikData[i] = NULL;
    }
}

void IKManager::SetTargetAngle(SAnimator2::eIKBones eBone, float targetAngle)
{ m_pikData[eBone]->SetTargetAngle(targetAngle); }

void IKManager::AdjustTargetHeight(SAnimator2::eIKBones eBone, EVec3& target, float height)
{
    IKData* pIKData = m_pikData[eBone];
    if (pIKData->IsArm())
    {
        return;
    }

    pIKData->AdjustTargetHeight(target, height);
}

void IKManager::ResetTargetAngles()
{
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i]->IsLeg())
        {
            m_pikData[i]->SetTargetAngle(0.0f);
        }
    }
}

int IKManager::FindBone(bool bIsArm, bool bIsLeft) const
{
    int bone = -1;
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i]->IsArm() == bIsArm && m_pikData[i]->IsLeft() == bIsLeft)
        {
            bone = i;
        }
    }
    return bone;
}

void IKManager::ComputeIK(EAnimController* pAC, EMat4& orient)
{
    for (unsigned int i = 0; i < SAnimator2::kTotalIKBones; i++)
    {
        if (m_pikData[i]->IsIKEnabled())
        {
            m_pikData[i]->ComputeIK(pAC, orient);
        }
    }
}

bool IKManager::LockTarget(SAnimator2::eIKBones eBone, EAnimController* pAC, unsigned int animationResId)
{
    IKData* pIKData = m_pikData[eBone];
    if (!pIKData->IsTargetPosUpdateNeeded())
    {
        return false;
    }

    EMat4 endBoneOrient;
    pAC->CalcNodeOrient(pIKData->GetIKBoneIdx(IKData::kEndBone), endBoneOrient);
    pIKData->SetTargetLockPos(endBoneOrient);
    pIKData->SetAnimationResID(animationResId);
    return true;
}

void IKManager::GetGroundNormal(EVec3& normal) const
{
    const EVec3& leftHand = m_pikData[SAnimator2::kIKLeftHandBone]->GetTargetLockPos();
    const EVec3& leftFoot = m_pikData[SAnimator2::kIKLeftFootBone]->GetTargetLockPos();
    const EVec3& rightHand = m_pikData[SAnimator2::kIKRightHandBone]->GetTargetLockPos();
    const EVec3& rightFoot = m_pikData[SAnimator2::kIKRightFootBone]->GetTargetLockPos();

    EVec3 forward = (leftHand + rightHand) - (leftFoot + rightFoot);
    EVec3 side = (leftHand + leftFoot) - (rightHand + rightFoot);
    normal = forward / side;
    normal.Normalize();
}
