#include "target/game/simulator/core/world.h"
#include "common/base/core/e_debug.h"
#include "target/game/global.h"
#include "target/game/simulator/core/tilewallstorage.h"
#include "target/game/simulator/core/tilewalls.h"
#include "target/game/level/e_bitarray2d.h"
#include "target/game/influencemap.h"
#include "target/game/simulator/core/passiveinfluencemap.h"
#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/interactor/floortile.h"
#include "target/game/walltile.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/collisionmap.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eorhouse.h"
#include "target/game/iobjectman.h"
#include "target/game/isiminstance.h"
#include "target/game/simulator/core/object.h"
#include "target/game/level/wallpost.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/ui/targets/fencedata.h"
#include "common/base/e_standard_macros.h"

inline CWallArray::CWallArray(int xSize, int ySize) : cArray<TileWallStorage>(xSize, ySize) {}

inline CFloorArray::CFloorArray(int xSize, int ySize) : cArray<unsigned char>(xSize, ySize) {}

static const int kMinWorldSize = 8;
static const int kDefaultWorldSize = 39;
static const int kBuildingBorder = 2;

static short kFlagLayrerRsrcID = 8;
static short kExtFloorRsrcID = 11;
static short kExtWallRsrcID = 12;

unsigned char GetFenceNumber(WallStyle style)
{
    const FenceSet& fenceSet = _globals.GetFenceSet();
    int index = -1;
    int count = fenceSet.size();
    for (int i = 0; i < count; i++)
    {
        const FenceData* fence = fenceSet[i];
        if (fence && fence->type == style)
        {
            index = i;
        }
    }
    return index + 1;
}

void AddWallCost(const TileWallStorage& wall, int& cost)
{
    const WallSet& wallSet = _globals.GetWallSet();
    cost += wallSet[wall.mTopLeftPattern]->cost;
    cost += wallSet[wall.mTopRightPattern]->cost;
    cost += wallSet[wall.mBottomLeftPattern]->cost;
    cost += wallSet[wall.mBottomRightPattern]->cost;

    const FenceSet& fenceSet = _globals.GetFenceSet();
    int count = fenceSet.size();
    for (int i = 0; i < count; i++)
    {
        if (fenceSet[i] && fenceSet[i]->type == wall.mTopLeftStyle)
        {
            cost += fenceSet[i]->cost;
        }
        if (fenceSet[i] && fenceSet[i]->type == wall.mTopRightStyle)
        {
            cost += fenceSet[i]->cost;
        }
    }
}

cFixedWorld::cFixedWorld(int xSize, int ySize)
{
    fXSize = 0;
    fYSize = 0;
    m_FloorLayer = NULL;
    m_RoomLayer = NULL;
    m_FlagLayer = NULL;
    m_influenceMap = NULL;
    m_passiveInfluenceMap = NULL;
    m_WallLayer = NULL;
    m_WallUndoBuffer = NULL;
    m_FloorUndoBuffer = NULL;
    SetSize(xSize, ySize, false);
    TileWalls::GenerateRotationLookups();
}

cFixedWorld::~cFixedWorld() { DeleteArrays(); }

bool cFixedWorld::SetSize(int newXSize, int newYSize, bool bRetainOldData)
{
    CFloorArray* pNewFloorLayer;

    if (fXSize == newXSize && fYSize == newYSize)
    {
        return true;
    }

    if (newXSize > GetMaxSize() || newYSize > GetMaxSize() || newXSize < kMinWorldSize || newYSize < kMinWorldSize)
    {
        return false;
    }

    if (bRetainOldData)
    {
        pNewFloorLayer = new CFloorArray(newXSize, newYSize);
        cArray<unsigned char>* pNewFlagLayer = new cArray<unsigned char>(newXSize, newYSize);
        CWallArray* pNewWallLayer = new CWallArray(newXSize, newYSize);

        int copyXSize = (fXSize < newXSize) ? fXSize : newXSize;
        int copyYSize = (fYSize < newYSize) ? fYSize : newYSize;
        int x;
        int y;
        for (y = 0; y < copyYSize; y++)
        {
            for (x = 0; x < copyXSize; x++)
            {
                (*pNewFloorLayer)[x][y] = (*m_FloorLayer)[x][y];
                (*pNewFlagLayer)[x][y] = (*m_FlagLayer)[x][y];
                (*pNewWallLayer)[x][y] = (*m_WallLayer)[x][y];
            }
        }

        for (y = 0; y < copyYSize; y++)
        {
            (*pNewWallLayer)[copyXSize - 1][y].Clear();
            (*pNewWallLayer)[copyXSize - 2][y].mSegments &= ~kBottomRight;
        }
        for (x = 0; x < copyXSize; x++)
        {
            (*pNewWallLayer)[x][copyYSize - 1].Clear();
            (*pNewWallLayer)[x][copyYSize - 2].mSegments &= ~kBottomLeft;
        }

        DeleteArrays();
        m_FloorLayer = pNewFloorLayer;
        m_FlagLayer = pNewFlagLayer;
        m_WallLayer = pNewWallLayer;
    }
    else
    {
        DeleteArrays();
        m_FloorLayer = new CFloorArray(newXSize, newYSize);
        m_FlagLayer = new cArray<unsigned char>(newXSize, newYSize);
        m_WallLayer = new CWallArray(newXSize, newYSize);
    }

    m_RoomLayer = new cArray<unsigned short>(newXSize, newYSize);
    m_influenceMap = new InfluenceMap(newXSize, newYSize);
    m_passiveInfluenceMap = new PassiveInfluenceMap(newXSize, newYSize);
    fXSize = newXSize;
    fYSize = newYSize;
    return true;
}

void cFixedWorld::DeleteArrays()
{
    SAFE_DELETE(m_FloorLayer);
    SAFE_DELETE(m_WallLayer);
    SAFE_DELETE(m_RoomLayer);
    SAFE_DELETE(m_FlagLayer);
    SAFE_DELETE(m_influenceMap);
    SAFE_DELETE(m_passiveInfluenceMap);
    SAFE_DELETE(m_WallUndoBuffer);
    SAFE_DELETE(m_FloorUndoBuffer);
}

