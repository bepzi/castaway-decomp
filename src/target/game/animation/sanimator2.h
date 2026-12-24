#ifndef TARGET_GAME_ANIMATION_SANIMATOR2_H
#define TARGET_GAME_ANIMATION_SANIMATOR2_H

#include <stddef.h>
#include <string.h>

#include "common/base/e_standard_heap.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_redblacktree.h"
#include "target/game/animation/sanimator2_enums.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/simulator/core/object_enums.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/interaction.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/sanimator.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/person.h"
#include "target/game/animation/awarenessmanager.h"
#include "common/base/e_standard_macros.h"

struct AnimParticleData;
struct AnimRef;
class AnimateNewParam;
class AwarenessManager;
class CasSimDescription;
class E3DWindow;
class EACTrack;
class EAnimController;
struct EAnimNote;
class EBoneParticle;
class EBoundSphere;
class EIWallPart;
class EInstance;
class EMat4;
class ERAnim;
class ERModel;
class ERC;
class EShader;
class ESim;
class EVec2;
class EVec3;
class IKData;
class IdleAnimateParam;
struct PropRef;
class REffectsAttachment;
class ReconBuffer;
struct RumbleDataElement;
class SmoothRouteInterpolator;
class StackElem;
class TileList;
class cXObject;
class cXPerson;

struct EPropItem
{
    unsigned int Id;
    bool DrawInWindow;
    ERModel* m_model;
};

enum SurfaceType
{
    kWood = 0,
    kSand = 1,
    kDirt = 2,
    kGrass = 3,
    kLeaves = 4,
    kMud = 5,
    kPebbles = 6,
    kStone = 7,
    kPuddle = 8,
    kSlosh = 9,

    kNumSurfaceType
};

enum ShoeType
{
    kBare = 0,
    kShoe = 1,
    kPaw = 2,
    kHoof = 3,

    kNumShoeType
};

static const float kNoDesiredFacing = -10000.0f;
static const float kFastTimeMultiplier = 2.0f;
static const float kTileMultipleFactor = 16.0f;
static const float kAnimFrameDuration = 0.03333333f;
static const float kFullTurn = TWO_PI;

class SAnimator2 : public SAnimator
{
public:
    enum eAnimState
    {
        kAnimStateSMIdle = 0,
        kAnimStateSMWalkRun = 1,
        kAnimStateSMStartShuffle = 2,
        kAnimStateSMEndShuffle = 3,
        kAnimStateSMSidestep = 4,
        kAnimStateSMSkill = 5,
        kAnimStateSocialModeStance = 6,
        kAnimStateSMSkillIdle = 7,
        kAnimStateFMContainedIdle = 8,
        kAnimStateFMIdle = 9,
        kAnimStateFMImpatientIdle = 10,
        kAnimStateFMRunStop = 11,
        kAnimStateFMTurning = 12,
        kAnimStateFMWalking = 13,
        kAnimStateFMRunning = 14,
        kAnimStateAWStartShuffle = 15,
        kAnimStateAWMiddle = 16,
        kAnimStateAWEndShuffle = 17,
        kAnimStateSMSitIdle = 18,
        kAnimStateFirstFMState = 9,
        kAnimStateFirstFMMovmentState = 13,
        kAnimStateLastFMMovmentState = 14,
        kAnimStateLastFMState = 14,
    };
    enum eFollowMode
    {
        kFollowModeNone = 0,
        kFollowStart = 1,
        kFollowSidestep = 2,
        kFollowMiddle = 3,
        kFollowEnd = 4,
        kFollowDone = 5,
        kAwarenessFollowStart = 6,
        kAwarenessFollowMiddle = 7,
        kAwarenessFollowEnd = 8,
        kFirstAwarenessFollowMode = 6,
    };
    enum PortalWalkMode
    {
        kPortalWalkNone = 0,
        kPortalWalkCrossing = 1,   // the walk ends in another room, so the Sim doesn't slow down for it
        kPortalWalkContinuing = 2, // the walk after a crossing, which starts without a standing turn
    };
    enum eIKBones
    {
        kIKLeftHandBone = 0,
        kIKLeftFootBone = 1,
        kIKRightHandBone = 2,
        kIKRightFootBone = 3,

