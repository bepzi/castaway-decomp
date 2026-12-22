#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECT_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECT_ENUMS_H

enum TreeReturnCode
{
    kTrueComplete = 1,
    kFalseComplete = 0,
    kEngaged = 2,
    kError = -1,
    kStackLoaded = 3,
    kGlobalEngaged = 4,
    kWatingForUpdate = 0xCAFEBEEF,
    kDead = 0xDEADBEEF
};

enum ObjectFlag
{
    kObjFlagBeingKilled = 1 << 0,
    kObjFlagNoPersonIntersection = 1 << 1,
    kObjFlagZeroExtent = 1 << 2,
    kObjFlagCanWalk = 1 << 3,
    kObjFlagAllowPersonIntersection = 1 << 4,
    kObjFlagOccupied = 1 << 5,
    kObjFlagNotified = 1 << 6,
    kObjFlagChairFacing = 1 << 8,
    kObjFlagBurning = 1 << 9,
    kObjFlagFireproof = 1 << 11,
    kObjFlagInFloor = 1 << 13,
    kObjFlagPlacedByPlayer = 1 << 14
};

enum ObjectFlag2
{
    kObjFlag2CanBurn = 1 << 5,
    kObjFlag2CanContributeLight = 1 << 10
};

enum PlacementFlag
{
    kPlacementFlagAllowOnFloor = 1 << 0,
    kPlacementFlagAllowOnGrass = 1 << 1,
    kPlacementFlagAllowOnWater = 1 << 2,
    kPlacementFlagWaterSurface = 1 << 7,
    kPlacementFlagAllowIntersectWall = 1 << 10,
    kPlacementFlagAllowInWater = 1 << 11,
    kPlacementFlagRequireWater = 1 << 12,
    kPlacementFlagAllowOnUnbuildable = 1 << 13
};

#endif
