#ifndef TARGET_GAME_SIMULATOR_CORE_SANIMATOR_H
#define TARGET_GAME_SIMULATOR_CORE_SANIMATOR_H

#include "target/game/simulator/core/object_enums.h"
#include "target/game/simulator/core/treesim.h"

class AnimateNewParam;
class EMat4;
class ERC;
class EShader;
class EVec3;
class IdleAnimateParam;
struct PropRef;
class ReconBuffer;
class StackElem;
class cXObject;
class cXPerson;

class SAnimator
{
public:
    enum BoneIdx
    {
        kRightHandBoneID = 0,
        kLeftHandBoneID = 1,
        kHeadBoneID = 2,
        kPelvisBoneID = 3,
        kTorsoBoneID = 4,
        kSpineBone0ID = 5,
        kSpineBone1ID = 6,
        kSpineBone2ID = 7,
        kNeckBone0ID = 8,
        kNeckBone1ID = 9,
        kLeftFootBoneID = 10,
        kRightFootBoneID = 11,

        kBoneIDMax,
    };
    enum OutfitS2C
    {
        kOutfitNormal = 0,
        kOutfitNaked = 1,
        kOutfitSwimSuit = 2,
        kOutfitJob = 3,
        kOutfitFormal = 4,
        kOutfitSleep = 5,
        kOutfitWorkout = 6,
        kOutfitSciFiJumpsuit = 7,
        kOutfitYeti = 8,
        kOutfitPanda = 9,
        kOutfitRobot = 10,

        kOutfitCount,
    };

public:
    virtual ~SAnimator() {}
    virtual bool Initialize(cXPerson*) = 0;
    virtual void Render(int) = 0;
    virtual void Update() = 0;
    virtual void Reset() = 0;
    virtual void ResetSuits() = 0;
    virtual void SnapToGrid() = 0;
    virtual void ForceLocation() = 0;
    virtual TreeReturnCode TryAnimate(StackElem* elem, const AnimateNewParam* param) = 0;
    virtual TreeReturnCode TryIdleAnimate(StackElem* elem, IdleAnimateParam* param) = 0;
    virtual TreeReturnCode TryChangeSuit() = 0;
    virtual void SetAnimDisplacements(float, float, float) = 0;
    virtual void BeginFollow(float routeDistance) = 0;
    virtual TreeReturnCode FollowOneStep() = 0;
    virtual bool EndFollow() = 0;
    virtual int IsFollowing() = 0;
    virtual int IsInterruptable() = 0;
    virtual int DequeueAnimEvent(int* number) = 0;
    virtual void ReconStream(ReconBuffer* r, int version) = 0;
    virtual void ResetCensorship() = 0;
    virtual void SetPixelated(int) = 0;
    virtual void Dress(const PropRef* pProp) = 0;
    virtual bool PreloadDress(const PropRef* pProp) = 0;
    virtual void Undress(const PropRef* pProp) = 0;
    virtual void GetCarryHandPosAndDir(EVec3&, EVec3&, EMat4&, unsigned int) = 0;
    virtual void DrawProps(ERC*, bool, EShader*) = 0;
    virtual void DrawCensor(ERC* prc) = 0;
    virtual void GetBonePos(BoneIdx, EVec3&) = 0;
    virtual EVec3& GetPos() = 0;
    virtual void GetBonePosAndDirForParticle(unsigned int, EMat4&) = 0;
    virtual void AttachParticleEffect(unsigned int bone, unsigned int effectId, int effectTypeAndFlags) = 0;
    virtual void DetachParticleEffect(unsigned int, unsigned int, int) = 0;
    virtual bool StartParticleEffectFromEdithPrimitive(unsigned int, unsigned int) = 0;
    virtual void SetIdleInitialized(bool) = 0;
    virtual float GetRealDir() = 0;
    virtual bool SetAwareOfObject(cXObject*) = 0;
    virtual bool SetAwareOfObjectKilled(cXObject*) = 0;
    virtual bool ClearAwareOfObject(cXObject*) = 0;
    SAnimator() {}
};

#endif
