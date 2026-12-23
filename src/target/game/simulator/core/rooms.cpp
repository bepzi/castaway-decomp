#include "target/game/simulator/core/rooms.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/floatconstants.h"
#include "target/game/simulator/core/house.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/utility/irect.h"
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/simulator/core/globalconstantsclient.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "target/game/simulator/utility/coordconversions.h"

class RoomScoreConstants : public GlobalConstantsClient
{
public:
    virtual void UpdateConstants();
    RoomScoreConstants();
};

static float sLightContributionFactor = 30.0f;
RoomManager* RoomManager::sRoomMgr;
static float sAreaScoreClip;
static float sAreaScoreLowLimit;
static float sAreaScoreRange;
static float sLightScoreLowLimit;
static float sLightScoreRange;
static float sEffectiveAreaLowClip;
static float sEffectiveAreaHighClip;
static float sRoomImpactMultiplier;
static float sOutdoorBadMultiplier;
static float sOutdoorGoodMultiplier;
static float sOutdoorObjectDivisor;
static float sOutdoorDaylightBonus;
static float sOutdoorDawnDuskBonus;
static float sOutdoorNightBonus;
static float sFloorScoreRange;
static float sFloorScoreLowLimit;
static float sWallScoreRange;
static float sWallScoreLowLimit;
static RoomScoreConstants sTheClient;

static const float kMinRoomScore = -100.0f;
static const float kMaxRoomScore = 100.0f;
static const float kOverheadLightLevel = 0.8f;
static const int kHalfTilesPerTile = 2;
static const int kNumDiagonalSides = 2;

void RoomScoreConstants::UpdateConstants()
{
    unsigned int fileID = GetFileID();
    signed short id = GetID();
    ConsoleAutoRefCount<FloatConstants> mc(FloatConstants::CreateInstance());
    mc->Load(fileID, id);

    sLightContributionFactor = mc->Get("object light contribution factor", 30.0f, true);
    sAreaScoreClip = mc->Get("area clip to score", 60.0f, true);
    sAreaScoreLowLimit = mc->Get("area score for zero tiles", -30.0f, true);
    float areaScoreHighLimit = mc->Get("area score for clip tile", 30.0f, true);
    sLightScoreLowLimit = mc->Get("light score for 0.0", -20.0f, true);
    float lightScoreHighLimit = mc->Get("light score for 1.0", 20.0f, true);
    sEffectiveAreaLowClip = mc->Get("room impact effective area min", 10.0f, true);
    sEffectiveAreaHighClip = mc->Get("room impact effective area max", 45.0f, true);
    sRoomImpactMultiplier = mc->Get("room impact multiplier", 10.0f, true);
    sOutdoorBadMultiplier = mc->Get("outdoor room impact factor", 2.0f, true);
    sOutdoorGoodMultiplier = mc->Get("outdoor good object count factor", 1.0f, true);
    sOutdoorObjectDivisor = mc->Get("outdoor object divisor", 3.0f, true);
    sOutdoorDaylightBonus = mc->Get("outdoor daylight bonus", 0.0f, true);
    sOutdoorDawnDuskBonus = mc->Get("outdoor dawn/dusk bonus", -20.0f, true);
    sOutdoorNightBonus = mc->Get("outdoor nighttime bonus", -50.0f, true);
    sFloorScoreLowLimit = mc->Get("floor score for 0%", -40.0f, true);
    float floorScoreHighLimit = mc->Get("floor score for 100%", 0.0f, true);
    sWallScoreLowLimit = mc->Get("wall score for 0%", -40.0f, true);
    float wallScoreHighLimit = mc->Get("wall score for 100%", 0.0f, true);

    sAreaScoreRange = areaScoreHighLimit - sAreaScoreLowLimit;
    sLightScoreRange = lightScoreHighLimit - sLightScoreLowLimit;
    sWallScoreRange = wallScoreHighLimit - sWallScoreLowLimit;
    sFloorScoreRange = floorScoreHighLimit - sFloorScoreLowLimit;
}

RoomManager::RoomManager()
{
    areRoomsDirty = false;
    fLightsInited = false;
    fOutdoorScore = 0.0f;
    fOutdoorObjectScore = 0.0f;
    sRoomMgr = this;
}

