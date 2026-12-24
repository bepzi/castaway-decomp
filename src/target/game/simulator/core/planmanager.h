#ifndef TARGET_GAME_SIMULATOR_CORE_PLANMANAGER_H
#define TARGET_GAME_SIMULATOR_CORE_PLANMANAGER_H

#include "common/base/core/e_vector.h"
#include <EASTL/allocator.h>
#include <EASTL/list.h>
#include <EASTL/fixed_list.h>
#include <EASTL/fixed_map.h>

struct CatalogToken;
class ELocString;
struct InventoryTokens;
struct Plan;
class ReconBuffer;
class cXPerson;

enum PlanType
{
    kPlanTypeUndefined = 0,
    kPlanTypeObject = 1,
    kPlanTypeToken = 2,
    kPlanTypeClothing = 3,
    kPlanTypeRecipe = 4,
    kPlanTypeHut = 5,
    kPlanTypeTokenObject = 6
};

enum PlanEvent
{
    kPlanEventUnknown0 = 0,
    kPlanEventEarthquake = 1,
    kPlanEventHurricane = 2,
    kPlanEventHomeTikiLit = 3,
    kPlanEventBramblesOpened = 4,
    kPlanEventRaftMade = 5,
    kPlanEventRopeBridgeMade = 6,
    kPlanEventCanoeMade = 7,
    kPlanEventAncientStaircaseOpened = 8,
    kPlanEventForgeRepaired = 9,
    kPlanEventSteamVentOpened = 10,
    kPlanEventQuicksandOpened = 11,
    kPlanEventSecretDoorOpened = 12,
    kPlanEventCatamaranMade = 13,
    kPlanEventRadioMade = 14,
    kPlanEventTikiMade = 15,
    kPlanEventSecretPassageOpened = 16,
    kPlanEventSkullRockOpened = 17
};

enum PlanNotification
{
    kPlanNotifyUnlockPlan = 1,
    kPlanNotifyMotive = 2,
    kPlanNotifyPlanMade = 3,
    kPlanNotifyResourceHarvested = 4,
    kPlanNotifyObjectUsed = 5,
    kPlanNotifyEvent = 6,
    kPlanNotifyLotEntered = 7,
    kPlanNotifyUnknown8 = 8,
    kPlanNotifyTransitionUsed = 10,
    kPlanNotifyUnlockGroupPlan = 11
};

enum PlanUnlockRule
{
    kPlanUnlockNone = 0,
    kPlanUnlockAtStart = 1,
    kPlanUnlockResourceHarvested = 2,
    kPlanUnlockObjectUsed = 3,
    kPlanUnlockPlanMade = 4,
    kPlanUnlockMotive = 5,
    kPlanUnlockEvent = 6,
    kPlanUnlockLotEntered = 7,
    kPlanUnlockUnknown8 = 8,
    kPlanUnlockSkillBonus = 9,
    kPlanUnlockSkillRequired = 11,
    kPlanUnlockToolRequired = 12
};

enum PlanRequirementCategory
{
    kPlanRequirementTool = 1,
    kPlanRequirementSkill = 2,
    kPlanRequirementCraftingObject = 3
};

enum PlanCraftingObject
{
    kPlanCraftingObjectNone = 0,
    kPlanCraftingObjectWorkbench = 1,
    kPlanCraftingObjectForge = 2,
    kPlanCraftingObjectFirePit = 3,
    kPlanCraftingObjectStove = 4,
    kPlanCraftingObjectHitchingPostRaft = 5,
    kPlanCraftingObjectHitchingPostCanoe = 6,
    kPlanCraftingObjectHitchingPostCatamaran = 7,
    kPlanCraftingObjectRopeBridge = 8
};

enum PlanWorkbenchLevel
{
    kPlanWorkbenchStone = 0,
    kPlanWorkbenchBamboo = 1,
    kPlanWorkbenchWood = 2
};

enum PlanSkill
{
    kPlanSkillCleaning = 9,
    kPlanSkillCooking = 10,
    kPlanSkillCharisma = 11,
    kPlanSkillMechanical = 12,
    kPlanSkillCreativity = 15,
    kPlanSkillBody = 17,
    kPlanSkillLogic = 18
};

enum ToolProp
{
    kToolPropHand = 0,
    kToolPropKnife = 1,
    kToolPropHammer = 2,
    kToolPropChisel = 3,
    kToolPropSewingKit = 4,
    kToolPropBag = 5,
    kToolPropMortar = 6
};

