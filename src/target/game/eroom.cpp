#include <stddef.h>
#include "common/base/core/e_debug.h"
#include "target/game/eroom.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/ewallutil.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_redblacktree.h"
#include "target/game/eroom_enums.h"
#include "common/base/e_standard_heap.h"
#include <string.h>
#include "target/game/level/e_istaticsubmodel.h"
#include "target/game/level/e_lightgrid.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/utility/e_misc.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"

static const int kMaxWalls = 500;
static const int kMaxWallTiles = 1000;
static const int kMaxFences = 200;

static const float kMaxDistToCam = 10000.0f;
static const float kOcclusionFadeBeginDist = 300.0f;
static const float kOcclusionFadeEndDist = 200.0f;
static const float kShadowLightSlope = 0.4f;

static const float kDiagWallNormal = -0.707106781f;
static const float kHalfTileSize = 0.5f;
static const float kWallCenterDist = 0.45f;
static const float kWallEndDist = 0.55f;
static const float kWallHalfThickness = 0.05f;

static const float kDebugWallBottom = 3.5f;
static const float kDebugWallTop = 6.5f;
static const float kPreviewWallHeight = 3.0f;
static const float kPreviewWallOffset = 0.04f;

static const unsigned int kVertexColorFull = 0x80;
static const unsigned int kDebugWallAlpha = 0x44;
static const int kVertexNormalOne = 0x7F;

static const int kNumStandardWallDirections = 4;

static const int kHorizDiagSegIndex = 4;
static const int kVertDiagSegIndex = 5;

struct ProcStandardWallsInfo
{
    TNodeList<ERoomWall*>* pSegWallList;
    TileWallsSegment seg;
};

unsigned int ERoomWall::m_tileCount = 0;
unsigned int ERoomWall::m_wallCount = 0;
WallFadeParms* ERoom::s_wallFadeParms = &ERoom::s_wallFadeParmsDC;
WallFadeParms ERoom::s_wallFadeParmsDC("DC Wall Fade Tunning", -0.75f, 0.15f, false);
WallFadeParms ERoom::s_wallFadeParmsClassic("Classic Wall Fade Tunning", -1.71f, 1.5f, false);

WallTypes EIWallPart::GetWallType(WallEndCapFlags capFlags)
{
    if (capFlags == 0)
    {
        return NO_EXTENSION_AND_NO_CAP;
    }

    switch (capFlags)
    {
        case WALL_END_CAP_FLAG_RIGHT_EXTENSION | WALL_END_CAP_FLAG_LEFT_EXTENSION:
            return BOTH_EXTENSION_AND_NO_CAP;
        case WALL_END_CAP_FLAG_RIGHT_EXTENSION | WALL_END_CAP_FLAG_LEFT_CAP:
            return RIGHT_EXTENSION_AND_CAP;
        case WALL_END_CAP_FLAG_LEFT_EXTENSION | WALL_END_CAP_FLAG_RIGHT_CAP:
            return LEFT_EXTENSION_AND_CAP;
        case WALL_END_CAP_FLAG_RIGHT_EXTENSION:
            return RIGHT_EXTENSION_AND_NO_CAP;
        case WALL_END_CAP_FLAG_LEFT_EXTENSION:
            return LEFT_EXTENSION_AND_NO_CAP;
        case WALL_END_CAP_FLAG_RIGHT_CAP | WALL_END_CAP_FLAG_LEFT_CAP:
            return NO_EXTENSION_DOUBLE_CAP;
        case WALL_END_CAP_FLAG_RIGHT_CAP:
            return NO_EXTENSION_RIGHT_CAP;
        case WALL_END_CAP_FLAG_LEFT_CAP:
            return NO_EXTENSION_LEFT_CAP;
    }

    return NO_EXTENSION_AND_NO_CAP;
}

bool EIWallPart::IsOpaque()
{
    if (GetInstAlpha() < 1.0f || m_mode[GetContext()] == kFade || m_mode[GetContext()] == kDown)
    {
        return false;
    }
    return true;
}