        kTotalIKBones,
    };
    enum eLocomotionState
    {
        SANIMATOR2_LOCOMOTION_LAND = 0,
        SANIMATOR2_LOCOMOTION_WATER = 1,
    };
    enum eFollowState
    {
        kNotFollowingDestListState = 0,
        kFollowDestListState = 1,
        kCompletedDestListState = 2,
        kErrorFollowingListState = 3,
    };
    enum eRaycastLocation
    {
        kRaycast_Front = 0,
        kRaycast_Left = 1,
        kRaycast_Back = 2,
        kRaycast_Right = 3,

        kRaycastTotal,
    };
    enum StateFlag
    {
        kStateFlagPlayerControl = 1 << 0,
        kStateFlagMotionStarted = 1 << 1,
        kStateFlagWalkRunFadeIn = 1 << 2,
        kStateFlagWalkRunFadeOut = 1 << 3,
        kStateFlagTurnStarted = 1 << 4,
        kStateFlagFollowDone = 1 << 5,
        kStateFlagShuffleRotationStarted = 1 << 6,
        kStateFlagRelationshipEvents = 1 << 7,
        kStateFlagSkillBackwards = 1 << 8,
        kStateFlagFXBackwards = 1 << 9,
        kStateFlagCarrySuspended = 1 << 10,
        kStateFlagDefaultCarry = 1 << 11,
        kStateFlagIdleOverlayActive = 1 << 12,
        kStateFlagIdleOverlaysDisabled = 1 << 13,
        kStateFlagCustomCarry = 1 << 14,
        kStateFlagDefaultCarryReplaced = 1 << 15,
        kStateFlagCleanupParticles = 1 << 16,
        kStateFlagCleanupRelationshipParticles = 1 << 17,
        kStateFlagImpatientIdleLoading = 1 << 18,
        kStateFlagLongIdleLoading = 1 << 19,
        kStateFlagLowMotiveIdlePending = 1 << 20,
        kStateFlagKeepCurrentIdle = 1 << 21,
        kStateFlagDCMotionAnimsLoaded = 1 << 22,
        kStateFlagRunStopStarted = 1 << 23,
        kStateFlagImpatientIdleStarted = 1 << 24,
        kStateFlagSMMotionAnimsLoaded = 1 << 25,
        kStateFlagLongIdleStarted = 1 << 26,
        kStateFlagLowMotiveIdlePlayed = 1 << 27,
        kStateFlagWalkToTurn = 1 << 28,
        kStateFlagStraightSegment = 1 << 29,
        kStateFlagWalkRunStyleChanged = 1 << 30,
        kStateFlagSmoothRouteDisabled = 1 << 31,
    };

    static const int kStateFollowMask = kStateFlagMotionStarted | kStateFlagWalkRunFadeIn | kStateFlagWalkRunFadeOut |
                                        kStateFlagTurnStarted | kStateFlagShuffleRotationStarted;

    enum PendingStateFlag
    {
        kPendingStateFlagIdleOverlay = 1 << 0,
        kPendingStateFlagCarry = 1 << 1,
    };
    enum MotionFlag
    {
        kMotionFlagWalkVelocity = 1 << 0,
        kMotionFlagRunVelocity = 1 << 1,
        kMotionFlagTiredWalkVelocity = 1 << 2,
        kMotionFlagBladderLowWalkVelocity = 1 << 3,
        kMotionFlagSidestepVelocity = 1 << 4,
        kMotionFlagTreadVelocity = 1 << 27,
        kMotionFlagFreeStyleSwimVelocity = 1 << 28,
    };

    static const int kMaxShuffleDir = 5;
    static const int kNumShuffleDirs = 2 * kMaxShuffleDir + 1;
    static const int kMotionTurnDurationShift = 8;

    enum TurnType
    {
        kTurnStationary = 0,
        kTurnMoving = 1
    };

    static const int kNumTurnTypes = 2;

    enum eWalkRunStyle
    {
        kWalkingStyle = 0,
        kRunningStyle = 1,
        kImmediateRunStyle = 2,
        kTiredWalkStyle = 3,
        kBladderLowWalkStyle = 4,
        kPreSidestepStyle = 5,
        kSidestepStyle = 6,
        kPostSidestepStyle = 7,
        kFreeMoveWalkStyle = 8,
        kFreeMoveRunStyle = 9,
    };