enum CraftingMotion
{
    kCraftingMotionNone = 0,
    kCraftingMotionHammering = 1,
    kCraftingMotionWeaving = 2,
    kCraftingMotionPouring = 3,
    kCraftingMotionGrinding = 4,
    kCraftingMotionSewing = 5,
    kCraftingMotionCutting = 6,
    kCraftingMotionKneading = 7,
    kCraftingMotionChiseling = 8,
    kCraftingMotionHeavyHammering = 9
};

enum PlanID
{
    kPlanNone = 0,
    kPlanFirstBed = 12,
    kPlanLastBed = 19,
    kPlanCraftingWorkbenchBamboo = 21,
    kPlanCraftingWorkbenchWood = 22,
    kPlanStoveSurvival = 27,
    kPlanFirepitSurvival = 30,
    kPlanShowerHardwood = 50,
    kPlanChairDiningDurable = 56,
    kPlanChairLivingDurable = 60,
    kPlanSofaLoveseatDurable = 64,
    kPlanSofaFullDurable = 68,
    kPlanFirstTable = 73,
    kPlanLastTable = 85,
    kPlanToolTorch = 102,
    kPlanRaft = 108,
    kPlanFirstRoof = 214,
    kPlanLastRoof = 230,
    kPlanHutPlacement01 = 244,
    kPlanHutPlacement02 = 245,
    kPlanHutPlacement03 = 246,
    kPlanHutPlacement04 = 247,
    kPlanHutPlacement05 = 248,
    kPlanHutPlacement06 = 249,
    kPlanHutPlacement07 = 250,
    kPlanHutPlacement08 = 251,
    kPlanHutPlacement09 = 252,
    kPlanHutPlacement10 = 253,
    kPlanHutPlacement11 = 254,
    kPlanHutPlacement12 = 255,
    kPlanHutPlacement13 = 256,
    kPlanHutPlacement14 = 257,
    kPlanHutPlacement15 = 258,
    kPlanHutPlacement16 = 259,
    kPlanHutPlacement17 = 260,
    kPlanHutPlacement18 = 261,
    kPlanHutPlacement19 = 262,
    kPlanHutPlacement20 = 263,
    kPlanHutPlacement21 = 264,
    kPlanHutPlacement22 = 265,
    kPlanHutPlacement23 = 266,
    kPlanHutPlacement24 = 267,
    kPlanWallPlacement01 = 268,
    kPlanWallPlacement02 = 269,
    kPlanWallPlacement03 = 270,
    kPlanWallPlacement04 = 271,
    kPlanWallPlacement05 = 272,
    kPlanWallPlacement06 = 273,
    kPlanWallPlacement07 = 274,
    kPlanWallPlacement08 = 275,
    kPlanWallPlacement09 = 276,
    kPlanWallPlacement10 = 277,
    kPlanWallPlacement11 = 278,
    kPlanWallPlacement12 = 279,
    kPlanWallPlacement13 = 280,
    kPlanWallPlacement14 = 281,
    kPlanWallPlacement15 = 282,
    kPlanFirstClothing = 300,
    kPlanFirstShellShirt = 389,
    kPlanLastShellShirt = 392,
    kPlanLastClothing = 461,
    kPlanToolChickenTrap = 473,
    kPlanToolFishTrap = 474
};

struct Plan
{
    bool GetName(ELocString& name) const;
    bool GetDescription(ELocString& desc) const;
    unsigned int GetLargeShaderSymbol() const;
    unsigned int GetSmallShaderSymbol() const;
    unsigned short GetResourceID(int index) const;
    InventoryTokens* GetResource(int index) const;
    int GetResourceCount(int index) const;
    bool ChargeTheSimForThePlan() const;
    int GetRequirementType(int index) const;
    int GetRequirementLevel(int index) const;
    bool DoesSimFillRequirement(int index, int crafting_object) const;
    unsigned int GetRequirementShader(int index) const;
    bool GetRequirementName(int index, ELocString& name) const;
    int GetCatalogMotive(int index) const;
    int GetCatalogValue(int index) const;
    signed short GetSkillToImprove() const;
    bool UnlockedToStart() const;
    bool PutItemInHand() const;
    bool PutItemOnGround() const;
    bool PutItemInInventory() const;
    bool AddTokenToInventory() const;
    signed short GetConstructionMotion() const;
    signed short GetResourcePile() const;
    signed short GetToolUsed() const;
    signed short ResolveToolEnumToExistingToken(short toolEnum) const;
    bool ClayOrSandRequired() const;
    signed short GetTimeToMake() const;
    bool TryToUnlockPlan(short event, int value, cXPerson* person) const;
    bool IsMadeAtObject(int object) const;
    int GetGUID() const { return GUID; }
    signed short GetTokenID() const { return tokenID; }
    int GetNumberOfResources() const { return resourceCount.size(); }

