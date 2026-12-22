#ifndef TARGET_GAME_SIMULATOR_CORE_EXPRESSIONPARAM_H
#define TARGET_GAME_SIMULATOR_CORE_EXPRESSIONPARAM_H

enum VariableOwner
{
    kOwnerMyAttribute = 0,
    kOwnerStackObjAttribute = 1,
    kOwnerMySemiAttribute = 2,
    kOwnerMyData = 3,
    kOwnerStackObjData = 4,
    kOwnerStackObjSemiAttribute = 5,
    kOwnerGlobal = 6,
    kOwnerLiteral = 7,
    kOwnerTemp = 8,
    kOwnerParam = 9,
    kOwnerStackObjID = 10,
    kOwnerTempByTemp = 11,
    kOwnerCheckTreeAdRange = 12,
    kOwnerStackObjTemp = 13,
    kOwnerMyMotive = 14,
    kOwnerStackObjMotive = 15,
    kOwnerStackObjSlot = 16,
    kOwnerStackObjMotiveByTemp = 17,
    kOwnerMyPersonData = 18,
    kOwnerStackObjPersonData = 19,
    kOwnerMySlot = 20,
    kOwnerStackObjDefinition = 21,
    kOwnerStackObjAttributeByParam = 22,
    kOwnerRoomByTemp0 = 23,
    kOwnerNeighborData = 24,
    kOwnerLocal = 25,
    kOwnerConstant = 26,
    kOwnerStackObjDynSpriteFlagsByTemp = 27,
    kOwnerCheckTreeAdPersonalityVar = 28,
    kOwnerCheckTreeAdMin = 29,
    kOwnerMyPersonDataByTemp = 30,
    kOwnerStackObjPersonDataByTemp = 31,
    kOwnerNeighborPersonData = 32,
    kOwnerJobData = 33,
    kOwnerNeighborhoodVar = 34,
    kOwnerStackObjHasFunction = 35,
    kOwnerMyTypeAttribute = 36,
    kOwnerStackObjTypeAttribute = 37,
    kOwnerNeighborDefinition = 38,
    kOwnerUnknown39 = 39,
    kOwnerLotVisited = 40,
    kOwnerTutorialUnlocked = 41,
    kOwnerIngredientByTemp0 = 42,
    kOwnerUnknown43 = 43,
    kOwnerUnknown44 = 44,
    kOwnerConstantByTemps = 45,
    kOwnerStackObjFamilyStat = 46,
    kOwnerStackObjQueuedInteraction = 47,
    kOwnerMyNewPersonData = 48,
    kOwnerMyNewPersonDataByTemp = 49,
    kOwnerStackObjNewPersonData = 50,
    kOwnerStackObjNewPersonDataByTemp = 51,
    kOwnerMyNeighborPersonData = 52,
    kOwnerMyNeighborPersonDataByTemp = 53,
    kOwnerStackObjNeighborPersonData = 54,
    kOwnerStackObjNeighborPersonDataByTemp = 55,
    kOwnerNeighborNewPersonData = 56,
    kOwnerNeighborNewPersonDataByTemp = 57,
    kOwnerUnknown58 = 58,
    kOwnerUnknown59 = 59,
    kOwnerUnknown60 = 60,
    kOwnerUnknown61 = 61,
    kOwnerUnknown62 = 62,
    kOwnerUnknown63 = 63,
    kOwnerMyStaticAttribute = 64,
    kOwnerStackObjStaticAttribute = 65,
    kOwnerInventoryTokenByTemp0 = 66,
    kOwnerPlanByTemp0 = 67,
    kOwnerLotTransitionByTemp0 = 68
};

enum RoomData
{
    kRoomDataAmbientLight = 0,
    kRoomDataIsOutside = 1,
    kRoomDataExists = 2,
    kRoomDataArea = 3,
    kRoomDataEnvironmentScore = 4
};