RoomManager::~RoomManager()
{
    sRoomMgr = NULL;
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i;
    for (i = fRooms.begin(); i != fRooms.end(); ++i)
    {
        Room* aRoom = (*i).second;
        delete aRoom;
    }

    fRooms.clear();
    fDiagonals.clear();
}

void RoomManager::RoomScoreChanged(int inRoomID)
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator f =
        fRooms.find(inRoomID);
    if (f != fRooms.end())
    {
        Room* aRoom = (*f).second;
        aRoom->SetDirty(true);
        areRoomsDirty = true;
    }
}

void RoomManager::RoomLightingChanged(int inRoomID)
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator f =
        fRooms.find(inRoomID);
    if (f != fRooms.end())
    {
        Room* aRoom = (*f).second;
        aRoom->SetDirty(true);
        areRoomsDirty = true;
    }
}

void RoomManager::AllRoomsLightingChanged()
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator f;
    for (f = fRooms.begin(); f != fRooms.end(); ++f)
    {
        Room* aRoom = (*f).second;
        if (aRoom->Used())
        {
            aRoom->SetDirty(true);
        }
    }
    areRoomsDirty = true;
}

void RoomManager::AllRoomsScoreChanged()
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator f;
    for (f = fRooms.begin(); f != fRooms.end(); ++f)
    {
        Room* aRoom = (*f).second;
        if (aRoom->Used())
        {
            aRoom->SetDirty(true);
        }
    }
    areRoomsDirty = true;
}

void RoomManager::ComputeRooms()
{
    static bool sConstantsLoaded = false;
    if (!sConstantsLoaded)
    {
        sTheClient.UpdateConstants();
        sConstantsLoaded = true;
    }

    if (!fLightsInited)
    {
        InitLights();
        fLightsInited = true;
    }

    fRooms.size();
    int houseArea = 0;
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator i;
    for (i = fRooms.begin(); !(i == fRooms.end()); ++i)
    {
        Room* aRoom = (*i).second;
        if (aRoom && aRoom->Used() && aRoom->IsDirty())
        {
            float old_ambient = aRoom->GetAmbientLight();
            aRoom->Clear();
            aRoom->SetDirty(false);
            aRoom->SetUsed(1);

            const eastl::vector<CTilePt, eastl::allocator>& roomList = aRoom->GetTileList();
            const CTilePt* it = roomList.begin();
            roomList.end();
            roomList.begin();
            if (it != roomList.end())
            {
                aRoom->SetIsPool(false);
                for (it = roomList.begin(); it != roomList.end(); ++it)
                {
                    aRoom->CollectTileStats(*it);
                    ObjectIterator oi(*it, ObjectIterator::kAll);
                    aRoom->CollectObjectStats(oi);
                }
            }

            aRoom->ComputeRoom();
            if (old_ambient != aRoom->GetAmbientLight())
            {
                GetRoomManager()->RoomLightingChanged(aRoom->GetRoomID());
            }
        }

        if (aRoom && aRoom->Used() && !aRoom->IsOutside())
        {
            houseArea += aRoom->GetArea();
        }
    }

    fOutdoorObjectScore = 0.0f;
    for (i = fRooms.begin(); !(i == fRooms.end()); ++i)
    {
        Room* aRoom = (*i).second;
        if (aRoom && aRoom->Used() && aRoom->IsOutside())
        {
            fOutdoorObjectScore += aRoom->BasicScore();
        }
    }

    fOutdoorScore = fOutdoorObjectScore / sOutdoorObjectDivisor;
    switch (GetSimulator()->GetTimeOfDay())
    {
        case kDay:
            fOutdoorScore += sOutdoorDaylightBonus;
            break;
        case kNight:
            fOutdoorScore += sOutdoorNightBonus;
            break;
        case kDusk:
        case kDawn:
            fOutdoorScore += sOutdoorDawnDuskBonus;
            break;
    }

    if (fOutdoorScore < kMinRoomScore)
    {
        fOutdoorScore = kMinRoomScore;
    }
    else if (fOutdoorScore > kMaxRoomScore)
    {
        fOutdoorScore = kMaxRoomScore;
    }

    GetSimulator()->SetGlobal(cSimulator::kSimGlobalHouseArea, houseArea);
    areRoomsDirty = false;
}

