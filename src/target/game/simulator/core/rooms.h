#ifndef TARGET_GAME_SIMULATOR_CORE_ROOMS_H
#define TARGET_GAME_SIMULATOR_CORE_ROOMS_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/ctilept.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/core/penaltyrect.h"
#include <EASTL/functional.h>
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include "target/game/simulator/core/wallstyles_enums.h"
#include "target/game/simulator/core/xprimitives.h"

class CTilePt;
class ConstantsClient;
class EVec3;
class PenaltyRect;
class Room;
class RoomManager;

enum ObjectStyle
{
    kStyleNone = 0,
    kStyleMakeshift = 1,
    kStyleSurvival = 2,
    kStyleDurable = 3,
    kStyleStylish = 4
};

class Room
{
public:
    enum Sides
    {
        kRoomNone = 0,
        kRoomLeft = 1,
        kRoomBelow = 2,
        kRoomRight = 3,
        kRoomAbove = 4
    };

    enum SpecialRoomID
    {
        kOutsideRoomID = 0,
        kInvalidRoomID = 0xFFFB,
        kPendingRoomID = 0xFFFC,
        kVertDiagRoomID = 0xFFFD,
        kHorizDiagRoomID = 0xFFFE,
        kUnassignedRoomID = 0xFFFF
    };

public:
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }
    float BasicScore() { return fBasicScore; }
    void SetDirty(bool dirty) { fDirty = dirty; }
    bool IsDirty() { return fDirty; }
    void SetIsPool(bool isPool) { fIsPool = isPool; }
    void SetUsed(int used) { fUsed = used; }
    void ClearPartition() { fPartition.erase(fPartition.begin(), fPartition.end()); }
    unsigned short GetRoomID() const { return fRoomID; }
    int Used() const { return fUsed; }
    const EVec3& GetRoomIntensityScale() const { return m_roomIntensityColorScale; }
    void SetRoomIntensityScale(EVec3 scale)
    {
        m_roomIntensityColorScale = scale;
        m_roomIntensityScaleDirty = true;
    }
    Room(unsigned short inRoomID, RoomManager* inMgr);
    ~Room();
    void Clear();
    eastl::vector<PenaltyRect, eastl::allocator>* GetPartition();
    void ComputeRoom();
    void CollectTileStats(const CTilePt& tile);
    void CollectObjectStats(ObjectIterator objectIter);
    float GetObjectDensity();
    int GetArea();
    void AbsorbNewRoomList(const eastl::vector<CTilePt, eastl::allocator>& inRoomList);
    bool IsTileInRoom(const CTilePt& where);
    bool IsOutside();
    void SetOverheadLights(bool on);
    int GetPeopleCount();
    float GetAmbientLight() const;
    float GetAmbientLightMultiplier();
    bool IsRoomIntensityScaleDirty() { return m_roomIntensityScaleDirty; }
    void ClearRoomIntensityScaleDirty() { m_roomIntensityScaleDirty = false; }
    float GetPointLightDimmer() const { return m_pointLightDimmer; }
    void SetPointLightDimmer(float dimmer) { m_pointLightDimmer = dimmer; }

    const eastl::vector<CTilePt, eastl::allocator>& GetTileList() const { return fRoomList; }

    unsigned short GetLightingGroup() const { return m_lightingGroup; }

    void SetLightingGroup(unsigned short) {}

    ObjectStyle m_LowestWallStyle;
    ObjectStyle m_LowestRoofStyle;

private:
    unsigned short fRoomID;
    unsigned short m_lightingGroup;
    eastl::vector<CTilePt, eastl::allocator> fRoomList;
    eastl::vector<EVec3, eastl::allocator> fLightPositions;
    eastl::vector<PenaltyRect, eastl::allocator> fPartition;
    int fUsed;
    EVec3 m_roomIntensityColorScale;
    bool m_roomIntensityScaleDirty;
    float m_pointLightDimmer;
    int fArea;
    int fFlooredArea;
    int fObjectCount;
    int fWindowLightContribution;
    int fObjLightContribution;
    int fDirtyTotal;
    int fRoomImpactContribution;
    int fGoodObjectCount;
    int fBedCount;
    int fBathFixtureCount;
    int fWallSegmentCount;
    int fPatternedWallSegmentCount;
    float fBasicScore;
    float fLightLevel;
    bool fDirty;
    bool fKnowIfOutside;
    bool fOutside;
    bool fOverheadLightsOn;
    bool fIsPool;
    RoomManager* fRoomManager;
    int fLampCount;
    int fPeopleCount;
};

