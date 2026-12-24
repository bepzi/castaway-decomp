#ifndef TARGET_GAME_ANIMATION_AWARENESSMANAGER_H
#define TARGET_GAME_ANIMATION_AWARENESSMANAGER_H

#include "common/base/core/e_quat.h"
#include "common/base/core/e_vec3.h"

struct AnimRef;
struct EACNodeState;
class EACTrack;
class EAnimController;
class EMat4;
class ERCharacter;
class ESim;
class EVec3;
class SAnimator2;
class cXObject;
class cXPerson;

class AwarenessManager
{
public:
    enum MemorySpriteID
    {
        kSpriteEmotionsFear = 903,
        kSpriteEmotionsHate = 904,
        kSpriteEmotionsJealousy = 905,
        kSpriteEmotionsPissedOff = 906,
        kSpriteEmotionsDisgust = 907,
        kSpriteEmotionsLove = 908,
        kSpriteEmotionsCrush = 909,
        kSpriteEmotionsFriend = 910
    };
    enum MiscAnimID
    {
        kMiscAnimAwareCrushBlowKiss = 307,
        kMiscAnimAwareDisgustStink = 308,
        kMiscAnimAwareFearCower = 309,
        kMiscAnimAwareFriendshipWave = 310,
        kMiscAnimAwareHateFist = 311,
        kMiscAnimAwareJealousySigh = 312,
        kMiscAnimAwareLoveSigh = 313,
        kMiscAnimAwarePissedOffScoff = 314,
        kMiscAnimPassiveFood = 320,
        kMiscAnimPassiveStereo = 321,
        kMiscAnimPassiveTrash = 322
    };
    enum eAwarenessAction
    {
        kAwarenessNone = 0,
        kAwarenessHeadTurn = 1,
        kAwarenessUpperBodyAction = 2,
        kAwarenessWholeBodyAction = 3,

        kAwarenessNumAwarenessActions
    };
    enum StateFlag
    {
        kStateFlagPlayerControl = 1 << 0,
        kStateFlagTurning = 1 << 1,
        kStateFlagTurnStartPending = 1 << 2,
        kStateFlagTurnEnding = 1 << 3,
        kStateFlagMemoryAwarenessAnimPending = 1 << 4,
        kStateFlagToldAwareOfObject = 1 << 5,
        kStateFlagPassiveInfluenceAnimLoading = 1 << 6,
        kStateFlagPassiveInfluenceTarget = 1 << 7,
        kStateFlagPassiveInfluenceAnimStarted = 1 << 8,
        kStateFlagAutoCarryActive = 1 << 9,
        kStateFlagAutoCarryUmbrella = 1 << 10,
        kStateFlagAwareOfObjectKilled = 1 << 11,
        kStateFlagAutoCarryAnimPending = 1 << 12,
    };

public:
    virtual void Init(SAnimator2* pSAnimator, EAnimController* pAC);
    virtual ~AwarenessManager();
    virtual EQuat GetFirstNodeRotation(float deltaTime, const EVec3& maxFirstNodeRotation);
    virtual EQuat GetSecondNodeRotation(const EVec3& maxFirstNodeRotation) const;
    virtual void handleAwarenessTurningAnimation();
    virtual bool SetAwarenessTargetAngle(cXObject* awarenessTargetObject);
    virtual void RelationshipAwarenessCheck(unsigned int animState);
    virtual void RainAwarenessCheck();
    virtual void PassiveInfluenceAwarenessCheck(unsigned int animState);
    virtual bool StartPassiveInfluenceAnimation(const AnimRef* SkillId);
    virtual int CanSeePlayer();
    virtual void startAutoCarry();
    AwarenessManager::eAwarenessAction GetAwarenessAction() const { return m_awarenessAction; }
    cXObject* GetAwareOfObject() { return m_pAwareOfObject; }
    bool IsMemoryAwarenessAnimPending() const { return (m_stateFlags & kStateFlagMemoryAwarenessAnimPending) != 0; }
    bool IsAutoCarryActive() const { return (m_stateFlags & kStateFlagAutoCarryActive) != 0; }
    void SetTimeMultiplier(float timeMultiplier) { m_timeMultiplier = timeMultiplier; }
    void SetPauseMultiplier(float pauseMultiplier) { m_pauseMultiplier = pauseMultiplier; }
    AwarenessManager();
    void Reset();
    void ClearPendingCarryAnim();
    void AwarenessCheck(unsigned int animState);
    void handleAwarenessAnimations(unsigned int animState);
    static void SetIsRaining(bool newVal);
    bool AwarenessAutoRunCheck(float fRouteDistance) const;
    void SetPlayerControl(bool isPlayerControlled);
    static void AwarenessAnimateHeadLeadsMotion(unsigned int userParam,
                                                EACTrack* track,
                                                const EMat4& mat,
                                                ERCharacter* ch,
                                                EACNodeState* nodes);
    static void AwarenessAnimateTorsoLeadsMotion(unsigned int userParam,
                                                 EACTrack* track,
                                                 const EMat4& mat,
                                                 ERCharacter* ch,
                                                 EACNodeState* nodes);
    void handlePassiveInfluenceAnimation(unsigned int animState);
    void handleMemoryAwarenessAnimation(unsigned int animState);
    bool SetAwareOfObject(cXObject* obj);
    bool SetAwareOfObjectKilled(cXObject* obj);
    bool ClearAwareOfObject(cXObject* obj);
    bool IsTimeToCheckMemoryAwareness(unsigned int animState);
    bool ShouldAwarenessBeActive(unsigned int animState);
    void GetActiveMemoryCategory(cXObject* obj, int& outputMemoryCategory, int& outputMemoryCategoryValue);
    void StartMemoryAwarenessSprite();
    bool SetPendingMemoryAwarenessAnim(AwarenessManager::eAwarenessAction action, int category);
    void StartMemoryAwarenessAnimation(AwarenessManager::eAwarenessAction awarenessAction, int category);
    void SetMemoryAwarenessActionToTry(cXObject* obj);
    void ClearPendingMemoryAwarenessAnim();
    void MemoryAwarenessClearAction();
    bool IsMemoryAwarenessAnimDone();
    void UpdateAwarenessAngle(unsigned int animState);
    void MemoryAwarenessCheck(unsigned int animState);
    void StopPassiveInfluenceAnimation();
    cXObject* GetPlayerObject(int) const;
    float GetDeltaAngleToTargetObject(cXObject* awarenessTargetObject);
    void getPassiveInfluenceSkillID(signed char skillType, const AnimRef*& skill);
    void getAwarenessSkillID(int action, int category, const AnimRef*& skill);
    bool shouldAutoCarry();
    void endAutoCarry();

protected:
    unsigned int m_stateFlags;
    SAnimator2* m_pSAnimator;
    EAnimController* m_pAC;
    EVec3 m_faceRot;
    float m_timeFromLastAwarenessCheck;
    int m_activeMemoryCategory;
    AwarenessManager::eAwarenessAction m_awarenessAction;
    cXObject* m_pAwareOfObject;
    EVec3 m_GoalAwarenessDirection;
    int m_headBoneIndex;
    int m_torsoBoneIndex;
    float m_timeMultiplier;
    float m_pauseMultiplier;
    cXPerson* m_pPerson;
    ESim* m_pSim;
    unsigned int m_pendingAnim;
    unsigned int m_pendingMemoryAwarenessAnim;
    int m_PropId;
    float m_HungerTimer;
    const AnimRef* m_PassiveInfluenceSkill;

    static float kMaxDistance;
    static float kAwarenessSmallEpsilon;
};

#endif