    int GetNumberOfRequirements() const { return requirementsCategory.size(); }

    int GetNumberOfMotivesForCatalog() const { return catalogMotive.size(); }

    int GetNumberOfBuildMotives() const { return buildMotive.size(); }

    int GetNumberOfUnlocks() const { return unlockRule.size(); }

    signed short ID;
    signed short type;
    int GUID;
    signed short tokenID;
    signed short resourcePile;
    CatalogToken* catalogRef;
    signed short groupID;
    unsigned short flags;
    InventoryTokens* resource_0;
    InventoryTokens* resource_1;
    InventoryTokens* resource_2;
    InventoryTokens* resource_3;
    InventoryTokens* resource_4;
    VECTOR<unsigned short> resourceCount;
    VECTOR<unsigned char> requirementsCategory;
    VECTOR<unsigned char> requirementsType;
    VECTOR<unsigned char> requirementsLevel;
    VECTOR<unsigned char> catalogMotive;
    VECTOR<unsigned char> catalogValue;
    VECTOR<unsigned char> buildMotive;
    VECTOR<signed char> buildMotiveDelta;
    VECTOR<signed char> buildMotiveMax;
    VECTOR<unsigned short> unlockRule;
    VECTOR<short> unlockPercent;
    VECTOR<int> unlockValue;
    VECTOR<unsigned short> unlockLevel;
    signed short skillToImprove;
    signed short skillBump;
};

enum PlanList
{
    kPlanListUnlocked = 0,
    kPlanListLocked = 1
};

class PlanManager
{
public:
    static const int MAX_NUM_PLANS = 400;
    typedef eastl::fixed_map<short, bool, MAX_NUM_PLANS, false, eastl::less<short> > PlanStatusMap;
    typedef eastl::fixed_list<const Plan*, MAX_NUM_PLANS, false> PlanList;

public:
    int GetNumUnlockedPlans();
    static PlanManager* GetInstance();
    PlanManager();
    void LoadPlans();
    void UnloadPlans();
    void FilterPlans(int filter, int crafting_object);
    const Plan* GetPlan(int filter, const Plan* lastPlan, int crafting_object);
    const Plan* GetAnyPlan(int filter, const Plan* lastPlan, int crafting_object);
    void SendNotification(signed char notification, short data, cXPerson* person);
    bool IsPlanUnlocked(short planID);
    const Plan* GetPlanByID(short planID);
    const Plan* GetPlanByGUID(int guid);
    const Plan* GetPlanByTokenID(short tokenID);
    const Plan* GetPlanByTokenObjectID(short tokenID);
    void DoStream(ReconBuffer* rb, int);
    void Reset();
    void LockEverything();
    bool UnlockPlan(short id, bool, bool silent);
    bool UnlockGroupPlan(short groupID, bool silent);
    void RelockPlan(short planID);
    void Update();
    bool DoesPlanBelongInFilter(int filter, const Plan* plan, int crafting_object);
    bool IsPlanMadeAtObject(const Plan* plan, int crafting_object);
    void ToggleAllPlansInUI();
    void ToggleIgnoreRequirements();
    bool IgnoringRequirements();
    void ForceAllPlansToUnlock();
    void ObjectPlanPlaced(int guid);

private:
    friend class ECheats;

    PlanStatusMap statusMap;
    PlanList unlockedPlans;
    PlanList lockedPlans;
    eastl::list<unsigned int, eastl::allocator> unlockingShaders;
    int unlockingTimer;
    unsigned int displayedUnlockShader;
    PlanList filteredPlans;
    int currentFilter;
    int currentCraftObject;
    int currentList;

    friend class KFTTarget;
    friend class CasSimDescription;

    static bool cheatShowAllPlans;
    static bool cheatIgnoreRequirements;
    static bool cheatIgnoreResources;
    static PlanManager* _pPlanManager;
};

extern const unsigned short* tempClothingName;
extern const unsigned short* tempClothingDesc;

#endif
