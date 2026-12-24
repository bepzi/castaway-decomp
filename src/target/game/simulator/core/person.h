#ifndef TARGET_GAME_SIMULATOR_CORE_PERSON_H
#define TARGET_GAME_SIMULATOR_CORE_PERSON_H

#include "target/game/simulator/core/queue.h"
#include "target/game/simulator/core/interaction.h"
#include "common/base/core/bitflags.h"
#include <EASTL/allocator.h>
#include <EASTL/list.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/motivecurve.h"
#include "target/game/simulator/core/object_enums.h"
#include "target/game/simulator/core/objselector_enums.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/motive.h"
#include "target/game/simulator/core/xrouting.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"

class ActionQueue;
class BString2;
class Behavior;
class CCollisionGrid;
class CasSimDescription;
class ConstantsClient;
class FTilePt;
class Interaction;
class InteractionList;
class MotiveEffects;
class Motives;
class Neighbor;
class ObjSelector;
class ObjTestSim;
class ObjectModule;
class ReconBuffer;
class RoutingSlot;
class SAnimator2;
struct ScoredInteraction;
namespace Sim
{
    struct NPC;
}
class StackElem;
class TTabScratchEntry;
class TileList;
namespace Weather
{
    struct Armor;
}
namespace Weather
{
    struct DamageEvent;
}
class XPrimParam;
class XRoute;
class cXObject;
class cXPerson;

class ActionQueue
{
public:
    unsigned int Count() const { return m_queue.Count(); }
    ActionQueue();
    unsigned int CountVisible() const;
    void AddActionToHUD(int index);
    void SendActionToSimSwitcher(int index);
    void RemoveActionFromHUD(int index);
    bool SetActionText(const BString2& text, unsigned int depth);
    bool SetIconObject(cXObject* iconObject, unsigned int depth);
    bool IsVisibleAction(const Interaction& action) const;
    unsigned int FindVisualInsertGUID(unsigned int searchIndex) const;
    bool UpdateAction(unsigned int depth);
    bool Insert(const Interaction& action, unsigned int depth);
    bool Remove(unsigned int depth);
    bool Enqueue(const Interaction& action);
    void DisableHUDAccess();
    void EnableHUDAccess();
    void SendAllActionsToSimSwitcher();
    bool Peek(unsigned int i, Interaction& out) const { return m_queue.Peek(i, out); }

    Interaction& PeekNC(unsigned int i) { return m_queue.Peek(i); }

    Interaction& Peek(unsigned int i) const { return const_cast<Interaction&>(m_queue.Peek(i)); }

private:
    Queue<Interaction, 12> m_queue;
    unsigned char m_hudAccessLock;
    unsigned char m_hudNum;
};

struct MotiveInc
{
    void DoStream(ReconBuffer* r, int);

    int whichMotive;
    float incPerTick;
    float limit;
};

struct ObjectRecord
{
    void DoStream(ReconBuffer* r, int);

    cXObject* fObject;
    int fStackLevel;
    bool fHasIcon;
};

struct TypedMotiveInc : public MotiveInc
{
    enum AffectFlag
    {
        kAffectFlagPerson = 1 << 0,
        kAffectFlagDog = 1 << 1,
        kAffectFlagCat = 1 << 2,
        kAffectFlagSleepingSims = 1 << 3
    };

    bool GetAfffectPerson() const { return (typeToAffectFlags & kAffectFlagPerson) != 0; }
    bool GetAffectDog() const { return (typeToAffectFlags & kAffectFlagDog) != 0; }
    bool GetAffectCat() const { return (typeToAffectFlags & kAffectFlagCat) != 0; }
    bool GetAffectSleepingSims() const { return (typeToAffectFlags & kAffectFlagSleepingSims) != 0; }
    void DoStream(ReconBuffer* r, int version);
    bool ShouldMotiveBeApplied(cXPerson* person);

    signed char typeToAffectFlags;
};

struct ScoredInteraction
{
    enum Flag
    {
        kFlagJoin = 0,
        kFlagAutoFirstSelect = 1,
        kFlagCheckTreePassed = 2,
        kFlagPrefixTreePassed = 3
    };

