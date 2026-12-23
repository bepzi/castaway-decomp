#ifndef TARGET_GAME_SIMULATOR_CORE_XPRIMITIVES_H
#define TARGET_GAME_SIMULATOR_CORE_XPRIMITIVES_H

#include "target/game/interactor/interactorinputmanager_enums.h"
#include "target/game/simulator/core/expressionparam.h"
#include "target/game/simulator/core/object.h"

enum Primitive
{
    kIdle = 0,
    kGenericSimCall = 1,
    kExpression = 2,
    kFindBestAction = 3,
    kGrab = 4,
    kDrop = 5,
    kChangeSuit = 6,
    kUpdate = 7,
    kRandom = 8,
    kBurn = 9,
    kTutorial = 10,
    kDistanceTo = 11,
    kDirectionTo = 12,
    kPushAction = 13,
    kFindFunctionalObject = 14,
    kTreeBreak = 15,
    kFindGoodLocation = 16,
    kIdleForInput = 17,
    kKillObject = 18,
    kMakeNewCharacter = 19,
    kCallFunctionalTree = 20,
    kSyncAudio = 21,
    kLookTowards = 22,
    kPlaySound = 23,
    kRelationship = 24,
    kBudget = 25,
    kRelationship2 = 26,
    kGotoRelative = 27,
    kCallNamedTree = 28,
    kSetMotiveDelta = 29,
    kGosubFoundAction = 30,
    kSetToNext = 31,
    kTestObjectType = 32,
    kFind5WorstMotives = 33,
    kUIEffect = 34,
    kUserEvent = 35,
    kDialog = 36,
    kTestInteractingWith = 37,
    kTwitchOMaticCommand = 38,
    kInventoryCommand = 39,
    kCameraControl = 40,
    kSetBalloon = 41,
    kCreateObject = 42,
    kDropOnto = 43,
    kAnimateNew = 44,
    kGotoRoutingSlot = 45,
    kSnap = 46,
    kNotifyPlans = 47,
    kKillSounds = 48,
    kNotifyStackObject = 49,
    kMakeActionString = 50,
    kPreloadObject = 51,
    kRoomEffect = 52,
    kCheckObject = 53,
    kManageClothing = 54,
    kAnimateObject = 55,
    kCompleteGoal = 56,
    kHUDCreate = 57,
    kHUDAddItem = 58,
    kHUDManage = 59,
    kHUDData = 60,
    kStartParticleEffect = 61,
    kSocialMode = 62,
    kMemory = 63,
    kIdleAnimate = 64,
    kPassiveInfluence = 65,
    kWantsAndFearsNotify = 66,
    kChangeWantFearTree = 67,
    kCustomUI = 68,
    kLotTransition = 69,
    kFamilyInventory = 70,
    kFollowSims = 71,
    kSnapObject = 72,

    kPrimitiveCount
};

enum AnimSource
{
    kAnimSourceObject = 0,
    kAnimSourceGlobal = 1,
    kAnimSourcePersonStock = 2,
    kAnimSourceMisc = 3
};

// What an animate primitive does with its animation. An animID of 0 stops a background, carry or FX animation.
enum AnimateBehavior
{
    kAnimateBehaviorNormal = 0,
    kAnimateBehaviorBackground = 1,
    kAnimateBehaviorCarry = 2,
    kAnimateBehaviorOverrideCarry = 3, // plays normally, with the carry animation suspended
    kAnimateBehaviorFX = 4,
    kAnimateBehaviorBlendedCarry = 5, // a carry animation that blends in and out
    kAnimateBehaviorAlgorithmicIdle = 6,
    kAnimateBehaviorPassiveInfluenceSelf = 7,
    kAnimateBehaviorPassiveInfluenceStackObject = 8
};

// When an idle animate primitive finishes
enum IdleAnimateBehavior
{
    kIdleAnimateDontWait = 0,
    kIdleAnimateCountTicks = 1,
    kIdleAnimateCountLoops = 2
};

class AnimateNewParam
{
public:
    enum Flag
    {
        kFlagBackground = 1 << 0,
        kFlagBackwards = 1 << 1,
        kFlagUsesStackVar = 1 << 2,
        kFlagCarry = 1 << 4,
        kFlagUseLocalForEvents = 1 << 5,
        kFlagPreloadOnly = 1 << 7
    };

    enum AdditionalFlag
    {
        kAdditionalFlagMirrored = 1 << 7
    };

    static const int kAdditionalBehaviorMask = 0x7F;

    bool GetBackwards() const { return (flags & kFlagBackwards) != 0; }
    bool GetUsesStackVar() const { return (flags & kFlagUsesStackVar) != 0; }
    bool GetUseLocalForEvents() const { return (flags & kFlagUseLocalForEvents) != 0; }
    bool GetPreloadOnly() const { return (flags & kFlagPreloadOnly) != 0; }
    bool GetMirrored() const { return (additionalBehaviors & kAdditionalFlagMirrored) != 0; }
    int GetBehavior() const
    {
        int beh = 0;
        unsigned char additionalBeh = additionalBehaviors & kAdditionalBehaviorMask;
        if (additionalBeh != 0)
        {
            beh = additionalBeh + kAnimateBehaviorOverrideCarry;
        }
        else
        {
            if (flags & kFlagBackground)
                beh |= kAnimateBehaviorBackground;
            if (flags & kFlagCarry)
                beh |= kAnimateBehaviorCarry;
        }
        return beh;
    }

    signed short animID;
    unsigned char localNumForEvent;
    unsigned char additionalBehaviors;
    signed char source;
    signed char flags;
    signed char animTableIndex;
    unsigned char syncObj;
};

class AnimateObjectParam
{
public:
    enum Flag
    {
        kFlagUseStackObject = 1 << 0,
        kFlagIgnoreAnimTags = 1 << 1,
        kFlagPreloadOnly = 1 << 2,
        kFlagSyncObjectLocUsed = 1 << 3,
        kFlagObjAnimTableUsed = 1 << 4,
        kFlagRunImmediate = 1 << 5
    };

    bool GetUseStackObject() const { return (flags & kFlagUseStackObject) != 0; }
    bool GetIgnoreAnimTags() const { return (flags & kFlagIgnoreAnimTags) != 0; }
    bool GetPreloadOnly() const { return (flags & kFlagPreloadOnly) != 0; }
    bool GetSyncObjectLocUsed() const { return (flags & kFlagSyncObjectLocUsed) != 0; }
    bool GetObjAnimTableUsed() const { return (flags & kFlagObjAnimTableUsed) != 0; }
    bool GetRunImmediate() const { return (flags & kFlagRunImmediate) != 0; }
    unsigned char GetAnimTagTarget() const { return animTagTarget; }
    signed short GetGraphicStateOwner() const { return graphicStateOwner; }
    signed short GetGraphicStateData() const { return graphicStateData; }
    unsigned char GetSyncObjectLoc() const { return syncObjectLoc; }
    signed short GetAnimationIndex() const { return animationIndex; }

private:
    unsigned char flags;
    unsigned char animTagTarget;
    signed short graphicStateOwner;

    union
    {
        signed short graphicStateData;
        unsigned short animationIndex;
    };

