#ifndef TARGET_GAME_ANIMATION_IK_IK_DATA_CHIMP_H
#define TARGET_GAME_ANIMATION_IK_IK_DATA_CHIMP_H

#include "target/game/animation/ik/ik_data.h"

class EAnimController;
class EMat4;
class EQuat;

class IKDataChimp : public IKData
{
public:
    virtual void ComputeIK(EAnimController* pAC, EMat4&);
    virtual void ComputeIKBoneOrient(EAnimController* pAC, EQuat& rootQ, EQuat& midQ);
};

#endif