Room* RoomManager::GetRoom(unsigned short inRoomID)
{
    if (VALIDROOMID(inRoomID))
    {
        eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i =
            fRooms.find(inRoomID);
        if (i != fRooms.end())
        {
            Room* aRoom = (*i).second;
            return aRoom;
        }
    }
    return NULL;
}

Room* RoomManager::GetNewRoom(unsigned short inRoomID)
{
    VALIDROOMID(inRoomID);
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i =
        fRooms.find(inRoomID);
    if (i != fRooms.end())
    {
        Room* aRoom = (*i).second;
        aRoom->Used();
        aRoom->Clear();
        aRoom->SetUsed(1);
        return aRoom;
    }

    Room* aRoom = new Room(inRoomID, this);
    if (aRoom)
    {
        eastl::pair<const unsigned short, Room*> v(inRoomID, aRoom);
        fRooms.insert(v);
        aRoom->SetUsed(1);
        return aRoom;
    }
    return NULL;
}

void RoomManager::UpdateRooms()
{
    if (areRoomsDirty)
    {
        ComputeRooms();
        GetHouse()->PrepareForBudgetWindow();
    }
}

void AddDiagonal(
    eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>& diagonals,
    eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>::iterator& i,
    const eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>::
        iterator& j,
    const CTilePt& pt,
    const DiagonalNode& a,
    const DiagonalNode& b)
{
    eastl::pair<DiagonalNode, DiagonalNode> n(a, b);
    i = j;
    {
        eastl::pair<const CTilePt, eastl::pair<DiagonalNode, DiagonalNode> > v(pt, n);
        diagonals.insert(v);
    }
    diagonals.end();
}

bool RoomManager::ProcessDegenerateTile(const CTilePt& inPt, unsigned short inRoom, Room::Sides inSide)
{
    eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>::iterator i;
    Room::Sides opposite_side = Room::kRoomNone;
    switch (inSide)
    {
        case Room::kRoomLeft:
            opposite_side = Room::kRoomRight;
            break;
        case Room::kRoomRight:
            opposite_side = Room::kRoomLeft;
            break;
        case Room::kRoomAbove:
            opposite_side = Room::kRoomBelow;
            break;
        case Room::kRoomBelow:
            opposite_side = Room::kRoomAbove;
            break;
        default:
            break;
    }

    i = fDiagonals.find(inPt);
    if (i == fDiagonals.end())
    {
        eastl::pair<const CTilePt, eastl::pair<DiagonalNode, DiagonalNode> > v(
            inPt, eastl::pair<DiagonalNode, DiagonalNode>(DiagonalNode(inRoom, inSide),
                                                          DiagonalNode(Room::kUnassignedRoomID, opposite_side)));
        fDiagonals.insert(v);
    }
    else
    {
        eastl::pair<const CTilePt, eastl::pair<DiagonalNode, DiagonalNode> >& v = *i;
        if (v.second.first.mID == inRoom)
        {
            fDiagonals.erase(i);
            return false;
        }

        v.second.second.mID = inRoom;
        v.second.second.mSide = inSide;
    }

    return true;
}

bool RoomManager::ResolveDiagonal(const CTilePt& inPt,
                                  Room** outRoom1,
                                  Room** outRoom2,
                                  Room::Sides* outSide1,
                                  Room::Sides* outSide2)
{
    eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>::iterator i;
    i = fDiagonals.find(inPt);
    if (i == fDiagonals.end())
    {
        *outRoom2 = *outRoom1 = GetRoom(GetFixedWorld()->GetRoom(inPt));
        *outSide2 = *outSide1 = Room::kRoomNone;
        return false;
    }

    eastl::pair<const CTilePt, eastl::pair<DiagonalNode, DiagonalNode> > v = *i;
    *outRoom1 = GetRoom(v.second.first.mID);
    *outSide1 = v.second.first.mSide;
    if (VALIDROOMID(v.second.second.mID))
    {
        *outRoom2 = GetRoom(v.second.second.mID);
        *outSide2 = v.second.second.mSide;
    }
    else
    {
        *outRoom2 = *outRoom1;
        *outSide2 = *outSide1 = Room::kRoomNone;
    }

    return true;
}