    unsigned char syncObjectLoc;
    unsigned char unused;
};

enum BudgetType
{
    kBudgetFunds = 0,
    kBudgetPetPoints = 1,
    kBudgetAspirationPoints = 2,
    kBudgetUnknown3 = 3,
    kBudgetUnknown4 = 4
};

class BudgetParam
{
public:
    enum Flag
    {
        kFlagJustTest = 1 << 0,
        kFlagAdd = 1 << 1
    };

    bool GetJustTest() const { return (flags & kFlagJustTest) != 0; }
    bool GetSubtract() const { return !(flags & kFlagAdd); }

    unsigned char budgetType;
    unsigned char amountOwner;
    signed short amountData;
    signed short flags;
    unsigned char unused8_2;
};

class BurnParam
{
public:
    enum Flag
    {
        kFlagAllowBusyObjects = 1 << 0
    };

    enum What
    {
        kStackObject = 0,
        kTileInFrontOfStackObject = 1
    };

    bool GetAllowBusyObjects() const { return (flags & kFlagAllowBusyObjects) != 0; }

    unsigned char what;
    unsigned char flags;
};

enum ObjectFunction
{
    kFunctionNone = -1,
    kFunctionPrep = 0,
    kFunctionCook = 1,
    kFunctionSurface = 2,
    kFunctionDispose = 3,
    kFunctionFood = 4,
    kFunctionPickupFromSlot = 5,
    kFunctionWashDish = 6,
    kFunctionEatingSurface = 7,
    kFunctionSit = 8,
    kFunctionStand = 9,
    kFunctionServingSurface = 10,
    kFunctionClean = 11,
    kFunctionGardening = 12,
    kFunctionWashHands = 13,
    kFunctionRepair = 14,
    kFunctionWeatherEffects = 15,
    kFunctionListenForInput = 16
};

class CallFunctionalTreeParam
{
public:
    enum Flag
    {
        kFlagChangeIcon = 1 << 0
    };

    bool GetChangeIcon() const { return (flags & kFlagChangeIcon) != 0; }

    signed short whichFunction;
    signed short flags;
};

enum CallNamedTreeHow
{
    kNamedTreeRunOnMe = 0,
    kNamedTreeRunOnStackObj = 1,
    kNamedTreeGosub = 2
};

class CallNamedTreeParam
{
public:
    enum NameScope
    {
        kNameGlobal = 1,
        kNameSemiGlobal = 2,
        kNamePrivate = 3
    };

    bool GetNameGlobal() const { return flags == kNameGlobal; }

    bool GetNameSemiGlobal() const { return flags == kNameSemiGlobal; }

    bool GetNamePrivate() const { return flags == kNamePrivate; }

    signed short stringsID;
    signed short flags;
    unsigned char stringIndex;
    unsigned char how;
};

enum SuitLocation
{
    kSuitLocationGlobal = 0,
    kSuitLocationPerson = 1,
    kSuitLocationObject = 2
};

class ChangeSuitParam
{
public:
    enum Flag
    {
        kFlagUndress = 1 << 0,
        kFlagPreloadOnly = 1 << 1
    };

    bool GetUndress() const { return (flags & kFlagUndress) != 0; }
    bool GetPreloadOnly() const { return (flags & kFlagPreloadOnly) != 0; }

    unsigned char suitIndex;
    unsigned char suitLocation;
    signed short flags;
};

class ChangeWantFearTreeParam
{
public:
    unsigned short treeGUID;
    signed short neighborData;
    unsigned char neighborOwner;
    unsigned char flags;
    unsigned short padding1;
};

enum CheckObjectChoice
{
    kCheckObjectPlayerControlled = 0,
    kCheckObjectExists = 1,
    kCheckObjectIsPerson = 2,
    kCheckObjectNeighborExists = 3,
    kCheckObjectCountRelationships = 4,
    kCheckObjectSelectedWithoutInteractor = 5
};

class CheckObjectParam
{
public:
    signed short checkData;
    signed short checkOwner;
    signed short checkChoice;
};

class CompleteGoalParam
{
public:
    static const int kOldPrimMask = 0x3;

    enum Operation
    {
        kOperationOpen = 1,
        kOperationSatisfy = 2,
        kOperationComplete = 3
    };

    enum Flag
    {
        kFlagPutStatusInTemp0 = 1 << 2,
        kFlagReturnTrueIfLocked = 1 << 3,
        kFlagReturnTrueIfOpen = 1 << 4,
        kFlagReturnTrueIfSatisfied = 1 << 5,
        kFlagReturnTrueIfCompleted = 1 << 6
    };

    unsigned char GetType() const { return type; }
    signed short GetGoalOwner() const { return goalOwner; }
    signed short GetGoalData() const { return goalData; }
    signed short GetOperation() const { return operation; }
    bool GetPutStatusInTemp0() const { return (flags & kFlagPutStatusInTemp0) != 0; }
    bool GetReturnTrueIfLocked() const { return (flags & kFlagReturnTrueIfLocked) != 0; }
    bool GetReturnTrueIfOpen() const { return (flags & kFlagReturnTrueIfOpen) != 0; }
    bool GetReturnTrueIfSatisfied() const { return (flags & kFlagReturnTrueIfSatisfied) != 0; }
    bool GetReturnTrueIfCompleted() const { return (flags & kFlagReturnTrueIfCompleted) != 0; }
    bool IsOldPrim() const { return (flags & kOldPrimMask) != 0; }

private:
    signed short operation;
    signed short goalData;
    unsigned char unused;
    unsigned char goalOwner;
    unsigned char flags;
    unsigned char type;
};

enum CreateObjectWhere
{
    kCreateInFrontOfMe = 0,
    kCreateUnknown1 = 1,
    kCreateOnMe = 2,
    kCreateInFrontOfStackObj = 3,
    kCreateOnStackObj = 4,
    kCreateAtMyLocation = 5,
    kCreateOutOfWorld = 6,
    kCreateAtParam0Object = 7,
    kCreateAtLocalObject = 8,
    kCreateBesideMeInLocalDirection = 9
};

class CreateObjectParam
{
public:
    enum Flag
    {
        kFlagNoDuplicate = 1 << 0,
        kFlagPassMyIDAndStackObjID = 1 << 1,
        kFlagCreateNeighborInStackObj = 1 << 2,
        kFlagEmptyTilesOnly = 1 << 3,
        kFlagPassTemp0 = 1 << 4,
        kFlagUseDirectionOfStackObj = 1 << 5,
        kFlagUseGUID = 1 << 6
    };

    bool GetNoDuplicate() const { return (flags & kFlagNoDuplicate) != 0; }
    bool GetPassMyIDAndStackObjID() const { return (flags & kFlagPassMyIDAndStackObjID) != 0; }
    bool GetCreateNeighborInStackObj() const { return (flags & kFlagCreateNeighborInStackObj) != 0; }
    bool GetEmptyTilesOnly() const { return (flags & kFlagEmptyTilesOnly) != 0; }
    bool GetPassTemp0() const { return (flags & kFlagPassTemp0) != 0; }
    bool GetUseDirectionOfStackObj() const { return (flags & kFlagUseDirectionOfStackObj) != 0; }
    bool GetUseGUID() const { return (flags & kFlagUseGUID) != 0; }

