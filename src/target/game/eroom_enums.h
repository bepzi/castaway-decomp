#ifndef TARGET_GAME_EROOM_ENUMS_H
#define TARGET_GAME_EROOM_ENUMS_H

enum WallTypes
{
    NO_EXTENSION_AND_NO_CAP = 0,
    BOTH_EXTENSION_AND_NO_CAP = 1,
    RIGHT_EXTENSION_AND_NO_CAP = 2,
    LEFT_EXTENSION_AND_NO_CAP = 3,
    NO_EXTENSION_RIGHT_CAP = 4,
    NO_EXTENSION_LEFT_CAP = 5,
    NO_EXTENSION_DOUBLE_CAP = 6,
    RIGHT_EXTENSION_AND_CAP = 7,
    LEFT_EXTENSION_AND_CAP = 8,

    NUM_WALL_VARIANTS
};

enum DiagonalSideSelector
{
    kNotSpecified = 0,
    kLeft = 1,
    kTop = 2,
    kRight = 3,
    kBottom = 4
};

enum TileWallsSegment
{
    kNoWalls = 0,
    kTopLeft = 1 << 0,
    kTopRight = 1 << 1,
    kBottomRight = 1 << 2,
    kBottomLeft = 1 << 3,
    kHorizDiag = 1 << 4,
    kVertDiag = 1 << 5,
    kAllWalls = 255
};

static const int kNumTileWallsSegments = 6;

#endif