bool RoomManager::ResolveDiagonal(const CTilePt& inPt,
                                  unsigned short* outRoom1,
                                  unsigned short* outRoom2,
                                  Room::Sides* outSide1,
                                  Room::Sides* outSide2)
{
    eastl::map<CTilePt, eastl::pair<DiagonalNode, DiagonalNode>, eastl::less<CTilePt>, eastl::allocator>::iterator i;
    i = fDiagonals.find(inPt);
    if (i == fDiagonals.end())
    {
        *outRoom2 = *outRoom1 = Room::kOutsideRoomID;
        *outSide2 = *outSide1 = Room::kRoomNone;
        return false;
    }

    eastl::pair<const CTilePt, eastl::pair<DiagonalNode, DiagonalNode> > v = *i;
    *outRoom1 = v.second.first.mID;
    *outSide1 = v.second.first.mSide;
    *outRoom2 = v.second.second.mID;
    *outSide2 = v.second.second.mSide;
    return true;
}

void RoomManager::ResetRooms()
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i;
    for (i = fRooms.begin(); i != fRooms.end(); ++i)
    {
        Room* rm = (*i).second;
        if (rm->Used())
        {
            rm->Clear();
        }
    }
    fDiagonals.clear();
}

void RoomManager::InitLights() {}

float RoomManager::GetOutsideAmbientLevel()
{
    float ambient;
    switch (GetSimulator()->GetTimeOfDay())
    {
        case kNight:
            ambient = 0.0f;
            break;
        case kDay:
        default:
            ambient = 1.0f;
            break;
        case kDusk:
        case kDawn:
            ambient = 0.5f;
            break;
    }

    return ambient * GetLightingParameters()->gTweeks[3];
}

void RoomManager::ClearRoomPartitions()
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i;
    for (i = fRooms.begin(); i != fRooms.end(); ++i)
    {
        Room* rm = (*i).second;
        rm->ClearPartition();
    }
}

void RoomManager::ResetRoomManager()
{
    if (fRooms.size() == 0)
    {
        return;
    }

    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i;
    for (i = fRooms.begin(); i != fRooms.end(); ++i)
    {
        delete (*i).second;
    }

    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator> tempRooms;
    tempRooms.swap(fRooms);
}

void RoomManager::SetRoomIntensityScale(int roomId, bool notRoom, float scale)
{
    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();

    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr(
        roomlist.begin());
    for (; roomItr != roomlist.end(); ++roomItr)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (!pRoom || !pRoom->Used())
        {
            continue;
        }

        if ((pRoom->GetRoomID() == roomId && !notRoom) || (pRoom->GetRoomID() != roomId && notRoom))
        {
            pRoom->SetRoomIntensityScale(EVec3(scale));
        }
    }
}

void RoomManager::SetRoomIntensityColorScale(int roomId, bool notRoom, int color, float scale)
{
    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();
    EVec3 scaleVect;

    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr(
        roomlist.begin());
    for (; roomItr != roomlist.end(); ++roomItr)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (!pRoom || !pRoom->Used())
        {
            continue;
        }

        if ((pRoom->GetRoomID() == roomId && !notRoom) || (pRoom->GetRoomID() != roomId && notRoom))
        {
            scaleVect = pRoom->GetRoomIntensityScale();
            scaleVect[color] = scale;
            pRoom->SetRoomIntensityScale(scaleVect);
        }
    }
}

void RoomManager::ChangeLightingGroup(unsigned short targetRoomID, unsigned short newGroup)
{
    Room* targetRoom = GetRoom(targetRoomID);
    if (!targetRoom)
    {
        return;
    }

    unsigned short oldGroup = targetRoom->GetLightingGroup();
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator roomItr;
    for (roomItr = fRooms.begin(); roomItr != fRooms.end(); ++roomItr)
    {
        Room* pRoom = (*roomItr).second;
        if (oldGroup == pRoom->GetLightingGroup())
        {
            pRoom->SetLightingGroup(newGroup);
        }
    }
}

Room::Room(unsigned short inRoomID, RoomManager* inMgr)
    : m_LowestWallStyle(kStyleNone)
    , m_LowestRoofStyle(kStyleNone)
    , fRoomID(inRoomID)
    , m_lightingGroup(0)
    , m_roomIntensityColorScale(1.0f)
{
    m_roomIntensityScaleDirty = false;
    fOverheadLightsOn = false;
    fRoomManager = inMgr;
    Clear();
}