int cFixedWorld::Save(iResFile* file, int)
{
    int err = m_FloorLayer->WriteToDisk(file, 'Arry', kExtFloorRsrcID, true);
    if (err != 0)
    {
        return err;
    }

    // POTENTIAL RETAIL BUG: wall error never checked
    err = m_WallLayer->WriteToDisk(file, 'Arry', kExtWallRsrcID, true);
    err = m_FlagLayer->WriteToDisk(file, 'Arry', kFlagLayrerRsrcID, true);
    if (err != 0)
    {
        return err;
    }

    return 0;
}

int cFixedWorld::Load(iResFile* file, int)
{
    int err = m_FloorLayer->ReadFromDisk(file, 'Arry', kExtFloorRsrcID, NULL);
    if (err != 0)
    {
        return err;
    }

    err = m_WallLayer->ReadFromDisk(file, 'Arry', kExtWallRsrcID, NULL);
    if (err != 0)
    {
        return err;
    }

    err = m_FlagLayer->ReadFromDisk(file, 'Arry', kFlagLayrerRsrcID, NULL);
    if (err != 0)
    {
        return err;
    }

    int xSize = m_FloorLayer->GetXSize();
    int ySize = m_FloorLayer->GetYSize();

    ERLevel* pLevel = _globals._pCurHouse->GetRLevel();
    if (pLevel && pLevel->m_pTilesBuildable && pLevel->m_pTilesSimRoutable && pLevel->m_pTilesWater)
    {
        bool bHaveRoutableBits = false;
        if (pLevel->m_pTilesSimRoutable->GetXSize() && pLevel->m_pTilesSimRoutable->GetYSize())
        {
            bHaveRoutableBits = true;
        }

        pLevel->m_WallPostCollection.m_xOffset = pLevel->m_pTilesBuildable->m_xOffset;
        pLevel->m_WallPostCollection.m_xSize = pLevel->m_pTilesBuildable->m_xSize;
        pLevel->m_WallPostCollection.m_yOffset = pLevel->m_pTilesBuildable->m_yOffset;
        pLevel->m_WallPostCollection.m_ySize = pLevel->m_pTilesBuildable->m_ySize;

        for (unsigned char y = 0; y < xSize; y++)
        {
            for (unsigned char x = 0; x < ySize; x++)
            {
                CTilePt tile(y, x, 0);
                unsigned char flags = GetFlags(tile);
                if (!bHaveRoutableBits)
                {
                    flags &= ~(kTileFlagNotRoutable | kTileFlagNotEditable);
                }
                else
                {
                    flags |= kTileFlagNotRoutable | kTileFlagNotEditable;
                    if (pLevel->m_pTilesSimRoutable->Get(x, y))
                    {
                        flags &= ~(kTileFlagNotRoutable | kTileFlagNotEditable);
                    }
                }

                flags &= ~kTileFlagBuildable;
                if (pLevel->m_pTilesBuildable->Get(x, y))
                {
                    flags |= kTileFlagBuildable;
                }

                flags &= ~kTileFlagWater;
                if (pLevel->m_pTilesWater->Get(x, y))
                {
                    flags |= kTileFlagWater;
                }
                SetFlags(tile, flags);
            }
        }

        SAFE_DELETE(pLevel->m_pTilesBuildable);
        SAFE_DELETE(pLevel->m_pTilesSimRoutable);
        SAFE_DELETE(pLevel->m_pTilesWater);
    }

    E_ASSERT(
        m_FloorLayer->GetXSize() == m_WallLayer->GetXSize() && m_FloorLayer->GetXSize() == m_FlagLayer->GetXSize() &&
        m_FloorLayer->GetYSize() == m_WallLayer->GetYSize() && m_FloorLayer->GetYSize() == m_FlagLayer->GetYSize());

    if (xSize != fXSize || ySize != fYSize)
    {
        if (m_RoomLayer)
        {
            delete m_RoomLayer;
        }
        m_RoomLayer = new cArray<unsigned short>(xSize, ySize);

        if (m_influenceMap)
        {
            delete m_influenceMap;
        }
        m_influenceMap = new InfluenceMap(xSize, ySize);

        if (m_passiveInfluenceMap)
        {
            delete m_passiveInfluenceMap;
        }
        m_passiveInfluenceMap = new PassiveInfluenceMap(xSize, ySize);

        fXSize = xSize;
        fYSize = ySize;
    }

    CollisionMap::ResetCollisionMap();
    return 0;
}

TileWalls cFixedWorld::GetWall(const CTilePt& inPt)
{
    int x = inPt.GetX();
    int y = inPt.GetY();

    if (m_WallLayer == NULL)
    {
        return TileWalls();
    }
    if (fXSize != m_WallLayer->GetXSize() || fYSize != m_WallLayer->GetYSize())
    {
        return TileWalls();
    }
    if ((x >= 0 && x <= m_WallLayer->GetXSize() - 1) == false || (y >= 0 && y <= m_WallLayer->GetYSize() - 1) == false)
    {
        return TileWalls();
    }

    TileWalls someWalls((*m_WallLayer)[x][y], x > 0 ? (*m_WallLayer)[x - 1][y].HasDiagonal() : false,
                        y > 0 ? (*m_WallLayer)[x][y - 1].HasDiagonal() : false,
                        y < fYSize - 1 ? (*m_WallLayer)[x][y + 1].HasDiagonal() : false,
                        x < fXSize - 1 ? (*m_WallLayer)[x + 1][y].HasDiagonal() : false);

    if (y < fYSize - 1)
    {
        if ((*m_WallLayer)[x][y + 1].mSegments & kTopRight)
        {
            someWalls.SetStyle((WallStyle)(*m_WallLayer)[x][y + 1].mTopRightStyle, kBottomLeft);
            someWalls.SetPlacement(
                (TileWalls::SheerPlacement)(((*m_WallLayer)[x][y + 1].mPlacement >> TileWalls::kPlacementBits) &
                                            TileWalls::kBoth),
                kBottomLeft);
        }
    }

    if (x < fXSize - 1)
    {
        if ((*m_WallLayer)[x + 1][y].mSegments & kTopLeft)
        {
            someWalls.SetStyle((WallStyle)(*m_WallLayer)[x + 1][y].mTopLeftStyle, kBottomRight);
            someWalls.SetPlacement((TileWalls::SheerPlacement)((*m_WallLayer)[x + 1][y].mPlacement & TileWalls::kBoth),
                                   kBottomRight);
        }
    }

    return someWalls;
}