    float m_AttenScore;
    int m_ActionIndex;
    Behavior* m_Behavior;
    int m_StackObjGuid;
    signed short m_StackObjectID;
    signed short m_CheckTreeID;
    signed short m_PrefixTreeID;
    BitFlags<unsigned short> m_Flags;
};

class cXPerson : public cXObject
{
public:
    enum PersonData
    {
        kPersonDataIdleState = 0,
        kPersonDataMoneyBalloonAmount = 1,
        kPersonDataOutfit = 2,
        kPersonDataUnknown3 = 3,
        kPersonDataUnknown4 = 4,
        kPersonDataUnknown5 = 5,
        kPersonDataUnknown6 = 6,
        kPersonDataUnknown7 = 7,
        kPersonDataTickCount = 8,
        kPersonDataTimer = 9,
        kPersonDataMotivesLocked = 10,
        kPersonDataCensorship = 11,
        kPersonDataNeighborID = 12,
        kPersonDataPersonType = 13,
        kPersonDataPriority = 14,
        kPersonDataVisitorStatus = 15,
        kPersonDataVisitorSchedule = 16,
        kPersonDataAutonomy = 17,
        kPersonDataRouteDirFlag = 18,
        kPersonDataUnknown19 = 19,
        kPersonDataUnknown20 = 20,
        kPersonDataSocialTargetID = 21,
        kPersonDataJealousyTargetID = 22,
        kPersonDataMovingOutOfWay = 23,
        kPersonDataUnknown24 = 24,
        kPersonDataUnknown25 = 25,
        kPersonDataUnknown26 = 26,
        kPersonDataUnknown27 = 27,
        kPersonDataRouteResult = 28,
        kPersonDataLocomotionState = 29,
        kPersonDataWantsPrivacy = 30,
        kPersonDataNonInterruptible = 31,
        kPersonDataFootprintMask = 32,
        kPersonDataFootprintExtensions = 33,
        kPersonDataSelectionRestriction = 34,
        kPersonDataUserCancel = 35,

        kPersonDataCount
    };
    enum IdleState
    {
        kIdleStateNone = -1,
        kIdleStateStanding = 0,
        kIdleStateChairSitting = 1,
        kIdleStateGroundSitting = 2,
        kIdleStateImpatient = 3,
        kIdleStateLyingDead = 4,
        kIdleStateSwimming = 5
    };
    enum RainItem
    {
        kRainItemNone = 0,
        kRainItemBananaLeaf = 1,
        kRainItemUmbrella = 2
    };
    enum PersonType
    {
        kPersonTypeFamilyMember = 0,
        kPersonTypeVisitor = 1,
        kPersonTypeService = 2,
        kPersonTypeScornedResident = 3,
        kPersonTypeClone = 4,
        kPersonTypePartyCrasher = 5
    };
    enum CensorFlag
    {
        kCensorFlagPelvis = 1 << 0,
        kCensorFlagChest = 1 << 1,
        kCensorFlagLap = 1 << 2,
        kCensorFlagRightHand = 1 << 3,
        kCensorFlagLeftHand = 1 << 4,
        kCensorFlagCurtain = 1 << 7
    };

    static const int kCensorBodyMask = kCensorFlagPelvis | kCensorFlagChest | kCensorFlagLap;

    static const int kMaxVisibleInteractions = 8;

    enum RoutingState
    {
        RoutingState_None = 0,
        RoutingState_Initial = 1,
        RoutingState_WaitingForPortal = 2,
        RoutingState_Walking = 3,
        RoutingState_WaitingForSit = 4,
        RoutingState_WaitingForStand = 5,
        RoutingState_Trapped = 6,
        RoutingState_Failed = 7,
        RoutingState_Succeeded = 8,
        RoutingState_WalkingSucceeded = 9,
        RoutingState_WalkingFailed = 10,
        RoutingState_WalkTerminated = 11,
        RoutingState_FoundPath = 12,
        RoutingState_Waiting = 13,
        RoutingState_WaitingForPersonToMove = 14,
        RoutingState_RouteInvalidatedWhileWalking = 15,
        RoutingState_NeedFailureFeedback = 16,
        RoutingState_WaitingForFailureFeedback = 17,
        RoutingState_FoundGoals = 18,
        RoutingState_ObjectDeleted = 19,
        RoutingState_ObjectDeletedWhileWalking = 20,
        RoutingState_ReRoute = 21,