Room::~Room()
{
    Clear();
    fPartition.erase(fPartition.begin(), fPartition.end());
}

void Room::Clear()
{
    fUsed = 0;
    fArea = 0;
    fObjectCount = 0;
    fWindowLightContribution = 0;
    fObjLightContribution = 0;
    fDirtyTotal = 0;
    fRoomImpactContribution = 0;
    fGoodObjectCount = 0;
    fBedCount = 0;
    fBathFixtureCount = 0;
    fFlooredArea = 0;
    fWallSegmentCount = 0;
    fPatternedWallSegmentCount = 0;
    fBasicScore = 0.0f;
    fLightLevel = 0.0f;
    fKnowIfOutside = false;
    fOutside = false;
    fLampCount = 0;
    fPeopleCount = 0;
    fIsPool = false;
    fDirty = true;
    m_pointLightDimmer = 0.0f;
    fLightPositions.clear();
}

eastl::vector<PenaltyRect, eastl::allocator>* Room::GetPartition()
{
    if (fPartition.size() == 0)
    {
        BuildRoomPartition(GetRoomID(), &fPartition);
    }
    return &fPartition;
}

void Room::ComputeRoom()
{
    float score;
    float objAmbient;
    float windowAmbient;
    float outsideAmbient;

    if (IsOutside())
    {
        fLightLevel = fRoomManager->GetOutsideAmbientLevel();
        score = fGoodObjectCount * sOutdoorGoodMultiplier;
        score += fRoomImpactContribution * sOutdoorBadMultiplier;
        fBasicScore = score;
        return;
    }

    objAmbient = fObjLightContribution;
    objAmbient /= 100.0f;
    objAmbient /= GetArea();
    objAmbient *= sLightContributionFactor;

    outsideAmbient = fRoomManager->GetOutsideAmbientLevel();
    windowAmbient = fWindowLightContribution;
    windowAmbient /= 100.0f;
    windowAmbient /= GetArea();
    windowAmbient *= outsideAmbient;
    windowAmbient *= sLightContributionFactor;
    if (windowAmbient > outsideAmbient)
    {
        windowAmbient = outsideAmbient;
    }

    float tem = windowAmbient + objAmbient;
    if (tem < 0.01f)
    {
        tem = 0.0f;
    }
    else if (tem > 0.9900000002235174)
    {
        tem = 1.0f;
    }
    fLightLevel = tem;

    float areaScore = GetArea();
    if (areaScore > sAreaScoreClip)
    {
        areaScore = sAreaScoreClip;
    }
    areaScore /= sAreaScoreClip;
    areaScore *= sAreaScoreRange;
    float lightScore = fLightLevel;
    areaScore += sAreaScoreLowLimit;
    lightScore *= sLightScoreRange;
    lightScore += sLightScoreLowLimit;

    float effectiveArea = GetArea();
    if (effectiveArea < sEffectiveAreaLowClip)
    {
        effectiveArea = sEffectiveAreaLowClip;
    }
    else if (effectiveArea > sEffectiveAreaHighClip)
    {
        effectiveArea = sEffectiveAreaHighClip;
    }

    float roomImpactScore = fRoomImpactContribution;
    roomImpactScore *= sRoomImpactMultiplier;
    roomImpactScore /= effectiveArea;

    float floorScore = (float)fFlooredArea / fArea;
    floorScore *= sFloorScoreRange;
    floorScore += sFloorScoreLowLimit;

    float wallScore = (float)fPatternedWallSegmentCount / fWallSegmentCount;
    wallScore *= sWallScoreRange;
    wallScore += sWallScoreLowLimit;

    score = wallScore + (floorScore + (roomImpactScore + (areaScore + lightScore)));
    fBasicScore = score;
    if (score < kMinRoomScore)
    {
        fBasicScore = kMinRoomScore;
    }
    else if (score > kMaxRoomScore)
    {
        fBasicScore = kMaxRoomScore;
    }
}

bool IsScoredStyle(WallStyle s) { return IsNormalStyle(s) || IsDoorStyle(s) || IsWindowStyle(s); }