    enum TrackCleanupFlag
    {
        kTrackCleanupWalkToTurn = 1 << 0
    };

    static const float s_unknown0;
    static const float s_unknown1;
    static const float s_minIntensity;
    static const float kSimSphereRadius;
    static const int kNumAnimationNames = 8;
    static const int kMaxAnimationNameLength = 128;
    static const int mkFootprintSoundNameLength = 256;

public:
    typedef TRedBlackTree<unsigned int, EBoneParticle*> ParticleTree;
    typedef TRedBlackTree<unsigned int, ParticleTree*> ParticleTreeMap;

    void* operator new(size_t size)
    {
        void* result = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(result, 0, size);
        return result;
    }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }
    virtual ~SAnimator2();
    virtual bool Initialize(cXPerson* pPerson);
    virtual void Render(int);
    virtual void Update();
    virtual void Reset();
    virtual void ResetSuits();
    virtual void SnapToGrid();
    virtual void ForceLocation();
    virtual TreeReturnCode TryAnimate(StackElem* elem, const AnimateNewParam* param);
    virtual TreeReturnCode TryIdleAnimate(StackElem* elem, IdleAnimateParam* param);
    virtual TreeReturnCode TryChangeSuit();
    virtual void SetAnimDisplacements(float, float, float);
    virtual void BeginFollow(float routeDistance);
    virtual TreeReturnCode FollowOneStep();
    virtual bool EndFollow();
    virtual int IsFollowing();
    virtual int IsInterruptable();
    virtual int DequeueAnimEvent(int* number);
    virtual void ReconStream(ReconBuffer* r, int version);
    virtual int GetCurDestNode() { return m_CurrentDestNode; }
    virtual void ResetCensorship() {}
    virtual void SetPixelated(int) {}
    virtual float GetRealDir() { return m_Dir; }
    virtual void Dress(const PropRef* pProp);
    virtual bool PreloadDress(const PropRef* pProp);
    virtual void Undress(const PropRef* pProp);
    virtual void GetCarryHandPosAndDir(EVec3& Pos, EVec3& Dir, EMat4& posDirMat, unsigned int slotId);
    virtual void DrawProps(ERC* prc, bool InWindow, EShader*);
    virtual void GetBonePos(SAnimator::BoneIdx bone, EVec3& pos);
    virtual EVec3& GetPos() { return m_Pos; }
    float GetTimeMultiplier() { return m_TimeMultiplier; }
    cXPerson* GetPerson() { return m_pPerson; }
    ESim* GetSim() { return m_pSim; }
    eAnimState GetAnimState() { return m_AnimState; }
    eFollowMode GetFollowMode() { return m_FollowMode; }
    signed char GetPortalMode() { return m_PortalWalkMode; }
    eWalkRunStyle GetWalkRunStyle() const { return m_WalkRunStyle; }
    void SetWalkRunStyle(eWalkRunStyle style) { m_WalkRunStyle = style; }
    virtual void GetBonePosAndDirForParticle(unsigned int bone, EMat4& mat);
    virtual void AttachParticleEffect(unsigned int bone, unsigned int effectId, int effectTypeAndFlags);
    virtual void DetachParticleEffect(unsigned int bone, unsigned int effectId, int effectTypeAndFlags);
    virtual bool StartParticleEffectFromEdithPrimitive(unsigned int, unsigned int);
    virtual void SetIdleInitialized(bool bInitialized);
    virtual bool SetAwareOfObject(cXObject* obj);
    virtual bool SetAwareOfObjectKilled(cXObject* obj);
    virtual bool ClearAwareOfObject(cXObject* obj);
    virtual void StartDefaultIdle();
    virtual void AddProp(unsigned int id, bool bShowInWindow);
    virtual void RemoveProp(unsigned int id);
    virtual cXObject* GetAwareOfObject();
    virtual float GetZRotation();
    virtual float GetXRotation() { return 0; }
    void SetDesiredAnimState(eAnimState s) { m_DesiredAnimState = s; }
    void SetCameraZoomRatio(float r) { m_CameraZoomRatio = r; }
    bool GetPlayerControl() { return (m_StateFlags & kStateFlagPlayerControl) ? true : false; }
    void setAnimationDirectionToPersonDirection() { m_Dir = getPersonDirection(); }
    CasSimDescription* GetNonCostumedSimDescription() const { return m_pNonCostumedSimDesc; }
    virtual bool rotateAnimation(float DeltaTime, float DesiredDir, float DeltaDir);
    virtual void handleSitToIdleAnimation() {}
    virtual void handleMoodAnimations() {}
    virtual void PlayBySource(const char* eventID, short sourceID, int preLoadMod);
    virtual void lockHandsUpCarryNodes() {}
    virtual void lockCarryArmNodes(float*, EACTrack*) {}
    virtual void lockCarryArmNodes(float*, int) {}
    float GetPauseMultiplier() { return m_pauseMultiplier; }
    void SetBoneIndex(int idx, int boneIdx) { boneIndex[idx] = boneIdx; }
    int GetBoneIndex(int i) { return boneIndex[i]; }
    bool IsRouting() { return m_FollowState == kFollowDestListState; }
    bool IsDirectControlEnabled() { return m_AnimState >= kAnimStateFMIdle && m_AnimState <= kAnimStateFMRunning; }
    int GetLastCostume() { return m_LastCostume; }
    void SetLastCostume(int c) { m_LastCostume = c; }
    int GetMinMovementIndex() const { return m_MinMovementIndex; }
    virtual float GetTrackScaleVelocityFactor() { return 1.0f; }
    virtual float GetMovementVelocityFromStyle(eWalkRunStyle) = 0;
    virtual float GetMinWalkTurnRadius() const { return 0.001f; }
    virtual void UpdateSimDirection(float fDir);
    virtual float GetWalkToRunDistance();
    virtual float GetRunToWalkDistance();
    virtual void setMovementVelocityFromAnimation();
    virtual void selectIdleOverlay() {}
    virtual int selectRandomIdle();
    virtual void startCarry() {}
    virtual TreeReturnCode CarryBehavior(const AnimateNewParam* param,
                                         short animID,
                                         const AnimRef*& skill,
                                         StackElem* elem);
    virtual void SetFXNodeArrayBlendFactor(EACTrack*) {}
    virtual bool IsPlayingSittingAnim() { return false; }
    static bool ShouldUpdateWallArray() { return s_bwallArrayDirty; }
    static void SetWallArrayDirty() { s_bwallArrayDirty = true; }
    IKData* GetIKData(eIKBones b) { return m_pikData[b]; }
    virtual bool IsSmoothRouteEnabled();
    virtual void GetAllIKBoneIndices(eIKBones,
                                     unsigned int& rootBoneIdx,
                                     unsigned int& midBoneIdx,
                                     unsigned int& endBoneIdx);
    virtual float GetLeftRightMulFactorForRaycast() { return 1.0f; }
    virtual float GetFrontBackMulFactorForRaycast() { return 1.0f; }
    virtual float ComputeOffset();
    virtual void AdjustIKTargetHeight(IKData* pIKData, EMat4& endBoneOrient);
    virtual void UpdateLocomotionState(eLocomotionState state);
    SAnimator2();
    static void SetIsRaining(bool newVal);
    void checkParticleCleanup();
    void updateFreeMoveState();
    eLocomotionState GetCurrentLocomotionState();
    void EndWaterParticleEffect();
    void SpawnWaterParticleEffect();
    void updateMovementState();
    void UpdateCheckDrawCurtain();
    void UpdateSetTimeMultiplier();
    void UpdateProcessSkillEvents();
    bool IsSkillTrackExecuting();
    void ClearAnimationNames();
    void adjustAnimationPlayRates();
    void ClearLowMotivePendingAnim();
    TreeReturnCode resolveSkillForPrimitive(StackElem* elem,
                                            const IdleAnimateParam* param,
                                            const AnimRef*& theSkill,
                                            bool& scale);
    TreeReturnCode resolveSkillForPrimitive(StackElem* elem,
                                            const AnimateNewParam* param,
                                            const AnimRef*& theSkill,
                                            bool& scale);
    TreeReturnCode loadSkillAnim(const AnimRef* skill);
    TreeReturnCode SelectAlgorithmicIdle(const AnimRef*& skill, bool& scale);
    void determineWalkRunStyle(float routeDistance);
    eFollowMode determineFirstFollowMode(const TileList*);
    void SetIdleAnimPlaybackParameters(EACTrack* pTrack);
    int getPersonX();
    int getPersonY();
    float getPersonZ();
    void DetachMonitoredTrack();
    void setFirstFollowMode(eFollowMode mode);
    void setFollowDone();
    bool endFollowDone();
    bool followStandToTurnUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime);
    bool followSidestepUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime);
    void SetMovingTurnRate(int, float deltaDir);
    bool followMiddleUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime);
    bool followMoveToTurnUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime);
    bool followDoneUpdate(float& DesiredDir, float& DeltaDir, float DeltaTime);
    void endMoveAnimation();
    void UpdatePortalMode();
    void moveAnimation();
    void setFollowMiddle();
    void updateDesiredAndDeltaDir(float& DesiredDir, float& DeltaDir);
    void setFollowEnd();
    void awarenessMove();
    float getAnimDuration(ERAnim* anim);
    void initShuffleRotation(float DeltaDir);
    float setRotationRateFromShuffleDir(int ShuffleDir, float DeltaDir);
    int getShuffleDirFromDeltaDir(float DeltaDir);
    float getDeltaDirFromDesiredDir(float DesiredDir);
    float getDesiredDir();
    float GetTurnRate();
    void sidestepAlongNode(float& DeltaTime);
    void advanceAlongNode(float& DeltaTime);
    float GetWalkRunIntensityRatio();
    void UpdateWalkRunStyleForMovingTurns();
    void UpdateWalkRunMonitoredTrack(float intensity);
    void UpdateWalkRunAnimation();
    float getUseSpeed(float maxSpeed, float rampUpTime, float dist, float deltaTime);
    void EnableWalkFade(unsigned int& uFlags, float dist, float maxSpeed, float rampUpTime);
    void moveTowardsDestination(float& DeltaTime, EVec2& Target);
    void setAnimationState();
    void updateRenderAnimation();
    void updateParticles();
    static float GetMotiveMag(float val);
    SurfaceType GetSurfaceType();
    void playFootprint(const char* anim_event);
    float GetAnimationTurnAngle(int ShuffleDir);
    void getTurnSkillID(const AnimRef*& SkillId, int ShuffleDir, bool& isMirrored, bool& scale);
    void getWalkRunSkillID(const AnimRef*& SkillId, bool& scale);
    void UpdateNPCAutoRun();
    bool UpdateNPCAutoRunState();
    void SetupWalkRunCurveBlendTrack(EACTrack* pTrack);
    void handleSidestepAnimation();
    void initSidestep();
    float getSidestepIntensity();
    void setSideStepSpeedFromAnimation(const AnimRef* SkillId);
    void getSidestepSkillIDs(const AnimRef*& ForwardSkillID,
                             const AnimRef*& SideSkillID,
                             float angle,
                             bool& fwdScale,
                             bool& sideScale);
    void handleWalkRunAnimation();
    void initWalkRunFadeOut();
    void initWalkRun();
    void getMotionCurveSkillID(const AnimRef*& SkillId, bool& scale);
    void CheckCollision(EVec2& startPosSimCoords, EVec2& endPosSimCoords);
    void handleFreeMoveWalkRunAnimation();
    void handleRunStopAnimation();
    bool getIsLeftFootUp();
    void SetNextStateFromCompletedTurn();
    void stopIdleOverlay();
    void handleSkillIdleAnimation();
    void SetPendingLowMotiveAnim(const AnimRef*& skill);
    void handleIdleAnimation();
    void handleImpatientIdleAnimation();
    void clearImpatientIdleAnimation();
    void LoadSMOptionalMotionAnims();
    void LoadDCOptionalMotionAnims();
    const AnimRef* LoadOptionalIdleAnim(bool& scale);
    void UnloadPendingLongIdleAnim();
    void UnloadOptionalIdleAnim();
    void UnloadDCOptionalMotionAnims();
    void UnloadSMOptionalMotionAnims();
    void CheckOptionalMotionAnimStatusOnStateChange(eAnimState nextAnimState);
    void handleTurnAnimation();
    void positionCharacter(EMat4* mOrient);
    void convertAnimationFormatToEngineFormat(const EVec3& in, EVec3& out);
    EVec3 GetEngineFormatPos();
    void processEvents(const AnimRef& anim, int iStartTime, int interval, bool bBackward, bool bUseRelationshipList);
    void eventHandler(const EAnimNote& event, int, int preLoadMod);
    void PreloadEvents(const AnimRef* animId);
    void PreloadBoneParticleEvent(const REffectsAttachment* particle);
    void _handleParticleEvent(const REffectsAttachment* particle, anim::PropKind kind);
    void procBoneParticleEvt(const AnimParticleData* pParticleData, anim::PropKind kind);
    void cleanupParticlesDelayed(ParticleTreeMap* pActiveParticleTree);
    void cleanupParticlesImmediate(ParticleTreeMap* pActiveParticleTree);
    void cleanupParticles(ParticleTreeMap* pActiveParticleTree);
    void cleanupAllParticles();
    void playRumble(const RumbleDataElement* pRumble);
    void footstepEvent(const char* anim_event);
    bool startSkill(const AnimRef* skill,
                    bool bBackwards,
                    unsigned int skillType,
                    bool scale,
                    float animPosOverride,
                    bool mirrored);
    bool MakeSureAllAnimEventsAreDone(const AnimRef* animId, int& iStartTime);
    bool isAnimationDone();
    bool ShouldEndSkillTrack();
    void stopCurAnim(bool bResetEventCount);
    void setPersonDirection(float dir);
    void updateCarryAnimation();
    void stopCarry();
    void clearSuspendedCarry();
    void updateRenderModels();
    bool setJobModel();
    bool wearNormal();
    bool setNewModel(const char* rowname, bool, bool);
    const char* GetCostumeName(SAnimator::OutfitS2C outfit);
    bool removeCostume();
    bool PropsHaveAlpha();
    void DrawPropsShadow(ERC* prc);
    void removeAllProps();
    void updateCensor();
    void UpdateAnimationValidity();
    void setAwarenessFollowStart(float deltaDir);
    void setAwarenessFollowEnd();
    void setAwarenessFollowMiddle();
    void exitAwarenessFollow();
    int shouldUseLowMotiveIdle();
    int shouldUseLowMotiveWalk();
    bool IsSimulatorControlled();
    void SetPlayerControl(bool isPlayerControlled);
    void SetAwarenessPauseMultiplier(float pauseMultiplier);
    eWalkRunStyle StartAutoRun(float fRouteDistance);
    bool UpdateFollowTarget(cXObject* pTarget, ESim* pTargetSim);
    void StartFollowingDCSim(cXObject* pTarget, ESim* pTargetSim, const RoutingSlot& slot);
    TreeReturnCode UpdateFollowRoute(cXObject* pTarget, ESim* pTargetSim);
    void StopFollowingDCSim();
    bool CreateGoHereObject(cXObject* pTarget);
    void CleanupGoHereObject();
    EAnimController& GetAnimController() const;
    bool PendingAnimationLoaded(TreeReturnCode& result, const AnimateNewParam* param);
    TreeReturnCode PreloadOnly(bool& shouldReturn,
                               const AnimateNewParam* param,
                               const AnimRef*& skill,
                               StackElem* elem);
    TreeReturnCode BackgroundBehavior(const AnimateNewParam* param, short animID, const AnimRef*& skill);
    TreeReturnCode FXAnimationBehavior(const AnimateNewParam* param,
                                       short eventNumber,
                                       const AnimRef*& skill,
                                       StackElem* elem);
    TreeReturnCode TurnOffAnim();
    TreeReturnCode ProcessDequeueEvent(const AnimateNewParam* param, int eventNumber, StackElem* elem);
    TreeReturnCode ProcessNoDequeueEvent(const AnimateNewParam* param, int eventNumber, StackElem* elem);
    bool ProcessAnimatePrimitiveNotEntered(TreeReturnCode& result,
                                           const AnimateNewParam* param,
                                           const AnimRef*& skill,
                                           StackElem* elem,
                                           bool overrideCarry,
                                           bool mirrored);
    void ProcessOverrideCarry(bool carry);
    void UpdateTrackScale(EACTrack* track, bool scale);
    static void TrackCleanup(unsigned int userParam, unsigned int flags);
    void WalkToTurnTrackEnd();
    void DisableSmoothRoute();
    void EnableSmoothRoute();
    EInstance* FindClosestWall(const EVec3& ray_dir, float& dist, E3DWindow* pWin, float distSq);
    void GetCurrentSimSphere(EBoundSphere& sphere);
    void GetAnimSimSphere(EBoundSphere& sphere);
    bool IsSimOccluded(E3DWindow* pWin, EVec3& simPos);
    static void InitStaticAnimationElements();
    static void DeallocateStaticAnimationElements();
    StdAnimIdx GetLocomotionAnimIndex(StdAnimIdx idx);
    void HandleIKEvent(const EAnimNote& event);
    float GetLowestRaycastElevation();
    float GetIKLeftRightDelta();
    float GetIKFrontBackDelta();
    bool IsFrontBackLower();
    float GetSocialModeDelta();
    float GetFootOrientation();
    bool IsIKEnabled();
    void updateIKAnimation();
    EVec2 GetRaycastPosition(eRaycastLocation eLoc);
    bool IsFrontBoneLower();
    bool IsLeftBoneLower();
    bool GetOffSetForSocialMode(float& offset);
    float GetSimTerrainOffset();
    void UpdateRaycastElevations();
    void ResetAwarenessManager() { m_pAwarenessManager->Reset(); }

    float getPersonDirection()
    {
        int Dir = m_pPerson->GetData(cXObject::kObjDataDirection);
        float TempDir = Dir - 2.0f;
        TempDir *= -PI / 4.0f;

        if (TempDir < -PI)
        {
            TempDir += TWO_PI;
        }
        if (TempDir > PI)
        {
            TempDir -= TWO_PI;
        }

        return TempDir;
    }

    bool EndAutoRun()
    {
        if (m_autoRunSet == true)
        {
            m_pPerson->SetData(cXObject::kObjDataWalkRunStyle, kWalkingStyle);
            m_autoRunSet = false;
            return true;
        }
        return false;
    }

    int getIndexOfPropID(unsigned int Id)
    {
        int index = -1;
        for (int i = 0; i < (int)m_PropItemArray.size(); i++)
        {
            if (m_PropItemArray[i]->Id == Id)
            {
                index = i;
                break;
            }
        }
        return index;
    }

    void SetSkillName(const AnimRef* skill)
    {
        m_iAnimDuration = 0;
        m_fAnimInterval = 0.0f;
        m_skillName = skill;
        m_StateFlags |= kStateFlagCleanupParticles;
    }

    void SetDesiredFacing(float fDesiredFacing)
    {
        if (m_fDesiredFacing != kNoDesiredFacing)
        {
            float fAngle = fDesiredFacing - m_fDesiredFacing;
            while (fAngle > PI)
            {
                fAngle -= TWO_PI;
            }
            while (fAngle < -PI)
            {
                fAngle += TWO_PI;
            }

            if (fabsf(fAngle) > PI / 8.0f)
            {
                m_lastRotation = kNoDesiredFacing;
            }
        }

        m_fDesiredFacing = fDesiredFacing;
    }