    int guid;
    signed char where;
    signed char flags;
    signed char local;
};

enum CustomUIType
{
    kCustomUIXamMode = 0,
    kCustomUILeaveLot = 1,
    kCustomUIGiveSocialInventory = 2,
    kCustomUIKeyboard = 3,
    kCustomUICrafting = 4,
    kCustomUICultivatableInventory = 5,
    kCustomUIExchange = 6,
    kCustomUIRenamePet = 12
};

enum BenchType
{
    kBenchTypeForge = 1,
    kBenchTypeRockWorkbench = 2,
    kBenchTypeBambooWorkbench = 3,
    kBenchTypeWoodWorkbench = 4,
    kBenchTypeHitchingPostRaft = 5,
    kBenchTypeHitchingPostCanoe = 6,
    kBenchTypeHitchingPostCatamaran = 7,
    kBenchTypeRopeBridge = 8
};

class CustomUIParam
{
public:
    signed short uiToDisplay;
};

enum DialogType
{
    kDialogTypeMessage = 0,
    kDialogTypeModeless = 1,
    kDialogTypeModelessNoTimeout = 2,
    kDialogTypeOK = 3,
    kDialogTypeYesNo = 4,
    kDialogTypeThoughtBalloon = 5
};

enum DialogIconType
{
    kDialogIconNone = 0,
    kDialogIconUnknown1 = 1,
    kDialogIconNeighbor = 2,
    kDialogIconObject = 3,
    kDialogIconTable = 4
};

class DialogParam
{
public:
    enum
    {
        kStringNone = 0xFE,
        kStringFromTemp = 0xFF
    };

    enum Flag
    {
        kFlagSemiGlobalStrings = 1 << 7
    };

    static const int kIconTypeShift = 1;
    static const int kIconTypeMask = 0x7;
    static const int kResultTempShift = 4;
    static const int kResultTempMask = 0x7 << kResultTempShift;

public:
    int GetResultTemp() const { return (flags & kResultTempMask) >> kResultTempShift; }
    int GetIconType() const { return (flags >> kIconTypeShift) & kIconTypeMask; }
    unsigned char GetIconIndex() const { return iconIndex; }
    bool IsUsingSemiGlobalStrings() const { return (flags & kFlagSemiGlobalStrings) != 0; }

    unsigned char cancelStr;
    unsigned char iconIndex;
    unsigned char messageStr;
    unsigned char yesStr;
    unsigned char noStr;
    unsigned char type : 4;
    unsigned char playerIDType : 4;
    unsigned char titleStr;
    unsigned char flags;
};

class DirectionToParam
{
public:
    enum Flag
    {
        kFlagUseFrom = 1 << 0
    };

    signed short GetFromOwner() const
    {
        if ((flags & kFlagUseFrom) == 0)
        {
            return kOwnerMyData;
        }
        return fromOwner;
    }

    signed short GetFromData() const
    {
        if ((flags & kFlagUseFrom) == 0)
        {
            return cXObject::kObjDataObjectID;
        }
        return fromData;
    }

    signed short destData;
    signed short destOwner;
    unsigned char flags;
    unsigned char fromOwner;
    signed short fromData;
};

class DistanceToParam
{
public:
    enum Flag
    {
        kFlagUseFrom = 1 << 0,
        kFlagReturnIn16thsOfTiles = 1 << 1
    };

    signed short GetFromOwner() const
    {
        if ((flags & kFlagUseFrom) == 0)
        {
            return kOwnerMyData;
        }
        return fromOwner;
    }

    signed short GetFromData() const
    {
        if ((flags & kFlagUseFrom) == 0)
        {
            return cXObject::kObjDataObjectID;
        }
        return fromData;
    }

    bool ReturnIn16thsOfTiles() const { return (flags & kFlagReturnIn16thsOfTiles) != 0; }

    signed short destTemp;
    unsigned char flags;
    unsigned char fromOwner;
    signed short fromData;
};

class DropOntoParam
{
public:
    signed short srcInStackVar;
    signed short src;
    signed short destInStackVar;
    signed short dest;
};

class DropParam
{
};

enum FamilyInventoryAction
{
    kFamilyInventoryAddItem = 0,
    kFamilyInventoryRemoveItem = 1,
    kFamilyInventoryGetItemIndex = 2,
    kFamilyInventoryCountItems = 3,
    kFamilyInventoryAddAttribute = 4,
    kFamilyInventoryGetAttribute = 5,
    kFamilyInventoryGetNumAttributes = 6,
    kFamilyInventoryGetOwnerID = 7,
    kFamilyInventoryGetCategory = 8,
    kFamilyInventoryGetCount = 9,
    kFamilyInventorySetStatusText = 10,
    kFamilyInventoryGetNonTokenCount = 11,
    kFamilyInventorySetAttribute = 12,
    kFamilyInventoryGetItemID = 13
};

class FamilyInventoryParam
{
public:
    static const int kItemCategoryMask = 0x7;

    enum Flag
    {
        kFlagFromObjectID = 1 << 5,
        kFlagUseNeigborIDsInventory = 1 << 6,
        kFlagFromInstanceID = 1 << 7
    };

    signed char GetItemCategory() { return flags & kItemCategoryMask; }
    bool GetUseNeigborIDsInventory() { return (flags & kFlagUseNeigborIDsInventory) != 0; }

    bool GetFromInstanceID() { return (flags & kFlagFromInstanceID) != 0; }

    bool GetFromObjectID() { return (flags & kFlagFromObjectID) != 0; }

    signed char actionSelection;
    signed char flags;
    signed char indexLocation;
    signed char valueLocation;
    int guid;
};

class FindBestActionParam
{
public:
    unsigned char roomLoc;
    unsigned char searchRoom;
};

class FindFunctionalObjectParam
{
public:
    signed short whichFunction;
};

enum PrimitiveWho
{
    kWhoMe = 0,
    kWhoStackObj = 1,
    kWhoUnknown2 = 2
};

struct Find5WorstMotivesParam
{
    unsigned short unused0;
    unsigned short unused1;
    unsigned short whoToSearch;
    unsigned short typeOfSearch;
};

enum FindGoodLocationCondition
{
    kFindGoodLocationNormal = 0,           // nearest free spot, in the start room first
    kFindGoodLocationOutOfWorld = 1,       // pick it up out of the lot
    kFindGoodLocationSmokeCloud = 2,       // on the relative object's tile
    kFindGoodLocationRelObjFacing = 3,     // search along the way the relative object faces
    kFindGoodLocationRelObjSideways = 4,   // search 90 degrees from that
    kFindGoodLocationOverlapRelObj = 5,    // match the relative object's footprint
    kFindGoodLocationRandomTile = 6,       // up to 10 random tiles
    kFindGoodLocationDirectionInTemp1 = 7, // search along the direction in temp 1
    kFindGoodLocationBestRotation = 8      // multi-tile: try all 4 rotations, keep the nearest
};