void Room::CollectTileStats(const CTilePt& tile)
{
    struct SegSearch
    {
        TileWallsSegment seg;
        DiagonalSideSelector ds[kNumDiagonalSides];
        Sides side[kNumDiagonalSides];
    };
    static SegSearch segSrch[2] = { { kHorizDiag, { kTop, kBottom }, { kRoomAbove, kRoomBelow } },
                                    { kVertDiag, { kLeft, kRight }, { kRoomLeft, kRoomRight } } };

    if (IsOutside())
    {
        fArea += kHalfTilesPerTile;
        return;
    }

    TileWalls tw = GetFixedWorld()->GetWall(tile);
    if (tw.HasWall())
    {
        if (tw.HasDiagonal())
        {
            fArea += 1;
            SegSearch* ss = tw.HasWall(segSrch[0].seg) ? &segSrch[0] : &segSrch[1];
            WallStyle style = tw.GetStyle(ss->seg);
            bool hasPatt = false;
            bool hasFloor = false;
            for (int i = 0; i < kNumDiagonalSides; i++)
            {
                WallPattern pattern = tw.GetPattern(ss->seg, ss->ds[i]);
                if (pattern)
                {
                    hasPatt = true;
                }
                if (tw.GetFloorValue(ss->ds[i]))
                {
                    hasFloor = true;
                }
            }

            if (IsScoredStyle(style))
            {
                fWallSegmentCount++;
                if (hasPatt)
                {
                    fPatternedWallSegmentCount++;
                }
            }

            if (hasFloor)
            {
                fFlooredArea++;
            }
        }
        else
        {
            fArea += kHalfTilesPerTile;
            if (GetFixedWorld()->GetFloor(tile))
            {
                fFlooredArea += kHalfTilesPerTile;
            }

            for (TileWallsSegment seg = tw.First(); seg; seg = tw.Next(seg))
            {
                WallStyle style = tw.GetStyle(seg);
                if (!IsScoredStyle(style))
                {
                    continue;
                }

                fWallSegmentCount++;
                WallPattern pattern = tw.GetPattern(seg, kNotSpecified);
                if (pattern)
                {
                    fPatternedWallSegmentCount++;
                }
            }
        }
    }
    else
    {
        fArea += kHalfTilesPerTile;
        if (GetFixedWorld()->GetFloor(tile))
        {
            fFlooredArea += kHalfTilesPerTile;
        }
    }
}

int CountObjects(cXObject* first)
{
    int count = 0;
    for (cXObject* obj = first; obj; obj = obj->GetNext())
    {
        count++;
    }
    return count;
}

void Room::CollectObjectStats(ObjectIterator objectIter)
{
    for (; !objectIter.finished(); ++objectIter)
    {
        cXObject* object = *objectIter;
        fObjectCount++;

        int category = object->GetData(cXObject::kObjDataCategory);
        switch (category)
        {
            case kObjCategoryBed:
                fBedCount++;
                break;
            case kObjCategoryToilet:
            case kObjCategoryShower:
            case kObjCategoryBath:
                fBathFixtureCount++;
                break;
            case kObjCategoryColumn:
                break;
        }

        if (object->GetType() == kObjTypePerson)
        {
            fPeopleCount++;
        }

        if (object->CanContributeLight())
        {
            if (object->GetType() != kObjTypePortal)
            {
                fLampCount++;
            }

            int objContrib = object->GetLightingContribution();
            if (objContrib)
            {
                if (object->GetType() == kObjTypePortal)
                {
                    fWindowLightContribution += objContrib;
                }
                else
                {
                    fObjLightContribution += objContrib;
                }

                if (object->GetObjectLightSource() == kOLS_Lamp)
                {
                    FTilePt aPt;
                    object->GetLocation(&aPt);
                    EVec3 position = IsoToWorld(aPt, 0);
                    position.y += 5.0f;
                    fLightPositions.push_back(position);
                }
            }
        }

        fDirtyTotal += object->GetData(cXObject::kObjDataDirtyLevel);
        int roomImpact = object->GetData(cXObject::kObjDataRoomImpact);
        fRoomImpactContribution += roomImpact;
        if (roomImpact >= 0)
        {
            fGoodObjectCount++;
        }
    }
}

float Room::GetObjectDensity() { return (float)fObjectCount / (float)fArea; }

int Room::GetArea() { return fArea / kHalfTilesPerTile; }

