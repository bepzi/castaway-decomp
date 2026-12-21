#ifndef TARGET_GAME_ANIMATION_IK_IK_DATA_BOAR_H
#define TARGET_GAME_ANIMATION_IK_IK_DATA_BOAR_H

#include "target/game/animation/ik/ik_data.h"

class EAnimController;
class EMat4;
class EQuat;
class EVec3;

class IKDataBoar : public IKData
{
public:
    virtual void ComputeIK(EAnimController* pAC, EMat4&);
    virtual void AdjustTargetHeight(EVec3& target, float height) { target.z += height; }
    virtual void SetTargetAngle(float) {}
    virtual void ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ);
};

#endif
