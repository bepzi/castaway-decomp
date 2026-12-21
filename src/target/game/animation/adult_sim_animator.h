#ifndef TARGET_GAME_ANIMATION_ADULT_SIM_ANIMATOR_H
#define TARGET_GAME_ANIMATION_ADULT_SIM_ANIMATOR_H

#include "target/game/simulator/core/object_enums.h"
#include "target/game/assets/skeleton_enums.h"
#include "target/game/animation/sanimator2.h"

struct AnimRef;
class AnimateNewParam;
class EACTrack;
class ERC;
class StackElem;
class cXPerson;

class AdultSimAnimator : public SAnimator2
{
public:
    static const unsigned int s_lRequiredAnimations[34];
    static const unsigned int s_nNumRequiredAnimations;

public:
    static const char* GetAutoCarryLabel();
    virtual ~AdultSimAnimator();
    virtual bool Initialize(cXPerson* person);
    virtual void DrawCensor(ERC* prc);
    virtual void handleMoodAnimations();
    virtual void lockHandsUpCarryNodes();
    virtual void lockCarryArmNodes(float* pNodeList, EACTrack* pTrack);
    virtual void lockCarryArmNodes(float* pNodeList, int eTrkFlag);
    virtual float GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual void selectIdleOverlay();
    virtual void startCarry();
    virtual TreeReturnCode CarryBehavior(const AnimateNewParam* param,
                                         short animID,
                                         const AnimRef*& skill,
                                         StackElem* elem);
    virtual void SetFXNodeArrayBlendFactor(EACTrack* pTrack);
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                     unsigned int& outRoot,
                                     unsigned int& outMid,
                                     unsigned int& outEnd);
    AdultSimAnimator();
    static void InitStaticAnimationElements();
    void LoadCarryAsync();
    bool CheckPendingCarryAnimation(const AnimRef*& skill, bool& scale);

    static float s_RightArmCarryIndexArray[kAdultNode_Count];
    static float s_LeftArmCarryIndexArray[kAdultNode_Count];
    static float s_DualArmCarryIndexArray[kAdultNode_Count];
    static float s_HeadIndexArray[kAdultNode_Count];
    static float s_FXNodeIndexArray[kAdultNode_Count];
    static float s_UpperBodyIndexArray[kAdultNode_Count];
};

#endif