class FindGoodLocationParam
{
public:
    enum Flag
    {
        kFlagStartAtRelObj = 1 << 0,
        kFlagNoEmptyTilePreference = 1 << 1,
        kFlagEditableTilesOnly = 1 << 2,
        kFlagOrientationInTemp0 = 1 << 3,
        kFlagPreferUnderRoof = 1 << 4
    };

    bool GetStartAtRelObj() const { return (flags & kFlagStartAtRelObj) != 0; }
    bool GetPreferEmptyTiles() const { return (flags & kFlagNoEmptyTilePreference) == 0; }
    bool GetEditableTilesOnly() const { return (flags & kFlagEditableTilesOnly) != 0; }
    bool GetOrientationInTemp0() const { return (flags & kFlagOrientationInTemp0) != 0; }
    bool GetPreferUnderRoof() const { return (flags & kFlagPreferUnderRoof) != 0; }

    unsigned char specialCondition;
    unsigned char relObjLocal;
    unsigned char flags;
};

enum RoutingSlotParamType
{
    kRoutingSlotParamStackVar = 0,
    kRoutingSlotParamLiteral = 1,
    kRoutingSlotParamGlobal = 2
};

class FollowSimsParam
{
public:
    enum Flag
    {
        kFlagNoFailureTrees = 1 << 0
    };

    bool GetAllowFailureTrees() const { return (flags & kFlagNoFailureTrees) == 0; }

    signed short paramValue;
    signed short paramType;
    unsigned char flags;
    unsigned char callback_type;
    signed short callbackValue;
};

enum GenericSimCall
{
    kSimCallHurricane = 0,
    kSimCallSwapContainers = 1,
    kSimCallChangeActionIcon = 2,
    kSimCallDeathTombstone = 3,
    kSimCallAddToFamily = 4,
    kSimCallMergeFamilyAssets = 5,
    kSimCallRemoveFromFamily = 6,
    kSimCallOpenAllBooksAndPages = 7,
    kSimCallStartLoadingScreen = 8,
    kSimCallFinishLoadingScreen = 9,
    kSimCallDisableBuyAndBuild = 10,
    kSimCallEnableBuyAndBuild = 11,
    kSimCallGimmeAllTools = 12,
    kSimCallCleanupPeople = 13,
    kSimCallSetRadioStation = 14,
    kSimCallSetFootprintMask = 15,
    kSimCallPlaySequence = 16,
    kSimCallSetupHarvestCount = 17,
    kSimCallIsBuildBuyMode = 18,
    kSimCallGimmeAllFood = 19,
    kSimCallGimmeAllResources = 20,
    kSimCallSetFreeWillOverride = 21,
    kSimCallTransitionHandoff = 22,
    kSimCallUnlockAllLots = 23,
    kSimCallSetDepreciation = 24,
    kSimCallUnknown25 = 25,
    kSimCallChangeSelectedSim = 26,
    kSimCallSetSelectedPerson = 31,
    kSimCallShowAllObjectDialogs = 33,
    kSimCallGotoWardrobe = 34,
    kSimCallReplenishInventory = 36,
    kSimCallSetPauseMenuLockout = 37,
    kSimCallIsObjectInWorld = 38,
    kSimCallAutonomousFoodSelection = 39,
    kSimCallUnknown40 = 40,
    kSimCallUnknown41 = 41,
    kSimCallIsCameraDirectorIdle = 42,
    kSimCallCountModelessDialogs = 43,
    kSimCallCleanupModelessDialogs = 44,
    kSimCallObjectActionMenu = 45,
    kSimCallUnknown46 = 46,
    kSimCallUnknown47 = 47,
    kSimCallAddAspirationPoints = 48,
    kSimCallShuffleWants = 49,
    kSimCallIsMusicGenreEnabled = 50,
    kSimCallSetTilesNonRoutable = 51,
    kSimCallUnknown52 = 52,
    kSimCallGetGuid16 = 53,
    kSimCallUnknown54 = 54,
    kSimCallAddToFreeFamily = 55,
    kSimCallGetPetColor = 56,
    kSimCallClearCachedCatalogResource = 57,
    kSimCallSetWallBetweenObjects = 58,
    kSimCallToggleAllPlansInUI = 59,
    kSimCallGetPlanOfObject = 60,
    kSimCallGetPlanOfToken = 61,
    kSimCallToggleIgnoreRequirements = 62,
    kSimCallForceAllPlansToUnlock = 63,
    kSimCallGetLotTransitionForNeighbor = 64,
    kSimCallIsInventoryToken = 65,
    kSimCallTryEvaluateGoals = 66
};

class GenericSimCallParam
{
public:
    signed short call;
};

class GosubFoundActionParam
{
};

enum GotoRelLocation
{
    kGotoRelLocationOnTop = -2,
    kGotoRelLocationAnySide = -1
};

enum GotoRelDirection
{
    kGotoRelDirectionTowardsObject = -2,
    kGotoRelDirectionAny = -1
};

class GotoRelativeParam
{
public:
    enum Flag
    {
        kFlagNoFailureTrees = 1 << 1,
        kFlagAllowDifferentAlts = 1 << 2
    };

    bool GetAllowFailureTrees() const { return (flags & kFlagNoFailureTrees) == 0; }

    bool GetAllowDifferentAlts() const { return (flags & kFlagAllowDifferentAlts) != 0; }

    signed short oldTrapCount;
    signed char relLocation;
    signed char relDirection;
    signed short routeCountUNUSED;
    unsigned char flags;
};

class GotoRoutingSlotParam
{
public:
    enum Flag
    {
        kFlagNoFailureTrees = 1 << 0
    };

    bool GetAllowFailureTrees() const { return (flags & kFlagNoFailureTrees) == 0; }

    signed short paramValue;
    signed short paramType;
    unsigned char flags;
};

class GrabParam
{
public:
    static const int kNumFlagValues = 2;

    enum Flag
    {
        kFlagParentingPropBone = 1 << 0
    };

    bool IsInitialized() const { return flags < kNumFlagValues; }

    bool GetParentingPropBone() const { return (flags & kFlagParentingPropBone) != 0; }

    unsigned char flags;
};

enum HUDItemAction
{
    kHUDItemAdd = 0,
    kHUDItemRemove = 1,
    kHUDItemUnknown2 = 2,
    kHUDItemApplyMotiveCurveArray = 3,
    kHUDItemUnknown4 = 4,
    kHUDItemUnknown5 = 5,
    kHUDItemUnknown6 = 6,
    kHUDItemUnknown7 = 7
};

class HUDAddRemoveItemParam
{
public:
    unsigned char GetHUDInstanceOwner() const { return hudInstanceOwner; }
    signed short GetHUDInstanceData() const { return hudInstanceData; }
    unsigned char GetControlInstanceOwner() const { return controlInstanceOwner; }
    signed short GetControlInstanceData() const { return controlInstanceData; }
    unsigned char GetControlType() const { return controlType; }
    unsigned char GetAction() const { return action; }

private:
    signed short hudInstanceData;
    unsigned char hudInstanceOwner;
    unsigned char controlType;
    signed short controlInstanceData;
    unsigned char controlInstanceOwner;
    unsigned char action;
};

