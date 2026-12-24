#ifndef TARGET_GAME_SIMULATOR_CORE_TILEWALLS_H
#define TARGET_GAME_SIMULATOR_CORE_TILEWALLS_H

#include "target/game/eroom_enums.h"
#include "target/game/interactor/wallpainter_enums.h"
#include "target/game/simulator/core/ctilept_enums.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/simulator/core/world_enums.h"

class CTilePt;
class TileWallStorage;

class TileWalls
{
public:
    static const int kNumRotations = 4;

    static const size_t kNumPatterns = 8;

    static const int kNumDiagonalSelectors = 5;

    static const int kPlacementBits = 2;

    enum StyleIndex
    {
        kStyleIndexTopLeft = 0,
        kStyleIndexTopRight = 1,
        kStyleIndexBottomRight = 2,
        kStyleIndexBottomLeft = 3,
        kStyleIndexHorizDiag = 4,
        kStyleIndexVertDiag = 5
    };

    enum PatternIndex
    {
        kPatternIndexTopLeft = 0,
        kPatternIndexTopRight = 1,
        kPatternIndexBottomRight = 2,
        kPatternIndexBottomLeft = 3,
        kPatternIndexHorizDiagTop = 4,
        kPatternIndexHorizDiagBottom = 5,
        kPatternIndexVertDiagLeft = 6,
        kPatternIndexVertDiagRight = 7
    };

    enum SheerPlacement
    {
        kUpper = 1,
        kLower = 2,
        kBoth = 3
    };

public:
    TileWalls(TileWallsSegment inSegs);
    TileWalls(const TileWallStorage& in,
              bool inAboveLeftHasDiagonal,
              bool inAboveRightHasDiagonal,
              bool inBelowLeftHasDiagonal,
              bool inBelowRightHasDiagonal);
    static void GenerateRotationLookups();
    TileWalls::SheerPlacement GetPlacement(TileWallsSegment inSeg) const;
    TileWallsSegment SetPlacement(TileWalls::SheerPlacement inPlc, TileWallsSegment inSeg);
    void Rotate(int inRot);
    bool CanAdd(TileWallsSegment inSeg) const;
    static void GetAdjacentTile(TileWallsSegment inSeg, CTilePt* inOutTile);
    static TileWallsSegment GetOppositeSegment(TileWallsSegment inSeg);
    static TileWallsSegment DirToWallSeg(eCTilePtDir inDir);
    static TileWallsSegment GetWallBetween(eCTilePtDir inDir);
    static bool GetWallSegsBetweenTiles(CTilePt* tile1, CTilePt* tile2, TileWallsSegment& seg1, TileWallsSegment& seg2);
    static int SegmentToIndex(TileWallsSegment inSeg, DiagonalSideSelector inSel);
    static TileWallsSegment IndexToSegment(int index, DiagonalSideSelector* outSel);
    static bool IsSingleWall(TileWallsSegment inSeg);
    TileWalls();
    TileWalls(const TileWalls& in);
    ~TileWalls();

    TileWalls& operator=(const TileWalls& in);

    bool HasWall(TileWallsSegment inSeg) const;
    bool HasWall() const;
    bool HasWallNotFence(TileWallsSegment inSeg) const;
    bool HasFenceNotWall(TileWallsSegment inSeg) const;
    bool HasDiagonal() const;
    bool HasDiagonalNotFence() const;
    bool HasDiagonalFence() const;
    WallPattern GetPattern(TileWallsSegment inSeg, DiagonalSideSelector inSel) const;
    TileWallsSegment SetPattern(WallPattern inPattern, TileWallsSegment inSeg, DiagonalSideSelector inSel);
    WallStyle GetStyle(TileWallsSegment inSeg) const;
    TileWallsSegment SetStyle(WallStyle inStyle, TileWallsSegment inSeg);
    TileWallsSegment AddWall(TileWallsSegment inSeg);
    void RemoveWall(TileWallsSegment inSeg);
    void RemoveAllWalls();
    TileWallsSegment First() const;
    TileWallsSegment Next(TileWallsSegment inPrevious) const;
    FloorPattern GetFloorValue(DiagonalSideSelector inSel) const;
    FloorPattern SetFloorValue(FloorPattern inPat, DiagonalSideSelector inSel);
    void ConvertToWorldCoords();
    static TileWallsSegment RotateSegment(TileWallsSegment inSeg, int inRot);
    static DiagonalSideSelector RotateDiagonal(DiagonalSideSelector inSel, int inRot);

    static TileWallsSegment sRotateSegmentLookup[kNumRotations][1 << kNumTileWallsSegments];
    static DiagonalSideSelector sRotateDiagonalLookup[kNumRotations][kNumDiagonalSelectors];

private:
    TileWallsSegment mSegments;
    int mPlacement;
    unsigned short mStyles[kNumTileWallsSegments];
    unsigned short mPatterns[kNumPatterns];
    int mRotation;
    bool mBelowLeftHasDiagonal;
    bool mBelowRightHasDiagonal;
    bool mAboveLeftHasDiagonal;
    bool mAboveRightHasDiagonal;
};

#endif
