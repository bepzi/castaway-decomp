#ifndef TARGET_GAME_SIMULATOR_CORE_TILEWALLSTORAGE_H
#define TARGET_GAME_SIMULATOR_CORE_TILEWALLSTORAGE_H

#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/wallstyles.h"
#include <string.h>

class TileWallStorage
{
public:
    bool HasDiagonal() const
    {
        if (mSegments & (kHorizDiag | kVertDiag))
        {
            return true;
        }
        return false;
    }
    bool HasDiagonalFence() const
    {
        if ((mSegments & (kHorizDiag | kVertDiag)) && IsFenceStyle((WallStyle)mDiagonalStyle))
        {
            return true;
        }
        return false;
    }
    bool HasDiagonalNotFence() const
    {
        if ((mSegments & (kHorizDiag | kVertDiag)) && !IsFenceStyle((WallStyle)mDiagonalStyle))
        {
            return true;
        }
        return false;
    }
    bool HasWalls(TileWallsSegment inSeg) const { return (inSeg & mSegments) == inSeg; }
    TileWallStorage& Clear()
    {
        memset(this, 0, sizeof(TileWallStorage));
        return *this;
    }

    unsigned char mSegments;
    unsigned char mPlacement;
    unsigned char mTopLeftStyle;

    union
    {
        unsigned char mTopRightStyle;
        unsigned char mDiagonalStyle;
    };

    unsigned char mTopLeftPattern;
    unsigned char mTopRightPattern;

    union
    {
        unsigned char mBottomLeftPattern;
        unsigned char mDiagTopLeftPattern;
    };
    union
    {
        unsigned char mBottomRightPattern;
        unsigned char mDiagBottomRightPattern;
    };
};

#endif