class HUDCreateParam
{
public:
    unsigned char GetHUDType() const { return hudType; }
    signed short GetHUDJobLevel() const { return hudJobLevel; }
    unsigned char GetHUDJobLevelOwner() const { return hudJobLevelOwner; }
    unsigned char GetHUDInstanceOwner() const { return hudInstanceOwner; }
    signed short GetHUDInstanceData() const { return hudInstanceData; }

private:
    signed short hudInstanceData;
    unsigned char hudInstanceOwner;
    unsigned char hudType;
    signed short hudJobLevel;
    unsigned char hudJobLevelOwner;
};

class HUDDataParam
{
private:
    signed short controlData;
    unsigned char controlOwner;
    unsigned char get_set_flag;
    signed short variableData;
    unsigned char variableOwner;
};

class HUDManageParam
{
public:
    enum Operation
    {
        kShowHUD = 0,
        kHideHUD = 1,
        kResetHUDMode = 2
    };

    unsigned char GetHUDInstanceOwner() const { return hudInstanceOwner; }

    signed short GetHUDInstanceData() const { return hudInstanceData; }

    unsigned char GetPlayerOwner() const { return playerOwner; }

    signed short GetPlayerData() const { return playerData; }

    unsigned char GetOperation() const { return operation; }

private:
    signed short hudInstanceData;
    unsigned char hudInstanceOwner;
    unsigned char operation;
    signed short playerData;
    unsigned char playerOwner;
};

class IdleAnimateParam
{
public:
    static const int kAnimTableIndexShift = 5;
    static const int kAnimTableIndexMask = 0x7;

    enum Flag
    {
        kFlagBackwards = 1 << 0,
        kFlagUsesStackVarForAnimID = 1 << 1,
        kFlagUseAlgorithmicSelection = 1 << 2,
        kFlagUseIdleOverlays = 1 << 3,
        kFlagLoopsStoredInLiteralField = 1 << 4
    };

    signed char GetDecParam() { return decAndSyncParam & 0xff; }
    signed char GetSyncObject() { return (decAndSyncParam & 0xff00) >> 8; }
    int GetBackwards() const { return flags & kFlagBackwards; }
    bool GetUsesStackVarForAnimID() const { return (flags & kFlagUsesStackVarForAnimID) != 0; }
    bool GetUseAlgorithmicSelection() const { return (flags & kFlagUseAlgorithmicSelection) != 0; }
    bool GetUseIdleOverlays() const { return (flags & kFlagUseIdleOverlays) != 0; }
    bool GetLoopsStoredInLiteralField() const { return (flags & kFlagLoopsStoredInLiteralField) != 0; }

    unsigned char GetLiteralLoopCount() { return loops; }

    signed char GetBehavior() const { return behavior; }

    signed char GetAnimTableIndex() const { return (flags >> kAnimTableIndexShift) & kAnimTableIndexMask; }

    signed short animID;
    signed short decAndSyncParam;
    signed char source;
    signed char flags;
    signed char behavior;
    unsigned char loops;
};

class IdleForInputParam
{
public:
    signed short decParam;
    signed short interruptable;
};

class IdleParam
{
public:
    signed short decStackVar;
};

enum PersonInAreaTarget
{
    kAreaTargetAnyPerson = 0,
    kAreaTargetNotPrimarySim = 1,
    kAreaTargetPrimarySim = 2,
    kAreaTargetUnknown3 = 3
};

class IsPersonInAreaParam
{
public:
    signed short targetData;
    signed char targetOwner;
    unsigned char targetType;
};

enum KillObjectWho
{
    kKillMe = 0,
    kKillStackObj = 1,
    kKillUnknown2 = 2
};

class KillObjectParam
{
public:
    enum Flag
    {
        kFlagReturnImmediately = 1 << 0,
        kFlagNoCleanupAll = 1 << 1
    };

    bool GetReturnImmediately() const { return (flags & kFlagReturnImmediately) != 0; }
    bool GetCleanupAll() const { return (flags & kFlagNoCleanupAll) == 0; }

    signed short who;
    unsigned char flags;
};

enum ListenInputIndex
{
    kListenInputSelect = 1,
    kListenInputCancel = 2,
    kListenInputUp = 3,
    kListenInputDown = 4,
    kListenInputLeft = 5,
    kListenInputRight = 6
};

class ListenForInputParam
{
public:
    enum Flag
    {
        kFlagTurnOffThisEvent = 1 << 0,
        kFlagTurnOffAllEvents = 1 << 1
    };

    unsigned char GetListenerOwner() const { return listenerOwner; }
    signed short GetListenerData() const { return listenerData; }
    unsigned char GetSimOwner() const { return simOwner; }
    signed short GetSimData() const { return simData; }
    unsigned char GetInputIndex() const { return inputIndex; }
    bool GetFlagTurnOffThisEvent() const { return (flags & kFlagTurnOffThisEvent) != 0; }
    bool GetFlagTurnOffAllEvents() const { return (flags & kFlagTurnOffAllEvents) != 0; }
    ECTRL_CMD GetCommand()
    {
        switch (inputIndex)
        {
            case kListenInputSelect:
                return ECTRL_CMD_SELECT;
            case kListenInputCancel:
                return ECTRL_CMD_CANCEL;
            case kListenInputUp:
                return ECTRL_CMD_NAVIGATE_UP;
            case kListenInputDown:
                return ECTRL_CMD_NAVIGATE_DOWN;
            case kListenInputLeft:
                return ECTRL_CMD_NAVIGATE_LEFT;
            case kListenInputRight:
                return ECTRL_CMD_NAVIGATE_RIGHT;
            default:
                return ECTRL_CMD_NONE;
        }
    }

private:
    signed short listenerData;
    signed short simData;
    unsigned char simOwner;
    unsigned char listenerOwner;
    unsigned char flags;
    unsigned char inputIndex;
};

enum LookType
{
    kLookTypeNone = 0,
    kLookTypeFaceCamera = 1,
    kLookTypeFaceStackObject = 2,
    kLookTypeFaceAwayFromStackObject = 3
};

class LookTowardsParam
{
public:
    signed short typeOfLook;
};

enum LotTransitionMode
{
    kLotTransitionModeMainMenu = 2,
    kLotTransitionModeNeighborhood = 3,
    kLotTransitionModeMoveIntoHouse = 5
};

class LotTransitionParam
{
public:
    unsigned char houseLoc;
    unsigned char modeLoc;
    unsigned char getTransitioners;
};

class MakeActionStringParam
{
public:
    enum Flag
    {
        kFlagUseOwnerCombo = 1 << 0
    };

    bool GetUseOwnerCombo() const { return (flags & kFlagUseOwnerCombo) != 0; }

    signed short stringsID;
    signed short flags;
    unsigned char stringIndex;
    unsigned char idOwner;
    signed short idData;
};

enum ClothingBodyPart
{
    kClothingBodyPartInInventory = -1,
    kClothingBodyPartTorso = 0,
    kClothingBodyPartLegsPants = 1,
    kClothingBodyPartShoes = 2,
    kClothingBodyPartHat = 3,
    kClothingBodyPartGlasses = 4,
    kClothingBodyPartNecklace = 5,
    kClothingBodyPartBelt = 6,
    kClothingBodyPartArmAccessory = 7,
    kClothingBodyPartHair = 8,
    kClothingBodyPartBeard = 9,