enum IngredientData
{
    kIngredientDataCost = 0,
    kIngredientDataFoodColor = 1,
    kIngredientDataHungerModifier = 2,
    kIngredientDataEnergyModifier = 3,
    kIngredientDataFunModifier = 4,
    kIngredientDataBladderModifier = 5,
    kIngredientDataUnlockLevel = 6
};

enum InventoryTokenData
{
    kTokenDataToolClass = 0,
    kTokenDataToolLevel = 1,
    kTokenDataHarvestHeight = 2,
    kTokenDataToolClassHarvest = 3,
    kTokenDataToolLevelHarvest = 4,
    kTokenDataReplenishRate = 5,
    kTokenDataUnknown6 = 6,
    kTokenDataFcsID = 7,
    kTokenDataFlagsLow = 8,
    kTokenDataFlagsHigh = 9,
    kTokenDataGuidLow = 10,
    kTokenDataGuidHigh = 11,
    kTokenDataInventoryIndex = 12,
    kTokenDataSeedSourceGuidLow = 13,
    kTokenDataSeedSourceGuidHigh = 14,
    kTokenDataHarvestTool = 15,
    kTokenDataEverCollected = 16
};

enum PlanData
{
    kPlanDataUnlocked = 0,
    kPlanDataType = 1,
    kPlanDataTokenID = 2,
    kPlanDataGuidLow = 3,
    kPlanDataGuidHigh = 4,
    kPlanDataPutItemInHand = 5,
    kPlanDataPutItemOnGround = 6,
    kPlanDataPutItemInInventory = 7,
    kPlanDataAddTokenToInventory = 8,
    kPlanDataConstructionMotion = 9,
    kPlanDataToolToken = 10,
    kPlanDataResourcePile = 11,
    kPlanDataToolUsed = 12,
    kPlanDataTimeToMake = 13,
    kPlanDataBuildMotive0 = 14,
    kPlanDataBuildMotiveDelta0 = 15,
    kPlanDataBuildMotiveMax0 = 16,
    kPlanDataBuildMotive1 = 17,
    kPlanDataBuildMotiveDelta1 = 18,
    kPlanDataBuildMotiveMax1 = 19,
    kPlanDataBuildMotive2 = 20,
    kPlanDataBuildMotiveDelta2 = 21,
    kPlanDataBuildMotiveMax2 = 22,
    kPlanDataSkillToImprove = 23,
    kPlanDataSkillBump = 24
};

enum LotTransitionData
{
    kLotTransitionDataIsOpen = 0,
    kLotTransitionDataIsOpenAndUnlocked = 1,
    kLotTransitionDataHasBeenUsed = 2
};

enum QueuedInteractionData
{
    kQueuedInteractionDataFirstStackObjID = 0,
    kQueuedInteractionDataFirstTreeTabEntryIndex = 1,
    kQueuedInteractionDataSecondStackObjID = 2,
    kQueuedInteractionDataSecondTreeTabEntryIndex = 3
};

enum ExpressionOperator
{
    kExprOpGreaterThan = 0,
    kExprOpLessThan = 1,
    kExprOpEqual = 2,
    kExprOpAdd = 3,
    kExprOpSubtract = 4,
    kExprOpAssign = 5,
    kExprOpMultiply = 6,
    kExprOpDivide = 7,
    kExprOpTestFlag = 8,
    kExprOpSetFlag = 9,
    kExprOpClearFlag = 10,
    kExprOpIncrementAndLessThan = 11,
    kExprOpModulo = 12,
    kExprOpAnd = 13,
    kExprOpGreaterEqual = 14,
    kExprOpLessEqual = 15,
    kExprOpNotEqual = 16,
    kExprOpDecrementAndGreaterThan = 17,
    kExprOpOr = 18
};

class ExpressionParam
{
public:
    signed short lhsData;
    signed short rhsData;
    signed char isSigned;
    signed char opType;
    signed char lhsOwner;
    signed char rhsOwner;
};

#endif
