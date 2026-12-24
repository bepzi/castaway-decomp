#include "target/game/simulator/core/tilewalls.h"
#include "common/base/core/e_debug.h"
#include "target/game/eroom_enums.h"
#include "target/game/interactor/wallpainter_enums.h"
#include "target/game/simulator/core/ctilept_enums.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/simulator/core/world_enums.h"

#include "target/game/simulator/core/tilewallstorage.h"
#include "target/game/simulator/core/ctilept.h"
#include <string.h>

TileWallsSegment TileWalls::sRotateSegmentLookup[kNumRotations][1 << kNumTileWallsSegments];
DiagonalSideSelector TileWalls::sRotateDiagonalLookup[kNumRotations][kNumDiagonalSelectors];

TileWalls::TileWalls(TileWallsSegment inSegs)
{
    mSegments = inSegs;
    mPlacement = 0;
    for (unsigned int i = 0; i < kNumTileWallsSegments; i++)
    {
        mStyles[i] = kNoStyle;
    }
    for (unsigned int j = 0; j < kNumPatterns; j++)
    {
        mPatterns[j] = 0;
    }

    mRotation = 0;
    mBelowLeftHasDiagonal = false;
    mBelowRightHasDiagonal = false;
    mAboveLeftHasDiagonal = false;
    mAboveRightHasDiagonal = false;
}

TileWalls::TileWalls(const TileWallStorage& in,
                     bool inAboveLeftHasDiagonal,
                     bool inAboveRightHasDiagonal,
                     bool inBelowLeftHasDiagonal,
                     bool inBelowRightHasDiagonal)
{
    mSegments = (TileWallsSegment)in.mSegments;
    mPlacement = in.mPlacement;
    mStyles[kStyleIndexTopLeft] = in.mTopLeftStyle;
    mStyles[kStyleIndexTopRight] = in.mTopRightStyle;
    mStyles[kStyleIndexHorizDiag] = in.mDiagonalStyle;
    mStyles[kStyleIndexVertDiag] = in.mDiagonalStyle;

    mPatterns[kPatternIndexTopLeft] = in.mTopLeftPattern;
    mPatterns[kPatternIndexTopRight] = in.mTopRightPattern;
    mPatterns[kPatternIndexBottomRight] = in.mBottomRightPattern;
    mPatterns[kPatternIndexBottomLeft] = in.mBottomLeftPattern;

    if (mSegments & kHorizDiag)
    {
        mPatterns[kPatternIndexHorizDiagTop] = in.mDiagTopLeftPattern;
        mPatterns[kPatternIndexHorizDiagBottom] = in.mDiagBottomRightPattern;
    }
    else
    {
        mPatterns[kPatternIndexHorizDiagTop] = mPatterns[kPatternIndexHorizDiagBottom] = 0;
    }

    if (mSegments & kVertDiag)
    {
        mPatterns[kPatternIndexVertDiagLeft] = in.mDiagTopLeftPattern;
        mPatterns[kPatternIndexVertDiagRight] = in.mDiagBottomRightPattern;
    }
    else
    {
        mPatterns[kPatternIndexVertDiagLeft] = mPatterns[kPatternIndexVertDiagRight] = 0;
    }

    mRotation = 0;
    mAboveLeftHasDiagonal = inAboveLeftHasDiagonal;
    mAboveRightHasDiagonal = inAboveRightHasDiagonal;
    mBelowLeftHasDiagonal = inBelowLeftHasDiagonal;
    mBelowRightHasDiagonal = inBelowRightHasDiagonal;
}