void cFixedWorld::SetWall(const CTilePt& inLocation, TileWalls inWalls)
{
    if (Globs::s_handlingPlacementObject)
    {
        return;
    }

    inWalls.ConvertToWorldCoords();
    int x = inLocation.GetX();
    int y = inLocation.GetY();
    TileWallStorage& walls = (*m_WallLayer)[x][y];

    if (inWalls.HasWall(kHorizDiag))
    {
        E_ASSERT(!inWalls.HasWall(kVertDiag));
        walls.mSegments = kHorizDiag;
        walls.mDiagonalStyle = inWalls.GetStyle(kHorizDiag);
        walls.mDiagTopLeftPattern = inWalls.GetPattern(kHorizDiag, kTop);
        walls.mDiagBottomRightPattern = inWalls.GetPattern(kHorizDiag, kBottom);
        walls.mTopLeftStyle = inWalls.GetFloorValue(kTop);
        walls.mTopLeftPattern = inWalls.GetFloorValue(kBottom);
    }
    else
    {
        walls.mSegments &= ~kHorizDiag;
    }

    if (inWalls.HasWall(kVertDiag))
    {
        E_ASSERT(!inWalls.HasWall(kHorizDiag));
        walls.mSegments = kVertDiag;
        walls.mDiagonalStyle = inWalls.GetStyle(kVertDiag);
        walls.mDiagTopLeftPattern = inWalls.GetPattern(kVertDiag, kLeft);
        walls.mDiagBottomRightPattern = inWalls.GetPattern(kVertDiag, kRight);
        walls.mTopLeftStyle = inWalls.GetFloorValue(kLeft);
        walls.mTopLeftPattern = inWalls.GetFloorValue(kRight);
    }
    else
    {
        walls.mSegments &= ~kVertDiag;
    }

    if (inWalls.HasWall(kTopLeft))
    {
        E_ASSERT(!inWalls.HasDiagonal());
        walls.mSegments |= kTopLeft;
        walls.mTopLeftStyle = inWalls.GetStyle(kTopLeft);
        walls.mTopLeftPattern = inWalls.GetPattern(kTopLeft, kNotSpecified);
        walls.mPlacement |= inWalls.GetPlacement(kTopLeft);
        if (x > 0)
        {
            TileWallStorage& northWest = (*m_WallLayer)[x - 1][y];
            E_ASSERT(!northWest.HasDiagonal());
            northWest.mSegments |= kBottomRight;
        }
    }
    else if (walls.mSegments & kTopLeft)
    {
        walls.mSegments &= ~kTopLeft;
        if (x > 0)
        {
            TileWallStorage& northWest = (*m_WallLayer)[x - 1][y];
            northWest.mSegments &= ~kBottomRight;
            northWest.mBottomRightPattern = kSheetRockPattern;
        }
    }

    if (inWalls.HasWall(kTopRight))
    {
        E_ASSERT(!inWalls.HasDiagonal());
        walls.mSegments |= kTopRight;
        walls.mTopRightStyle = inWalls.GetStyle(kTopRight);
        walls.mTopRightPattern = inWalls.GetPattern(kTopRight, kNotSpecified);
        walls.mPlacement |= inWalls.GetPlacement(kTopRight) << TileWalls::kPlacementBits;
        if (y > 0)
        {
            TileWallStorage& northEast = (*m_WallLayer)[x][y - 1];
            E_ASSERT(!northEast.HasDiagonal());
            northEast.mSegments |= kBottomLeft;
        }
    }
    else if (walls.mSegments & kTopRight)
    {
        walls.mSegments &= ~kTopRight;
        if (y > 0)
        {
            TileWallStorage& northEast = (*m_WallLayer)[x][y - 1];
            northEast.mSegments &= ~kBottomLeft;
            northEast.mBottomLeftPattern = kSheetRockPattern;
        }
    }

    if (inWalls.HasWall(kBottomRight))
    {
        E_ASSERT(!inWalls.HasDiagonal());
        walls.mSegments |= kBottomRight;
        walls.mBottomRightPattern = inWalls.GetPattern(kBottomRight, kNotSpecified);
        if (x < fXSize - 1)
        {
            TileWallStorage& southEast = (*m_WallLayer)[x + 1][y];
            southEast.mSegments |= kTopLeft;
            southEast.mTopLeftStyle = inWalls.GetStyle(kBottomRight);
            southEast.mPlacement |= inWalls.GetPlacement(kBottomRight);
            E_ASSERT(!southEast.HasDiagonal());
        }
    }
    else if (walls.mSegments & kBottomRight)
    {
        walls.mSegments &= ~kBottomRight;
        if (x < fXSize - 1)
        {
            TileWallStorage& southEast = (*m_WallLayer)[x + 1][y];
            southEast.mSegments &= ~kTopLeft;
            southEast.mTopLeftPattern = kSheetRockPattern;
        }
    }

    if (inWalls.HasWall(kBottomLeft))
    {
        E_ASSERT(!inWalls.HasDiagonal());
        walls.mSegments |= kBottomLeft;
        walls.mBottomLeftPattern = inWalls.GetPattern(kBottomLeft, kNotSpecified);
        if (y < fYSize - 1)
        {
            TileWallStorage& southWest = (*m_WallLayer)[x][y + 1];
            southWest.mSegments |= kTopRight;
            southWest.mTopRightStyle = inWalls.GetStyle(kBottomLeft);
            southWest.mPlacement |= inWalls.GetPlacement(kBottomLeft) << TileWalls::kPlacementBits;
            E_ASSERT(!southWest.HasDiagonal());
        }
    }
    else if (walls.mSegments & kBottomLeft)
    {
        walls.mSegments &= ~kBottomLeft;
        if (y < fYSize - 1)
        {
            TileWallStorage& southWest = (*m_WallLayer)[x][y + 1];
            southWest.mSegments &= ~kTopRight;
            southWest.mTopRightPattern = kSheetRockPattern;
        }
    }
}

