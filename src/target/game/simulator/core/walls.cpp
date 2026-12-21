#include "tilewalls.h"
#include "ctilept.h"
#include "world.h"
#include "globs.h"
#include "wallstyles.h"
#include "tiles.h"
#include "target/game/simulator/core/walls.h"

bool SectWall(FTileRect* testRect, int inLevel)
{
    int left = testRect->left.whole >> 4;
    int right = (testRect->right.whole - 1) >> 4;
    int bottom = (testRect->bottom.whole - 1) >> 4;
    int y;
    int x;
    TileWallsSegment seg;
    int wallPos;
    int side1;
    int side2;
    TileWallsSegment end = kNoWalls;
    for (y = testRect->top.whole >> 4; y <= bottom; y++)
    {
        for (x = left; x <= right; x++)
        {
            CTilePt cur(x, y, inLevel);
            TileWalls tw = GetFixedWorld()->GetWall(cur);
            for (seg = tw.First(); seg != end; seg = tw.Next(seg))
            {
                if (IsDoorlikeStyle(tw.GetStyle(seg)))
                    continue;
                switch (seg)
                {
                    case kTopLeft:
                        wallPos = cur.GetX() << 4;
                        side1 = testRect->left.whole;
                        side2 = testRect->right.whole;
                        break;
                    case kTopRight:
                        wallPos = cur.GetY() << 4;
                        side1 = testRect->top.whole;
                        side2 = testRect->bottom.whole;
                        break;
                    case kHorizDiag:
                        wallPos = (cur.GetY() + cur.GetX() + 1) << 4;
                        side1 = testRect->bottom.whole + testRect->right.whole;
                        side2 = testRect->top.whole + testRect->left.whole;
                        break;
                    case kVertDiag:
                        wallPos = (cur.GetY() - cur.GetX()) << 4;
                        side1 = testRect->top.whole - testRect->right.whole;
                        side2 = testRect->bottom.whole - testRect->left.whole;
                        break;
                    default:
                        continue;
                }
                if ((side1 < wallPos && side2 > wallPos) || (side1 > wallPos && side2 < wallPos))
                    return true;
            }
        }
    }
    return false;
}

bool CheckWallFlags(const FTilePt& location, int level, int objDir, int wflags)
{
    static const int kNumSides = 4;
    int x = location.x.Integer();
    int y = location.y.Integer();
    CTilePt pt(x, y, level);
    TileWalls walls = GetFixedWorld()->GetWall(pt);
    bool wallIsDiag = walls.HasDiagonal();
    if ((wflags & kWallPlacementFlagRequireDiagonal) && !wallIsDiag)
    {
        gPlacementError = kPlacementErrorRequiresDiagonalWall;
        return false;
    }
    if (!(wflags & kWallPlacementFlagAllowDiagonal) && wallIsDiag)
    {
        gPlacementError = kPlacementErrorWallInTheWay;
        return false;
    }
    if (wflags == 0)
        return true;
    if ((8 - objDir) >> 1 & 3)
        walls.Rotate((8 - objDir) >> 1 & 3);
    bool corner = (walls.HasWall(kTopLeft) && walls.HasWall(kTopRight)) ||
                  (walls.HasWall(kTopLeft) && walls.HasWall(kBottomLeft)) ||
                  (walls.HasWall(kTopRight) && walls.HasWall(kBottomRight)) ||
                  (walls.HasWall(kBottomLeft) && walls.HasWall(kBottomRight));
    if (wflags & kWallPlacementFlagRequireCorner)
    {
        if (!corner)
        {
            gPlacementError = kPlacementErrorRequiresCorner;
            return false;
        }
    }
    if (wflags & kWallPlacementFlagProhibitCorner)
    {
        if (corner)
        {
            gPlacementError = kPlacementErrorCannotBeInCorner;
            return false;
        }
    }
    TileWallsSegment segs[kNumSides] = { kTopRight, kTopLeft, kBottomRight, kBottomLeft };
    unsigned char requires[kNumSides] = { (wflags & kWallPlacementFlagRequireTopRight) != 0,
                                          (wflags & kWallPlacementFlagRequireTopLeft) != 0,
                                          (wflags & kWallPlacementFlagRequireBottomRight) != 0,
                                          (wflags & kWallPlacementFlagRequireBottomLeft) != 0 };
    unsigned char prohibits[kNumSides] = { (wflags & kWallPlacementFlagProhibitTopRight) != 0,
                                           (wflags & kWallPlacementFlagProhibitTopLeft) != 0,
                                           (wflags & kWallPlacementFlagProhibitBottomRight) != 0,
                                           (wflags & kWallPlacementFlagProhibitBottomLeft) != 0 };
    CTilePt borderTiles[kNumSides];
    switch (objDir)
    {
        case 0:
            borderTiles[0] = pt + CTilePt(0, -1, 0);
            borderTiles[1] = pt + CTilePt(-1, 0, 0);
            borderTiles[2] = pt + CTilePt(1, 0, 0);
            borderTiles[3] = pt + CTilePt(0, 1, 0);
            break;
        case 2:
            borderTiles[0] = pt + CTilePt(1, 0, 0);
            borderTiles[1] = pt + CTilePt(0, -1, 0);
            borderTiles[2] = pt + CTilePt(0, 1, 0);
            borderTiles[3] = pt + CTilePt(-1, 0, 0);
            break;
        case 4:
            borderTiles[0] = pt + CTilePt(0, 1, 0);
            borderTiles[1] = pt + CTilePt(1, 0, 0);
            borderTiles[2] = pt + CTilePt(-1, 0, 0);
            borderTiles[3] = pt + CTilePt(0, -1, 0);
            break;
        case 6:
            borderTiles[0] = pt + CTilePt(-1, 0, 0);
            borderTiles[1] = pt + CTilePt(0, 1, 0);
            borderTiles[2] = pt + CTilePt(0, -1, 0);
            borderTiles[3] = pt + CTilePt(1, 0, 0);
            break;
        default:
            borderTiles[0] = pt + CTilePt(0, 0, 0);
            borderTiles[1] = pt + CTilePt(0, 0, 0);
            borderTiles[2] = pt + CTilePt(0, 0, 0);
            borderTiles[3] = pt + CTilePt(0, 0, 0);
            break;
    }
    for (int i = 0; i < kNumSides; i++)
    {
        bool walled = walls.HasWall(segs[i]);
        bool normal = false;
        WallStyle style = kNoStyle;
        if (walled)
        {
            style = walls.GetStyle(segs[i]);
            normal = IsNormalStyle(style) || IsWindowStyle(style);
        }
        CTilePt borderPt = borderTiles[i];
        bool edgeOfLot = GetFixedWorld()->OutOfBounds(borderPt);
        if (prohibits[i] && (walled || edgeOfLot))
        {
            gPlacementError = kPlacementErrorWallInTheWay;
            return false;
        }
        if (requires[i])
        {
            if (!walled)
            {
                gPlacementError = kPlacementErrorRequiresWall;
                return false;
            }
            if (!((wflags & kWallPlacementFlagAllowFence) && IsFenceStyle(style)))
            {
                if (!normal)
                {
                    gPlacementError = kPlacementErrorWallSegmentUnavailable;
                    return false;
                }
            }
        }
    }
    return true;
}