    kClothingBodyPartCount
};

enum ClothingOperation
{
    kClothingOpGetItem = 0,
    kClothingOpDamage = 1,
    kClothingOpIsDamaged = 2,
    kClothingOpRepair = 3,
    kClothingOpUnknown4 = 4,
    kClothingOpPutOn = 5,
    kClothingOpGetCount = 6
};

class ManageClothingParam
{
public:
    unsigned char GetOperation() const { return operation; }

    unsigned char GetLocationOwner() const { return locationOwner; }

    signed short GetLocationData() const { return locationData; }

    unsigned char GetValueOwner() const { return valueOwner; }

    signed short GetValueData() const { return valueData; }

    signed short locationData;
    signed short valueData;
    unsigned char locationOwner;
    unsigned char valueOwner;
    unsigned char operation;
    unsigned char unused;
};

enum MemoryCommand
{
    kMemoryGet = 0,
    kMemorySet = 1,
    kMemoryAdd = 2,
    kMemorySubtract = 3,
    kMemoryGetDominant = 4
};

enum WhichRelationship
{
    kRelMeToStackObj = 0,
    kRelStackObjToMe = 1,
    kRelStackObjToLocal = 2,
    kRelLocalToStackObj = 3
};

class MemoryParam
{
public:
    enum Flag
    {
        kFlagUseTempForMemID = 1 << 0,
        kFlagUseNeighbors = 1 << 1
    };

    bool GetUseTempForMemID() const { return (flags & kFlagUseTempForMemID) != 0; }
    bool GetUseNeighbors() const { return (flags & kFlagUseNeighbors) != 0; }

    unsigned char command;
    unsigned char whichRel;
    unsigned char whichMem;
    unsigned char flags;
    unsigned char localForObject;
    unsigned char owner;
    signed short data;
};

class NotifyPlansParam
{
public:
    enum Flag
    {
        kFlagUseSimFromTemp = 1 << 0
    };

    unsigned char GetLocationOwner() const { return rhsOwner; }
    signed short GetLocationData() const { return rhsData; }
    bool GetUseSimFromTemp() const { return (flags & kFlagUseSimFromTemp) != 0; }

    signed char notification;
    signed char rhsOwner;
    signed short rhsData;
    signed char flags;
};

class NotifyStackObjectParam
{
};

enum PassiveInfluenceType
{
    kPassiveInfluenceTypeNone = 0,
    kPassiveInfluenceTypeUnknown1 = 1,
    kPassiveInfluenceTypeDance = 2,
    kPassiveInfluenceTypeTrash = 3,
    kPassiveInfluenceTypeHunger = 4
};

enum PassiveInfluenceArea
{
    kPassiveInfluenceAreaArc60Degrees = 0,
    kPassiveInfluenceAreaArc120Degrees = 1,
    kPassiveInfluenceAreaArc180Degrees = 2,
    kPassiveInfluenceAreaCircle = 3,
    kPassiveInfluenceAreaFront = 4,
    kPassiveInfluenceAreaRemove = 5
};

enum PassiveInfluenceKind
{
    kPassiveInfluenceKindPerson = 0 << 2,
    kPassiveInfluenceKindObject = 1 << 2,
    kPassiveInfluenceKindMovable = 2 << 2,
    kPassiveInfluenceKindPortal = 3 << 2
};

static const int kPassiveInfluenceKindMask = 0xC;

class PassiveInfluenceParam
{
public:
    enum Flag
    {
        kFlagNoEffectToHolder = 1 << 0,
        kFlagNoEffectWhenHeld = 1 << 1,
        kFlagUseMFJHRules = 1 << 4,
        kFlagTriggerTree = 1 << 5,
        kFlagLockoutObject = 1 << 6
    };

    bool GetTriggerTreeFlag() const { return (flags & kFlagTriggerTree) != 0; }

    bool GetLockoutObjectFlag() const { return (flags & kFlagLockoutObject) != 0; }

    signed short targetData;
    signed char targetOwner;

    union
    {
        unsigned char animType;
        unsigned char category;
    };

    unsigned char targetArea;
    unsigned char targetSizeLoc;
    unsigned char flags;
};

class PlaySoundParam
{
public:
    static const int kFlagsNotSet = 0xFF;

    enum Flag
    {
        kFlagLooped = 1 << 0,
        kFlagUseStackObjAsSource = 1 << 1,
        kFlagUseSoundInTemp0 = 1 << 7
    };

    unsigned char GetLooped() const { return (flags & kFlagLooped) != 0; }
    bool GetUseStackObjAsSource() const { return (flags & kFlagUseStackObjAsSource) != 0; }
    bool GetUseSoundInTemp0() const { return (flags & kFlagUseSoundInTemp0) != 0; }

    signed short soundID;
    unsigned short sampleRate;
    unsigned char flags;
    signed char volume;
};

class PreloadObjectParam
{
public:
    enum Flag
    {
        kFlagUnload = 1 << 0
    };

    bool GetUnload() const { return (flags & kFlagUnload) != 0; }

    int guid;
    signed short flags;
};

enum PushPriority
{
    kPushPriorityInherit = 0,
    kPushPriorityHigh = 1,
    kPushPriorityLow = 2,
    kPushPriorityMedium = 3
};

class PushActionParam
{
public:
    enum Flag
    {
        kFlagUseSpecialIcon = 1 << 0,
        kFlagUseLocal = 1 << 1,
        kFlagContinue = 1 << 2,
        kFlagCarryNameOver = 1 << 3,
        kFlagPushToHead = 1 << 4,
        kFlagRunAsSub = 1 << 5,
        kFlagUseTemp = 1 << 6
    };

    bool GetUseSpecialIcon() const { return (flags & kFlagUseSpecialIcon) != 0; }
    bool GetUseLocal() const { return (flags & kFlagUseLocal) != 0; }
    bool GetContinue() const { return (flags & kFlagContinue) != 0; }
    bool GetCarryNameOver() const { return (flags & kFlagCarryNameOver) != 0; }
    bool GetPushToHead() const { return (flags & kFlagPushToHead) != 0; }
    bool GetRunAsSub() const { return (flags & kFlagRunAsSub) != 0; }
    bool GetUseTemp() const { return (flags & kFlagUseTemp) != 0; }

    unsigned char interactionIndex;
    unsigned char dataForInteractingObject;
    unsigned char priority;
    unsigned char flags;
    unsigned char stackLocalForIconObject;
};

struct Relationship2Param
{
    enum Flag
    {
        kFlagNoCreate = 1 << 0,
        kFlagUseNeighbors = 1 << 1,
        kFlagAssign = 1 << 2,
        kFlagPetOwnership = 1 << 3
    };

    bool GetCreate() const { return !(flags2 & kFlagNoCreate); }
    bool GetUseNeighbors() const { return (flags2 & kFlagUseNeighbors) != 0; }
    bool GetAssign() const { return (flags2 & kFlagAssign) != 0; }
    bool GetPetOwnership() const { return (flags2 & kFlagPetOwnership) != 0; }