WallTypes _kBottomLeftWallsEndCapTest(const CTilePt& point,
                                      const TileWalls& thisTile,
                                      TileWallsSegment,
                                      DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt swPt = point + CTilePt::sDirections[kSW];
    TileWalls swTile = world.GetWall(swPt);
    CTilePt sPt = point + CTilePt::sDirections[kS];
    TileWalls sTile = world.GetWall(sPt);
    CTilePt wPt = point + CTilePt::sDirections[kW];
    TileWalls wTile = world.GetWall(wPt);
    CTilePt sePt = point + CTilePt::sDirections[kSE];
    TileWalls seTile = world.GetWall(sePt);
    CTilePt nwPt = point + CTilePt::sDirections[kNW];
    TileWalls nwTile = world.GetWall(nwPt);

    bool exposed = !(thisTile.HasWallNotFence(kBottomRight) || sTile.HasWallNotFence(kVertDiag) ||
                     seTile.HasWallNotFence(kHorizDiag) || seTile.HasWallNotFence(kBottomLeft));
    if (exposed)
    {
        if (swTile.HasWallNotFence(kBottomRight))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    exposed = !(thisTile.HasWallNotFence(kTopLeft) || nwTile.HasWallNotFence(kVertDiag) ||
                wTile.HasWallNotFence(kHorizDiag) || nwTile.HasWallNotFence(kBottomLeft));
    if (exposed)
    {
        if (swTile.HasWallNotFence(kTopLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kTopRightWallsEndCapTest(const CTilePt& point,
                                    const TileWalls& thisTile,
                                    TileWallsSegment,
                                    DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt nePt = point + CTilePt::sDirections[kNE];
    TileWalls neTile = world.GetWall(nePt);
    CTilePt nghPt = point + CTilePt::sDirections[kSE];
    TileWalls nghTile = world.GetWall(nghPt);
    CTilePt nPt = point + CTilePt::sDirections[kN];
    TileWalls nTile = world.GetWall(nPt);
    CTilePt ePt = point + CTilePt::sDirections[kE];
    TileWalls eTile = world.GetWall(ePt);

    bool exposed = !(thisTile.HasWallNotFence(kBottomRight) || nghTile.HasWallNotFence(kVertDiag) ||
                     eTile.HasWallNotFence(kHorizDiag) || nghTile.HasWallNotFence(kTopRight));
    if (exposed)
    {
        if (neTile.HasWallNotFence(kBottomRight))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kNW];
    nghTile = world.GetWall(nghPt);
    exposed = !(thisTile.HasWallNotFence(kTopLeft) || nTile.HasWallNotFence(kVertDiag) ||
                nghTile.HasWallNotFence(kHorizDiag) || nghTile.HasWallNotFence(kTopRight));
    if (exposed)
    {
        if (neTile.HasWallNotFence(kTopLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kBottomRightWallsEndCapTest(const CTilePt& point,
                                       const TileWalls& thisTile,
                                       TileWallsSegment,
                                       DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt sePt = point + CTilePt::sDirections[kSE];
    TileWalls seTile = world.GetWall(sePt);
    CTilePt nghPt = point + CTilePt::sDirections[kNE];
    TileWalls nghTile = world.GetWall(nghPt);
    CTilePt sPt = point + CTilePt::sDirections[kS];
    TileWalls sTile = world.GetWall(sPt);
    CTilePt ePt = point + CTilePt::sDirections[kE];
    TileWalls eTile = world.GetWall(ePt);

    bool exposed = !(thisTile.HasWallNotFence(kTopRight) || nghTile.HasWallNotFence(kVertDiag) ||
                     eTile.HasWallNotFence(kHorizDiag) || nghTile.HasWallNotFence(kBottomRight));
    if (exposed)
    {
        if (seTile.HasWallNotFence(kTopRight))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kSW];
    nghTile = world.GetWall(nghPt);
    exposed = !(thisTile.HasWallNotFence(kBottomLeft) || sTile.HasWallNotFence(kVertDiag) ||
                nghTile.HasWallNotFence(kHorizDiag) || nghTile.HasWallNotFence(kBottomRight));
    if (exposed)
    {
        if (seTile.HasWallNotFence(kBottomLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kTopLeftWallsEndCapTest(const CTilePt& point,
                                   const TileWalls& thisTile,
                                   TileWallsSegment,
                                   DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt nwPt = point + CTilePt::sDirections[kNW];
    TileWalls nwTile = world.GetWall(nwPt);
    CTilePt nPt = point + CTilePt::sDirections[kN];
    TileWalls nTile = world.GetWall(nPt);
    CTilePt wPt = point + CTilePt::sDirections[kW];
    TileWalls wTile = world.GetWall(wPt);
    CTilePt nghPt = point + CTilePt::sDirections[kNE];
    TileWalls nghTile = world.GetWall(nghPt);

    bool exposed = !(thisTile.HasWallNotFence(kTopRight) || nghTile.HasWallNotFence(kTopLeft) ||
                     nTile.HasWallNotFence(kVertDiag) || nghTile.HasWallNotFence(kHorizDiag));
    if (exposed)
    {
        if (nwTile.HasWallNotFence(kTopRight))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kSW];
    nghTile = world.GetWall(nghPt);
    exposed = !(thisTile.HasWallNotFence(kBottomLeft) || nghTile.HasWallNotFence(kTopLeft) ||
                nghTile.HasWallNotFence(kVertDiag) || wTile.HasWallNotFence(kHorizDiag));
    if (exposed)
    {
        if (nwTile.HasWallNotFence(kBottomLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kHorizDiagWallskTopEndCapTest(const CTilePt& point,
                                         const TileWalls& thisTile,
                                         TileWallsSegment,
                                         DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt sePt = point + CTilePt::sDirections[kSE];
    TileWalls seTile = world.GetWall(sePt);
    CTilePt swPt = point + CTilePt::sDirections[kSW];
    TileWalls swTile = world.GetWall(swPt);
    CTilePt ePt = point + CTilePt::sDirections[kE];
    TileWalls eTile = world.GetWall(ePt);
    CTilePt wPt = point + CTilePt::sDirections[kW];
    TileWalls wTile = world.GetWall(wPt);
    CTilePt nghPt = point + CTilePt::sDirections[kNE];
    TileWalls nghTile = world.GetWall(nghPt);

    bool exposed =
        !(eTile.HasWallNotFence(kHorizDiag) || eTile.HasWallNotFence(kTopLeft) || nghTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (seTile.HasWallNotFence(kVertDiag) || eTile.HasWallNotFence(kBottomLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kNW];
    nghTile = world.GetWall(nghPt);
    exposed =
        !(wTile.HasWallNotFence(kHorizDiag) || wTile.HasWallNotFence(kTopRight) || nghTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (swTile.HasWallNotFence(kVertDiag) || wTile.HasWallNotFence(kBottomRight))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kHorizDiagWallskBottomEndCapTest(const CTilePt& point,
                                            const TileWalls& thisTile,
                                            TileWallsSegment,
                                            DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt nwPt = point + CTilePt::sDirections[kNW];
    TileWalls nwTile = world.GetWall(nwPt);
    CTilePt nePt = point + CTilePt::sDirections[kNE];
    TileWalls neTile = world.GetWall(nePt);
    CTilePt ePt = point + CTilePt::sDirections[kE];
    TileWalls eTile = world.GetWall(ePt);
    CTilePt wPt = point + CTilePt::sDirections[kW];
    TileWalls wTile = world.GetWall(wPt);
    CTilePt nghPt = point + CTilePt::sDirections[kSW];
    TileWalls nghTile = world.GetWall(nghPt);

    bool exposed = !(wTile.HasWallNotFence(kHorizDiag) || wTile.HasWallNotFence(kBottomRight) ||
                     nghTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (nwTile.HasWallNotFence(kVertDiag) || wTile.HasWallNotFence(kTopRight))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kSE];
    nghTile = world.GetWall(nghPt);
    exposed = !(eTile.HasWallNotFence(kHorizDiag) || eTile.HasWallNotFence(kBottomLeft) ||
                nghTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (neTile.HasWallNotFence(kVertDiag) || eTile.HasWallNotFence(kTopLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kVertDiagWallskRightEndCapTest(const CTilePt& point,
                                          const TileWalls& thisTile,
                                          TileWallsSegment,
                                          DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt sePt = point + CTilePt::sDirections[kSE];
    TileWalls seTile = world.GetWall(sePt);
    CTilePt nePt = point + CTilePt::sDirections[kNE];
    TileWalls neTile = world.GetWall(nePt);
    CTilePt sPt = point + CTilePt::sDirections[kS];
    TileWalls sTile = world.GetWall(sPt);
    CTilePt nPt = point + CTilePt::sDirections[kN];
    TileWalls nTile = world.GetWall(nPt);
    CTilePt nghPt = point + CTilePt::sDirections[kSW];
    TileWalls nghTile = world.GetWall(nghPt);

    bool exposed =
        !(nghTile.HasWallNotFence(kHorizDiag) || sTile.HasWallNotFence(kTopLeft) || sTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (seTile.HasWallNotFence(kHorizDiag) || sTile.HasWallNotFence(kTopRight))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kNW];
    nghTile = world.GetWall(nghPt);
    exposed = !(nghTile.HasWallNotFence(kHorizDiag) || nTile.HasWallNotFence(kBottomLeft) ||
                nTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (neTile.HasWallNotFence(kHorizDiag) || nTile.HasWallNotFence(kBottomRight))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

WallTypes _kVertDiagWallskLeftEndCapTest(const CTilePt& point,
                                         const TileWalls& thisTile,
                                         TileWallsSegment,
                                         DiagonalSideSelector)
{
    cFixedWorld& world = *GetFixedWorld();
    WallEndCapFlags capFlags = 0;

    CTilePt nwPt = point + CTilePt::sDirections[kNW];
    TileWalls nwTile = world.GetWall(nwPt);
    CTilePt swPt = point + CTilePt::sDirections[kSW];
    TileWalls swTile = world.GetWall(swPt);
    CTilePt sPt = point + CTilePt::sDirections[kS];
    TileWalls sTile = world.GetWall(sPt);
    CTilePt nPt = point + CTilePt::sDirections[kN];
    TileWalls nTile = world.GetWall(nPt);
    CTilePt nghPt = point + CTilePt::sDirections[kNE];
    TileWalls nghTile = world.GetWall(nghPt);

    bool exposed = !(nghTile.HasWallNotFence(kHorizDiag) || nTile.HasWallNotFence(kBottomRight) ||
                     nTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (nwTile.HasWallNotFence(kHorizDiag) || nTile.HasWallNotFence(kBottomLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_RIGHT_CAP;
        }
    }

    nghPt = point + CTilePt::sDirections[kSE];
    nghTile = world.GetWall(nghPt);
    exposed =
        !(nghTile.HasWallNotFence(kHorizDiag) || sTile.HasWallNotFence(kTopRight) || sTile.HasWallNotFence(kVertDiag));
    if (exposed)
    {
        if (swTile.HasWallNotFence(kHorizDiag) || sTile.HasWallNotFence(kTopLeft))
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_EXTENSION;
        }
        else
        {
            capFlags |= WALL_END_CAP_FLAG_LEFT_CAP;
        }
    }

    return EIWallPart::GetWallType(capFlags);
}

bool SplitWallBottomRight(TileWalls& walls, CTilePt&)
{
    E_ASSERT(walls.HasWallNotFence(kBottomRight));
    if (walls.HasWallNotFence(kTopRight))
    {
        return true;
    }
    return false;
}

bool SplitWallTopLeft(TileWalls& walls, CTilePt&)
{
    E_ASSERT(walls.HasWallNotFence(kTopLeft));
    if (walls.HasWallNotFence(kTopRight))
    {
        return true;
    }
    return false;
}

bool SplitWallBottomLeft(TileWalls& walls, CTilePt&)
{
    E_ASSERT(walls.HasWallNotFence(kBottomLeft));
    if (walls.HasWallNotFence(kTopLeft))
    {
        return true;
    }
    return false;
}

bool SplitWallTopRight(TileWalls& walls, CTilePt&)
{
    E_ASSERT(walls.HasWallNotFence(kTopRight));
    if (walls.HasWallNotFence(kTopLeft))
    {
        return true;
    }
    return false;
}

bool SplitWallHorizDiag(TileWalls&, CTilePt& point)
{
    int xSize = GetFixedWorld()->GetXSize();
    int ySize = GetFixedWorld()->GetYSize();
    CTilePt lastPoint1(xSize - point.mX, point.mY, 1);
    CTilePt lastPoint2(xSize - point.mX - 1, point.mY - 1, 1);

    if (lastPoint1.mX >= 0 && lastPoint1.mX <= xSize - 1 && lastPoint1.mY >= 0 && lastPoint1.mY <= ySize - 1)
    {
        const TileWallStorage& walls1 = GetFixedWorld()->GetWallStorage(lastPoint1);
        if (walls1.HasWalls(kVertDiag))
        {
            return true;
        }
    }

    if (lastPoint2.mX >= 0 && lastPoint2.mX <= xSize - 1 && lastPoint2.mY >= 0 && lastPoint2.mY <= ySize - 1)
    {
        const TileWallStorage& walls2 = GetFixedWorld()->GetWallStorage(lastPoint2);
        if (walls2.HasWalls(kVertDiag))
        {
            return true;
        }
    }

    return false;
}

bool SplitWallVertDiag(TileWalls&, CTilePt& point)
{
    int xSize = GetFixedWorld()->GetXSize();
    int ySize = GetFixedWorld()->GetYSize();
    CTilePt lastPoint1(point.mX - 1, point.mY, 1);
    CTilePt lastPoint2(point.mX, point.mY - 1, 1);

    if (lastPoint1.mX >= 0 && lastPoint1.mX <= xSize - 1 && lastPoint1.mY >= 0 && lastPoint1.mY <= ySize - 1)
    {
        const TileWallStorage& walls1 = GetFixedWorld()->GetWallStorage(lastPoint1);
        if (walls1.HasWalls(kHorizDiag))
        {
            return true;
        }
    }

    if (lastPoint2.mX >= 0 && lastPoint2.mX <= xSize - 1 && lastPoint2.mY >= 0 && lastPoint2.mY <= ySize - 1)
    {
        const TileWallStorage& walls2 = GetFixedWorld()->GetWallStorage(lastPoint2);
        if (walls2.HasWalls(kHorizDiag))
        {
            return true;
        }
    }

    return false;
}

WallTypes (*_wallEndCapFnTab[ERoom::kNumWallDirections])(const CTilePt&,
                                                         const TileWalls&,
                                                         TileWallsSegment,
                                                         DiagonalSideSelector) = {
    _kTopLeftWallsEndCapTest,          _kTopRightWallsEndCapTest,       _kBottomRightWallsEndCapTest,
    _kBottomLeftWallsEndCapTest,       _kHorizDiagWallskTopEndCapTest,  _kVertDiagWallskLeftEndCapTest,
    _kHorizDiagWallskBottomEndCapTest, _kVertDiagWallskRightEndCapTest,
};

bool (*_WallSplitTestFnTab[kNumTileWallsSegments])(TileWalls&, CTilePt&) = { SplitWallTopLeft,     SplitWallTopRight,
                                                                             SplitWallBottomRight, SplitWallBottomLeft,
                                                                             SplitWallHorizDiag,   SplitWallVertDiag };

int EIFenceWall::m_nInstances = 0;
E_IMPLEMENT_TYPE(EIFenceWall, 0);
E_IMPLEMENT_TYPE(EIWallPart, 0);

float EIFenceWall::GetFenceMeterValue() { return m_nInstances / (float)kMaxFences; }

float ERoomWall::GetWallMeterValue(int& totalRooms)
{
    int nRooms = 0;
    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr =
        roomlist.begin();

    for (; roomItr != roomlist.end(); roomItr++)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (pRoom->Used() && !pRoom->IsOutside())
        {
            nRooms++;
        }
    }

    totalRooms = nRooms;

    float roomratio = nRooms / (float)ERoom::kMaxInsideRooms;
    float roomIdRatio = pRoomman->GetMaxRoomId() / (float)(ELightGrid::kMaxRooms - 1);
    float tileratio = m_tileCount / (float)kMaxWallTiles;
    float planeratio = m_wallCount / (float)kMaxWalls;

    float retval = planeratio > tileratio ? planeratio : tileratio;
    retval = retval > roomIdRatio ? retval : roomIdRatio;
    retval = retval > roomratio ? retval : roomratio;

    return retval;
}

unsigned int EIFenceWall::VisibilityTest(E3DWindow& win) { return win.Test(GetBounds()); }

bool ERoomWall::IsWallsOpaque(int player) { return m_isWallsOpaque[player]; }

bool ERoomWall::CalWallsOpaque(int player)
{
    NLIteratorPtrType* wallInstIdx = m_wallInstances.Head();
    if (wallInstIdx == NULL)
    {
        m_isWallsOpaque[player] = false;
        return false;
    }

    m_isWallsOpaque[player] = true;
    for (; wallInstIdx != NULL; wallInstIdx = ENodeList::Next(wallInstIdx))
    {
        EIWallPart* wallPart = TNodeList<EIWallPart*>::GetData(wallInstIdx);
        if (!wallPart->IsOpaque())
        {
            m_isWallsOpaque[player] = false;
            break;
        }
    }

    return m_isWallsOpaque[player];
}

float ERoomWall::CalShortDistToCam(int player)
{
    m_shortDistToCam[player] = kMaxDistToCam;
    NLIteratorPtrType* wallInstIdx = m_wallInstances.Head();
    if (wallInstIdx == NULL)
    {
        return m_shortDistToCam[player];
    }

    bool first = true;
    EVec3 vEye = _globals._pCurCam->GetEye();
    for (; wallInstIdx != NULL; wallInstIdx = ENodeList::Next(wallInstIdx))
    {
        EIWallPart* wallPart = TNodeList<EIWallPart*>::GetData(wallInstIdx);
        if (!wallPart->GetVisible(player))
        {
            continue;
        }

        EMat4 wallMat = wallPart->GetOrient();
        float dist = (vEye - ((EVec3&)wallMat[3])).MagSq();
        if (first)
        {
            m_shortDistToCam[player] = dist;
            first = false;
        }
        else if (dist < m_shortDistToCam[player])
        {
            m_shortDistToCam[player] = dist;
        }
    }

    return m_shortDistToCam[player];
}

void* EIWallPart::operator new(size_t size)
{
    void* p = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
    memset(p, 0, size);
    return p;
}

void EIWallPart::operator delete(void* p) { MainHeap()->Free(p); }

E_IMPLEMENT_TYPE_STREAMING(EIFenceWall)

EIFenceWall::EIFenceWall(TileWallsSegment& seg, CTilePt& tile, WallStyle style)
{
    m_nInstances++;
    m_point = tile;

    bool diag = (seg == kHorizDiag || seg == kVertDiag);
    unsigned int modelid = 0;
    switch (style)
    {
        case kFenceStyle1:
            modelid = diag ? kModel_fence_white_picket_45 : kModel_fence_white_picket;
            break;
        case kFenceStyle2:
            modelid = diag ? kModel_fence_expensive_45 : kModel_fence_expensive;
            break;
        case kFenceStyle3:
            modelid = diag ? kModel_fence_japanese_45 : kModel_fence_japanese_straight;
            break;
        case kFenceStyle4:
            modelid = diag ? kModel_fence_white_picket_45 : kModel_fence_white_picket;
            break;
        case kFenceStyle5:
            modelid = diag ? kModel_fenceexpensive45 : kModel_fenceexpensive;
            break;
        default:
            break;
    }

    SetModel(modelid, false, NULL, NULL);
    m_shadowModel = NULL;

    EMat4 mRot;
    EWallSetup setup = g_wallConfigs[RemapWallId(seg)];
    EVec2 vWallOff = _globals._pCurHouse->GetHouseOff();
    mRot.Id();
    mRot.RotateZ(PI / 4.0f * setup.rot);
    mRot.PostTranslate(EVec3(tile.mX + setup.yoff + vWallOff.x, tile.mY + setup.xoff + vWallOff.y, 0.0f));
    mRot.SwapXY();
    SetOrient(mRot);

    CTilePt ptThis;
    CTilePt ptOther;
    GetPoints(ptThis, ptOther, true);
    FTilePt fPtThis = ptThis.ToFTilePt();
    FTilePt fPtOther = ptOther.ToFTilePt();
    m_thisRoom = GetFixedWorld()->ResolveRoomID(fPtThis, 1);
    m_otherRoom = GetFixedWorld()->ResolveRoomID(fPtOther, 1);

    GetShadowModel();
    _globals._pCurHouse->GetRLevel()->InsertWall(this, m_shadowModel != NULL);
}

EIFenceWall::~EIFenceWall()
{
    m_nInstances--;
    if (m_pLevel)
    {
        m_pLevel->RemoveWall(this);
    }

    if (m_shadowModel)
    {
        m_shadowModel->DelRef();
        m_shadowModel = NULL;
    }
}

void WallLocation(unsigned int id, bool, short& loc, short& lightLoc)
{
    lightLoc = id;
    loc = id;
    RoomManager* roomManager = GetRoomManager();
    if (roomManager && VALIDROOMID(loc))
    {
        Room* room = roomManager->GetRoom(loc);
        if (room)
        {
            lightLoc = room->GetLightingGroup();
        }
    }
}

E_IMPLEMENT_TYPE_STREAMING(EIWallPart)

void EIWallPart::GetShadowModel()
{
    unsigned int shadowId = 0;
    short location;
    short lightLoc;

    GetLocationId(location, lightLoc);
    if (location == Room::kOutsideRoomID)
    {
        if (m_thisRoom == Room::kOutsideRoomID && m_otherRoom == Room::kOutsideRoomID)
        {
            shadowId = m_instanceData.m_modelId;
        }
        else if (m_thisRoom == Room::kOutsideRoomID || m_otherRoom == Room::kOutsideRoomID)
        {
            shadowId = RemapWallShadowId(m_instanceData.m_modelId);
        }
    }

    if (shadowId != 0)
    {
        m_shadowModel = _modelman.AddRef(shadowId, NULL, 0);
    }
}

EIWallPart::EIWallPart()
{
    m_mode[0] = NO_STATE;
    m_mode[1] = NO_STATE;

    m_side = kNotSpecified;
    m_seg = kNoWalls;
    m_pPaperShader = NULL;
    m_stripCount = 0;
    m_thisRoom = Room::kOutsideRoomID;
    m_otherRoom = Room::kOutsideRoomID;
    m_shadowModel = NULL;
    m_isWall = true;
    m_bIsWindow = false;

    m_normalLocal.Set(0.0f);
    m_positionLocal.Set(0.0f);
    m_w0Local.Set(0.0f);
    m_w1Local.Set(0.0f);

    RegisterThisSideFn(m_thisRoom, WallLocation);

    for (int i = 0; i < kMaxWallShaders; i++)
    {
        m_pSortedShaders[i] = NULL;
        m_shaderIdx[i] = 0;
    }
}

static unsigned int kWallShaderOrder[EIWallPart::kMaxWallShaders] = { kShader_northlow, kShader_north,
                                                                      kShader_wall_blacklowtop, kShader_wall_black,
                                                                      kShader_wall_blacklow };
static const int kNorthShaderIndex = 1;

void EIWallPart::OptimizeOrderTable()
{
    ESubModel& sm = m_instanceData.m_pModel->m_subModels[0];
    int whichWallShader;
    for (whichWallShader = 0; whichWallShader < kMaxWallShaders; whichWallShader++)
    {
        m_pSortedShaders[whichWallShader] = NULL;
        m_shaderIdx[whichWallShader] = 0;
    }

    for (whichWallShader = 0; whichWallShader < kMaxWallShaders; whichWallShader++)
    {
        for (int cSubModelShader = 0, nSMShaders = sm.m_subModelShaders.GetSize(); cSubModelShader < nSMShaders;
             cSubModelShader++)
        {
            ESubModelShader& sms = sm.m_subModelShaders[cSubModelShader];
            if (sms.m_shaderId != kWallShaderOrder[whichWallShader])
            {
                continue;
            }

            if (m_pSortedShaders[whichWallShader] != NULL)
            {
                return;
            }

            m_pSortedShaders[whichWallShader] = &sms;
            m_shaderIdx[whichWallShader] = cSubModelShader;
            break;
        }
    }
}

EIWallPart::EIWallPart(TileWalls& walls, TileWallsSegment seg, DiagonalSideSelector side, const CTilePt& point)
{
    m_mode[0] = NO_STATE;
    m_mode[1] = NO_STATE;
    m_shouldFrontPlaneFade = eFrontPlaneFadeNone;
    m_isWall = true;
    m_pPaperShader = NULL;
    m_seg = seg;
    m_side = side;
    m_point = point;
    m_stripCount = 0;
    m_shadowModel = NULL;
    m_isWall = true;
    m_bIsWindow = false;

    float rotAngle = 0.0f;
    GetWallModelId(point, walls, seg, side, rotAngle);
    if (m_wallModelId == 0)
    {
        return;
    }

    SetModel(m_wallModelId, false, NULL, NULL);
    OptimizeOrderTable();

    WallPattern pattern = walls.GetPattern(seg, side);
    unsigned int wallpaperShaderId = RemapWallpaperId(pattern);
    if (wallpaperShaderId != 0)
    {
        ChangeWallpaper(wallpaperShaderId);
    }

    if (walls.HasDiagonal())
    {
        m_normalLocal.y = kDiagWallNormal;
        m_normalLocal.x = kDiagWallNormal;
        m_positionLocal.y = 0.0f;
        m_positionLocal.x = 0.0f;
    }
    else
    {
        m_normalLocal.x = 0.0f;
        m_normalLocal.y = 1.0f;
        m_positionLocal.x = 0.0f;
        m_positionLocal.y = -kHalfTileSize;
    }

    if (walls.HasDiagonal())
    {
        m_w0Local.x = -kHalfTileSize;
        m_w0Local.y = kWallCenterDist;
        m_w1Local.x = kWallCenterDist;
        m_w1Local.y = -kHalfTileSize;
    }
    else
    {
        m_w0Local.x = -kHalfTileSize;
        m_w0Local.y = -kWallCenterDist;
        m_w1Local.x = kHalfTileSize;
        m_w1Local.y = -kWallCenterDist;
    }

    EMat4 mat;
    mat.Id();
    const EVec2& voff = _globals._pCurHouse->GetHouseOff();
    mat.Translate(point.mY + voff[1], point.mX + voff[0], 0.0f);
    mat.PreRotateZ(rotAngle);
    SetOrient(mat);
    Init();

    CTilePt ptThis;
    CTilePt ptOther;
    GetPoints(ptThis, ptOther, true);
    FTilePt fPtThis = ptThis.ToFTilePt();
    FTilePt fPtOther = ptOther.ToFTilePt();
    m_thisRoom = GetFixedWorld()->ResolveRoomID(fPtThis, 1);
    m_otherRoom = GetFixedWorld()->ResolveRoomID(fPtOther, 1);
    RegisterThisSideFn(m_thisRoom, WallLocation);

    GetShadowModel();
    _globals._pCurHouse->GetRLevel()->InsertWall(this, m_shadowModel != NULL);
}

void EIWallPart::SetOrient(const EMat4& mat)
{
    m_normal.x = m_normalLocal.x * mat.d[0][0] + m_normalLocal.y * mat.d[1][0];
    m_normal.y = m_normalLocal.x * mat.d[0][1] + m_normalLocal.y * mat.d[1][1];

    EVec2 worldPos;
    worldPos.x = m_positionLocal.x * mat.d[0][0] + m_positionLocal.y * mat.d[1][0] + mat.d[3][0];
    worldPos.y = m_positionLocal.x * mat.d[0][1] + m_positionLocal.y * mat.d[1][1] + mat.d[3][1];
    m_positionDotNormal = worldPos.x * m_normal.x + worldPos.y * m_normal.y;

    m_w0.x = m_w0Local.x * mat.d[0][0] + m_w0Local.y * mat.d[1][0] + mat.d[3][0];
    m_w0.y = m_w0Local.x * mat.d[0][1] + m_w0Local.y * mat.d[1][1] + mat.d[3][1];
    m_w0.z = 0.0f;

    m_w1.x = m_w1Local.x * mat.d[0][0] + m_w1Local.y * mat.d[1][0] + mat.d[3][0];
    m_w1.y = m_w1Local.x * mat.d[0][1] + m_w1Local.y * mat.d[1][1] + mat.d[3][1];
    m_w1.z = 0.0f;

    EIStaticModel::SetOrient(mat);
}

unsigned int EIWallPart::VisibilityTest(E3DWindow& win)
{
    const EVec3& cameraPos = win.GetLookPos();
    float dot = cameraPos.x * m_normal.x + cameraPos.y * m_normal.y - m_positionDotNormal;
    if (dot < 0.0f)
    {
        SetVisible(false);
        return E_VIS_CULLED;
    }

    int status = win.Test(GetBounds());
    SetVisible(status != E_VIS_CULLED);
    return status;
}

void EIFenceWall::Draw(ELevelDrawData&) {}

void EIWallPart::Draw(ELevelDrawData&) {}

void EIWallPart::DrawShadow(ELevelDrawData& renderParam)
{
    if (m_instanceData.m_pModel == NULL || m_shadowModel == NULL)
    {
        return;
    }

    renderParam.ModelMatrix(GetDrawMatrix());
    if (m_otherRoom != m_thisRoom)
    {
        const EVec3& light = renderParam.m_vOutsideLight;
        float dot = m_normal.x * light.x + m_normal.y * light.y;
        if (dot < 0.0f)
        {
            return;
        }
    }

    renderParam.ViewMatrix(&renderParam.m_mShadowView);
    renderParam.ChangeShaderShadow(m_instanceData.m_pDigest[m_shaderIdx[kNorthShaderIndex]].m_pShader);
    m_shadowModel->DrawGeometry(renderParam.prc);
}

void EIWallPart::DrawOutsideShadows(const TNodeList<EInstance*>& list, const EVec3& light, ELevelDrawData& renderParam)
{
    EVec3 shadowLight;
    shadowLight.x = light.x;
    shadowLight.y = light.y;
    shadowLight.z = light.z - kShadowLightSlope;
    shadowLight.Normalize();
    shadowLight.z = -1.0f / shadowLight.z;
    float kx = shadowLight.x * shadowLight.z;
    float ky = shadowLight.y * shadowLight.z;

    EBound3 bbox;
    float* start = (float*)&bbox;
    int fxMinZ;
    int fyMinZ;
    int fxMaxZ;
    int fyMaxZ;
    fxMinZ = fyMinZ = &bbox.vMin.z - start;
    fxMaxZ = fyMaxZ = &bbox.vMax.z - start;

    if (kx < 0.0f)
    {
        int tmp = fxMinZ;
        fxMinZ = fxMaxZ;
        fxMaxZ = tmp;
    }
    if (ky < 0.0f)
    {
        int tmp = fyMinZ;
        fyMinZ = fyMaxZ;
        fyMaxZ = tmp;
    }

    renderParam.ViewMatrix(&renderParam.m_mShadowView);
    for (NLIteratorPtrType* i = list.Head(); i; i = ENodeList::Next(i))
    {
        EIWallPart* wall = (EIWallPart*)TNodeList<EInstance*>::GetData(i);
        if (wall->m_otherRoom != wall->m_thisRoom)
        {
            float dot = wall->m_normal.x * shadowLight.x + wall->m_normal.y * shadowLight.y;
            if (dot < 0.0f)
            {
                continue;
            }
        }

        const EBound3& bboxModel = wall->GetBounds();
        const float* array = (const float*)&bboxModel;
        EBound3 rect;
        rect.vMin.x = array[0] + kx * array[fxMinZ];
        rect.vMin.y = array[1] + ky * array[fyMinZ];
        rect.vMax.x = array[3] + kx * array[fxMaxZ];
        rect.vMax.y = array[4] + ky * array[fyMaxZ];
        if (renderParam.pWin->TestAsRect(rect))
        {
            continue;
        }

        renderParam.prc->ModelMatrix(wall->GetDrawMatrix());
        int digest = wall->m_instanceData.m_nDigest > 1;
        renderParam.ChangeShaderShadow(wall->m_instanceData.m_pDigest[digest].m_pShader);
        wall->m_shadowModel->DrawGeometry(renderParam.prc);
    }

    renderParam.DirtyModelMatrix();
}

signed short EIWallPart::GetAdjacentRoom() const { return m_otherRoom; }

void EIWallPart::GetPoint(CTilePt& outPt, bool offsetDiagonals)
{
    outPt = m_point;
    if (!IsDiagonal())
    {
        return;
    }
    if (!offsetDiagonals)
    {
        return;
    }

    switch (m_side)
    {
        case kLeft:
            outPt = CTilePt(m_point.GetX() + 1, m_point.GetY() - 1, 1);
            break;
        case kRight:
            outPt = CTilePt(m_point.GetX() - 1, m_point.GetY() + 1, 1);
            break;
        case kTop:
            outPt = CTilePt(m_point.GetX() - 1, m_point.GetY() - 1, 1);
            break;
        case kBottom:
            outPt = CTilePt(m_point.GetX() + 1, m_point.GetY() + 1, 1);
            break;
        default:
            break;
    }
}

void EIWallPart::GetPoints(CTilePt& outPt, CTilePt& outPtOther, bool offsetDiagonals)
{
    GetPoint(outPt, offsetDiagonals);
    if (IsDiagonal())
    {
        switch (m_side)
        {
            case kLeft:
                outPtOther = CTilePt(m_point.GetX() - 1, m_point.GetY() + 1, 1);
                break;
            case kRight:
                outPtOther = CTilePt(m_point.GetX() + 1, m_point.GetY() - 1, 1);
                break;
            case kTop:
                outPtOther = CTilePt(m_point.GetX() + 1, m_point.GetY() + 1, 1);
                break;
            case kBottom:
                outPtOther = CTilePt(m_point.GetX() - 1, m_point.GetY() - 1, 1);
                break;
            default:
                break;
        }
    }
    else
    {
        switch (m_seg)
        {
            case kBottomLeft:
                outPtOther = CTilePt(m_point.GetX(), m_point.GetY() + 1, 1);
                break;
            case kBottomRight:
                outPtOther = CTilePt(m_point.GetX() + 1, m_point.GetY(), 1);
                break;
            case kTopRight:
                outPtOther = CTilePt(m_point.GetX(), m_point.GetY() - 1, 1);
                break;
            case kTopLeft:
                outPtOther = CTilePt(m_point.GetX() - 1, m_point.GetY(), 1);
                break;
            default:
                break;
        }
    }
}

void EIWallPart::GetPoints(EVec2& pt1, EVec2& pt2)
{
    pt1 = EVec2(m_w0.x - kWallHalfThickness * m_normal.x, m_w0.y - kWallHalfThickness * m_normal.y);
    pt2 = EVec2(m_w1.x - kWallHalfThickness * m_normal.x, m_w1.y - kWallHalfThickness * m_normal.y);
}

void EIWallPart::GetNormal(EVec2& n) { n = m_normal; }

EIWallPart::~EIWallPart()
{
    if (m_shadowModel)
    {
        m_shadowModel->DelRef();
        m_shadowModel = NULL;
    }
    if (m_pLevel)
    {
        m_pLevel->RemoveWall(this);
    }
    SAFE_DEL_REF(m_pPaperShader);
}

void EIWallPart::GetWallModelId(const CTilePt& point,
                                const TileWalls& walls,
                                TileWallsSegment seg,
                                DiagonalSideSelector side,
                                float& rotAngle)
{
    m_wallModelId = 0;
    int segIndex = log2down(seg);
    if (side == kRight || side == kBottom)
    {
        segIndex += 2;
    }

    WallTypes wallPiece = _wallEndCapFnTab[segIndex](point, walls, seg, side);
    rotAngle = -PI * segIndex / 2.0f;

    WallStyle style = walls.GetStyle(seg);
    if (IsDoorStyle(style))
    {
        E_ASSERT(walls.HasDiagonal());
        ObjectIterator objitr(point, ObjectIterator::kAll);
        cXObject* pObj = NULL;
        for (; !objitr.finished(); ++objitr)
        {
            pObj = *objitr;
            cXPortal* pPortal = pObj->GetPortal();
            if (pPortal)
            {
                break;
            }
        }

        if (pObj)
        {
            if (!pObj->GetPortal())
            {
                m_wallModelId = g_wallTable.standard.wall[wallPiece];
                const_cast<TileWalls&>(walls).SetStyle(kNormalStyle, seg);
            }
            else
            {
                int cutoutStyle = pObj->GetDef()->customWallStyleID;
                EPortalType portalType = g_wallTable.door[cutoutStyle].portalType;
                m_wallModelId = g_wallTable.door[cutoutStyle].wall[wallPiece];
                ISimInstance* pInstance = pObj->GetISimInstance();
                pInstance->SetPortalType(portalType);
            }
        }
        else
        {
            E_ASSERT(_gd.IsAuthorMode());
            m_wallModelId = g_wallTable.standard.wall[wallPiece];
        }
    }
    else if (IsWindowStyle(style))
    {
        E_ASSERT(walls.HasDiagonal());
        ObjectIterator objitr(point, ObjectIterator::kAll);
        cXObject* pObj = NULL;
        for (; !objitr.finished(); ++objitr)
        {
            pObj = *objitr;
            cXPortal* pPortal = pObj->GetPortal();
            if (!pPortal)
            {
                continue;
            }

            ObjSelector* pMasterSel = pObj->GetSelector()->GetMasterSelector();
            CTilePt neighborPoint;
            neighborPoint.mX = point.mX;
            neighborPoint.mY = point.mY;
            neighborPoint.mLevel = point.mLevel;
            TileWalls::GetAdjacentTile(seg, &neighborPoint);

            bool isWindowOnWall = false;
            ObjectIterator nitr(neighborPoint, ObjectIterator::kAll);
            for (; !nitr.finished(); ++nitr)
            {
                cXObject* pnObj = *nitr;
                cXPortal* pNPortal = pnObj->GetPortal();
                if (pNPortal && pnObj->GetSelector()->GetMasterSelector() == pMasterSel)
                {
                    isWindowOnWall = true;
                    break;
                }
            }

            if (isWindowOnWall)
            {
                break;
            }
        }

        bool inNHoodMode = _gd.IsAuthorMode();
        if (!inNHoodMode && (!pObj || !pObj->GetPortal()))
        {
            m_wallModelId = g_wallTable.standard.wall[wallPiece];
        }
        else if (pObj)
        {
            if (!pObj->GetPortal())
            {
                m_wallModelId = g_wallTable.standard.wall[wallPiece];
                const_cast<TileWalls&>(walls).SetStyle(kNormalStyle, seg);
            }
            else
            {
                int cutoutStyle = pObj->GetDef()->customWallStyleID;
                EPortalType portalType = g_wallTable.window[cutoutStyle].portalType;
                m_wallModelId = g_wallTable.window[cutoutStyle].wall[wallPiece];
                pObj->GetISimInstance()->SetPortalType(portalType);
                m_bIsWindow = true;
            }
        }
        else
        {
            E_ASSERT(_gd.IsAuthorMode());
            m_wallModelId = g_wallTable.standard.wall[wallPiece];
        }
    }
    else if (!walls.HasDiagonal())
    {
        m_wallModelId = g_wallTable.standard.wall[wallPiece];
    }
    else
    {
        m_wallModelId = g_diagWallTable.wall[wallPiece];
    }

    E_ASSERT(_modelman.IsValid(m_wallModelId));
}

void EIWallPart::ChangeWallpaper(unsigned int id)
{
    ERShader* pNewShader = _shaderman.AddRef(id, NULL, 0);
    ChangeShader(kShader_north, id);
    ChangeShader(kShader_northlow, id);
    SAFE_DEL_REF(m_pPaperShader);
    m_pPaperShader = pNewShader;
}

ERShader* EIWallPart::GetWallpaperShader()
{
    if (m_pPaperShader)
    {
        return m_pPaperShader;
    }

    ERModel* model = GetModel();
    if (!model || model->m_subModels.GetSize() == 0 || model->m_subModels[0].m_subModelShaders.GetSize() == 0)
    {
        return NULL;
    }
    return model->m_subModels[0].m_subModelShaders[0].m_pRShader;
}

void EIWallPart::SetVisible(bool vis)
{
    unsigned int flags = m_instanceFlags;
    if (GetContext() == 0)
    {
        if (vis)
        {
            flags |= E_INSTANCE_VISIBLE0;
        }
        else
        {
            flags &= ~E_INSTANCE_VISIBLE0;
        }
    }
    else
    {
        if (vis)
        {
            flags |= E_INSTANCE_VISIBLE1;
        }
        else
        {
            flags &= ~E_INSTANCE_VISIBLE1;
        }
    }

    m_instanceFlags = flags;
}

bool EIWallPart::GetVisible(int i) const
{
    if (i == 0)
    {
        return m_instanceFlags & E_INSTANCE_VISIBLE0;
    }
    if (i == 1)
    {
        return (m_instanceFlags & E_INSTANCE_VISIBLE1) != 0;
    }
    return false;
}

void EIWallPart::SetWallState(EWallUpDownStateType state, bool bSkipSame)
{
    if (!bSkipSame)
    {
        if (m_mode[GetContext()] == kUp && state == WallUp && 1.0f == m_upperAlpha[GetContext()])
        {
            return;
        }
        if (m_mode[GetContext()] == kDown && state == WallDown && 0.0f == m_upperAlpha[GetContext()])
        {
            return;
        }
    }

    if (state == WallUp)
    {
        m_upperAlpha[GetContext()] = 1.0f;
        m_mode[GetContext()] = kUp;
    }
    else if (state == WallFade)
    {
        m_mode[GetContext()] = kFade;
    }
    else
    {
        m_upperAlpha[GetContext()] = 0.0f;
        m_mode[GetContext()] = kDown;
    }
}

EFenceWall::EFenceWall(TileWallsSegment& theSeg, CTilePt& thePt, WallStyle style)
{ m_wallInstances.AddTail(new EIFenceWall(theSeg, thePt, style)); }

void* ERoomWall::operator new(size_t size)
{
    void* ptr = MainHeap()->MallocAlignedWrapper(sizeof(ERoomWall), 16, 0, 0);
    memset(ptr, 0, size);
    return ptr;
}

void ERoomWall::operator delete(void* ptr) { MainHeap()->Free(ptr); }

ERoomWall::ERoomWall(TileWallsSegment theSeg, DiagonalSideSelector side, CTilePt& thePt, bool doAlloc)
{
    TileWalls walls = GetFixedWorld()->GetWall(thePt);
    Room* r1;
    Room* r2;
    Room::Sides s1;
    Room::Sides s2;

    m_c0 = thePt;
    m_c1 = thePt;
    m_seg = theSeg;
    m_side = side;
    m_isWallsOpaque[0] = false;
    m_isWallsOpaque[1] = false;
    m_shortDistToCam[0] = kMaxDistToCam;
    m_shortDistToCam[1] = kMaxDistToCam;

    cFixedWorld* gWorld = GetFixedWorld();
    unsigned short room = gWorld->GetRoom(m_c0);
    RoomManager* roommgr = GetRoomManager();
    if (room == Room::kInvalidRoomID)
    {
        roommgr->ResolveDiagonal(m_c0, &r1, &r2, &s1, &s2);
        E_VERIFY(r1 && r2);

        if (side == kLeft)
        {
            m_roomId = s1 == Room::kRoomLeft ? r1->GetRoomID() : r2->GetRoomID();
        }
        else if (side == kRight)
        {
            m_roomId = s1 == Room::kRoomRight ? r1->GetRoomID() : r2->GetRoomID();
        }
        else if (side == kTop)
        {
            m_roomId = s1 == Room::kRoomAbove ? r1->GetRoomID() : r2->GetRoomID();
        }
        else if (side == kBottom)
        {
            m_roomId = s1 == Room::kRoomBelow ? r1->GetRoomID() : r2->GetRoomID();
        }
    }
    else
    {
        m_roomId = room;
    }

    if (!doAlloc)
    {
        return;
    }

    m_wallInstances.AddTail(new EIWallPart(walls, theSeg, side, thePt));
}

ERoomWall::~ERoomWall()
{
    NLIteratorPtrType* i = m_wallInstances.Head();
    while (i)
    {
        NLIteratorPtrType* next = ENodeList::Next(i);
        EIWallPart* pData = TNodeList<EIWallPart*>::GetData(i);
        pData->SafeDelete();
        i = next;
    }

    m_wallInstances.RemoveAll();
}

void ERoomWall::GetWallDims(TileWallsSegment seg, DiagonalSideSelector side, EVec3& v0, EVec3& v1)
{
    v0[2] = 0.0f;
    v1[2] = 0.0f;
    const EVec2& vOff = _globals._pCurHouse->GetHouseOff();
    v0[0] += vOff[0];
    v0[1] += vOff[1];
    v1[0] += vOff[0];
    v1[1] += vOff[1];

    EVec3 vdiagoff(kHalfTileSize, kHalfTileSize, 0.0f);
    switch (seg)
    {
        case kBottomLeft:
            v0[1] -= kWallEndDist;
            v1[1] += kWallEndDist;
            v0[0] += kWallCenterDist;
            v1[0] += kWallCenterDist;
            break;
        case kBottomRight:
            v0[0] -= kWallEndDist;
            v1[0] += kWallEndDist;
            v0[1] += kWallCenterDist;
            v1[1] += kWallCenterDist;
            break;
        case kTopLeft:
            v0[0] -= kWallEndDist;
            v1[0] += kWallEndDist;
            v0[1] -= kWallCenterDist;
            v1[1] -= kWallCenterDist;
            break;
        case kTopRight:
            v0[1] -= kWallEndDist;
            v1[1] += kWallEndDist;
            v0[0] -= kWallCenterDist;
            v1[0] -= kWallCenterDist;
            break;

        case kVertDiag:
        {
            v0 -= vdiagoff;
            v1 += vdiagoff;

            EVec3 vline = v1 - v0;
            EVec3 vlineNorm(vline[1], -vline[0], 0.0f);
            vlineNorm.Normalize();
            vlineNorm = vlineNorm * kWallHalfThickness;
            if (side == kLeft)
            {
                v0 += vlineNorm;
                v1 += vlineNorm;
            }
            else
            {
                v0 -= vlineNorm;
                v1 -= vlineNorm;
            }
            break;
        }

        case kHorizDiag:
        {
            v0 += vdiagoff;
            v1 -= vdiagoff;
            v0[0] -= 1.0f;
            v1[0] += 1.0f;

            EVec3 vline = v1 - v0;
            EVec3 vlineNorm(vline[1], -vline[0], 0.0f);
            vlineNorm.Normalize();
            vlineNorm = vlineNorm * kWallHalfThickness;
            if (side == kTop)
            {
                v0 += vlineNorm;
                v1 += vlineNorm;
            }
            else
            {
                v0 -= vlineNorm;
                v1 -= vlineNorm;
            }
            break;
        }
    }
}

void ERoomWall::SetWallUpDownMode(EWallUpDownStateType mode, bool bForceUpdate)
{
    for (NLIteratorPtrType* i = m_wallInstances.Head(); i; i = ENodeList::Next(i))
    {
        EIWallPart* pData = TNodeList<EIWallPart*>::GetData(i);
        pData->SetWallState(mode, bForceUpdate);
    }
}

void ERoomWall::AddTile(const CTilePt& tilePt,
                        TileWalls& walls,
                        TileWallsSegment seg,
                        DiagonalSideSelector side,
                        bool doAlloc)
{
    m_c1 = tilePt;
    if (doAlloc)
    {
        m_wallInstances.AddTail(new EIWallPart(walls, seg, side, tilePt));
    }
}

void ERoomWall::DrawWall(ERC* prc)
{
    EVec3 v0 = m_c0.GetEVec3M();
    EVec3 v1 = m_c1.GetEVec3M();
    GetWallDims(m_seg, m_side, v0, v1);

    int tilerep = (v0 - v1).Mag();
    tilerep = EMAX(tilerep, 1);

    EGEVert* v = (EGEVert*)prc->Alloc(4 * sizeof(*v), kVertexDataAlign);
    switch (m_seg)
    {
        case kBottomLeft:
            v->color[0] = kVertexColorFull;
            v->color[1] = 0;
            v->color[2] = 0;
            break;
        case kBottomRight:
            v->color[0] = 0;
            v->color[1] = kVertexColorFull;
            v->color[2] = 0;
            break;
        case kTopLeft:
            v->color[0] = 0;
            v->color[1] = 0;
            v->color[2] = kVertexColorFull;
            break;
        case kTopRight:
            v->color[0] = kVertexColorFull;
            v->color[1] = kVertexColorFull;
            v->color[2] = 0;
            break;

        case kVertDiag:
            if (m_side == kLeft)
            {
                v->color[0] = kVertexColorFull;
                v->color[1] = 0;
                v->color[2] = kVertexColorFull;
            }
            else
            {
                v->color[0] = 0;
                v->color[1] = kVertexColorFull;
                v->color[2] = kVertexColorFull;
            }
            break;

        case kHorizDiag:
            if (m_side == kTop)
            {
                v->color[0] = 0;
                v->color[1] = 0;
                v->color[2] = 0;
            }
            else
            {
                v->color[0] = kVertexColorFull;
                v->color[1] = kVertexColorFull;
                v->color[2] = kVertexColorFull;
            }
            break;

        default:
            return;
    }

    v->color[3] = kDebugWallAlpha;

    v->normal[0] = 0;
    v->normal[1] = kVertexNormalOne;
    v->normal[2] = 0;
    v->normal[3] = 0;

    v[0].vModel.Set(v0[0], v0[1], kDebugWallTop, 1.0f);
    v[1] = v[0];
    v[1].vModel.Set(v1[0], v1[1], kDebugWallTop, 1.0f);
    v[2] = v[0];
    v[2].vModel.Set(v0[0], v0[1], kDebugWallBottom, 1.0f);
    v[3] = v[0];
    v[3].vModel.Set(v1[0], v1[1], kDebugWallBottom, 1.0f);

    v[0].tc.Set(1.0f, -tilerep, 0.0f, 0.0f);
    v[1].tc.Set(1.0f, 0.0f, 0.0f, 0.0f);
    v[2].tc.Set(0.0f, -tilerep, 0.0f, 0.0f);
    v[3].tc.Set(0.0f, 0.0f, 0.0f, 0.0f);

    prc->ModelMatrixId();
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
    prc->TriStrip(v, 4);
}

TileWallsSegment _segTab[kNumTileWallsSegments] = { kBottomLeft, kBottomRight, kTopRight,
                                                    kTopLeft,    kHorizDiag,   kVertDiag };

void ERoomWall::getWallNormalOnSideOfCursor(const EVec3& v0, const EVec3& v1, const EVec2&, EVec2& vNorm)
{
    EVec3 vWallDir = (v1 - v0).Normalize();
    vNorm.x = -vWallDir.y;
    vNorm.y = vWallDir.x;
}

float ERoomWall::GetDistToCursor(const EVec2& vCursorPos)
{
    EVec3 v0 = m_c0.GetEVec3M();
    EVec3 v1 = m_c1.GetEVec3M();
    GetWallDims(m_seg, m_side, v0, v1);

    EVec2 vNorm;
    getWallNormalOnSideOfCursor(v0, v1, vCursorPos, vNorm);

    EVec2 vToCursor(vCursorPos.x - v0.x, vCursorPos.y - v0.y);
    float dist = vToCursor * vNorm;
    return EABS(dist);
}

int ERoomWall::DrawWallpaperPreview(ERC* prc, const EVec2& vCursorPos)
{
    EVec3 v0 = m_c0.GetEVec3M();
    EVec3 v1 = m_c1.GetEVec3M();
    GetWallDims(m_seg, m_side, v0, v1);

    int wallCount;
    if (v0.x == v1.x)
    {
        wallCount = (int)EABS(v0.y - v1.y);
    }
    else
    {
        wallCount = (int)EABS(v0.x - v1.x);
    }

    EVec2 vNorm;
    getWallNormalOnSideOfCursor(v0, v1, vCursorPos, vNorm);
    if (m_seg == kTopRight || m_seg == kBottomRight || m_side == kLeft || m_side == kTop)
    {
        vNorm = -vNorm;
    }

    v0 += EVec3(kPreviewWallOffset * vNorm);
    v1 += EVec3(kPreviewWallOffset * vNorm);

    int tilerep = (int)(v0 - v1).Mag();
    tilerep = EMAX(tilerep, 1);

    EGEVert* v = (EGEVert*)prc->Alloc(4 * sizeof(*v), kVertexDataAlign);

#if defined(EA_PLATFORM_PS2)
    float stepX = (v1.x - v0.x) / tilerep;
    float stepY = (v1.y - v0.y) / tilerep;

    for (int i = 0; i < tilerep; i++)
    {
        v->color[0] = kVertexColorFull;
        v->color[1] = kVertexColorFull;
        v->color[2] = kVertexColorFull;
        v->color[3] = kVertexColorFull;

        v->normal[0] = 0;
        v->normal[1] = kVertexNormalOne;
        v->normal[2] = 0;
        v->normal[3] = EGEVert::kFullBrightness;

        v[0].vModel.Set(v0.x + stepX * i, v0.y + stepY * i, kPreviewWallHeight, 1.0f);
        v[1] = v[0];
        v[1].vModel.Set(v[0].vModel.x + stepX, v[0].vModel.y + stepY, kPreviewWallHeight, 1.0f);
        v[2] = v[0];
        v[2].vModel.Set(v[0].vModel.x, v[0].vModel.y, 0.0f, 1.0f);
        v[3] = v[0];
        v[3].vModel.Set(v[1].vModel.x, v[1].vModel.y, 0.0f, 1.0f);

        v[0].tc.Set(1.0f, -1.0f, 0.0f, 0.0f);
        v[1].tc.Set(1.0f, 0.0f, 0.0f, 0.0f);
        v[2].tc.Set(0.0f, -1.0f, 0.0f, 0.0f);
        v[3].tc.Set(0.0f, 0.0f, 0.0f, 0.0f);

        prc->TriStrip(v, 4);
    }
#else
    v->color[0] = kVertexColorFull;
    v->color[1] = kVertexColorFull;
    v->color[2] = kVertexColorFull;
    v->color[3] = kVertexColorFull;

    v->normal[0] = 0;
    v->normal[1] = kVertexNormalOne;
    v->normal[2] = 0;
    v->normal[3] = EGEVert::kFullBrightness;

    v[0].vModel.Set(v0[0], v0[1], kPreviewWallHeight, 1.0f);
    v[1] = v[0];
    v[1].vModel.Set(v1[0], v1[1], kPreviewWallHeight, 1.0f);
    v[2] = v[0];
    v[2].vModel.Set(v0[0], v0[1], 0.0f, 1.0f);
    v[3] = v[0];
    v[3].vModel.Set(v1[0], v1[1], 0.0f, 1.0f);

    v[0].tc.Set(1.0f, -tilerep, 0.0f, 0.0f);
    v[1].tc.Set(1.0f, 0.0f, 0.0f, 0.0f);
    v[2].tc.Set(0.0f, -tilerep, 0.0f, 0.0f);
    v[3].tc.Set(0.0f, 0.0f, 0.0f, 0.0f);

    prc->TriStrip(v, 4);
#endif

    return wallCount;
}

ERoom::ERoom()
{
    m_listTab[kWallListBottomLeft] = &m_kBottomLeftWalls;
    m_listTab[kWallListBottomRight] = &m_kBottomRightWalls;
    m_listTab[kWallListTopRight] = &m_kTopRightWalls;
    m_listTab[kWallListTopLeft] = &m_kTopLeftWalls;
    m_listTab[kWallListHorizDiagTop] = &m_kHorizDiagWallskTop;
    m_listTab[kWallListHorizDiagBottom] = &m_kHorizDiagWallskBottom;
    m_listTab[kWallListVertDiagLeft] = &m_kVertDiagWallskLeft;
    m_listTab[kWallListVertDiagRight] = &m_kVertDiagWallskRight;
    m_listTab[kWallListFences] = &m_fenceWalls;

    m_bInit = false;
    m_occlusionFadeBeginDist = kOcclusionFadeBeginDist;
    m_occlusionFadeEndDist = kOcclusionFadeEndDist;
}

ERoom::~ERoom()
{
    m_kBottomLeftWalls.SafeDeleteAll();
    m_kBottomRightWalls.SafeDeleteAll();
    m_kTopRightWalls.SafeDeleteAll();
    m_kTopLeftWalls.SafeDeleteAll();
    m_kHorizDiagWallskTop.SafeDeleteAll();
    m_kHorizDiagWallskBottom.SafeDeleteAll();
    m_kVertDiagWallskLeft.SafeDeleteAll();
    m_kVertDiagWallskRight.SafeDeleteAll();
    m_fenceWalls.SafeDeleteAll();
    m_roomLookup.DeleteAll();
    m_roomOcclude.DeleteAll();
    m_bInit = false;
}

void ERoom::InitRoomLookupTab()
{
    m_roomLookup.DeleteAll();
    m_roomOcclude.DeleteAll();

    for (int i = 0; i < kNumWallDirections; i++)
    {
        TNodeList<ERoomWall*>* plist = m_listTab[i];
        if (!plist)
        {
            continue;
        }

        for (NLIteratorPtrType* i = plist->Head(); i; i = ENodeList::Next(i))
        {
            ERoomWall* pData = TNodeList<ERoomWall*>::GetData(i);
            unsigned int roomid = pData->m_roomId;
            RBIteratorPtrType* iRoomList = m_roomLookup.Find(roomid, NULL);
            if (iRoomList)
            {
                TNodeList<ERoomWall*>* pOldList = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
                pOldList->AddTail(pData);
            }
            else
            {
                TNodeList<ERoomWall*>* pNew = new TNodeList<ERoomWall*>(true);
                m_roomLookup.Insert(roomid, pNew, false);
                pNew->AddTail(pData);

                ERoomOcclude* pRoomOcclude = new ERoomOcclude;
                m_roomOcclude.Insert(roomid, pRoomOcclude, false);
            }
        }
    }
}

int ERoom::GetNumWalls(unsigned short room)
{
    int numWalls = 0;
    RBIteratorPtrType* iRoomList = m_roomLookup.Find(room, NULL);
    if (iRoomList)
    {
        TNodeList<ERoomWall*>* plist = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
        if (plist)
        {
            for (NLIteratorPtrType* i = plist->Head(); i; i = ENodeList::Next(i))
            {
                ERoomWall* pData = TNodeList<ERoomWall*>::GetData(i);
                numWalls += pData->CountWalls();
            }
        }
    }

    return numWalls;
}

int ERoom::DrawWallpaperPreview(ERC* prc, unsigned short room, const EVec2& vCursorPos)
{
    prc->ModelMatrixId();
    RBIteratorPtrType* iRoomList = m_roomLookup.Find(room, NULL);
    int wallCount = 0;
    if (iRoomList)
    {
        TNodeList<ERoomWall*>* plist = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
        if (plist)
        {
            for (NLIteratorPtrType* i = plist->Head(); i; i = ENodeList::Next(i))
            {
                ERoomWall* pData = TNodeList<ERoomWall*>::GetData(i);
                wallCount += pData->DrawWallpaperPreview(prc, vCursorPos);
            }
        }
    }

    return wallCount;
}

TNodeList<ERoomWall*>* ERoom::GetWallListByDirection(int dir)
{
    if (dir < 0 || dir >= kNumWallLists)
    {
        return NULL;
    }
    return m_listTab[dir];
}

bool ERoom::IsRoomWallsOpaque(int room, int player)
{
    RBIteratorPtrType* iRoomList = m_roomOcclude.Find(room, NULL);
    if (!iRoomList)
    {
        return false;
    }

    ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomList);
    if (pRoomOcclude)
    {
        return pRoomOcclude->isOpaque[player];
    }
    return false;
}

float ERoom::GetRoomShortDistToCam(int room, int player)
{
    RBIteratorPtrType* iRoomList = m_roomOcclude.Find(room, NULL);
    if (!iRoomList)
    {
        return 0.0f;
    }

    ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomList);
    if (pRoomOcclude)
    {
        return pRoomOcclude->shortDistToCam[player];
    }
    return 0.0f;
}

float ERoom::GetRoomAlpha(int room, int player)
{
    RBIteratorPtrType* iRoomList = m_roomOcclude.Find(room, NULL);
    if (!iRoomList)
    {
        return 0.0f;
    }

    ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomList);
    if (pRoomOcclude)
    {
        return pRoomOcclude->alpha[player];
    }
    return 0.0f;
}

void ERoom::CalAllRoomOpaque(int player)
{
    RBIteratorPtrType* iRoomList = m_roomLookup.Head();
    RBIteratorPtrType* iRoomOcclude = m_roomOcclude.Head();
    for (; iRoomList; iRoomList = ERedBlackTree::Next(iRoomList), iRoomOcclude = ERedBlackTree::Next(iRoomOcclude))
    {
        TNodeList<ERoomWall*>* roomWallList = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
        ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomOcclude);

        pRoomOcclude->isOpaque[player] = true;
        for (NLIteratorPtrType* roomWallListIdx = roomWallList->Head(); roomWallListIdx;
             roomWallListIdx = ENodeList::Next(roomWallListIdx))
        {
            ERoomWall* pRoomWall = TNodeList<ERoomWall*>::GetData(roomWallListIdx);
            if (!pRoomWall->CalWallsOpaque(player))
            {
                pRoomOcclude->isOpaque[player] = false;
                break;
            }
        }
    }
}

bool ERoom::IsRoomRoofOpaque(int room, int player)
{
    RBIteratorPtrType* iRoomList = m_roomOcclude.Find(room, NULL);
    if (!iRoomList)
    {
        return false;
    }

    ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomList);
    if (pRoomOcclude)
    {
        return pRoomOcclude->isRoofOpaque[player];
    }
    return false;
}

void ERoom::CalRoofOpaque(int player)
{
    RBIteratorPtrType* iRoomList = m_roomLookup.Head();
    RBIteratorPtrType* iRoomOcclude = m_roomOcclude.Head();
    const EVec2& vOff = _globals._pCurHouse->GetHouseOff();
    for (; iRoomList; iRoomOcclude = ERedBlackTree::Next(iRoomOcclude), iRoomList = ERedBlackTree::Next(iRoomList))
    {
        EBound3 boundingBox;
        TNodeList<ERoomWall*>* roomWallList = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
        ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomOcclude);

        NLIteratorPtrType* iRoomWallList = roomWallList->Head();
        bool bFirst = true;
        for (; iRoomWallList; iRoomWallList = ENodeList::Next(iRoomWallList))
        {
            ERoomWall* pRoomWall = TNodeList<ERoomWall*>::GetData(iRoomWallList);
            EVec3 vec(0.0f);
            EVec3 vec1(0.0f);
            vec.x = pRoomWall->m_c0.GetY() + vOff.y;
            vec.y = pRoomWall->m_c0.GetX() + vOff.x;
            vec1.x = pRoomWall->m_c1.GetY() + vOff.y;
            vec1.y = pRoomWall->m_c1.GetX() + vOff.x;

            if (bFirst)
            {
                boundingBox = vec;
                bFirst = false;
            }
            else
            {
                boundingBox += vec;
            }
            boundingBox += vec1;
        }

        pRoomOcclude->isRoofOpaque[player] = false;
        ERLevel* level = _globals._pCurHouse->GetRLevel();
        for (int i = 0; i < level->m_numRoofs; i++)
        {
            EBound3 roofBound(level->m_roofs[i]->GetBounds());
            roofBound.vMin.z = 0.0f;
            roofBound.vMax.z = 0.0f;
            if (boundingBox.IsWithin(roofBound) && level->m_roofs[i]->GetInstAlpha() == 1.0f)
            {
                pRoomOcclude->isRoofOpaque[player] = true;
                break;
            }
        }
    }
}

void ERoom::CalShortDistToCam(int player)
{
    RBIteratorPtrType* iRoomList = m_roomLookup.Head();
    RBIteratorPtrType* iRoomOcclude = m_roomOcclude.Head();
    for (; iRoomList; iRoomList = ERedBlackTree::Next(iRoomList), iRoomOcclude = ERedBlackTree::Next(iRoomOcclude))
    {
        TNodeList<ERoomWall*>* roomWallList = TRedBlackTree<int, TNodeList<ERoomWall*>*>::GetValue(iRoomList);
        ERoomOcclude* pRoomOcclude = TRedBlackTree<int, ERoomOcclude*>::GetValue(iRoomOcclude);

        pRoomOcclude->shortDistToCam[player] = kMaxDistToCam;
        for (NLIteratorPtrType* roomWallListIdx = roomWallList->Head(); roomWallListIdx;
             roomWallListIdx = ENodeList::Next(roomWallListIdx))
        {
            ERoomWall* pRoomWall = TNodeList<ERoomWall*>::GetData(roomWallListIdx);
            float dist = pRoomWall->CalShortDistToCam(player);
            if (dist < pRoomOcclude->shortDistToCam[player])
            {
                pRoomOcclude->shortDistToCam[player] = dist;
            }
        }

        pRoomOcclude->alpha[player] = (m_occlusionFadeBeginDist - pRoomOcclude->shortDistToCam[player]) /
                                      (m_occlusionFadeBeginDist - m_occlusionFadeEndDist);
        if (pRoomOcclude->alpha[player] < 0.0f)
        {
            pRoomOcclude->alpha[player] = 0.0f;
        }
        else if (pRoomOcclude->alpha[player] > 1.0f)
        {
            pRoomOcclude->alpha[player] = 1.0f;
        }
    }
}

void SetAllUpOrDownForList(bool up, TNodeList<ERoomWall*>& list)
{
    const bool forceUpdate = true;
    for (NLIteratorPtrType* i = list.Head(); i; i = ENodeList::Next(i))
    {
        ERoomWall* pData = TNodeList<ERoomWall*>::GetData(i);
        pData->SetWallUpDownMode(up ? WallUp : WallDown, forceUpdate);
    }
}

void ERoom::SetWallState(EWallUpDownStateType state)
{
    bool up = state == WallUp || state == WallFade;
    SetAllUpOrDownForList(up, m_kBottomLeftWalls);
    SetAllUpOrDownForList(up, m_kBottomRightWalls);
    SetAllUpOrDownForList(up, m_kTopRightWalls);
    SetAllUpOrDownForList(up, m_kTopLeftWalls);
    SetAllUpOrDownForList(up, m_kHorizDiagWallskTop);
    SetAllUpOrDownForList(up, m_kHorizDiagWallskBottom);
    SetAllUpOrDownForList(up, m_kVertDiagWallskLeft);
    SetAllUpOrDownForList(up, m_kVertDiagWallskRight);
}

bool EIWallPart::DoFadeCollisonWallList(TrapezoidFade&, EVec3&, TNodeList<EIWallPart*>& list)
{
    NLIteratorPtrType* iter = list.Head();
    bool oneFaded = false;
    float fAlpha = 1.0f;
    for (; iter; iter = ENodeList::Next(iter))
    {
        EIWallPart* pData = TNodeList<EIWallPart*>::GetData(iter);
        if (pData->m_forceFadeOff)
        {
            fAlpha = 1.0f;
        }
        else
        {
            EBound3 wallBounds(pData->GetBounds());
            fAlpha = _interestFade.CalcAlpha(wallBounds);
            fAlpha = g_heightFade.GetWallAlpha(fAlpha);
        }

        pData->m_upperAlpha[EInstance::GetContext()] = fAlpha;

        if (fAlpha == 1.0f)
        {
            pData->SetWallState(WallUp, false);
        }
        else
        {
            oneFaded = true;
            pData->SetWallState(fAlpha > 0.0f ? WallFade : WallDown, false);
        }
    }

    return oneFaded;
}

void EIWallPart::DoFadeCollisonForList(TrapezoidFade& interestFade, TNodeList<ERoomWall*>& list)
{
    for (NLIteratorPtrType* iter = list.Head(); iter; iter = ENodeList::Next(iter))
    {
        ERoomWall* pData = TNodeList<ERoomWall*>::GetData(iter);
        DoFadeCollisonWallList(interestFade, pData->m_vNormal, pData->m_wallInstances);
    }
}

void ERoom::UpdateWallFade(int player)
{
    if (!_gd.m_bUpdateWalls || !_globals._pCurHouse)
    {
        return;
    }

    if (_globals._pCurHouse->GetWallUpDownState() == WallFade)
    {
        if (!_globals._pCurCam)
        {
            return;
        }

        if (s_wallFadeParms->m_fade)
        {
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kBottomLeftWalls);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kBottomRightWalls);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kTopRightWalls);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kTopLeftWalls);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kHorizDiagWallskTop);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kHorizDiagWallskBottom);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kVertDiagWallskLeft);
            EIWallPart::DoFadeCollisonForList(_interestFade, m_kVertDiagWallskRight);
        }
    }

    CalAllRoomOpaque(player);
    CalRoofOpaque(player);
    CalShortDistToCam(player);
}

void ERoom::Init()
{
    int wallcount = 0;
    int tilecount = 0;
    ProcStandardWalls(true, wallcount, tilecount, true);
    ProcStandardWalls(false, wallcount, tilecount, true);
    ProcDiagonalWalls(wallcount, tilecount, true);

    InitRoomLookupTab();
    ERoomWall::m_wallCount = wallcount;
    ERoomWall::m_tileCount = tilecount;
    SetWallState(_globals._pCurHouse->GetWallUpDownState());
}

void ERoom::ProcStandardWalls(bool row, int& wallcount, int& tilecount, bool doAlloc)
{
    cFixedWorld* gWorld = GetFixedWorld();
    int dir = row ? 0 : 1;
    ProcStandardWallsInfo listTab[2][2] = { { { &m_kTopLeftWalls, kTopLeft }, { &m_kBottomRightWalls, kBottomRight } },
                                            { { &m_kTopRightWalls, kTopRight },
                                              { &m_kBottomLeftWalls, kBottomLeft } } };

    ERoomWallPtr curEWall;
    for (int k = 0; k < 2; k++)
    {
        int size1 = gWorld->GetXSize();
        int size2 = gWorld->GetYSize();
        if (!row)
        {
            eastl::swap(size1, size2);
        }

        for (int i = 0; i < size1; i++)
        {
            TNodeList<ERoomWall*>& curList = *listTab[dir][k].pSegWallList;
            TileWallsSegment theSeg = listTab[dir][k].seg;
            int segidx = log2down(theSeg);

            for (int j = 0; j < size2; j++)
            {
                CTilePt thePt(0, 0, 1);
                if (row)
                {
                    thePt.Set(i, j, 1);
                }
                else
                {
                    thePt.Set(j, i, 1);
                }

                TileWalls walls = gWorld->GetWall(thePt);
                ProcessCell(curList, curEWall, thePt, theSeg, kNotSpecified, walls, segidx, wallcount, tilecount,
                            doAlloc);
            }

            if (!doAlloc)
            {
                curEWall.Delete();
            }
            curEWall.SetPtr(NULL);
        }
    }
}

void ERoom::ProcDiagonalWalls(int& wallcount, int& tilecount, bool doAlloc)
{
    cFixedWorld* gWorld = GetFixedWorld();
    int xSize = gWorld->GetXSize();
    int ySize = gWorld->GetYSize();
    int jend = xSize > ySize ? xSize : ySize;

    ERoomWallPtr curEWall[2];
    for (int k = 0; k < 2; k++)
    {
        int jstart = 0;
        for (int i = 0; i < 2; i++)
        {
            for (int j = jstart; j < jend; j++)
            {
                int xstart;
                int ystart;
                if (i)
                {
                    xstart = 0;
                    ystart = j;
                }
                else
                {
                    xstart = j;
                    ystart = 0;
                }

                int x = xstart;
                int y = ystart;
                if (x >= xSize || y >= ySize)
                {
                    break;
                }

                for (; x < xSize && y < ySize; x++, y++)
                {
                    if (k == 0)
                    {
                        CTilePt thePoint(xSize - x - 1, y, 1);
                        TileWalls walls = gWorld->GetWall(thePoint);
                        ProcessCell(m_kHorizDiagWallskTop, curEWall[0], thePoint, kHorizDiag, kTop, walls,
                                    kHorizDiagSegIndex, wallcount, tilecount, doAlloc);
                        ProcessCell(m_kHorizDiagWallskBottom, curEWall[1], thePoint, kHorizDiag, kBottom, walls,
                                    kHorizDiagSegIndex, wallcount, tilecount, doAlloc);
                    }
                    else
                    {
                        CTilePt thePoint(x, y, 1);
                        TileWalls walls = gWorld->GetWall(thePoint);
                        ProcessCell(m_kVertDiagWallskLeft, curEWall[0], thePoint, kVertDiag, kRight, walls,
                                    kVertDiagSegIndex, wallcount, tilecount, doAlloc);
                        ProcessCell(m_kVertDiagWallskRight, curEWall[1], thePoint, kVertDiag, kLeft, walls,
                                    kVertDiagSegIndex, wallcount, tilecount, doAlloc);
                    }
                }

                if (!doAlloc)
                {
                    curEWall[0].Delete();
                    curEWall[1].Delete();
                }

                curEWall[0].SetPtr(NULL);
                curEWall[1].SetPtr(NULL);
            }
            jstart++;
        }
    }
}

void ERoom::ProcessCell(TNodeList<ERoomWall*>& curList,
                        ERoomWallPtr& curEWall,
                        CTilePt& thePt,
                        TileWallsSegment theSeg,
                        DiagonalSideSelector side,
                        TileWalls& walls,
                        int segidx,
                        int& wallcount,
                        int& tilecount,
                        bool doAlloc)
{
    bool hasWall = walls.HasWall(theSeg);
    bool isFence = hasWall ? IsFenceStyle(walls.GetStyle(theSeg)) : false;
    if (hasWall && IsGateStyle(walls.GetStyle(theSeg)))
    {
        return;
    }

    if (hasWall && !isFence)
    {
        if (curEWall.GetPtr() == NULL)
        {
            if (doAlloc)
            {
                curEWall.SetPtr(new ERoomWall(theSeg, side, thePt, doAlloc));
                curList.AddTail(curEWall.GetPtr());
            }
            else
            {
                curEWall.Delete();
                curEWall.SetPtr(new ERoomWall(theSeg, side, thePt, doAlloc));
            }

            wallcount++;
            tilecount++;
        }
        else if (_WallSplitTestFnTab[segidx](walls, thePt))
        {
            if (doAlloc)
            {
                curEWall.SetPtr(new ERoomWall(theSeg, side, thePt, doAlloc));
                curList.AddTail(curEWall.GetPtr());
            }
            else
            {
                curEWall.Delete();
                curEWall.SetPtr(new ERoomWall(theSeg, side, thePt, doAlloc));
            }

            wallcount++;
            tilecount++;
        }
        else
        {
            if (doAlloc)
            {
                curEWall.GetPtr()->AddTile(thePt, walls, theSeg, side, doAlloc);
            }

            tilecount++;
        }
    }
    else if (isFence)
    {
        if (doAlloc && !(theSeg == kTopRight || theSeg == kTopLeft))
        {
            WallStyle style = walls.GetStyle(theSeg);
            m_fenceWalls.AddTail(new EFenceWall(theSeg, thePt, style));
        }
        else if (!doAlloc)
        {
            curEWall.Delete();
        }

        curEWall.SetPtr(NULL);
    }
    else if (curEWall.GetPtr())
    {
        if (!doAlloc)
        {
            curEWall.Delete();
        }

        curEWall.SetPtr(NULL);
    }
}

ERoomWallBuildReturnCode ERoom::PreviewWallBuild(bool testFences)
{
    GetFixedWorld()->ComputeRooms(0);

    int nRooms = 0;
    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr =
        roomlist.begin();

    int maxRoomId = pRoomman->GetMaxRoomId();
    if (maxRoomId > ELightGrid::kMaxRooms - 1)
    {
        return kERoomWallBuild_TooManyRooms;
    }

    for (; roomItr != roomlist.end(); roomItr++)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (pRoom->Used() && !pRoom->IsOutside())
        {
            nRooms++;
        }
    }

    if (nRooms >= kMaxInsideRooms)
    {
        return kERoomWallBuild_TooManyRooms;
    }

    if (testFences)
    {
        int nfences = 0;
        cFixedWorld& world = *GetFixedWorld();
        int xSize = world.GetXSize() - 1;
        int ySize = world.GetYSize() - 1;
        CTilePt point;
        TileWalls walls;
        point.mLevel = 1;

        for (unsigned char x = 1; x < xSize; x++)
        {
            for (unsigned char y = 1; y < ySize; y++)
            {
                point.mX = x;
                point.mY = y;
                walls = world.GetWall(point);
                for (TileWallsSegment seg = walls.First(); seg != kNoWalls; seg = walls.Next(seg))
                {
                    bool isSide = (seg == kTopRight || seg == kTopLeft);
                    if (!isSide && IsFenceStyle(walls.GetStyle(seg)))
                    {
                        nfences++;
                    }
                }
            }
        }

        if (nfences >= kMaxFences)
        {
            return kERoomWallBuild_TooManyFences;
        }
        return kERoomWallBuild_Success;
    }

    int wallcount = 0;
    int tilecount = 0;
    ProcStandardWalls(true, wallcount, tilecount, false);
    ProcStandardWalls(false, wallcount, tilecount, false);
    ProcDiagonalWalls(wallcount, tilecount, false);
    if (wallcount >= kMaxWalls)
    {
        return kERoomWallBuild_TooManyWalls;
    }
    if (tilecount >= kMaxWallTiles)
    {
        return kERoomWallBuild_TooManyWalls;
    }

    return kERoomWallBuild_Success;
}

int ERoomWall::CountWalls()
{
    int count = 0;
    for (NLIteratorPtrType* i = m_wallInstances.Head(); i != NULL; i = ENodeList::Next(i))
    {
        EIWallPart* pData = TNodeList<EIWallPart*>::GetData(i);
        if (pData)
        {
            count++;
        }
    }
    return count;
}

bool ERoomWall::HasSegment(TileWallsSegment seg, CTilePt& c0, CTilePt& c1) const
{
    if (m_seg != seg)
    {
        return false;
    }
    if (m_c0 == m_c1 && c0 == c1 && c0 == m_c0)
    {
        return true;
    }

    eCTilePtDir tileDir = CTilePt::GetTileDirection(m_c0, m_c1);
    bool c0in = false;
    bool c1in = false;
    CTilePt cCur(m_c0);
    cCur = cCur + CTilePt::sDirections[tileDir];
    while (cCur != m_c1)
    {
        if (!c0in && cCur == c0)
        {
            c0in = true;
        }
        if (!c1in && cCur == c1)
        {
            c1in = true;
        }

        cCur = cCur + CTilePt::sDirections[tileDir];
    }

    if (!c0in && cCur == c0)
    {
        c0in = true;
    }
    if (!c1in && cCur == c1)
    {
        c1in = true;
    }

    if (c0in && c1in)
    {
        return true;
    }
    return false;
}

int ERoomWall::DeleteWallAtTile(CTilePt& tile)
{
    cFixedWorld& world = *GetFixedWorld();
    CTilePt adjTile;
    TileWalls walls = world.GetWall(tile);
    E_ASSERT(walls.HasWall(m_seg));

    int ObjectID = 0;
    WallStyle style = walls.GetStyle(m_seg);
    if ((IsDoorStyle(style) || IsWindowStyle(style)) && ERoom::KillArchitecturalObject(tile, m_seg, ObjectID, false))
    {
        return ObjectID;
    }

    if ((m_seg == kHorizDiag || m_seg == kVertDiag) && world.GetFloor(tile) == kDummyFloor)
    {
        world.SetFloor(tile, walls.GetFloorValue(m_seg == kHorizDiag ? kBottom : kRight));
    }

    walls.RemoveWall(m_seg);
    world.SetWall(tile, walls);
    return ObjectID;
}

void ERoomWall::RemoveWallsFromWorld()
{
    eCTilePtDir tileDir = CTilePt::GetTileDirection(m_c0, m_c1);
    CTilePt cCur(m_c0);
    DeleteWallAtTile(cCur);
    cCur = cCur + CTilePt::sDirections[tileDir];

    if (m_c0 != m_c1)
    {
        while (cCur != m_c1)
        {
            DeleteWallAtTile(cCur);
            cCur = cCur + CTilePt::sDirections[tileDir];
        }
        DeleteWallAtTile(cCur);
    }
}

ERoomWall* ERoom::FindWallContainingSegment(TNodeList<ERoomWall*>& list,
                                            TileWallsSegment seg,
                                            CTilePt& c0,
                                            CTilePt& c1) const
{
    for (NLIteratorPtrType* i = list.Head(); i; i = ENodeList::Next(i))
    {
        ERoomWall* pData = TNodeList<ERoomWall*>::GetData(i);
        if (pData->HasSegment(seg, c0, c1))
        {
            return pData;
        }
    }
    return NULL;
}

EIWallPart* ERoomWall::GetWallAtTile(CTilePt& tile)
{
    NLIteratorPtrType* i = m_wallInstances.Head();
    while (i != NULL)
    {
        EIWallPart* pData = TNodeList<EIWallPart*>::GetData(i);
        CTilePt pt;
        pData->GetPoint(pt, false);
        if (tile.mX == pt.mX && tile.mY == pt.mY)
        {
            return pData;
        }

        i = ENodeList::Next(i);
    }
    return NULL;
}

EIWallPart* ERoom::GetWallFromTileAndSegment(TileWallsSegment seg, CTilePt& c0) const
{
    for (int i = 0; i < kNumStandardWallDirections; i++)
    {
        TNodeList<ERoomWall*>* pList = m_listTab[i];
        if (!pList || !pList->Head())
        {
            continue;
        }

        ERoomWall* pTempWall = TNodeList<ERoomWall*>::GetData(pList->Head());
        if (pTempWall->m_seg != seg)
        {
            continue;
        }

        for (NLIteratorPtrType* nli = pList->Head(); nli != NULL; nli = ENodeList::Next(nli))
        {
            ERoomWall* pCurWall = TNodeList<ERoomWall*>::GetData(nli);
            EIWallPart* pRetVal = pCurWall->GetWallAtTile(c0);
            if (pRetVal)
            {
                return pRetVal;
            }
        }
        return NULL;
    }
    return NULL;
}

void ERoom::DeleteERoomWallContainingSegment(TileWallsSegment seg, CTilePt& c0, CTilePt& c1)
{
    switch (seg)
    {
        case kTopLeft:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kTopLeftWalls, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        case kTopRight:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kTopRightWalls, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        case kBottomRight:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kBottomRightWalls, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        case kBottomLeft:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kBottomLeftWalls, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        case kHorizDiag:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kHorizDiagWallskBottom, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        case kVertDiag:
        {
            ERoomWall* pWall = FindWallContainingSegment(m_kVertDiagWallskRight, seg, c0, c1);
            if (pWall)
            {
                pWall->RemoveWallsFromWorld();
            }
            break;
        }
        default:
            break;
    }
}

int ERoom::DeleteWallAtTile(const CTilePt& inTile, TileWalls& theWalls, TileWallsSegment theSeg)
{
    cFixedWorld* gWorld = GetFixedWorld();
    CTilePt adjTile;
    int ObjectID = 0;
    WallStyle style = theWalls.GetStyle(theSeg);
    if ((IsDoorStyle(style) || IsWindowStyle(style)) && KillArchitecturalObject(inTile, theSeg, ObjectID, false))
    {
        return ObjectID;
    }

    if ((theSeg == kHorizDiag || theSeg == kVertDiag) && gWorld->GetFloor(inTile) == kDummyFloor)
    {
        gWorld->SetFloor(inTile, theWalls.GetFloorValue(theSeg == kHorizDiag ? kBottom : kRight));
    }

    theWalls.RemoveWall(theSeg);
    gWorld->SetWall(inTile, theWalls);
    return ObjectID;
}

bool ERoom::KillArchitecturalObject(const CTilePt& pt, TileWallsSegment seg, int& ObjectId, bool doKill)
{
    bool result = false;
    ObjectId = 0;

    cXObject* obj = NULL;
    ObjectIterator i(pt, ObjectIterator::kAll);
    for (; !i.finished(); ++i)
    {
        cXObject* thisobj = *i;
        if (thisobj->GetType() != kObjTypePortal || thisobj->GetType() == kObjTypePerson)
        {
            continue;
        }

        short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
        short objDir = thisobj->GetData(cXObject::kObjDataDirection);
        TileWallsSegment rotseg =
            TileWalls::RotateSegment(seg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
        if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagRequireTopLeft)) ||
            (rotseg == kBottomLeft && (wflags & kWallPlacementFlagRequireBottomLeft)) ||
            (rotseg == kTopRight && (wflags & kWallPlacementFlagRequireTopRight)) ||
            (rotseg == kBottomRight && (wflags & kWallPlacementFlagRequireBottomRight)))
        {
            obj = thisobj;
            break;
        }
    }

    if (obj)
    {
        ObjectId = obj->GetDef()->guid;
        if (doKill)
        {
            GetObjectModule()->KillObject(obj->GetID());
        }
        result = true;
    }

    return result;
}

WallFadeParms::WallFadeParms(char*, float nearDist, float farDist, bool b3d)
    : m_fade(true)
    , m_fadeDistFarSideOfFadeLine(farDist)
    , m_fadeDistNearSideOfFadeLine(nearDist)
    , m_fadeMinAlpha(0.05f)
    , m_fadeMaxAlpha(1.0f)
    , m_fadeLowAlpha(0.0f)
    , m_trapWidthAtCursor(2.55f)
    , m_trapWidthAtEye(15.0f)
    , m_3d(b3d)
{
    m_fadeRange = m_fadeDistFarSideOfFadeLine - m_fadeDistNearSideOfFadeLine;
    m_fadeRecipricalRange = 1.0f / m_fadeRange;
}

void WallFadeParms::Validate()
{
    // POTENTIAL RETAIL BUG: tests cursor, sets eye
    if (m_trapWidthAtCursor < m_fadeDistNearSideOfFadeLine)
    {
        m_trapWidthAtEye = m_fadeDistNearSideOfFadeLine;
    }
    if (m_fadeDistFarSideOfFadeLine < m_fadeDistNearSideOfFadeLine)
    {
        m_fadeDistFarSideOfFadeLine = m_fadeDistNearSideOfFadeLine;
    }

    m_fadeRange = m_fadeDistFarSideOfFadeLine - m_fadeDistNearSideOfFadeLine;
    m_fadeRecipricalRange = 1.0f / m_fadeRange;
}
