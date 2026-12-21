#ifndef TARGET_GAME_ANIMATION_BOAR_ANIMATOR_H
#define TARGET_GAME_ANIMATION_BOAR_ANIMATOR_H

#include "target/game/simulator/core/object_enums.h"
#include "target/game/assets/skeleton_enums.h"
#include "target/game/animation/sanimator2.h"

struct AnimRef;
class AnimateNewParam;
class EMat4;
class ERC;
class IKData;
class StackElem;
class cXPerson;

class BoarAnimator : public SAnimator2
{
public:
    static const unsigned int s_lRequiredAnimations[12];
    static const unsigned int s_nNumRequiredAnimations;

public:
    virtual ~BoarAnimator();
    virtual bool Initialize(cXPerson* person);
    virtual void Update();
    virtual void DrawCensor(ERC*) {}
    virtual float GetZRotation();
    virtual float GetXRotation();
    virtual bool rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir);
    virtual void handleMoodAnimations();
    virtual float GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual float GetMinWalkTurnRadius() const { return 0.12125f; }
    virtual void UpdateSimDirection(float dir);
    virtual float GetWalkToRunDistance();
    virtual float GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual TreeReturnCode CarryBehavior(const AnimateNewParam* param,
                                         short animID,
                                         const AnimRef*& skill,
                                         StackElem* elem);
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                     unsigned int& outRoot,
                                     unsigned int& outMid,
                                     unsigned int& outEnd);
    virtual float GetFrontBackMulFactorForRaycast() { return 2.0f; }
    virtual bool IsSmoothRouteEnabled() { return false; }
    virtual float ComputeOffset();
    virtual void AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient);
    BoarAnimator();
    static void InitStaticAnimationElements();

    static float s_RightArmCarryIndexArray[kBoarNode_Count];
};

#endif