void TileWalls::GenerateRotationLookups()
{
    int rot;
    int s;
    TileWallsSegment seg;
    for (rot = 0; rot < kNumRotations; rot++)
    {
        memset(sRotateSegmentLookup[rot], 0, sizeof(sRotateSegmentLookup[rot]));
        for (s = 0; s < kNumTileWallsSegments; s++)
        {
            seg = (TileWallsSegment)(1 << s);
            if (seg == kVertDiag)
            {
                if (rot & 1)
                {
                    sRotateSegmentLookup[rot][seg] = kHorizDiag;
                }
                else
                {
                    sRotateSegmentLookup[rot][seg] = seg;
                }
            }
            else if (seg == kHorizDiag)
            {
                if (rot & 1)
                {
                    sRotateSegmentLookup[rot][seg] = kVertDiag;
                }
                else
                {
                    sRotateSegmentLookup[rot][seg] = seg;
                }
            }
            else
            {
                unsigned int temp = seg;
                for (int i = 0; i < rot; i++)
                {
                    temp <<= 1;
                    if (temp > kBottomLeft)
                    {
                        temp = kTopLeft;
                    }
                }

                sRotateSegmentLookup[rot][seg] = (TileWallsSegment)temp;
            }
        }

        for (int iseg = 1; iseg < 1 << kNumTileWallsSegments; iseg++)
        {
            if (sRotateSegmentLookup[rot][iseg] != kNoWalls)
            {
                continue;
            }

            for (s = 0; s < kNumTileWallsSegments; s++)
            {
                seg = (TileWallsSegment)(1 << s);
                if (iseg & seg)
                {
                    sRotateSegmentLookup[rot][iseg] =
                        (TileWallsSegment)(sRotateSegmentLookup[rot][iseg] | sRotateSegmentLookup[rot][seg]);
                }
            }
        }

        memset(sRotateDiagonalLookup[rot], 0, sizeof(sRotateDiagonalLookup[rot]));
        for (s = kLeft; s <= kBottom; s++)
        {
            int temp = s + rot;
            if (temp > kBottom)
            {
                temp -= kBottom;
            }
            sRotateDiagonalLookup[rot][s] = (DiagonalSideSelector)temp;
        }
    }
}

TileWalls::SheerPlacement TileWalls::GetPlacement(TileWallsSegment inSeg) const
{
    E_ASSERT(HasWall(inSeg));
    E_ASSERT(IsSingleWall(inSeg));
    int index = SegmentToIndex(inSeg, kNotSpecified);
    if (index > kStyleIndexBottomLeft)
    {
        return kBoth;
    }

    index *= kPlacementBits;
    return (SheerPlacement)((mPlacement & (kBoth << index)) >> index);
}

TileWallsSegment TileWalls::SetPlacement(TileWalls::SheerPlacement inPlc, TileWallsSegment inSeg)
{
    E_ASSERT(HasWall(inSeg));
    E_ASSERT(IsSingleWall(inSeg));
    int index = SegmentToIndex(inSeg, kNotSpecified);
    if (index < kStyleIndexHorizDiag)
    {
        mPlacement = (mPlacement & ~(kBoth << (index * kPlacementBits))) | (inPlc << (index * kPlacementBits));
    }
    return inSeg;
}

void TileWalls::Rotate(int inRot)
{
    TileWalls viewRep(*this);
    viewRep.mRotation = (viewRep.mRotation + inRot) & (kNumRotations - 1);
    viewRep.RemoveAllWalls();

    for (TileWallsSegment ourSegs = First(); ourSegs != kNoWalls; ourSegs = Next(ourSegs))
    {
        TileWallsSegment viewSegs = RotateSegment(ourSegs, inRot);
        viewRep.AddWall(viewSegs);
        viewRep.SetStyle(GetStyle(ourSegs), viewSegs);

        if (ourSegs == kVertDiag)
        {
            viewRep.SetPattern(GetPattern(ourSegs, kLeft), viewSegs, RotateDiagonal(kLeft, inRot));
            viewRep.SetPattern(GetPattern(ourSegs, kRight), viewSegs, RotateDiagonal(kRight, inRot));
            viewRep.SetFloorValue(GetFloorValue(kRight), RotateDiagonal(kRight, inRot));
            viewRep.SetFloorValue(GetFloorValue(kLeft), RotateDiagonal(kLeft, inRot));
        }
        else if (ourSegs == kHorizDiag)
        {
            viewRep.SetPattern(GetPattern(ourSegs, kTop), viewSegs, RotateDiagonal(kTop, inRot));
            viewRep.SetPattern(GetPattern(ourSegs, kBottom), viewSegs, RotateDiagonal(kBottom, inRot));
            viewRep.SetFloorValue(GetFloorValue(kTop), RotateDiagonal(kTop, inRot));
            viewRep.SetFloorValue(GetFloorValue(kBottom), RotateDiagonal(kBottom, inRot));
        }
        else
        {
            viewRep.SetPattern(GetPattern(ourSegs, kNotSpecified), viewSegs, kNotSpecified);
        }
        viewRep.SetPlacement(GetPlacement(ourSegs), viewSegs);
    }

    *this = viewRep;
}