    unsigned char whichVar;
    unsigned char whichRel;
    unsigned char flags2;
    unsigned char localForObject;
    unsigned char owner;
    unsigned char _pad;
    signed short data;
};

enum WhoseRelationship
{
    kWhoseRelMeToStackObj = 0,
    kWhoseRelStackObjToMe = 1,
    kWhoseRelStackObjToParam0 = 2,
    kWhoseRelParam0ToStackObj = 3
};

class RelationshipParam
{
public:
    enum Flag
    {
        kFlagNoCreate = 1 << 0,
        kFlagUseNeighbors = 1 << 1
    };

    bool GetCreate() const { return !(flags & kFlagNoCreate); }
    bool GetUseNeighbors() const { return (flags & kFlagUseNeighbors) != 0; }

    signed char doSet;
    signed char index;
    signed char stackVar;
    signed char whoseRelationship;
    signed char flags;
};

enum RoomEffect
{
    kRoomEffectSetIntensityScale = 0,
    kRoomEffectSetIntensityColorScale = 1,
    kRoomEffectTriggerLightning = 2,
    kRoomEffectUnknown3 = 3,
    kRoomEffectUnknown4 = 4,
    kRoomEffectGetWeatherState = 5,
    kRoomEffectSetWeatherState = 6,
    kRoomEffectGetRainLevel = 7,
    kRoomEffectSetRainLevel = 8,
    kRoomEffectGetWindLevel = 9,
    kRoomEffectSetWindLevel = 10,
    kRoomEffectGetWindSpeed = 11,
    kRoomEffectSetWindSpeed = 12,
    kRoomEffectGetWindDirection = 13,
    kRoomEffectSetWindDirection = 14,
    kRoomEffectGetGloomLevel = 15,
    kRoomEffectSetGloomLevel = 16,
    kRoomEffectGetFogIntensity = 17,
    kRoomEffectSetFogIntensity = 18,
    kRoomEffectGetCloudLevel = 19,
    kRoomEffectSetCloudLevel = 20,
    kRoomEffectUnknown21 = 21,
    kRoomEffectUnknown22 = 22,
    kRoomEffectGetWeatherCanChange = 23,
    kRoomEffectSetWeatherCanChange = 24
};

class RoomEffectParam
{
public:
    enum Flag
    {
        kFlagNotRoom = 1 << 0,
        kFlagUseTargetRoom = 1 << 1
    };

    unsigned char GetRoomEffect() const { return m_roomEffect; }
    bool GetFlagNotRoom() const { return (m_flags & kFlagNotRoom) != 0; }
    bool GetFlagUseTargetRoom() const { return (m_flags & kFlagUseTargetRoom) != 0; }
    signed char GetParm0Owner() const { return m_parm0Owner; }
    signed short GetParm0Data() const { return m_parm0Data; }
    signed char GetParm1Owner() const { return m_parm1Owner; }
    signed short GetParm1Data() const { return m_parm1Data; }

    unsigned char m_roomEffect;
    unsigned char m_flags;
    signed char m_parm0Owner;
    signed char m_parm1Owner;
    signed short m_parm0Data;
    signed short m_parm1Data;
};

class SetBalloonParam
{
public:
    static const int kIndexMask = 0xFF;
    static const int kGroupShift = 8;
    static const int kGroupMask = 0xFF << kGroupShift;
    static const int kTypeMask = 0xFF;
    static const int kLocalNumShift = 1;
    static const int kLocalNumMask = 0x7E0;

    enum Flag
    {
        kFlagShowWhenInactive = 1 << 8,
        kFlagShowNotSign = 1 << 9,
        kFlagReverse = 1 << 10,
        kFlagDurationIsInLoops = 1 << 11,
        kFlagOffsetByTemp0 = 1 << 12,
        kFlagBlinkOption = 1 << 13
    };

    enum Flag2
    {
        kFlag2OverStackObject = 1 << 0
    };

    enum ObjectIcon
    {
        kObjectIconStackObject = 0,
        kObjectIconStackNeighbor = 1,
        kObjectIconLocal = 2
    };

    int GetIndex() const { return indexAndGroup & kIndexMask; }
    int GetGroup() const { return (indexAndGroup & kGroupMask) >> kGroupShift; }
    int GetType() const { return flagsAndType & kTypeMask; }
    bool GetShowWhenInactive() const { return (flagsAndType & kFlagShowWhenInactive) != 0; }
    bool GetShowNotSign() const { return (flagsAndType & kFlagShowNotSign) != 0; }
    bool GetReverse() const { return (flagsAndType & kFlagReverse) != 0; }
    bool GetDurationIsInLoops() const { return (flagsAndType & kFlagDurationIsInLoops) != 0; }
    bool GetOffsetByTemp0() const { return (flagsAndType & kFlagOffsetByTemp0) != 0; }
    bool GetBlinkOption() const { return (flagsAndType & kFlagBlinkOption) != 0; }
    bool GetOverStackObject() const { return (flags2 & kFlag2OverStackObject) != 0; }
    signed short GetLocalNum() const { return (flags2 & kLocalNumMask) >> kLocalNumShift; }

    signed short flags2;
    signed short indexAndGroup;
    signed short duration;
    signed short flagsAndType;
};

class SetMotiveDeltaParam
{
public:
    static const int kAffectFlagsShift = 3;
    static const int kAffectFlagsMask = 0xF << kAffectFlagsShift;

    enum Flag
    {
        kFlagClearAll = 1 << 0,
        kFlagInfluenceOnMe = 1 << 1,
        kFlagInfluenceOnStackObject = 1 << 2
    };

    bool GetClearAll() const { return (flags & kFlagClearAll) != 0; }
    bool IsInfluence() const { return (flags & (kFlagInfluenceOnMe | kFlagInfluenceOnStackObject)) != 0; }
    bool IsInfluenceOnMe() const { return (flags & kFlagInfluenceOnMe) != 0; }
    bool IsInfluenceOnStackObject() const { return (flags & kFlagInfluenceOnStackObject) != 0; }

    signed char GetFlagsInTypedMotiveIncFormat()
    {
        signed char retval = flags & kAffectFlagsMask;
        return retval / (1 << kAffectFlagsShift);
    }

    unsigned char deltaOwner;
    unsigned char maxOwner;
    unsigned char motiveNum;
    unsigned char flags;
    signed short deltaData;
    signed short maxData;
};

enum SetToNextSearch
{
    kNextObject = 0,
    kNextPerson = 1,
    kNextNonPerson = 2,
    kNextPartOfMultiTile = 3,
    kNextObjectOfType = 4,
    kNextNeighborID = 5,
    kNextObjectWithCategory = 6,
    kNextNeighborOfType = 7,
    kNextObjectOnSameTile = 8,
    kNextObjectAdjacentToLocal = 9,
    kNextUnknown10 = 10,
    kNextNeighborHouse = 11,
    kNextObjectInWorld = 12
};

class SetToNextParam
{
public:
    static const int kSearchTypeMask = 0xF;

