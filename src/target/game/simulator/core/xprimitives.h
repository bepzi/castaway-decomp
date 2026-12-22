#ifndef TARGET_GAME_SIMULATOR_CORE_XPRIMITIVES_H
#define TARGET_GAME_SIMULATOR_CORE_XPRIMITIVES_H

#include "target/game/interactor/interactorinputmanager_enums.h"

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
    bool GetBackwards() const { return (flags >> 1) & 1; }
    bool GetUsesStackVar() const { return (flags >> 2) & 1; }
    bool GetUseLocalForEvents() const { return (flags >> 5) & 1; }
    bool GetPreloadOnly() const { return (flags >> 7) & 1; }
    bool GetMirrored() const { return (additionalBehaviors >> 7) & 1; }
    int GetBehavior() const
    {
        int beh = 0;
        unsigned char additionalBeh = additionalBehaviors & 0x7f;
        if (additionalBeh != 0)
        {
            beh = additionalBeh + kAnimateBehaviorOverrideCarry;
        }
        else
        {
            if (flags & 1)
                beh |= kAnimateBehaviorBackground;
            if (flags & 0x10)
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
    bool GetUseStackObject() const { return flags & 1; }
    bool GetIgnoreAnimTags() const { return (flags >> 1) & 1; }
    bool GetPreloadOnly() const { return (flags >> 2) & 1; }
    bool GetSyncObjectLocUsed() const { return (flags >> 3) & 1; }
    bool GetObjAnimTableUsed() const { return (flags >> 4) & 1; }
    bool GetRunImmediate() const { return (flags >> 5) & 1; }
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
    bool GetJustTest() const { return flags & 1; }
    bool GetSubtract() const { return !(flags & 2); }

    unsigned char budgetType;
    unsigned char amountOwner;
    signed short amountData;
    signed short flags;
    unsigned char unused8_2;
};

class BurnParam
{
public:
    bool GetAllowBusyObjects() const { return flags & 1; }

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
    bool GetChangeIcon() const { return flags & 1; }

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
    bool GetNameGlobal() const { return flags == 1; }

    bool GetNameSemiGlobal() const { return flags == 2; }

    bool GetNamePrivate() const { return flags == 3; }

    signed short stringsID;
    signed short flags;
    unsigned char stringIndex;
    unsigned char how;
};

class ChangeSuitParam
{
public:
    bool GetUndress() const { return flags & 1; }
    bool GetPreloadOnly() const { return (flags >> 1) & 1; }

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
    unsigned char GetType() const { return type; }
    signed short GetGoalOwner() const { return goalOwner; }
    signed short GetGoalData() const { return goalData; }
    signed short GetOperation() const { return operation; }
    bool GetPutStatusInTemp0() const { return (flags >> 2) & 1; }
    bool GetReturnTrueIfLocked() const { return (flags >> 3) & 1; }
    bool GetReturnTrueIfOpen() const { return (flags >> 4) & 1; }
    bool GetReturnTrueIfSatisfied() const { return (flags >> 5) & 1; }
    bool GetReturnTrueIfCompleted() const { return (flags >> 6) & 1; }
    bool IsOldPrim() const { return (flags & 3) != 0; }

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
    bool GetNoDuplicate() const { return flags & 1; }
    bool GetPassMyIDAndStackObjID() const { return (flags >> 1) & 1; }
    bool GetCreateNeighborInStackObj() const { return (flags >> 2) & 1; }
    bool GetEmptyTilesOnly() const { return (flags >> 3) & 1; }
    bool GetPassTemp0() const { return (flags >> 4) & 1; }
    bool GetUseDirectionOfStackObj() const { return (flags >> 5) & 1; }
    bool GetUseGUID() const { return (flags >> 6) & 1; }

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

public:
    int GetResultTemp() const { return (flags >> 4) & 0x7; }
    int GetIconType() const { return (flags >> 1) & 0x7; }
    unsigned char GetIconIndex() const { return iconIndex; }
    bool IsUsingSemiGlobalStrings() const { return (flags >> 7) & 1; }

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
    signed short GetFromOwner() const
    {
        if ((flags & 1) == 0)
        {
            return 3;
        }
        return fromOwner;
    }

    signed short GetFromData() const
    {
        if ((flags & 1) == 0)
        {
            return 11;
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
    signed short GetFromOwner() const
    {
        if ((flags & 1) == 0)
        {
            return 3;
        }
        return fromOwner;
    }

    signed short GetFromData() const
    {
        if ((flags & 1) == 0)
        {
            return 11;
        }
        return fromData;
    }

    bool ReturnIn16thsOfTiles() const { return (flags >> 1) & 1; }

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
    signed char GetItemCategory() { return flags & 7; }
    bool GetUseNeigborIDsInventory() { return (flags >> 6) & 1; }

    bool GetFromInstanceID() { return (flags >> 7) & 1; }

    bool GetFromObjectID() { return (flags >> 5) & 1; }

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
    bool GetStartAtRelObj() const { return flags & 1; }
    bool GetPreferEmptyTiles() const { return (flags & 2) == 0; }
    bool GetEditableTilesOnly() const { return (flags >> 2) & 1; }
    bool GetOrientationInTemp0() const { return (flags >> 3) & 1; }
    bool GetPreferUnderRoof() const { return (flags >> 4) & 1; }

    unsigned char specialCondition;
    unsigned char relObjLocal;
    unsigned char flags;
};

class FollowSimsParam
{
public:
    bool GetAllowFailureTrees() const { return (flags & 1) == 0; }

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
    bool GetAllowFailureTrees() const { return ((flags >> 1) & 1) == 0; }

    bool GetAllowDifferentAlts() const { return (flags >> 2) & 1; }

    signed short oldTrapCount;
    signed char relLocation;
    signed char relDirection;
    signed short routeCountUNUSED;
    unsigned char flags;
};

class GotoRoutingSlotParam
{
public:
    bool GetAllowFailureTrees() const { return (flags & 1) == 0; }

    signed short paramValue;
    signed short paramType;
    unsigned char flags;
};

class GrabParam
{
public:
    bool IsInitialized() const { return flags < 2; }

    bool GetParentingPropBone() const { return flags & 1; }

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
    signed char GetDecParam() { return decAndSyncParam & 0xff; }
    signed char GetSyncObject() { return (decAndSyncParam >> 8) & 0xff; }
    int GetBackwards() const { return flags & 1; }
    bool GetUsesStackVarForAnimID() const { return (flags >> 1) & 1; }
    bool GetUseAlgorithmicSelection() const { return (flags >> 2) & 1; }
    bool GetUseIdleOverlays() const { return (flags >> 3) & 1; }
    bool GetLoopsStoredInLiteralField() const { return (flags >> 4) & 1; }

    unsigned char GetLiteralLoopCount() { return loops; }

    signed char GetBehavior() const { return behavior; }

    signed char GetAnimTableIndex() const { return (flags >> 5) & 0x7; }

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
    bool GetReturnImmediately() const { return flags & 1; }
    bool GetCleanupAll() const { return ((flags >> 1) & 1) == 0; }

    signed short who;
    unsigned char flags;
};

class ListenForInputParam
{
public:
    unsigned char GetListenerOwner() const { return listenerOwner; }
    signed short GetListenerData() const { return listenerData; }
    unsigned char GetSimOwner() const { return simOwner; }
    signed short GetSimData() const { return simData; }
    unsigned char GetInputIndex() const { return inputIndex; }
    bool GetFlagTurnOffThisEvent() const { return flags & 1; }
    bool GetFlagTurnOffAllEvents() const { return (flags >> 1) & 1; }
    ECTRL_CMD GetCommand()
    {
        switch (inputIndex)
        {
            case 1:
                return ECTRL_CMD_SELECT;
            case 2:
                return ECTRL_CMD_CANCEL;
            case 3:
                return ECTRL_CMD_NAVIGATE_UP;
            case 4:
                return ECTRL_CMD_NAVIGATE_DOWN;
            case 5:
                return ECTRL_CMD_NAVIGATE_LEFT;
            case 6:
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
    bool GetUseOwnerCombo() const { return flags & 1; }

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
    bool GetUseTempForMemID() const { return flags & 1; }
    bool GetUseNeighbors() const { return (flags >> 1) & 1; }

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
    unsigned char GetLocationOwner() const { return rhsOwner; }
    signed short GetLocationData() const { return rhsData; }
    bool GetUseSimFromTemp() const { return flags & 1; }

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
    kPassiveInfluenceAreaUnknown0 = 0,
    kPassiveInfluenceAreaUnknown1 = 1,
    kPassiveInfluenceAreaUnknown2 = 2,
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
    bool GetTriggerTreeFlag() const { return (flags >> 5) & 1; }

    bool GetLockoutObjectFlag() const { return (flags >> 6) & 1; }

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
    unsigned char GetLooped() const { return flags & 1; }
    bool GetUseStackObjAsSource() const { return (flags >> 1) & 1; }
    bool GetUseSoundInTemp0() const { return (flags >> 7) & 1; }

    signed short soundID;
    unsigned short sampleRate;
    unsigned char flags;
    signed char volume;
};

class PreloadObjectParam
{
public:
    bool GetUnload() const { return flags & 1; }

    int guid;
    signed short flags;
};

class PushActionParam
{
public:
    bool GetUseSpecialIcon() const { return flags & 1; }
    bool GetUseLocal() const { return (flags >> 1) & 1; }
    bool GetContinue() const { return (flags >> 2) & 1; }
    bool GetCarryNameOver() const { return (flags >> 3) & 1; }
    bool GetPushToHead() const { return (flags >> 4) & 1; }
    bool GetRunAsSub() const { return (flags >> 5) & 1; }
    bool GetUseTemp() const { return (flags >> 6) & 1; }

    unsigned char interactionIndex;
    unsigned char dataForInteractingObject;
    unsigned char priority;
    unsigned char flags;
    unsigned char stackLocalForIconObject;
};

struct Relationship2Param
{
    bool GetCreate() const { return !(flags2 & 1); }
    bool GetUseNeighbors() const { return (flags2 >> 1) & 1; }
    bool GetAssign() const { return (flags2 >> 2) & 1; }
    bool GetPetOwnership() const { return (flags2 >> 3) & 1; }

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
    bool GetCreate() const { return !(flags & 1); }
    bool GetUseNeighbors() const { return (flags >> 1) & 1; }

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
    unsigned char GetRoomEffect() const { return m_roomEffect; }

    bool GetFlagNotRoom() const { return m_flags & 1; }

    bool GetFlagUseTargetRoom() const { return (m_flags >> 1) & 1; }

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
    int GetIndex() const { return indexAndGroup & 0xff; }
    int GetGroup() const { return (indexAndGroup >> 8) & 0xff; }
    int GetType() const { return flagsAndType & 0xff; }
    bool GetShowWhenInactive() const { return (flagsAndType >> 8) & 1; }
    bool GetShowNotSign() const { return (flagsAndType >> 9) & 1; }
    bool GetReverse() const { return (flagsAndType >> 10) & 1; }
    bool GetDurationIsInLoops() const { return (flagsAndType >> 11) & 1; }
    bool GetOffsetByTemp0() const { return (flagsAndType >> 12) & 1; }
    bool GetBlinkOption() const { return (flagsAndType >> 13) & 1; }
    bool GetOverStackObject() const { return flags2 & 1; }

    signed short GetLocalNum() const { return (flags2 >> 1) & 0x3f0; }

    signed short flags2;
    signed short indexAndGroup;
    signed short duration;
    signed short flagsAndType;
};

class SetMotiveDeltaParam
{
public:
    bool GetClearAll() const { return flags & 1; }
    bool IsInfluence() const { return (flags & 6) != 0; }
    bool IsInfluenceOnMe() const { return (flags >> 1) & 1; }

    bool IsInfluenceOnStackObject() const { return (flags >> 2) & 1; }

    signed char GetFlagsInTypedMotiveIncFormat()
    {
        signed char retval = (flags & 0x78) / 8;
        return retval;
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
    int GetSearchType() const { return flags & 0xf; }
    int GetTargetOwner() const { return (flags & 0x80) ? targOwner : 10; }

    int GetTargetData() const { return (flags & 0x80) ? targData : 0; }

    bool GetSkipNonLeads() const { return (flags >> 6) & 1; }

    bool GetGuidFromTemps() const { return (flags >> 5) & 1; }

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

class SnapParam
{
public:
    bool GetOriginOnly() const { return flags & 1; }
    bool GetAskPersonToMove() const { return (flags >> 1) & 1; }
    bool GetUseFootprint() const { return (flags >> 2) & 1; }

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
    bool GetUseSampleFromTemps() const { return flags & 1; }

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
    enum Flag
    {
        kFlagEnableCancel = 1 << 0,
        kFlagGlobalDummyNames = 1 << 1,
        kFlagGlobalAnimTable = 1 << 2,
        kFlagRelativeAnim = 1 << 3,
        kFlagDummyOnStackObject = 1 << 4,
        kFlagReturnAfterStart = 1 << 5,
        kFlagTestCameraFree = 1 << 6,
        kFlagNoLetterBox = 1 << 7,
    };
    enum Flag01
    {
        kFlag01DisableCancel = 1 << 0,
        kFlag01InterpByTime = 1 << 1,
        kFlag01AllowRayInteractor = 1 << 2,
        kFlag01HeightFromTemp0 = 1 << 3,
        kFlag01MirroredToTemp1 = 1 << 4,
        kFlag01HoldAtEnd = 1 << 5,
    };

public:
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
    bool GetLogOnly() const { return flags & 1; }

    bool GetBreakAll() const { return (flags >> 1) & 1; }

    signed short checkData;
    signed short checkOwner;
    signed short flags;
};

class UserEventParam
{
public:
    unsigned char GetTurnOn() const { return flags & 1; }
    unsigned char GetLiveAction() const { return (flags >> 1) & 1; }
    bool GetShowIfObjectVisible() const { return (flags >> 2) & 1; }
    unsigned char GetJustCenter() const { return (flags >> 3) & 1; }
    bool GetTimoutUsesLocal() const { return (flags >> 5) & 1; }

    unsigned short timeout;
    unsigned char size;
    unsigned char zoom;
    unsigned char flags;
    unsigned char strIndex;
};

#endif