bool TileWalls::CanAdd(TileWallsSegment inSeg) const
{
    E_ASSERT(IsSingleWall(inSeg));
    TileWallsSegment total = (TileWallsSegment)(inSeg | mSegments);
    if (((total & kHorizDiag) && total != kHorizDiag) || ((total & kVertDiag) && total != kVertDiag))
    {
        return false;
    }

    if (mBelowLeftHasDiagonal || mBelowRightHasDiagonal || mAboveLeftHasDiagonal || mAboveRightHasDiagonal)
    {
        int effective_rotation = 0;
        if (mRotation != 0)
        {
            effective_rotation = kNumRotations - mRotation;
        }
        TileWallsSegment rotSeg = effective_rotation ? RotateSegment(inSeg, effective_rotation) : inSeg;
        switch (rotSeg)
        {
            case kBottomLeft:
                return !mBelowLeftHasDiagonal;
                break;
            case kBottomRight:
                return !mBelowRightHasDiagonal;
                break;
            case kTopLeft:
                return !mAboveLeftHasDiagonal;
                break;
            case kTopRight:
                return !mAboveRightHasDiagonal;
                break;
        }
    }

    return true;
}

void TileWalls::GetAdjacentTile(TileWallsSegment inSeg, CTilePt* inOutTile)
{
    switch (inSeg)
    {
        case kTopLeft:
            *inOutTile += CTilePt(kNW, 0);
            break;
        case kTopRight:
            *inOutTile += CTilePt(kNE, 0);
            break;
        case kBottomRight:
            *inOutTile += CTilePt(kSE, 0);
            break;
        case kBottomLeft:
            *inOutTile += CTilePt(kSW, 0);
            break;
        case kHorizDiag:
        case kVertDiag:
            break;
    }
}

TileWallsSegment TileWalls::GetOppositeSegment(TileWallsSegment inSeg)
{
    switch (inSeg)
    {
        case kTopLeft:
            return kBottomRight;
        case kTopRight:
            return kBottomLeft;
        case kBottomRight:
            return kTopLeft;
        case kBottomLeft:
            return kTopRight;
        case kHorizDiag:
        case kVertDiag:
            return inSeg;
    }

    return kNoWalls;
}

TileWallsSegment TileWalls::DirToWallSeg(eCTilePtDir inDir)
{
    switch (inDir)
    {
        case kNE:
        case kSW:
            return kTopLeft;
        case kNW:
        case kSE:
            return kTopRight;
        case kN:
        case kS:
            return kVertDiag;
        case kE:
        case kW:
            return kHorizDiag;
    }

    return kTopLeft;
}

TileWallsSegment TileWalls::GetWallBetween(eCTilePtDir inDir)
{
    switch (inDir)
    {
        case kNE:
            return kTopRight;
        case kSW:
            return kBottomLeft;
        case kNW:
            return kTopLeft;
        case kSE:
            return kBottomRight;
        case kN:
        case kS:
            return kHorizDiag;
        case kE:
        case kW:
            return kVertDiag;
    }

    return kNoWalls;
}

bool TileWalls::GetWallSegsBetweenTiles(CTilePt* tile1, CTilePt* tile2, TileWallsSegment& seg1, TileWallsSegment& seg2)
{
    seg1 = kNoWalls;
    seg2 = kNoWalls;
    if (tile1 == NULL || tile2 == NULL)
    {
        return false;
    }

    CTilePt tile(*tile1);
    tile -= *tile2;
    int i;
    for (i = 0; i < kNone; i++)
    {
        if (tile == CTilePt::sDirections[i])
        {
            break;
        }
    }

    if (i == kNone)
    {
        return false;
    }

    switch (i)
    {
        case kSE:
            seg1 = kTopLeft;
            seg2 = kBottomRight;
            break;
        case kSW:
            seg1 = kTopRight;
            seg2 = kBottomLeft;
            break;
        case kNW:
            seg1 = kBottomRight;
            seg2 = kTopLeft;
            break;
        case kNE:
            seg1 = kBottomLeft;
            seg2 = kTopRight;
            break;
        default:
            E_ASSERT(false);
            return false;
    }

    return true;
}

