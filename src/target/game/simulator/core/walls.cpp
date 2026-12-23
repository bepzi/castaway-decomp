#include "tilewalls.h"
#include "ctilept.h"
#include "world.h"
#include "globs.h"
#include "wallstyles.h"
#include "tiles.h"
#include "target/game/simulator/core/walls.h"

bool SectWall(FTileRect* testRect, int inLevel)
{
    int left = testRect->left.whole >> kTileFracBits;
    int right = (testRect->right.whole - 1) >> kTileFracBits;
    int bottom = (testRect->bottom.whole - 1) >> kTileFracBits;

    int y;
    int x;
    TileWallsSegment seg;
    int wallPos;
    int side1;
    int side2;

    for (y = testRect->top.whole >> kTileFracBits; y <= bottom; y++)
    {
        for (x = left; x <= right; x++)
        {
            CTilePt cur(x, y, inLevel);
            TileWalls tw = GetFixedWorld()->GetWall(cur);
            TileWallsSegment end = kNoWalls;
            for (seg = tw.First(); seg != end; seg = tw.Next(seg))
            {
                if (IsDoorlikeStyle(tw.GetStyle(seg)))
                {
                    continue;
                }

                switch (seg)
                {
                    case kTopLeft:
                        wallPos = cur.GetX() << kTileFracBits;
                        side1 = testRect->left.whole;
                        side2 = testRect->right.whole;
                        break;
                    case kTopRight:
                        wallPos = cur.GetY() << kTileFracBits;
                        side1 = testRect->top.whole;
                        side2 = testRect->bottom.whole;
                        break;
                    case kHorizDiag:
                        wallPos = (cur.GetY() + cur.GetX() + 1) << kTileFracBits;
                        side1 = testRect->bottom.whole + testRect->right.whole;
                        side2 = testRect->top.whole + testRect->left.whole;
                        break;
                    case kVertDiag:
                        wallPos = (cur.GetY() - cur.GetX()) << kTileFracBits;
                        side1 = testRect->top.whole - testRect->right.whole;
                        side2 = testRect->bottom.whole - testRect->left.whole;
                        break;
                    default:
                        continue;
                }

                if ((side1 < wallPos && side2 > wallPos) || (side1 > wallPos && side2 < wallPos))
                {
                    return true;
                }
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
    {
        return true;
    }

    int rotation = ((kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1;
    if (rotation)
    {
        walls.Rotate(rotation);
    }

    bool corner = (walls.HasWall(kTopLeft) && walls.HasWall(kTopRight)) ||
                  (walls.HasWall(kTopLeft) && walls.HasWall(kBottomLeft)) ||
                  (walls.HasWall(kTopRight) && walls.HasWall(kBottomRight)) ||
                  (walls.HasWall(kBottomLeft) && walls.HasWall(kBottomRight));
    if ((wflags & kWallPlacementFlagRequireCorner) && !corner)
    {
        gPlacementError = kPlacementErrorRequiresCorner;
        return false;
    }

    if ((wflags & kWallPlacementFlagProhibitCorner) && corner)
    {
        gPlacementError = kPlacementErrorCannotBeInCorner;
        return false;
    }

    TileWallsSegment segs[kNumSides] = { kTopRight, kTopLeft, kBottomRight, kBottomLeft };
    bool requires[kNumSides] = { (wflags & kWallPlacementFlagRequireTopRight) != 0,
                                 (wflags & kWallPlacementFlagRequireTopLeft) != 0,
                                 (wflags & kWallPlacementFlagRequireBottomRight) != 0,
                                 (wflags & kWallPlacementFlagRequireBottomLeft) != 0 };
    bool prohibits[kNumSides] = { (wflags & kWallPlacementFlagProhibitTopRight) != 0,
                                  (wflags & kWallPlacementFlagProhibitTopLeft) != 0,
                                  (wflags & kWallPlacementFlagProhibitBottomRight) != 0,
                                  (wflags & kWallPlacementFlagProhibitBottomLeft) != 0 };

    CTilePt borderTiles[kNumSides];
    switch (objDir)
    {
        case kTileDirectionNorth:
            borderTiles[0] = pt + CTilePt(0, -1, 0);
            borderTiles[1] = pt + CTilePt(-1, 0, 0);
            borderTiles[2] = pt + CTilePt(1, 0, 0);
            borderTiles[3] = pt + CTilePt(0, 1, 0);
            break;
        case kTileDirectionEast:
            borderTiles[0] = pt + CTilePt(1, 0, 0);
            borderTiles[1] = pt + CTilePt(0, -1, 0);
            borderTiles[2] = pt + CTilePt(0, 1, 0);
            borderTiles[3] = pt + CTilePt(-1, 0, 0);
            break;
        case kTileDirectionSouth:
            borderTiles[0] = pt + CTilePt(0, 1, 0);
            borderTiles[1] = pt + CTilePt(1, 0, 0);
            borderTiles[2] = pt + CTilePt(-1, 0, 0);
            borderTiles[3] = pt + CTilePt(0, -1, 0);
            break;
        case kTileDirectionWest:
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

            if (!((wflags & kWallPlacementFlagAllowFence) && IsFenceStyle(style)) && !normal)
            {
                gPlacementError = kPlacementErrorWallSegmentUnavailable;
                return false;
            }
        }
    }

    return true;
}
