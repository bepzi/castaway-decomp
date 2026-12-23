#ifndef TARGET_GAME_ANIMATION_CHIMP_ANIMATOR_H
#define TARGET_GAME_ANIMATION_CHIMP_ANIMATOR_H

#include "target/game/simulator/core/object_enums.h"
#include "target/game/assets/skeleton_enums.h"
#include "target/game/animation/sanimator2.h"

struct AnimRef;
class AnimateNewParam;
class EACTrack;
class EMat4;
class ERC;
class IKData;
class StackElem;
class cXPerson;

class ChimpAnimator : public SAnimator2
{
public:
    static const unsigned int s_lRequiredAnimations[];
    static const unsigned int s_nNumRequiredAnimations;

public:
    virtual ~ChimpAnimator();
    virtual bool Initialize(cXPerson* person);
    virtual void Update();
    virtual TreeReturnCode TryAnimate(StackElem* elem, const AnimateNewParam* param);
    virtual void DrawCensor(ERC*) {}
    virtual float GetZRotation();
    virtual bool rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir);
    virtual void handleSitToIdleAnimation();
    virtual void handleMoodAnimations();
    virtual void lockCarryArmNodes(float* pNodeList, EACTrack* pTrack);
    virtual void lockCarryArmNodes(float* pNodeList, int eTrkFlag);
    virtual float GetMovementVelocityFromStyle(SAnimator2::eWalkRunStyle style);
    virtual float GetMinWalkTurnRadius() const { return 0.12125f; }
    virtual void UpdateSimDirection(float dir);
    virtual float GetWalkToRunDistance();
    virtual float GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual int selectRandomIdle();
    virtual TreeReturnCode CarryBehavior(const AnimateNewParam* param,
                                         short animID,
                                         const AnimRef*& skill,
                                         StackElem* elem);
    virtual bool IsPlayingSittingAnim();
    virtual bool IsSmoothRouteEnabled() { return false; }
    virtual void GetAllIKBoneIndices(SAnimator2::eIKBones eBone,
                                     unsigned int& outRoot,
                                     unsigned int& outMid,
                                     unsigned int& outEnd);
    virtual void AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient);
    ChimpAnimator();
    static void InitStaticAnimationElements();
    int SelectRandomIdleSit(bool bForce);
    int SelectRandomIdleStand(bool bForce);
    bool IsCurrentlySitting();
    bool IsInSitToStandTransition(bool& transComplete);

    static float s_RightArmCarryIndexArray[kChimpNode_Count];

private:
    bool m_bIsSitting;
    unsigned int m_nStandOrSitCount;
};

#endif