int TileWalls::SegmentToIndex(TileWallsSegment inSeg, DiagonalSideSelector inSel)
{
    int index = 0;
    int seg = inSeg;
    int allBits = kAllWalls;
    while (!(seg & kTopLeft) && allBits != 0)
    {
        seg >>= 1;
        index++;
        allBits >>= 1;
    }

    switch (inSel)
    {
        case kNotSpecified:
        case kTop:
            break;
        case kBottom:
            index += 1;
            break;
        case kLeft:
            index += 1;
            break;
        case kRight:
            index += 2;
            break;
    }

    return index;
}

TileWallsSegment TileWalls::IndexToSegment(int index, DiagonalSideSelector* outSel)
{
    int segs = 1 << index;
    if (outSel)
    {
        *outSel = kNotSpecified;
    }

    if (outSel == NULL || segs < kHorizDiag)
    {
        return (TileWallsSegment)segs;
    }

    if (segs == kHorizDiag)
    {
        *outSel = kTop;
    }
    else if (segs == kVertDiag)
    {
        segs = kHorizDiag;
        *outSel = kBottom;
    }
    else if (segs == 1 << kPatternIndexVertDiagLeft)
    {
        segs = kVertDiag;
        *outSel = kLeft;
    }
    else if (segs == 1 << kPatternIndexVertDiagRight)
    {
        segs = kVertDiag;
        *outSel = kRight;
    }
    return (TileWallsSegment)segs;
}

bool TileWalls::IsSingleWall(TileWallsSegment inSeg)
{
    unsigned int segs = inSeg;
    int bitCount = 0;
    while (segs != 0)
    {
        bitCount++;
        segs &= segs - 1;
    }
    return bitCount == 1 && inSeg <= kVertDiag;
}

TileWalls::TileWalls() { memset(this, 0, sizeof(TileWalls)); }

TileWalls::TileWalls(const TileWalls& in) { memcpy(this, &in, sizeof(TileWalls)); }

TileWalls::~TileWalls() {}

TileWalls& TileWalls::operator=(const TileWalls& in)
{
    memcpy(this, &in, sizeof(TileWalls));
    return *this;
}

bool TileWalls::HasWall(TileWallsSegment inSeg) const { return (mSegments & inSeg) == inSeg; }

bool TileWalls::HasWall() const { return mSegments != kNoWalls; }

bool TileWalls::HasWallNotFence(TileWallsSegment inSeg) const
{
    if ((mSegments & inSeg) == inSeg)
    {
        return !IsFenceStyle(GetStyle(inSeg));
    }
    return false;
}

bool TileWalls::HasFenceNotWall(TileWallsSegment inSeg) const
{
    if ((mSegments & inSeg) == inSeg)
    {
        return IsFenceStyle(GetStyle(inSeg));
    }
    return false;
}

bool TileWalls::HasDiagonal() const { return (mSegments & (kHorizDiag | kVertDiag)) != 0; }

bool TileWalls::HasDiagonalNotFence() const
{
    if (((mSegments & kHorizDiag) && !IsFenceStyle(GetStyle(kHorizDiag))) ||
        ((mSegments & kVertDiag) && !IsFenceStyle(GetStyle(kVertDiag))))
    {
        return true;
    }
    return false;
}

bool TileWalls::HasDiagonalFence() const
{
    if (((mSegments & kHorizDiag) && IsFenceStyle(GetStyle(kHorizDiag))) ||
        ((mSegments & kVertDiag) && IsFenceStyle(GetStyle(kVertDiag))))
    {
        return true;
    }
    return false;
}

WallPattern TileWalls::GetPattern(TileWallsSegment inSeg, DiagonalSideSelector inSel) const
{
    E_ASSERT(IsSingleWall(inSeg));
    E_ASSERT(HasWall(inSeg));
    if (inSeg == kHorizDiag && inSel == kNotSpecified)
    {
        inSel = kBottom;
    }
    else if (inSeg == kVertDiag && inSel == kNotSpecified)
    {
        inSel = kLeft;
    }
    return (WallPattern)mPatterns[SegmentToIndex(inSeg, inSel)];
}