        RoutingState_NumRoutingStates
    };

    static const int kSimTicksPerMotiveTick = 60;
    static const size_t kMaxMotiveCurvePoints = 5;
    static const int kWaitLimitTicks = 30;
    static const int kMoveRequestWaitLimitTicks = 300;
    static const int ROUTING_QUEUE_MAX_SIZE = 24;
    static const int INIT_ROUTE_ITERATION_LIMIT_CAP = 1000;
    static const int ASK_OTHERS_TO_MOVE_ITERATION_LIMIT_CAP = 500;
    static const int MAX_ROUTING_CALLS_PER_FRAME = 1;
    static const int MAX_ASK_OTHERS_TO_MOVE_CALLS_PER_FRAME = 1;

public:
    float GetMaxGotoDistance();
    virtual ~cXPerson();
    virtual TreeReturnCode TryElement(StackElem* elem, short id, XPrimParam* param);
    virtual void StackJustPopped();
    virtual bool Simulate(int ticks);
    virtual void Cleanup(cXObject* respect);
    virtual bool GosubObjectTree(cXObject* obj, short* locals, short stackObjectID, bool hasIcon);
    virtual void Initialize();
    virtual void Reset(bool simonce);
    virtual void PostLoad(int version, Globs::TransitionType transitionType);
    virtual void PreSave();
    virtual void ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier);
    virtual void CalcArmorAgainstDamage(const Weather::DamageEvent& damage, Weather::Armor& armor);
    virtual void Turn(int notches);
    virtual void Place(const FTilePt& pt, int level, cXObject* obj, int flags);
    virtual bool UserCanPickup();
    virtual void ForceLocation();
    virtual void ReconStream(ReconBuffer* r, int version, bool placeHolder);
    virtual int ReconType();
    virtual bool CancelLastAction();
    Motives* GetMotives() { return &fMotives; }
    void SetRainCarry(int i) { m_rainItem = i; }
    int GetRainCarry() { return m_rainItem; }
    int CountActions(bool bIncludeCurrent)
    {
        unsigned int count = fTreeQueue.Count();
        if (!bIncludeCurrent && m_bActionExecuting)
        {
            count--;
        }
        return count;
    }
    ActionQueue* GetActionQueue() { return &fTreeQueue; }
    int GetPendingAction() const { return m_bActionExecuting ? 1 : 0; }
    signed short* GetPersonDataArray() { return fPersonData; }
    signed short GetPersonData(int i) const { return fPersonData[i]; }
    signed short GetNeighborID() const { return GetPersonData(kPersonDataNeighborID); }
    void SetNeighborID(short id) { SetPersonData(kPersonDataNeighborID, id); }
    Neighbor* GetNeighbor() const { return mNeighbor; }
    bool IsVisitor() { return GetPersonData(kPersonDataPersonType) != kPersonTypeFamilyMember; }
    bool IsInvisible() { return GetPersonData(kPersonDataNeighborID) ? GetNeighbor()->IsInvisible() : false; }
    bool IsGreen() { return GetPersonData(kPersonDataNeighborID) ? GetNeighbor()->IsGreen() : false; }
    bool IsGhost() { return GetPersonData(kPersonDataNeighborID) ? GetNeighbor()->IsGhost() : false; }
    bool IsInMotiveFailure()
    { return GetPersonData(kPersonDataNeighborID) ? GetNeighbor()->IsInMotiveFailure() : false; }
    bool IsChimp() { return IsChild(); }
    CasSimDescription* GetSimDescription() { return fObjSel->GetSimDescription(); }
    Sim::NPC* GetServiceNPC() { return fObjSel->GetServiceNPC(); }
    static int GetNumRoutedThisFrame() { return s_nNumRoutedThisFrame; }
    static void ResetNumRoutedThisFrame() { s_nNumRoutedThisFrame = 0; }
    static void ClearRoutingQueue() { s_RoutingQueue.Clear(); }
    bool IsRoutingQueueEmpty() { return s_RoutingQueue.Count() == 0; }
    static int GetNumTrappedThisFrame() { return s_nNumTrappedThisFrame; }
    static void ResetNumTrappedThisFrame() { s_nNumTrappedThisFrame = 0; }
    static void ClearTrappedQueue() { s_TrappedQueue.Clear(); }
    bool IsTrappedQueueEmpty() { return s_TrappedQueue.Count() == 0; }
    TileList* GetDestList() { return &fDestList; }
    int GetRouteStackSize() { return fRouteStack.size(); }
    bool IsRouting() { return GetCurrentRoute() != NULL; }
    static void InitializeMotiveStatics();
    static void CleanupMotiveStatics();
    void LoadMotiveEffects();
    cXPerson(ObjSelector* selector, ObjectModule* module);
    TreeReturnCode TrySetMotiveDelta(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryGosubFoundAction(StackElem* elem);
    TreeReturnCode TryLookTowards(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryGotoRoutingSlot(StackElem* elem, XPrimParam* param);
    TreeReturnCode FollowGetRoutingSlot(StackElem* elem, XPrimParam* param, cXObject* to, RoutingSlot** rs);
    bool FollowIsPathUpdated(cXObject* to);
    TreeReturnCode TryFollowSims(StackElem* elem, XPrimParam* param);
    static void RemoveAllFromRoutingQueue(cXPerson* pPerson);
    static void RemoveAllFromTrappedQueue(cXPerson* pPerson);
    static bool PopFromRoutingQueue(cXPerson* pPerson);
    static bool PopFromTrappedQueue(cXPerson* pPerson);
    bool CanRouteThisFrame();
    bool CanAskOthersToMoveThisFrame();
    TreeReturnCode GotoRoutingSlot(cXObject* to, const RoutingSlot* rs, int& primState);
    cXPerson::RoutingState Routing_Initial(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_WaitingForPortal(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_Walking(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_WaitingForSit(bool&, TreeReturnCode&);
    cXPerson::RoutingState Routing_WaitingForStand(bool&, TreeReturnCode&);
    cXPerson::RoutingState Routing_Trapped(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_Failed(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_Succeeded(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_WalkingSucceeded(bool& bYieldPrimitive, TreeReturnCode&);
    cXPerson::RoutingState Routing_WalkingFailed(bool& bYieldPrimitive, TreeReturnCode&);
    cXPerson::RoutingState Routing_WalkTerminated(bool& bYieldPrimitive, TreeReturnCode&);
    cXPerson::RoutingState Routing_FoundPath(bool& bYieldPrimitive, TreeReturnCode&);
    cXPerson::RoutingState Routing_Waiting(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_WaitingForPersonToMove(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_RouteInvalidatedWhileWalking(bool& bYieldPrimitive, TreeReturnCode&);
    cXPerson::RoutingState Routing_NeedFailureFeedback(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_WaitingForFailureFeedback(bool&, TreeReturnCode&);
    cXPerson::RoutingState Routing_FoundGoals(bool& bYieldPrimitive, TreeReturnCode& result);
    cXPerson::RoutingState Routing_ObjectDeleted(bool&, TreeReturnCode&);
    cXPerson::RoutingState Routing_ObjectDeletedWhileWalking(bool& bYieldPrimitive, TreeReturnCode&);
    void CleanUpAfterFinishingRoute(cXPerson::RoutingState currentState);
    bool AskOthersToMove(XRoute* inRoute);
    bool MoveOutOfWay(int priority);
    bool MoveOutOfWay(XRoute* inRoute, TileList& desiredPath);
    XRoute* GetCurrentRoute();
    TreeReturnCode InitRoute(XRoute* route);
    TreeReturnCode TryGotoRelative(StackElem* elem, XPrimParam* param);
    bool TryRoomRouting(XRoute* route);
    float GetMotive(int i);
    float* GetMotiveRef(int i);
    void SetMotive(int i, float v);
    void SetMotiveAtLeast(int i, float v, float minimum);
    void SimMotives();
    void CalcHappy();
    bool RunImmediateAction(Interaction* interaction);
    void ShowSpriteOverInactivePeople(int priority, bool show);
    bool IsIdle();
    bool AddAction(Interaction* interaction);
    bool RemoveAction(int actionID);
    bool CancelAllActions();
    bool CancelAllButLastActions();
    Interaction* GetIndAction(int index, bool bIncludeCurrent);
    Interaction& GetCurrentAction();
    cXObject* GetCurrentInteractionStackObject();
    cXPerson* GetInteractionPerson();
    bool ShouldInterrupt();
    TreeReturnCode TryTestInteractingWith(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryChangeSuit(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryIdleForInput(StackElem* elem, XPrimParam* param);
    TreeReturnCode executeInterruptOnIdlePrimitve(StackElem* elem, short* dec, bool interruptable);
    TreeReturnCode TryIdleAnimate(StackElem* elem, XPrimParam* param);
    TreeReturnCode TryFindBestAction(StackElem* elem, XPrimParam* param);
    TreeReturnCode TestAutonomy(bool& runFBA);
    void GatherInteractions(cXObject* obj,
                            InteractionList& unscoredInteractions,
                            ObjTestSim& testSim,
                            bool bIsPrimarySim);
    void ScoreInteractions(cXObject* obj,
                           InteractionList& unscoredInteractions,
                           eastl::list<ScoredInteraction, eastl::allocator>& fInteractions,
                           ObjTestSim& testSim,
                           float baseHappy);
    int CalcInteractionRandCount();
    ScoredInteraction* SelectInteraction(eastl::list<ScoredInteraction, eastl::allocator>& fInteractions, bool& bYield);
    void UpdateCurrentRoom();
    TreeReturnCode TrySocialMode(StackElem* elem, XPrimParam* param);
    void SetHilite(int newMask);
    bool IsSelected();
    bool IsSelectableByPlayer();
    bool IsPrimarySim(int player);
    void AttachToHUD(bool b);
    void SendActionQueueToSimSwitcher();
    void SetCurrentAction(const Interaction& action);
    void UpdateCurrentAction();
    void CompleteCurrentAction();
    void DeleteTopAction();
    void ActionSkipped(const Interaction& action);
    void SetNeighbor(Neighbor* neighbor);
    bool IsSleeping();
    bool IsAtWork();
    PersistentData::tSimType GetSimType();
    bool IsPet();
    bool IsBoar();
    bool IsDog();
    bool IsCat();
    bool IsChild();
    bool IsMale();
    bool IsFemale();
    bool IsAdult();
    void InvalidateRoutes();
    bool IsModelLoaded();
    bool IsPersonDying();
    void SetCurrentActionText(const BString2& text);
    void SetIdlePlayerSimAutonomous();
    bool IsCarryingDCObject();
    CasSimDescription* GetNonCostumedSimDescription();
    cXObject* GetControllingObject();
    bool SetAwareOfObject(cXObject* o);
    bool SetAwareOfObjectKilled(cXObject* o);
    bool ClearAwareOfObject(cXObject* o);
    void SetPersonData(int idx, short v);
    void UpdatetoNewPersonData(short* oldstyle, bool toNew);
    static bool isValidPersonDataField(short field);
    static int TranslasteToNewPersonDataIndex(int idx, bool);
    static int TranslasteToOldPersonDataIndex(int idx, bool);
    int GetHighestActionPriority(bool bIncludeCurrent);
    int GetLowestActionPriority(bool bIncludeCurrent);
    static CCollisionGrid* GetStaticCollisionGrid();
    static void DeleteCollisionGrid();
    void GetFullName(char* szName, int size);
    int GetSimMemory(cXPerson* person2, int memID);
    void SetSimMemory(cXPerson* person2, int memID, int memValue);
    int GetDominantMemory(cXPerson* person2, int threshold);
    cXObject* IgnoringObject() { return m_ignoringThisObjectWhenRouting; }
    void SetIgnoringObject(cXObject* o) { m_ignoringThisObjectWhenRouting = o; }
    void ClearIgnoringObject() { m_ignoringThisObjectWhenRouting = NULL; }
    unsigned short GetCurrentRoom() const { return fCurrentRoom; }
    SAnimator2* GetSAnimator() const { return fAnimator; }
    bool IsCarrying() { return GetObjectSlot(0)->GetObjectID() != 0; }
    signed short GetIdleState() const { return GetPersonData(kPersonDataIdleState); }
    bool IsIdling() const { return GetIdleState() == kIdleStateStanding || GetIdleState() == kIdleStateImpatient; }
    void SetIdleLoopCount(short c) { m_idleLoopCount = c; }
    bool IsInSocialMode() { return false; }

private:
    friend class ECheats;
    friend class cXObject;

    Motives fMotives;
    eastl::vector<MotiveInc, eastl::allocator> fMotiveIncs;
    MotiveEffects* fMotiveEffects;
    int fLastMotiveTick;
    int m_rainItem;
    ActionQueue fTreeQueue;
    eastl::vector<ObjectRecord, eastl::allocator> fObjectRecords;
    bool m_bActionExecuting;
    eastl::list<ScoredInteraction, eastl::allocator> m_Interactions;
    signed short fPersonData[kPersonDataCount];
    Neighbor* mNeighbor;
    signed short lastCensorshipState;
    bool bChangingOutfit;
    TileList fDestList;
    TileList fTempList;
    FTilePt m_TargetLastLoc;
    signed short m_time;
    signed short m_tick_counter;
    bool m_time_to_end;
    signed char m_error_count;
    eastl::vector<XRoute, eastl::allocator> fRouteStack;
    cXObject* m_ignoringThisObjectWhenRouting;
    unsigned short fCurrentRoom;
    bool m_bInRoutingQueue;
    bool m_bInTrappedQueue;
    SAnimator2* fAnimator;
    signed short m_idleLoopCount;
    unsigned char m_Transitions[30];

    static bool sMoodCurvesSetup;
    static MotiveCurveArray<kNumMoodWeightCurves> sAdultMoodWeightCurves;
    static MotiveCurveArray<kNumMoodWeightCurves> sChimpMoodWeightCurves;
    static MotiveCurveArray<kNumMoodWeightCurves> sBoarMoodWeightCurves;
    static bool sUseScalingInteractionRange;
    static bool sDumpTFBA;
    static signed short sDumpTFBACount;
    static bool sbAllowingCheckTreeAds;
    static signed char sOldPersondataIndexArray[Neighbor::kNumOldPersonDataFields];
    static int s_nNumRoutedThisFrame;
    static Queue<cXPerson*, ROUTING_QUEUE_MAX_SIZE> s_RoutingQueue;
    static int s_nNumTrappedThisFrame;
    static Queue<cXPerson*, ROUTING_QUEUE_MAX_SIZE> s_TrappedQueue;
    static CCollisionGrid* m_sCollisionGrid;
};

ConstantsClient* GetAutonomyConstantsClient();
bool operator<(const ScoredInteraction& a, const ScoredInteraction& b);
extern TTabScratchEntry sCheckTreeAds;
extern const int kMinMotiveCurvePoints;
extern const int kMaxMotiveTick;
extern const int kNoMotiveTick;
extern float gMinAutonomyFamilyScore;
extern float gMinAutonomyVisitorScore;
extern float gMinAutonomySittingScore;
extern int gInteractionRandCount;
extern float gFunctionalScoreDistanceAttenuation;
extern float gLowAttenuation;
extern float gModerateAttenuation;
extern float gHighAttenuation;
extern float gVisLowAttenuation;
extern float gVisModerateAttenuation;
extern float gVisHighAttenuation;

#endif