    enum Flag
    {
        kFlagGuidFromTemps = 1 << 5,
        kFlagSkipNonLeads = 1 << 6,
        kFlagUseTarget = 1 << 7
    };

    int GetSearchType() const { return flags & kSearchTypeMask; }
    int GetTargetOwner() const
    {
        if (flags & kFlagUseTarget)
        {
            return targOwner;
        }
        return kOwnerStackObjID;
    }
    int GetTargetData() const
    {
        if (flags & kFlagUseTarget)
        {
            return targData;
        }
        return 0;
    }

    bool GetSkipNonLeads() const { return (flags & kFlagSkipNonLeads) != 0; }

    bool GetGuidFromTemps() const { return (flags & kFlagGuidFromTemps) != 0; }

    int guid;
    unsigned char flags;
    unsigned char targOwner;
    unsigned char local;
    unsigned char targData;
};

class SnapObjectParam
{
public:
    signed short sourceObjectData;
    unsigned char sourceObjectOwner;
    signed short destObjectData;
    unsigned char destObjectOwner;
    unsigned char slotLoc;
};

enum SnapType
{
    kSnapRoutingSlotByParam = 0,
    kSnapOnStackObj = 1,
    kSnapInFrontOfStackObj = 2,
    kSnapRoutingSlot = 3,
    kSnapGlobalRoutingSlot = 4
};

enum SnapResult
{
    kSnapResultNone = 0,
    kSnapResultPersonMoving = 1,
    kSnapResultOutOfBounds = 2
};

class SnapParam
{
public:
    enum Flag
    {
        kFlagOriginOnly = 1 << 0,
        kFlagAskPersonToMove = 1 << 1,
        kFlagUseFootprint = 1 << 2
    };

    bool GetOriginOnly() const { return (flags & kFlagOriginOnly) != 0; }
    bool GetAskPersonToMove() const { return (flags & kFlagAskPersonToMove) != 0; }
    bool GetUseFootprint() const { return (flags & kFlagUseFootprint) != 0; }

    signed short stackVarOfRoutingSlot;
    signed short howToSnap;
    signed short flags;
};

class SnapToParam
{
public:
    unsigned char holdTile[8];
};

class SocialModeParam
{
public:
    unsigned short unused_param3;
    unsigned short timeOutIndex;
    unsigned short localID;
    unsigned char command;
    unsigned char flags;
};

class SyncAudioParam
{
public:
    enum Flag
    {
        kFlagUseSampleFromTemps = 1 << 0
    };

    bool GetUseSampleFromTemps() const { return (flags & kFlagUseSampleFromTemps) != 0; }

    int sampleID;
    signed char command;
    signed char channel;
    signed char object;
    signed char flags;
};

class TestInteractingWithParam
{
};

class TestObjectTypeParam
{
public:
    static const unsigned char kMatchSemiGlobal = 1;
    static const unsigned char kReturnGUID = 2;
    static const unsigned char kMatchGUID = 4;

public:
    int guid;
    signed short idData;
    unsigned char idOwner;
    unsigned char flags;
};

enum TutorialAction
{
    kTutorialActionSetObject = 0,
    kTutorialActionClearObject = 1
};

class TutorialParam
{
public:
    unsigned char action;
};

class TwitchOMaticParam
{
public:
    unsigned char flags;
    unsigned char targetSize;
    unsigned char initialSpeed;
    unsigned char decaySpeed;
    unsigned short scale;
    unsigned short targetObject;
};

class UIEffectParam
{
public:
    unsigned char type;
    unsigned char whichOwner;
    signed short whichData;
    unsigned char flags;
};

enum UpdateWhat
{
    kUpdateUnknown0 = 0,
    kUpdateLighting = 1,
    kUpdateRoomScore = 2,
    kUpdateOrientation = 3,
    kUpdateLotData = 4
};

class UpdateParam
{
public:
    signed short who;
    signed short what;
};

class WantsAndFearsParam
{
public:
    unsigned short eventGUID;
    unsigned char firstLoc;
    unsigned char secondLoc;
    unsigned char flags;
    unsigned char padding1;
    unsigned short padding2;
};

class CameraControlParam
{
public:
    enum TransType
    {
        kTransCut = 0,
        kTransInterp = 1,
        kTransReleaseToGame = 2,
        kTransInterpToGame = 3
    };

    enum DummyType
    {
        kDummyNone = 0,
        kDummyBoundsCorner = 1,
        kDummySimFrame = 9,
        kDummyNamed = 10
    };

    static const int kFirstNoiseType = 2;

    enum Flag
    {
        kFlagEnableCancel = 1 << 0,
        kFlagGlobalDummyNames = 1 << 1,
        kFlagGlobalAnimTable = 1 << 2,
        kFlagRelativeAnim = 1 << 3,
        kFlagDummyOnStackObject = 1 << 4,
        kFlagReturnAfterStart = 1 << 5,
        kFlagTestCameraFree = 1 << 6,
        kFlagNoLetterBox = 1 << 7
    };

    enum Flag01
    {
        kFlag01DisableCancel = 1 << 0,
        kFlag01InterpByTime = 1 << 1,
        kFlag01AllowRayInteractor = 1 << 2,
        kFlag01HeightFromTemp0 = 1 << 3,
        kFlag01MirroredToTemp1 = 1 << 4,
        kFlag01HoldAtEnd = 1 << 5
    };

    signed char transType;
    signed char animID2Player;
    signed char dummyType;
    signed char animID;
    signed char flag;
    signed char interpSpeed;
    signed char flag01;
    signed char noiseType;
};

class RandomParam
{
public:
    signed short destData;
    signed short destOwner;
    signed short rangeData;
    signed short rangeOwner;
};

class ParticleEffectParam
{
public:
    unsigned int guid;
    unsigned int duration;
};

class TreeBreakParam
{
public:
    enum Flag
    {
        kFlagLogOnly = 1 << 0,
        kFlagBreakAll = 1 << 1
    };

    bool GetLogOnly() const { return (flags & kFlagLogOnly) != 0; }

    bool GetBreakAll() const { return (flags & kFlagBreakAll) != 0; }

    signed short checkData;
    signed short checkOwner;
    signed short flags;
};

class UserEventParam
{
public:
    enum Flag
    {
        kFlagTurnOn = 1 << 0,
        kFlagLiveAction = 1 << 1,
        kFlagShowIfObjectVisible = 1 << 2,
        kFlagJustCenter = 1 << 3,
        kFlagTimoutUsesLocal = 1 << 5
    };

    unsigned char GetTurnOn() const { return (flags & kFlagTurnOn) != 0; }
    unsigned char GetLiveAction() const { return (flags & kFlagLiveAction) != 0; }
    bool GetShowIfObjectVisible() const { return (flags & kFlagShowIfObjectVisible) != 0; }
    unsigned char GetJustCenter() const { return (flags & kFlagJustCenter) != 0; }
    bool GetTimoutUsesLocal() const { return (flags & kFlagTimoutUsesLocal) != 0; }

    unsigned short timeout;
    unsigned char size;
    unsigned char zoom;
    unsigned char flags;
    unsigned char strIndex;
};

#endif
