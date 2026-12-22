#ifndef TARGET_GAME_SIMULATOR_CORE_TREESIM_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_TREESIM_ENUMS_H

enum NodeAction
{
    kNA_Continue = 0,
    kNA_TickFinished = 1,
    kNA_StopSim = 2
};

enum PrimState
{
    kPrimStateStart = 0,
    kPrimStateInProgress = 1
};

enum UserEventState
{
    kUserEventStateRun = 1,
    kUserEventStateDone = 2
};

enum CameraControlState
{
    kCameraControlStateStartAnim = 1,
    kCameraControlStateWaitForAnim = 2,
    kCameraControlStateWaitForTransition = 3
};

enum TreeError
{
    kTreeErrorNone = 0,
    kTreeErrorBadExpressionOperator = 1,
    kTreeErrorBadTemp = 2,
    kTreeErrorUnknown3 = 3,
    kTreeErrorRandomRangeZero = 4,
    kTreeErrorBadPrimitive = 5,
    kTreeErrorBadAttribute = 6,
    kTreeErrorBadDataField = 7,
    kTreeErrorBadParam = 8,
    kTreeErrorBadOwner = 9,
    kTreeErrorUnknown10 = 10,
    kTreeErrorUnknown12 = 12,
    kTreeErrorValueOutOfRange = 13,
    kTreeErrorBadStackObjIDField = 15,
    kTreeErrorNullVariable = 19,
    kTreeErrorUnknown20 = 20,
    kTreeErrorBadStackObject = 21,
    kTreeErrorBadInteraction = 22,
    kTreeErrorUnknown23 = 23,
    kTreeErrorBadInventoryCategory = 24,
    kTreeErrorBadMotive = 26,
    kTreeErrorBadSlot = 27,
    kTreeErrorNotAPerson = 28,
    kTreeErrorBadSearchType = 30,
    kTreeErrorUnknown31 = 31,
    kTreeErrorBadContainerSlot = 32,
    kTreeErrorBadPersonDataField = 33,
    kTreeErrorBadDefinitionField = 35,
    kTreeErrorBadSnapType = 36,
    kTreeErrorBadRoutingSlot = 37,
    kTreeErrorDivideByZero = 38,
    kTreeErrorBadLookTowardsType = 39,
    kTreeErrorBadRoom = 40,
    kTreeErrorBadRoomDataField = 41,
    kTreeErrorBadSimCall = 42,
    kTreeErrorNoTreeNames = 44,
    kTreeErrorBadNamedTree = 45,
    kTreeErrorBadPushPriority = 46,
    kTreeErrorBadConstant = 47,
    kTreeErrorBadSuitType = 48,
    kTreeErrorNoSuit = 49,
    kTreeErrorBadDynSprite = 50,
    kTreeErrorUnknown51 = 51,
    kTreeErrorBadLocal = 52,
    kTreeErrorNoRouteTarget = 53,
    kTreeErrorBadTutorialCommand = 54,
    kTreeErrorUnknown55 = 55,
    kTreeErrorBadNeighbor = 56,
    kTreeErrorUnknown58 = 58,
    kTreeErrorUnknown60 = 60,
    kTreeErrorNoRelativeObject = 61,
    kTreeErrorTreeBreak = 62,
    kTreeErrorBadGlobal = 63,
    kTreeErrorBadTypeAttribute = 64,
    kTreeErrorMissingAnimation = 66,
    kTreeErrorFireNotPreloaded = 68,
    kTreeErrorBadHUDRequest = 74,
    kTreeErrorContinuationWhileIdle = 75,
    kTreeErrorUnknown76 = 76,
    kTreeErrorIdleWhileActionExecuting = 81,
    kTreeErrorUnknown82 = 82,
    kTreeErrorUnknown86 = 86,
    kTreeErrorUnknown91 = 91,
    kTreeErrorNoPet = 92,
    kTreeErrorTokenNotFound = 93,
    kTreeErrorOutOfWorldBounds = 94,
    kTreeErrorBadDirection = 95,
    kTreeErrorNoWallBetweenTiles = 96,
    kTreeErrorUnknown97 = 97,
    kTreeErrorBadStringIndex = 98,
    kTreeErrorUnknown99 = 99,
    kTreeErrorNoListenForInputTree = 100,
    kTreeErrorNoSyncChannel = 101,
    kTreeErrorTooManySyncSamples = 102,
    kTreeErrorNoSyncSample = 103,
    kTreeErrorBadSyncChannel = 104,
    kTreeErrorSyncSampleNotLoaded = 105,
    kTreeErrorBadPlanNotification = 106,
    kTreeErrorNoPlanForToken = 107,
    kTreeErrorNoInventoryItem = 108,
    kTreeErrorBadUnlockType = 110,
    kTreeErrorBadClothingLocation = 111,
    kTreeErrorUnknown112 = 112,
    kTreeErrorUnknown1000 = 1000,
    kTreeErrorStackUnderflow = 1001,
    kTreeErrorBadTransition = 1100,
    kTreeErrorTooManyIterations = 1101,
    kTreeErrorUnknown1102 = 1102,
    kTreeErrorUnknown1103 = 1103
};

#endif
