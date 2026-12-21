#ifndef TARGET_GAME_SIMULATOR_CORE_WORLD_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_WORLD_ENUMS_H

enum FloorPattern
{
    kNoFloor = 0,
    kFloorFirstHardCoded = 1,
    kFloorLastHardCoded = 29,
    kOrigPlugInFloorPatternMin = 30,
    kOrigPlugInFloorPatternMax = 254,
    kDummyFloor = 255,
    kOrigFloorPatternCount = 255,
    kPlugInFloorPatternMin = 256,
    kPlugInFloorPatternMax = 0xFFFE,
    kFloorPatternInvalid = 0xFFFF,
    kFloorPatternCount = 0xFFFF
};

enum TileFlag
{
    kTileFlagBuildable = 1 << 0,
    kTileFlagRoomSeeded = 1 << 1,
    kTileFlagOutside = 1 << 2,
    kTileFlagHasRoof = 1 << 3,
    kTileFlagNotRoutable = 1 << 4,
    kTileFlagNotEditable = 1 << 5,
    kTileFlagSuppressNPCAdvertisement = 1 << 6,
    kTileFlagWater = 1 << 7
};

#endif