protected:
    EMat4 m_mHeadOrient;
    EMat4 m_Orient;
    cXPerson* m_pPerson;
    ESim* m_pSim;
    TileList* m_pDestList;
    eFollowState m_FollowState;
    int m_CurrentDestNode;
    eFollowMode m_FollowMode;
    EVec3 m_Pos;
    bool m_ResetPos;
    unsigned int m_AnimPending;
    unsigned int m_AnimLowMotivePending;
    int m_pendingCount;
    eAnimState m_AnimState;
    float m_Dir;
    float m_LastDir;
    float m_DirCompensation;
    float m_RenderPosX;
    float m_RenderPosY;
    float m_RenderPosZ;
    unsigned int m_MotionFlags;
    float m_TurnDurations[kNumTurnTypes][kNumShuffleDirs];
    float m_RoutingTurnRate;
    float m_RoutingWalkVelocity;
    float m_RoutingRunVelocity;
    float m_RoutingTreadVelocity;
    float m_RoutingFreeStyleSwimVelocity;
    float m_RoutingSidestepVelocity;
    float m_TiredWalkVelocity;
    float m_BladderLowWalkVelocity;
    eAnimState m_DesiredAnimState;
    float m_fDesiredFacing;
    float m_CameraZoomRatio;
    const REffectsAttachment* m_CurParticleEffect;
    int m_CurParticleDuration;
    int m_CurParticleTime;
    int m_iAnimDuration;
    int m_iFXAnimDuration;
    float m_fAnimInterval;
    const AnimRef* m_skillName;
    const AnimRef* m_FXSkillName;
    eastl::vector<int> m_eventQueue;
    bool m_bAnimatePrimitiveEntered;
    int m_iAnimatePrimitiveEventCount;
    EVec2 m_ContinueDestination;
    float m_TimeMultiplier;
    float m_LastTimeMultiplier;
    float m_pauseMultiplier;
    eWalkRunStyle m_WalkRunStyle;
    eWalkRunStyle m_LastWalkRunStyle;
    float m_MotionBlendingFactor;
    float m_LastSpeed;
    int m_ShuffleDir;
    int m_IdleCount;
    bool m_IdleInitialized;
    int m_IdleState;
    float m_ImpatientTiming;
    const AnimRef* m_CustomIdleSkill;
    int m_LastCostume;
    EVec3 m_CarryPos;
    EVec3 m_CarryDir;
    EVec3 m_HeadPos;
    EVec3 m_PelvisPos;
    signed short m_carryObjectID;
    eastl::vector<EPropItem*> m_PropItemArray;
    int m_LastHappySadAnimId;
    bool m_DrawCensor;
    float m_FootprintTiming;
    bool m_UpdateFootprints;
    int m_MinMovementIndex;
    int m_bFirstFollowRoute;
    char m_AnimationName[kNumAnimationNames][kMaxAnimationNameLength];
    ParticleTreeMap m_activeParticles;
    ParticleTreeMap m_activeRelationshipParticles;
    unsigned int m_CurrentAnimationId;
    unsigned int m_SpecialOverrideAnimId;
    bool m_bSpecialAnimOverride;
    bool m_bCheckDrawCurtain;