TileWallsSegment TileWalls::SetPattern(WallPattern inPattern, TileWallsSegment inSeg, DiagonalSideSelector inSel)
{
    DiagonalSideSelector outSel;
    E_ASSERT(inSeg == kAllWalls || HasWall(inSeg));

    if (inSeg == kHorizDiag && inSel == kNotSpecified)
    {
        inSel = kBottom;
    }
    else if (inSeg == kVertDiag && inSel == kNotSpecified)
    {
        inSel = kLeft;
    }

    for (unsigned int i = 0; i < kNumPatterns; i++)
    {
        if ((IndexToSegment(i, &outSel) & inSeg) && outSel == inSel)
        {
            mPatterns[i] = inPattern;
        }
    }

    return inSeg;
}

WallStyle TileWalls::GetStyle(TileWallsSegment inSeg) const
{
    E_ASSERT(IsSingleWall(inSeg));
    E_ASSERT(HasWall(inSeg));
    return (WallStyle)mStyles[SegmentToIndex(inSeg, kNotSpecified)];
}

TileWallsSegment TileWalls::SetStyle(WallStyle inStyle, TileWallsSegment inSeg)
{
    E_ASSERT(inSeg == kAllWalls || HasWall(inSeg));
    for (unsigned int i = 0; i < kNumTileWallsSegments; i++)
    {
        if (IndexToSegment(i, NULL) & inSeg)
        {
            mStyles[i] = inStyle;
        }
    }

    return inSeg;
}

TileWallsSegment TileWalls::AddWall(TileWallsSegment inSeg)
{
    E_ASSERT(IsSingleWall(inSeg));
    E_ASSERT(CanAdd(inSeg));
    mSegments = (TileWallsSegment)(mSegments | inSeg);
    if (inSeg == kHorizDiag || inSeg == kVertDiag)
    {
        mStyles[kStyleIndexTopLeft] = 0;
        mPatterns[kPatternIndexTopLeft] = 0;
    }
    return inSeg;
}

void TileWalls::RemoveWall(TileWallsSegment inSeg)
{
    E_ASSERT(IsSingleWall(inSeg));
    E_ASSERT(HasWall(inSeg));
    mSegments = (TileWallsSegment)(mSegments & ~inSeg);
}

void TileWalls::RemoveAllWalls() { mSegments = kNoWalls; }

TileWallsSegment TileWalls::First() const
{
    if (mSegments != kNoWalls)
    {
        unsigned int out = kTopLeft;
        while (!HasWall((TileWallsSegment)out))
        {
            out <<= 1;
        }
        E_ASSERT(IsSingleWall((TileWallsSegment)out));
        return (TileWallsSegment)out;
    }

    return kNoWalls;
}

TileWallsSegment TileWalls::Next(TileWallsSegment inPrevious) const
{
    E_ASSERT(IsSingleWall(inPrevious));
    int out = inPrevious;
    do
    {
        out <<= 1;
    } while (!HasWall((TileWallsSegment)out) && out < kVertDiag);
    // POTENTIAL RETAIL BUG: skips kVertDiag
    if (out >= kVertDiag)
    {
        return kNoWalls;
    }

    return (TileWallsSegment)out;
}

FloorPattern TileWalls::GetFloorValue(DiagonalSideSelector inSel) const
{
    if (inSel == kLeft || inSel == kTop)
    {
        return (FloorPattern)mStyles[kStyleIndexTopLeft];
    }
    return (FloorPattern)mPatterns[kPatternIndexTopLeft];
}

FloorPattern TileWalls::SetFloorValue(FloorPattern inPat, DiagonalSideSelector inSel)
{
    FloorPattern pat;
    if (inSel == kLeft || inSel == kTop)
    {
        pat = (FloorPattern)mStyles[kStyleIndexTopLeft];
        mStyles[kStyleIndexTopLeft] = inPat;
    }
    else
    {
        pat = (FloorPattern)mPatterns[kPatternIndexTopLeft];
        mPatterns[kPatternIndexTopLeft] = inPat;
    }
    return pat;
}

void TileWalls::ConvertToWorldCoords()
{
    if (mRotation != 0)
    {
        Rotate(kNumRotations - mRotation);
    }
}

TileWallsSegment TileWalls::RotateSegment(TileWallsSegment inSeg, int inRot)
{ return sRotateSegmentLookup[inRot][inSeg]; }

DiagonalSideSelector TileWalls::RotateDiagonal(DiagonalSideSelector inSel, int inRot)
{ return sRotateDiagonalLookup[inRot][inSel]; }
