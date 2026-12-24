#ifndef TARGET_GAME_SIMULATOR_CORE_XROUTING_H
#define TARGET_GAME_SIMULATOR_CORE_XROUTING_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/penaltyrect.h"
#include "target/game/simulator/core/routegoal.h"
#include "target/game/simulator/core/slots.h"

class CCollisionGrid;
class FTilePt;
class ReconBuffer;
struct RouteGoal;
class RoutingSlot;
class TileList;
class cXObject;
class cXPerson;
class cXPortal;

enum EvalTile
{
    kEvalTileOutOfBounds = 0,
    kEvalTileObstacle = 1,
    kEvalTileRoom = 2,
    kEvalTileWallInFront = 3,
    kEvalTilePersonObstacle = 4,
    kEvalTileAllClear = 5
};

enum RouteResult
{
    kRouteResultSuccess = 0,
    kRouteResultCantRoute = 1,
    kRouteResultRoomNotFound = 2,
    kRouteResultPathNotFound = 3,
    kRouteResultInterrupted = 4,
    kRouteResultCouldntSit = 5,
    kRouteResultCouldntStand = 6,
    kRouteResultNoValidGoals = 7,
    kRouteResultDestinationTileOccupied = 8,
    kRouteResultDestinationChairOccupied = 9,
    kRouteResultNoChairFound = 10,
    kRouteResultWallInWay = 11,
    kRouteResultAltitudesDontMatch = 12,
    kRouteResultDestinationOccupiedByPerson = 13
};

struct RouteBlockers
{
    int ComputeRouteResult();
    void ProcessTile(int tileResult);
    RouteBlockers(bool);

    bool fChairOnly;
    bool fChairOccupied;
    bool fTileGoalOffWorld;
    bool fTileOccupied;
    bool fTileOccupiedByPerson;
    bool fWallInTheWay;
};

class TileList : public eastl::vector<FTilePt, eastl::allocator>
{
public:
    void FindNearestPoint(FTilePt* inOutPt, int destNode);
};

void BuildRoomPartition(unsigned short inRoom, eastl::vector<PenaltyRect, eastl::allocator>* outPartition, bool);
void BuildRoomPartition(unsigned short inRoom, eastl::vector<PenaltyRect, eastl::allocator>* outPartition);

class XRoute : private eastl::vector<RouteGoal, eastl::allocator>
{
public:
    cXObject* GetDest() { return fDest; }
    cXObject* GetStart() { return fStart; }
    int GetTrapCount() const { return fTrapCount; }
    void SetTrapCount(int c) { fTrapCount = c; }
    int GetWaitStartTicks() const { return fWaitStartTicks; }
    void SetWaitStartTicks(int t) { fWaitStartTicks = t; }
    const FTilePt& GetLastLocation() const { return fLastLocation; }
    void SetLastLocation(const FTilePt& pt) { fLastLocation = pt; }
    cXPortal* GetCurPortal() { return fCurPortal; }
    void SetCurPortal(cXPortal* p) { fCurPortal = p; }
    signed short GetFootprintMask() const { return fFootprintMask; }
    const FTilePt& GetStartPt() const { return fStartPt; }
    void SetStartPt(const FTilePt& pt) { fStartPt = pt; }
    int GetExitDirFlag() const { return fExitDirFlag; }
    void SetExitDirFlag(int f) { fExitDirFlag = f; }
    bool GetValid() const { return fValid; }
    void SetValid(bool v) { fValid = v; }
    static float GetPersonVisibilityRadius() { return 3.0f; }
    void SetPersonToIgnore(cXPerson* p) { fIgnore = p; }
    cXPerson* GetMovingPerson() { return fMoving; }
    int GetMovingInteractionID() const { return fMoveInteractionID; }
    void SetMovingPerson(cXPerson* p, int id)
    {
        fMoving = p;
        fMoveInteractionID = id;
    }
    bool GetMoveSuccess() const { return fMoveSuccess; }
    void SetMoveSuccess(bool b) { fMoveSuccess = b; }
    int GetResult() const { return fResult; }
    void SetResult(int r) { fResult = r; }
    signed short GetBlockingObjectID() const { return fBlockingObjectID; }
    void SetIgnoreAllPeople(bool b) { fIgnoreAllPeople = b; }
    EvalTile EvalTileForGoal(FTilePt& loc, int facingDirection);
    XRoute();
    XRoute(cXObject* start, cXObject* dest, const RoutingSlot* slot);
    void Construct(cXObject* start, cXObject* dest, const RoutingSlot* slot);
    bool HasCurrentGoal();
    int CountGoals();
    int DebugCountGoals();
    RouteGoal& GetNthGoal(int n);
    void SetCurrentGoal(int goal);
    void ClearCurrentGoal();
    int GetMaxScore();
    RoutingSlot* GetRoutingSlot();
    void AddGoal(const RouteGoal& goal);
    RouteGoal& GetCurrentGoal();
    bool IsPersonSittingOnChairGoal(cXPerson* person);
    bool ShouldIgnore(cXObject* obj);
    void DoStream(ReconBuffer*, int);
    void ResetGoals();
    void BuildGoalList();
    bool FindPath(TileList& outTileList, int nMaxIterations);
    void ChooseStartingPoint();
    void ConstructGoals();
    static void DeallocateAllPathData();

    static eastl::vector<PenaltyRect, eastl::allocator> s_objPartition;

private:
    RoutingSlot fSlot;
    cXObject* fDest;
    cXObject* fStart;
    int fCurGoal;
    int fMaxScore;
    int fTrapCount;
    int fWaitStartTicks;
    FTilePt fLastLocation;
    cXPortal* fCurPortal;
    FTilePt fStartPt;
    int fExitDirFlag;
    bool fValid;
    cXPerson* fIgnore;
    cXPerson* fMoving;
    bool fMoveSuccess;
    int fResult;
    signed short fBlockingObjectID;
    bool fIgnoreAllPeople;
    int fMoveInteractionID;
    signed short fFootprintMask;
    int fMaxGoalCount;
    CCollisionGrid* m_CollisionGrid;
};

#endif