void cFixedWorld::ComputeRooms(int inLevel)
{
    static const int kNumSides = 4;
    int x;
    int y;
    eastl::vector<CTilePt> sStack;
    sStack.reserve(fXSize * fYSize);
    eastl::vector<CTilePt> sRoomList;
    sRoomList.reserve(fXSize * fYSize);

    RoomManager* roomManager = RoomManager::GetRoomManager();
    unsigned short curRoomID;
    ERLevel* pLevel = _globals._pCurHouse->GetRLevel();

    int start = 1;
    int stop = 1;
    if (inLevel != 0)
    {
        start = inLevel;
        stop = inLevel;
    }

    roomManager->ResetRooms();
    roomManager->ClearRoomPartitions();
    pLevel->UpdateWallPosts(NULL);

    for (int level = start; level <= stop; level++)
    {
        unsigned short nextRoomID = 0;
        sStack.clear();

        cArray<unsigned short>& roomLayer = *m_RoomLayer;
        cArray<unsigned char>& flagLayer = *m_FlagLayer;
        cArray<TileWallStorage>& wallLayer = *m_WallLayer;

        roomLayer.Clear(Room::kUnassignedRoomID);
        flagLayer.AndAll(~(kTileFlagRoomSeeded | kTileFlagOutside));

        for (x = 0; x < fXSize; x++)
        {
            roomLayer[x][0] = Room::kOutsideRoomID;
            flagLayer[x][0] |= kTileFlagOutside;
            roomLayer[x][fYSize - 1] = Room::kOutsideRoomID;
            flagLayer[x][fYSize - 1] |= kTileFlagOutside;
        }

        for (y = 0; y < fYSize; y++)
        {
            roomLayer[0][y] = Room::kOutsideRoomID;
            flagLayer[0][y] |= kTileFlagOutside;
            roomLayer[fXSize - 1][y] = Room::kOutsideRoomID;
            flagLayer[fXSize - 1][y] |= kTileFlagOutside;
        }

        for (x = 1; x < fXSize - 1; x++)
        {
            for (y = 1; y < fYSize - 1; y++)
            {
                unsigned short r1;
                unsigned short r2;
                Room::Sides s1;
                Room::Sides s2;
                if (roomLayer[x][y] > Room::kPendingRoomID || roomLayer[x][y] == Room::kInvalidRoomID)
                {
                    if (roomLayer[x][y] == Room::kInvalidRoomID)
                    {
                        roomManager->ResolveDiagonal(CTilePt(x, y, level), &r1, &r2, &s1, &s2);
                        if (r2 != Room::kUnassignedRoomID)
                        {
                            continue;
                        }
                    }

                    curRoomID = nextRoomID;
                    sRoomList.clear();
                    CTilePt pt(x, y, level);

                    if (roomLayer[x][y] == Room::kInvalidRoomID)
                    {
                        const TileWallStorage& walls = wallLayer(pt);
                        if (walls.HasDiagonalFence())
                        {
                            unsigned short r1;
                            unsigned short r2;
                            Room::Sides s1;
                            Room::Sides s2;
                            roomManager->ResolveDiagonal(CTilePt(x, y, level), &r1, &r2, &s1, &s2);
                            VALIDROOMID(r1);
                            roomManager->ChangeLightingGroup(r1, nextRoomID);
                        }
                    }

                    sStack.push_back(pt);
                    while (sStack.size() != 0)
                    {
                        CTilePt curTile(sStack.back());
                        sStack.pop_back();
                        const TileWallStorage& walls = wallLayer(curTile);
                        bool searchable_dirs[kNumSides] = { true, true, true, true };
                        unsigned short curTileRoom = roomLayer(curTile);
                        if (curTileRoom == nextRoomID)
                        {
                            continue;
                        }

                        if (curTileRoom == Room::kPendingRoomID)
                        {
                            roomLayer(curTile) = nextRoomID;
                        }
                        else if (curTileRoom == Room::kUnassignedRoomID)
                        {
                            if (walls.HasWalls(kHorizDiag))
                            {
                                searchable_dirs[kSE] = false;
                                searchable_dirs[kSW] = false;
                                roomLayer(curTile) = Room::kHorizDiagRoomID;
                            }
                            else if (walls.HasWalls(kVertDiag))
                            {
                                searchable_dirs[kNW] = false;
                                searchable_dirs[kSW] = false;
                                roomLayer(curTile) = Room::kVertDiagRoomID;
                            }
                            else
                            {
                                roomLayer(curTile) = Room::kPendingRoomID;
                            }

                            sStack.push_back(curTile);
                            sRoomList.push_back(curTile);
                        }
                        else if (curTileRoom == Room::kHorizDiagRoomID)
                        {
                            if (walls.HasWalls(kHorizDiag))
                            {
                                searchable_dirs[kSE] = false;
                                searchable_dirs[kSW] = false;
                                if (!roomManager->ProcessDegenerateTile(curTile, nextRoomID, Room::kRoomAbove))
                                {
                                    roomLayer(curTile) = nextRoomID;
                                }
                                else
                                {
                                    roomLayer(curTile) = Room::kInvalidRoomID;
                                }
                            }
                            else if (walls.HasWalls(kVertDiag))
                            {
                                searchable_dirs[kNE] = false;
                                searchable_dirs[kSE] = false;
                                if (!roomManager->ProcessDegenerateTile(curTile, nextRoomID, Room::kRoomLeft))
                                {
                                    roomLayer(curTile) = nextRoomID;
                                }
                                else
                                {
                                    roomLayer(curTile) = Room::kInvalidRoomID;
                                }
                            }
                        }
                        else if (curTileRoom == Room::kVertDiagRoomID)
                        {
                            if (walls.HasWalls(kHorizDiag))
                            {
                                searchable_dirs[kNW] = false;
                                searchable_dirs[kNE] = false;
                                if (!roomManager->ProcessDegenerateTile(curTile, nextRoomID, Room::kRoomBelow))
                                {
                                    roomLayer(curTile) = nextRoomID;
                                }
                                else
                                {
                                    roomLayer(curTile) = Room::kInvalidRoomID;
                                }
                            }
                            else
                            {
                                searchable_dirs[kNW] = false;
                                searchable_dirs[kSW] = false;
                                if (!roomManager->ProcessDegenerateTile(curTile, nextRoomID, Room::kRoomRight))
                                {
                                    roomLayer(curTile) = nextRoomID;
                                }
                                else
                                {
                                    roomLayer(curTile) = Room::kInvalidRoomID;
                                }
                            }
                        }
                        else if (curTileRoom == Room::kInvalidRoomID)
                        {
                            unsigned short r1;
                            unsigned short r2;
                            Room::Sides s1;
                            Room::Sides s2;
                            roomManager->ResolveDiagonal(curTile, &r1, &r2, &s1, &s2);
                            if (r2 == nextRoomID)
                            {
                                continue;
                            }

                            if (r2 == Room::kUnassignedRoomID)
                            {
                                sRoomList.push_back(curTile);
                            }

                            switch (s2)
                            {
                                case Room::kRoomNone:
                                    break;
                                case Room::kRoomLeft:
                                    searchable_dirs[kNE] = false;
                                    searchable_dirs[kSE] = false;
                                    break;
                                case Room::kRoomRight:
                                    searchable_dirs[kNW] = false;
                                    searchable_dirs[kSW] = false;
                                    break;
                                case Room::kRoomAbove:
                                    searchable_dirs[kSW] = false;
                                    searchable_dirs[kSE] = false;
                                    break;
                                case Room::kRoomBelow:
                                    searchable_dirs[kNW] = false;
                                    searchable_dirs[kNE] = false;
                                    break;
                            }

                            if (!roomManager->ProcessDegenerateTile(curTile, nextRoomID, s2))
                            {
                                roomLayer(curTile) = nextRoomID;
                            }
                            else
                            {
                                roomLayer(curTile) = Room::kInvalidRoomID;
                            }
                        }

                        TileWallsSegment blockers[kNumSides] = { kBottomLeft, kTopRight, kBottomRight, kTopLeft };
                        for (int dir = 0; dir < kNumSides; dir++)
                        {
                            if (!searchable_dirs[dir])
                            {
                                continue;
                            }

                            CTilePt neighbor = curTile + CTilePt((eCTilePtDir)dir, 0);
                            if (OutOfBounds(neighbor))
                            {
                                continue;
                            }

                            unsigned short neighborSeed = roomLayer(neighbor);
                            if (neighborSeed == nextRoomID || neighborSeed == Room::kPendingRoomID)
                            {
                                continue;
                            }

                            const TileWallStorage& wallsAdj = wallLayer(neighbor);
                            if (wallsAdj.mSegments & blockers[dir])
                            {
                                WallStyle style = kNoStyle;
                                switch (dir)
                                {
                                    case kNE:
                                        style = (WallStyle)walls.mTopRightStyle;
                                        break;
                                    case kSE:
                                        style = (WallStyle)wallsAdj.mTopLeftStyle;
                                        break;
                                    case kSW:
                                        style = (WallStyle)wallsAdj.mTopRightStyle;
                                        break;
                                    case kNW:
                                        style = (WallStyle)walls.mTopLeftStyle;
                                        break;
                                }

                                if (IsFenceStyle(style) && neighborSeed < Room::kInvalidRoomID)
                                {
                                    roomManager->ChangeLightingGroup(neighborSeed, nextRoomID);
                                }
                                continue;
                            }

                            if (wallsAdj.HasDiagonal())
                            {
                                Room::Sides incomingSide = Room::kRoomNone;
                                if (wallsAdj.HasWalls(kHorizDiag))
                                {
                                    switch (dir)
                                    {
                                        case kNW:
                                        case kNE:
                                            incomingSide = Room::kRoomBelow;
                                            break;
                                        case kSE:
                                        case kSW:
                                            incomingSide = Room::kRoomAbove;
                                            break;
                                    }
                                }
                                else
                                {
                                    switch (dir)
                                    {
                                        case kSE:
                                        case kNE:
                                            incomingSide = Room::kRoomLeft;
                                            break;
                                        case kSW:
                                        case kNW:
                                            incomingSide = Room::kRoomRight;
                                            break;
                                    }
                                }

                                switch (neighborSeed)
                                {
                                    case Room::kUnassignedRoomID:
                                        switch (incomingSide)
                                        {
                                            case Room::kRoomNone:
                                                break;
                                            case Room::kRoomLeft:
                                            case Room::kRoomAbove:
                                                neighborSeed = Room::kHorizDiagRoomID;
                                                break;
                                            case Room::kRoomBelow:
                                            case Room::kRoomRight:
                                                neighborSeed = Room::kVertDiagRoomID;
                                                break;
                                        }
                                        break;

                                    case Room::kHorizDiagRoomID:
                                        if (incomingSide == Room::kRoomBelow || incomingSide == Room::kRoomRight)
                                        {
                                            neighborSeed = Room::kPendingRoomID;
                                        }
                                        else
                                        {
                                            continue;
                                        }
                                        break;
                                    case Room::kVertDiagRoomID:
                                        if (incomingSide == Room::kRoomLeft || incomingSide == Room::kRoomAbove)
                                        {
                                            neighborSeed = Room::kPendingRoomID;
                                        }
                                        else
                                        {
                                            continue;
                                        }
                                        break;

                                    case Room::kInvalidRoomID:
                                    {
                                        unsigned short r1 = Room::kUnassignedRoomID;
                                        unsigned short r2 = Room::kUnassignedRoomID;
                                        Room::Sides s1 = Room::kRoomNone;
                                        Room::Sides s2 = Room::kRoomNone;
                                        roomManager->ResolveDiagonal(neighbor, &r1, &r2, &s1, &s2);

                                        unsigned short seedingRoomId;
                                        unsigned short neighborRoomId;
                                        if (s1 == incomingSide)
                                        {
                                            seedingRoomId = r1;
                                            neighborRoomId = r2;
                                        }
                                        else
                                        {
                                            seedingRoomId = r2;
                                            neighborRoomId = r1;
                                        }

                                        if (neighborRoomId != nextRoomID && neighborRoomId != Room::kUnassignedRoomID &&
                                            wallsAdj.HasDiagonalFence())
                                        {
                                            roomManager->ChangeLightingGroup(neighborRoomId, nextRoomID);
                                        }

                                        if (seedingRoomId != Room::kUnassignedRoomID)
                                        {
                                            continue;
                                        }
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                neighborSeed = Room::kPendingRoomID;
                            }

                            sStack.push_back(neighbor);
                            SetRoom(neighbor, neighborSeed);
                            sRoomList.push_back(neighbor);
                        }
                    }

                    if (sRoomList.size() != 0)
                    {
                        Room* curRoom = roomManager->GetNewRoom(nextRoomID);
                        nextRoomID++;
                        if (!curRoom)
                        {
                            continue;
                        }

                        curRoom->AbsorbNewRoomList(sRoomList);
                        curRoom->SetLightingGroup(curRoomID);
                    }
                }
            }
        }

        roomManager->ChangeLightingGroup(Room::kOutsideRoomID, Room::kOutsideRoomID);
        sStack.push_back(CTilePt(1, 1, level));
        while (sStack.size() != 0)
        {
            CTilePt curTile(sStack.back());
            sStack.pop_back();
            int tx;
            int ty;
            curTile.Get(&tx, &ty);
            int flags = flagLayer[tx][ty];
            if (flags & kTileFlagRoomSeeded)
            {
                continue;
            }

            TileWalls walls = GetWall(curTile);
            flags |= kTileFlagRoomSeeded | kTileFlagOutside;
            if (walls.HasDiagonalNotFence())
            {
                int hdiag = walls.HasWall(kHorizDiag);
                int pt0x = tx;
                int pt0y = hdiag ? ty + 1 : ty - 1;
                int& curX = tx;
                int& curY = ty;
                int pt1x = curX + 1;
                int pt1y = curY;
                int pt2x = curX - 1;
                int pt2y = curY;
                int pt3x = tx;
                int pt3y = hdiag ? ty - 1 : ty + 1;

                int seeded0 = (pt0y < 1 || pt0y > fYSize - 2) ? kTileFlagRoomSeeded :
                                                                (flagLayer[pt0x][pt0y] & kTileFlagRoomSeeded);
                // POTENTIAL RETAIL BUG: seeded1 and seeded2 test pt0x, seeded3 tests pt0y
                int seeded1 = (pt0x < 1 || pt0x > fXSize - 2) ? kTileFlagRoomSeeded :
                                                                (flagLayer[pt1x][pt1y] & kTileFlagRoomSeeded);
                int seeded2 = (pt0x < 1 || pt0x > fXSize - 2) ? kTileFlagRoomSeeded :
                                                                (flagLayer[pt2x][pt2y] & kTileFlagRoomSeeded);
                int seeded3 = (pt0y < 1 || pt0y > fYSize - 2) ? kTileFlagRoomSeeded :
                                                                (flagLayer[pt3x][pt3y] & kTileFlagRoomSeeded);

                if (seeded0 && !seeded1)
                {
                    sStack.push_back(CTilePt(pt1x, pt1y, level));
                }
                if (seeded1 && !seeded0)
                {
                    sStack.push_back(CTilePt(pt0x, pt0y, level));
                }
                if (seeded2 && !seeded3)
                {
                    sStack.push_back(CTilePt(pt3x, pt3y, level));
                }
                if (seeded3 && !seeded2)
                {
                    sStack.push_back(CTilePt(pt2x, pt2y, level));
                }
            }
            else
            {
                if (tx > 1)
                {
                    if (!(flagLayer[tx - 1][ty] & kTileFlagRoomSeeded))
                    {
                        if (!walls.HasWallNotFence(kTopLeft) && !wallLayer[tx - 1][ty].HasDiagonalNotFence())
                        {
                            sStack.push_back(CTilePt(tx - 1, ty, level));
                        }
                    }
                }

                if (tx < fXSize - 2)
                {
                    if (!(flagLayer[tx + 1][ty] & kTileFlagRoomSeeded))
                    {
                        if (!walls.HasWallNotFence(kBottomRight) && !wallLayer[tx + 1][ty].HasDiagonalNotFence())
                        {
                            sStack.push_back(CTilePt(tx + 1, ty, level));
                        }
                    }
                }

                if (ty > 1)
                {
                    if (!(flagLayer[tx][ty - 1] & kTileFlagRoomSeeded))
                    {
                        if (!walls.HasWallNotFence(kTopRight) && !wallLayer[tx][ty - 1].HasDiagonalNotFence())
                        {
                            sStack.push_back(CTilePt(tx, ty - 1, level));
                        }
                    }
                }

                if (ty < fYSize - 2)
                {
                    if (!(flagLayer[tx][ty + 1] & kTileFlagRoomSeeded))
                    {
                        if (!walls.HasWallNotFence(kBottomLeft) && !wallLayer[tx][ty + 1].HasDiagonalNotFence())
                        {
                            sStack.push_back(CTilePt(tx, ty + 1, level));
                        }
                    }
                }
            }

            flagLayer[tx][ty] = flags;
        }

        UpdateRoomStyles();
    }

    GlobalDispatch(kCommandUpdateRooms, inLevel);
}

int cFixedWorld::ComputeArchValue(bool* outValid)
{
    *outValid = false;
    return 0;
}

bool cFixedWorld::DoCommand(short cmd, int info)
{
    switch (cmd)
    {
        case kCommandComputeRooms:
            ComputeRooms(info);
            return true;
        case kCommandOffsetWorld:
            OffsetWorld(CTilePt(((short*)&info)[1], ((short*)&info)[0], 0));
            return true;
    }

    return false;
}

void cFixedWorld::OffsetWorld(const CTilePt& inOffset)
{
    if (inOffset.GetX() == 0 && inOffset.GetY() == 0)
    {
        return;
    }

    GetObjectModule()->OffsetWorld(inOffset);
    for (int level = 0; level < 1; level++)
    {
        m_FloorLayer->DoOffset(inOffset, 0);
        m_RoomLayer->DoOffset(inOffset, 0);
        m_FlagLayer->DoOffset(inOffset, 0);
        m_WallLayer->DoOffset(inOffset, TileWallStorage().Clear());

        for (int y = 0; y < fYSize; y++)
        {
            (*m_WallLayer)[0][y].Clear();
            (*m_WallLayer)[1][y].mSegments &= ~kTopLeft;
            (*m_WallLayer)[fXSize - 1][y].Clear();
            (*m_WallLayer)[fXSize - 2][y].mSegments &= ~kBottomRight;
        }

        for (int x = 1; x < fXSize; x++)
        {
            (*m_WallLayer)[x][0].Clear();
            (*m_WallLayer)[x][1].mSegments &= ~kTopRight;
            (*m_WallLayer)[x][fYSize - 1].Clear();
            (*m_WallLayer)[x][fYSize - 2].mSegments &= ~kBottomLeft;
        }
    }

    GetHouse()->RefreshHouse();
}

bool cFixedWorld::OutOfBuildingBounds(const CTilePt& in, bool diagonal) const
{
    int xUpperBound;
    int yUpperBound;
    if (diagonal)
    {
        xUpperBound = fXSize - kBuildingBorder;
        yUpperBound = fYSize - kBuildingBorder;
    }
    else
    {
        xUpperBound = fXSize - kBuildingBorder;
        yUpperBound = fYSize - kBuildingBorder;
    }

    if (in.mX < kBuildingBorder || in.mX >= xUpperBound || in.mY < kBuildingBorder || in.mY >= yUpperBound)
    {
        return true;
    }
    return false;
}

void cFixedWorld::ClampToGrid(CTilePt& aPt) const
{
    if (aPt.mX < 0)
    {
        aPt.SetX(0);
    }
    else if (aPt.mX >= fXSize)
    {
        aPt.SetX(fXSize - 1);
    }

    if (aPt.mY < 0)
    {
        aPt.SetY(0);
    }
    else if (aPt.mY >= fYSize)
    {
        aPt.SetY(fYSize - 1);
    }
}

bool cFixedWorld::OutOfGrid(const CTilePt& in) const
{
    if (in.mX < 0 || in.mX >= fXSize || in.mY < 0 || in.mY >= fYSize)
    {
        return true;
    }
    return false;
}

int cFixedWorld::GetXSize() const { return fXSize; }

int cFixedWorld::GetYSize() const { return fYSize; }

int cFixedWorld::GetMaxSize() const { return kMaxWorldSize; }

FloorPattern cFixedWorld::GetFloor(const CTilePt& in)
{
    CTilePt useIn(in);
    ClampToGrid(useIn);
    return (FloorPattern)(*m_FloorLayer)(useIn);
}

bool cFixedWorld::IsGrassAt(const CTilePt& in)
{
    FloorPattern floorType = GetFloor(in);
    const FloorSet& floorSet = _globals.GetFloorSet();
    if (floorType < floorSet.size())
    {
        if (floorSet[floorType]->category == FloorTile::kFloorTile_Grass ||
            floorSet[floorType]->category == FloorTile::kFloorTile_Landscape)
        {
            return true;
        }

        return false;
    }

    return false;
}

FloorPattern cFixedWorld::SetFloor(const CTilePt& in, FloorPattern newFloor)
{
    FloorPattern pat = (FloorPattern)(*m_FloorLayer)(in);
    if (pat == newFloor)
    {
        return pat;
    }
    (*m_FloorLayer)(in) = newFloor;
    return pat;
}

unsigned short cFixedWorld::GetRoom(const CTilePt& in)
{
    if (m_RoomLayer == NULL)
    {
        return Room::kOutsideRoomID;
    }
    if (in.GetX() < 0 || in.GetX() >= m_RoomLayer->GetXSize() || in.GetY() < 0 || in.GetY() >= m_RoomLayer->GetYSize())
    {
        return Room::kOutsideRoomID;
    }

    return (*m_RoomLayer)(in);
}

void cFixedWorld::SetRoom(const CTilePt& in, unsigned short inRoom) { (*m_RoomLayer)(in) = inRoom; }

bool cFixedWorld::IsOutside(const CTilePt& in) { return ((*m_FlagLayer)(in)&kTileFlagOutside) != 0; }

void cFixedWorld::SetFlag(int x, int y, int level, unsigned char nFlag, bool bVal)
{
    CTilePt pt(x, y, level);
    if (!OutOfBounds(pt))
    {
        unsigned char flags = GetFlags(pt);
        if (bVal)
        {
            flags |= nFlag;
        }
        else
        {
            flags &= ~nFlag;
        }
        SetFlags(pt, flags);
    }
}

void cFixedWorld::UpdateRoomStyles()
{
    unsigned char mask = ~kTileFlagHasRoof;
    m_FlagLayer->AndAll(mask);
    RoomManager::GetRoomManager()->ResetRoomStyles();

    EIObjectMan* pObjMan = _globals._pCurHouse->m_pObjectMan;
    TNodeList<ISimInstance*> allObjects(true);
    pObjMan->GetObjects(allObjects);
    for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
    {
        ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);
        cXObject* obj = instance->GetXOb();
        ObjectStyle style = (ObjectStyle)obj->GetStyle();

        if (obj->IsRoof())
        {
            if (obj->IsBuilt())
            {
                EBound3 bounds;
                WallPostCollection::FindRoofBounds(obj, bounds);
                for (int x = bounds.vMin.x; x < (int)bounds.vMax.x; x++)
                {
                    for (int y = bounds.vMin.y; y < (int)bounds.vMax.y; y++)
                    {
                        SetFlag(y, x, 0, kTileFlagHasRoof, true);
                        unsigned short roomID = GetRoom(CTilePt(y, x, 0));
                        Room* r = RoomManager::GetRoomManager()->GetRoom(roomID);
                        if (!r->IsOutside() && style < r->m_LowestRoofStyle)
                        {
                            r->m_LowestRoofStyle = style;
                        }
                    }
                }
            }
        }
        else if ((obj->IsStructure() || obj->IsWindow() || obj->IsDoor() || obj->IsGate()) && obj->IsBuilt())
        {
            EBound3 bounds;
            WallPostCollection::FindWallBounds(obj, bounds);
            if (bounds.vMin.x == bounds.vMax.x)
            {
                unsigned short roomID = GetRoom(CTilePt(bounds.vMin.y, bounds.vMin.x, 0));
                Room* r = RoomManager::GetRoomManager()->GetRoom(roomID);
                if (!r->IsOutside() && style < r->m_LowestWallStyle)
                {
                    r->m_LowestWallStyle = style;
                }

                roomID = GetRoom(CTilePt(bounds.vMin.y, bounds.vMin.x - 1.0f, 0));
                r = RoomManager::GetRoomManager()->GetRoom(roomID);
                if (!r->IsOutside() && style < r->m_LowestWallStyle)
                {
                    r->m_LowestWallStyle = style;
                }
            }
            else
            {
                unsigned short roomID = GetRoom(CTilePt(bounds.vMin.y, bounds.vMin.x, 0));
                Room* r = RoomManager::GetRoomManager()->GetRoom(roomID);
                if (!r->IsOutside() && style < r->m_LowestWallStyle)
                {
                    r->m_LowestWallStyle = style;
                }

                roomID = GetRoom(CTilePt(bounds.vMin.y - 1.0f, bounds.vMin.x, 0));
                r = RoomManager::GetRoomManager()->GetRoom(roomID);
                if (!r->IsOutside() && style < r->m_LowestWallStyle)
                {
                    r->m_LowestWallStyle = style;
                }
            }
        }
    }
}

bool cFixedWorld::IsAreaClear(const CTilePt& topLeft, int width, int height, const cXObject* pIgnore)
{
    for (int x = topLeft.GetX(); x < topLeft.GetX() + width; x++)
    {
        for (int y = topLeft.GetY(); y < topLeft.GetY() + height; y++)
        {
            CTilePt tile(x, y, topLeft.GetLevel());
            if (OutOfBounds(tile) || HasWalls(tile))
            {
                return false;
            }

            ObjectIterator begin(tile, ObjectIterator::kAll);
            for (ObjectIterator i(begin); !i.finished(); ++i)
            {
                if (*i != pIgnore && (*i)->GetType() != kObjTypePerson)
                {
                    return false;
                }
            }
        }
    }
    return true;
}

bool cFixedWorld::HasWalls(const CTilePt& in) { return (*m_WallLayer)(in).mSegments != kNoWalls; }

TileWallStorage& cFixedWorld::GetWallStorage(const CTilePt& in) { return (*m_WallLayer)(in); }

void cFixedWorld::SetWallStorage(const CTilePt& in, const TileWallStorage& inWall) { (*m_WallLayer)(in) = inWall; }

bool cFixedWorld::MayEditTile(const CTilePt& inWhere) const
{
    if (GetEORGlobals()->Cheats.m_cheatEnableAllObjectsMoveable)
    {
        return true;
    }
    return ((*m_FlagLayer)(inWhere)&kTileFlagNotEditable) == 0;
}

unsigned short cFixedWorld::GetRoomIdFromPoint(CTilePt& wherePt)
{
    unsigned short room = GetRoom(wherePt);
    RoomManager* room_mgr = GetRoomManager();
    if (room_mgr == NULL)
    {
        return Room::kOutsideRoomID;
    }

    if (room == Room::kInvalidRoomID)
    {
        Room* r1;
        Room* r2;
        Room::Sides s1;
        Room::Sides s2;
        room_mgr->ResolveDiagonal(wherePt, &r1, &r2, &s1, &s2);

        TileWalls walls = GetWall(wherePt);
        if (walls.HasWall(kVertDiag))
        {
            room = r1->GetRoomID();
        }
        else
        {
            E_ASSERT(walls.HasWall(kHorizDiag));
            room = r1->GetRoomID();
        }
    }

    return room;
}

unsigned short cFixedWorld::ResolveRoomID(const FTilePt& inPt, int inLevel)
{
    CTilePt cpt(inPt, inLevel);
    if (OutOfBounds(cpt))
    {
        return Room::kInvalidRoomID;
    }

    unsigned short roomID = GetRoom(cpt);
    if (roomID == Room::kInvalidRoomID)
    {
        TileWalls tw = GetWall(cpt);
        CTilePt adj1(cpt);
        CTilePt adj2(cpt);

        if (tw.HasWall(kHorizDiag))
        {
            if (inPt.x.Frac() < kFracsPerTile - inPt.y.Frac())
            {
                adj1.SetX(adj1.GetX() - 1);
                adj2.SetY(adj2.GetY() - 1);
            }
            else
            {
                adj1.SetX(adj1.GetX() + 1);
                adj2.SetY(adj2.GetY() + 1);
            }
        }
        else if (tw.HasWall(kVertDiag))
        {
            if (inPt.x.Frac() < inPt.y.Frac())
            {
                adj1.SetX(adj1.GetX() - 1);
                adj2.SetY(adj2.GetY() + 1);
            }
            else
            {
                adj1.SetX(adj1.GetX() + 1);
                adj2.SetY(adj2.GetY() - 1);
            }
        }

        if (!OutOfBounds(adj1))
        {
            roomID = GetRoom(adj1);
            if (roomID == Room::kInvalidRoomID && !OutOfBounds(adj2))
            {
                roomID = GetRoom(adj2);
            }
        }
    }

    return roomID;
}

void cFixedWorld::PrepareWallUndoBuffer(CWallArray* pWallArray)
{
    if (m_WallUndoBuffer == NULL)
    {
        m_WallUndoBuffer = CreateWallUndoBuffer();
    }
    if (pWallArray)
    {
        m_WallUndoBuffer->CopyFrom(pWallArray);
    }
    else
    {
        m_WallUndoBuffer->CopyFrom(m_WallLayer);
    }
}

CWallArray* cFixedWorld::CreateWallUndoBuffer()
{
    CWallArray* pBuffer = new CWallArray(fXSize, fYSize);
    if (pBuffer == NULL)
    {
        return NULL;
    }
    pBuffer->CopyFrom(m_WallLayer);
    return pBuffer;
}

void cFixedWorld::DestroyWallUndoBuffer(CWallArray* pWallArray)
{
    if (pWallArray == NULL)
    {
        SAFE_DELETE(m_WallUndoBuffer);
    }
    else
    {
        delete pWallArray;
    }
}

void cFixedWorld::CommitWallChanges()
{
    ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
    SAnimator2::SetWallArrayDirty();
}

void cFixedWorld::UndoWallChanges()
{
    if (m_WallUndoBuffer)
    {
        CWallArray temp(fXSize, fYSize);
        temp.CopyFrom(m_WallLayer);
        m_WallLayer->CopyFrom(m_WallUndoBuffer);
        CommitWallChanges();
        m_WallUndoBuffer->CopyFrom(&temp);
    }
}

void cFixedWorld::PrepareFloorUndoBuffer()
{
    if (m_FloorUndoBuffer == NULL)
    {
        m_FloorUndoBuffer = new CFloorArray(fXSize, fYSize);
    }
    m_FloorUndoBuffer->CopyFrom(m_FloorLayer);
}

void cFixedWorld::CommitFloorChanges()
{
    GetFixedWorld()->ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
}

void cFixedWorld::UndoFloorChanges()
{
    CFloorArray temp(fXSize, fYSize);
    temp.CopyFrom(m_FloorLayer);
    if (m_FloorUndoBuffer)
    {
        m_FloorLayer->CopyFrom(m_FloorUndoBuffer);
        m_FloorUndoBuffer->CopyFrom(&temp);
    }
}

void cFixedWorld::DestroyFloorUndoBuffer() { SAFE_DELETE(m_FloorUndoBuffer); }

void cFixedWorld::CreateTheWorld() { Globs::pFixedWorld = new cFixedWorld(kDefaultWorldSize, kDefaultWorldSize); }

void cFixedWorld::DestroyTheWorld()
{
    delete Globs::pFixedWorld;
    Globs::pFixedWorld = NULL;
}

void GetWorldNames(eastl::vector<StackString<64>, eastl::allocator>& names)
{
    names.clear();
    StackString<64> name;
    names.push_back(name);
}