void Room::AbsorbNewRoomList(const eastl::vector<CTilePt, eastl::allocator>& inRoomList)
{
    Clear();
    fRoomList = inRoomList;
    fUsed = 1;
    fDirty = true;
    fRoomList.size();
}

bool Room::IsTileInRoom(const CTilePt& where)
{
    const eastl::vector<CTilePt, eastl::allocator>& tiles = GetTileList();
    const CTilePt* it = tiles.begin();
    if (tiles.begin() != tiles.end())
    {
        for (; it != tiles.end(); it++)
        {
            if (*it == where)
            {
                return true;
            }
        }
    }

    return false;
}

bool Room::IsOutside()
{
    if (fUsed == 0)
    {
        return false;
    }

    if (!fKnowIfOutside)
    {
        fRoomList.size();
        const CTilePt* it = fRoomList.begin();
        fRoomList.end();
        fRoomList.begin();
        for (; it != fRoomList.end(); it++)
        {
            int id = GetFixedWorld()->GetRoom(*it);
            if (id == fRoomID)
            {
                int flags = GetFixedWorld()->GetFlags(*it);
                fOutside = (flags & kTileFlagOutside) != 0;
                fKnowIfOutside = true;
                break;
            }
        }

        if (!fKnowIfOutside)
        {
            if (fRoomList.size() == 1)
            {
                fOutside = true;
            }
            else
            {
                fOutside = false;
            }
            fKnowIfOutside = true;
        }
    }

    return fOutside;
}

void Room::SetOverheadLights(bool on)
{
    if (!IsOutside() && fOverheadLightsOn != on && !fIsPool)
    {
        fOverheadLightsOn = on;
        if (fLampCount == 0 && fLightLevel < kOverheadLightLevel)
        {
            GetRoomManager()->RoomLightingChanged(GetRoomID());
        }
    }
}

int Room::GetPeopleCount()
{
    int count = 0;
    ObjectModule* om = GetObjectModule();
    int iNumPeople = om->GetNumPeople();

    for (int i = 0; i < iNumPeople; i++)
    {
        cXPerson* p = om->GetPeople(i);
        if (!p->IsGhost() && p->GetCurrentRoom() == GetRoomID())
        {
            count++;
        }
    }

    return count;
}

float Room::GetAmbientLight() const
{
    if (fIsPool || (fOverheadLightsOn && fLampCount == 0 && fPeopleCount > 0 && fLightLevel < kOverheadLightLevel))
    {
        return kOverheadLightLevel;
    }
    return fLightLevel;
}

float Room::GetAmbientLightMultiplier()
{
    const eastl::vector<CTilePt, eastl::allocator>& tiles = GetTileList();
    float portalCount = 0.0f;

    for (const CTilePt* it = tiles.begin(); it != tiles.end(); it++)
    {
        int id = GetObjectModule()->GetTileObjectID(*it);
        cXObject* pObj = GetObjectModule()->GetObjectFromID(id);
        if (pObj && pObj->GetType() == kObjTypePortal)
        {
            portalCount += 1.0f;
        }
    }

    float roomArea = GetArea();
    float portalFactor = portalCount / roomArea;
    portalFactor = ECLAMP(portalFactor, 0.0f, 1.0f);
    return BlendFloat(portalFactor, 1.0f, 1.25f);
}

unsigned short GetLightRoomID(unsigned short roomId)
{
    RoomManager* roomMan = GetRoomManager();
    Room* room = roomMan->GetRoom(roomId);
    if (room)
    {
        Room* lightRoom = roomMan->GetRoom(room->GetLightingGroup());
        if (lightRoom)
        {
            return lightRoom->GetRoomID();
        }
    }
    return roomId;
}

void RoomManager::ResetRoomStyles()
{
    eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::iterator i;
    for (i = fRooms.begin(); i != fRooms.end(); ++i)
    {
        Room* rm = (*i).second;
        if (rm->IsOutside())
        {
            rm->m_LowestWallStyle = kStyleNone;
            rm->m_LowestRoofStyle = kStyleNone;
        }
        else
        {
            rm->m_LowestWallStyle = kStyleStylish;
            rm->m_LowestRoofStyle = kStyleStylish;
        }
    }
}

inline RoomScoreConstants::RoomScoreConstants() : GlobalConstantsClient(kRoomScoreConstantsID) {}
