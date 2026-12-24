#ifndef TARGET_GAME_ANIMATION_IK_IK_MANAGER_H
#define TARGET_GAME_ANIMATION_IK_IK_MANAGER_H

#include "target/game/animation/sanimator2.h"

class EAnimController;
class EMat4;
class EVec3;
class IKData;

class IKManager
{
public:
    IKManager();
    void SetIKData(SAnimator2::eIKBones eBone, IKData* pIKData) { m_pikData[eBone] = pIKData; }
    IKData* GetIKData(SAnimator2::eIKBones eBone) const { return m_pikData[eBone]; }
    void SetTargetAngle(SAnimator2::eIKBones eBone, float targetAngle);
    void AdjustTargetHeight(SAnimator2::eIKBones eBone, EVec3& target, float height);
    void ResetTargetAngles();
    int FindBone(bool bIsArm, bool bIsLeft) const;
    void ComputeIK(EAnimController* pAC, EMat4& orient);
    bool LockTarget(SAnimator2::eIKBones eBone, EAnimController* pAC, unsigned int animationResId);
    void GetGroundNormal(EVec3& normal) const;

private:
    IKData* m_pikData[SAnimator2::kTotalIKBones];
};

#endif