public:
    signed char m_PortalWalkMode;

protected:
    unsigned char m_lowMotiveWalk;
    unsigned char m_lowMotiveIdle;
    unsigned char m_pendingLongIdle;
    unsigned char m_pendingIdleOverlay;
    bool m_PortalModeSet;
    bool m_autoRunSet;
    CasSimDescription* m_pNonCostumedSimDesc;
    float m_lastRotation;
    int boneIndex[kBoneIDMax];
    unsigned int m_StateFlags;
    unsigned int m_PendingStateFlags;
    AwarenessManager* m_pAwarenessManager;
    EACTrack* m_pMonitoredTrack;
    SmoothRouteInterpolator* m_pRouteInterpolator;
    float m_movingTurnRate;
    bool m_bMustComputeAnimationThisFrame;
    IKData* m_pikData[kTotalIKBones];
    float m_raycast_elevation[kRaycastTotal];
    RaycastLastHit m_raycast_elevation_cache[kRaycastTotal];
    EVec2 m_LastRaycastSimPosition;
    float m_LastRaycastSimDir;
    eLocomotionState m_locomotion_state;
    float m_terrain_swim_height;

public:
    bool m_bFollowingDCSim;
    cXObject* m_pPathFindingGoalObject;
    EVec3 m_LastPosOfTargetSim;
    FTilePt m_LastTileOfTargetSim;
    StackElem m_CurrentStackElem;
    RoutingSlot m_CurrentRoutingSlot;
    bool m_bNoDirectRouteAvailable;
    Interaction m_RoutingInteraction;
    bool m_bFollowingNewRoute;
    bool m_bWaitingForNewRoute;
    cXObject* m_GoHereObject;
    bool m_bTerminateCurrentRoute;

protected:
    EBoneParticle* m_pWaterEffect;

    static float s_censor_rect_Z_offset;
    static float s_censor_rect_Y_offset;
    static float kMinWalkAnimDistance;
    static eastl::vector<EIWallPart*, eastl::allocator> s_wallPartArray;
    static bool s_bwallArrayDirty;
    static char* m_surfaceTypeTable[kNumSurfaceType];
    static char* m_shoeTypeTable[kNumShoeType];
};

#endif