struct DiagonalNode
{
    DiagonalNode(unsigned short id, Room::Sides side)
    {
        mID = id;
        mSide = side;
    }

    unsigned short mID;
    Room::Sides mSide;
};

class RoomManager
{
public:
    typedef eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator> RoomMap;
    typedef eastl::pair<DiagonalNode, DiagonalNode> DiagonalPair;
    typedef eastl::map<CTilePt, DiagonalPair, eastl::less<CTilePt>, eastl::allocator> DiagonalMap;

    unsigned short GetMaxRoomId()
    {
        unsigned short maxId = 0;
        RoomMap::const_iterator i;
        for (i = fRooms.begin(); !(i == fRooms.end()); ++i)
        {
            Room* aRoom = (*i).second;
            if (!aRoom || !aRoom->Used() || aRoom->IsOutside())
            {
                continue;
            }

            unsigned short cand = (*i).first;
            if (cand > maxId)
            {
                maxId = cand;
            }
        }
        return maxId;
    }

    float GetRoomEnvironmentScore(unsigned short id)
    {
        Room* r = GetRoom(id);
        if (r)
        {
            if (r->IsOutside())
            {
                return fOutdoorScore;
            }
            return r->BasicScore();
        }
        return 0.0f;
    }

    const RoomMap& GetRoomCollection() const { return fRooms; }
    Room* GetRoom(RoomMap::const_iterator it) const { return (*it).second; }
    Room* GetRoom(RoomMap::iterator it) { return (*it).second; }
    static RoomManager* GetRoomManager() { return sRoomMgr; }

    RoomManager();
    ~RoomManager();
    void RoomScoreChanged(int inRoomID);
    void RoomLightingChanged(int inRoomID);
    void AllRoomsLightingChanged();
    void AllRoomsScoreChanged();
    void ComputeRooms();
    Room* GetUnusedRoom();
    Room* GetRoom(unsigned short inRoomID);
    Room* GetNewRoom(unsigned short inRoomID);
    void UpdateRooms();
    void OffsetWorld(const CTilePt& inOffset);
    bool ProcessDegenerateTile(const CTilePt& inPt, unsigned short inRoom, Room::Sides inSide);
    bool ResolveDiagonal(const CTilePt& inPt,
                         Room** outRoom1,
                         Room** outRoom2,
                         Room::Sides* outSide1,
                         Room::Sides* outSide2);
    bool ResolveDiagonal(const CTilePt& inPt,
                         unsigned short* outRoom1,
                         unsigned short* outRoom2,
                         Room::Sides* outSide1,
                         Room::Sides* outSide2);
    void ResetRooms();
    void InitLights();
    float GetOutsideAmbientLevel();
    void ClearRoomPartitions();
    void ResetRoomManager();
    static void SetRoomIntensityScale(int roomId, bool notRoom, float scale);
    static void SetRoomIntensityColorScale(int roomId, bool notRoom, int color, float scale);
    void ChangeLightingGroup(unsigned short targetRoomID, unsigned short newGroup);
    void ResetRoomStyles();
    static RoomManager* CreateInstance() { return new RoomManager; }
    static void DestroyInstance(RoomManager* p) { delete p; }

    static RoomManager* sRoomMgr;

private:
    RoomMap fRooms;
    DiagonalMap fDiagonals;
    bool areRoomsDirty;
    bool fLightsInited;
    float fOutdoorScore;
    float fOutdoorObjectScore;
};

inline bool VALIDROOMID(unsigned short inRoomID) { return inRoomID < Room::kInvalidRoomID; }
bool IsScoredStyle(WallStyle s);
unsigned short GetLightRoomID(unsigned short roomId);
ConstantsClient* GetRoomScoreConstantsClient();

#endif
