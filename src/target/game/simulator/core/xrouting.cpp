#include "target/game/simulator/core/xrouting.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/objectdata/objfntableimpl.h"
#include "target/game/simulator/core/stdresfile.h"
#include "target/game/simulator/core/objresfile.h"
#include "target/game/simulator/core/quickresfile.h"
#include "target/game/simulator/core/language.h"
#include "target/game/simulator/core/xlingo.h"
#include "target/game/simulator/core/playerfamilyimpl.h"
#include "target/game/simulator/core/familyimpl.h"
#include "target/game/simulator/core/routing.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/utility/coordconversions.h"
#include "target/game/simulator/core/house.h"
#include <limits.h>

namespace
{
}
namespace
{
    void ConvertToFTileRect(PenaltyRect& r);
}

eastl::vector<PenaltyRect, eastl::allocator> XRoute::s_objPartition;

namespace
{
    void TransformToWorldCoords(const FTilePt* baseLocation, float tileX, float tileY, int dir, FTilePt* worldPoint)
    {
        int tem;
        switch (dir)
        {
            case 0:
                break;
            case 2:
            {
                tem = tileX;
                tileX = -tileY;
                tileY = tem;
                break;
            }
            case 4:
                tileX = -tileX;
                tileY = -tileY;
                break;
            case 6:
            {
                tem = tileX;
                tileX = tileY;
                tileY = -tem;
                break;
            }
            default:
            {
                EMat4 tr = ObjectRotationTf(dir);
                EVec3 point = IsoFracsToWorld(tileX, tileY);
                point = point * tr;
                FTilePt isoCoord = WorldToIso(point);
                tileX = isoCoord.x.whole;
                tileY = isoCoord.y.whole;
                break;
            }
        }
        tileX += baseLocation->x.whole;
        tileY += baseLocation->y.whole;
        worldPoint->x.whole = tileX;
        worldPoint->y.whole = tileY;
    }
} // namespace

namespace
{
    bool TILEROUTABLE(int x, int y, int level, unsigned short room, House*)
    {
        cFixedWorld* inWorld = GetFixedWorld();
        CTilePt pt(x, y, level);
        bool bNonRoutable = (inWorld->GetFlags(pt) & kTileFlagNotRoutable) != 0;
        if (bNonRoutable)
        {
            return false;
        }
        unsigned short tileRoom = inWorld->GetRoom(pt);
        bool roomOK = false;
        if (tileRoom == room)
        {
            roomOK = true;
        }
        else if (tileRoom == Room::kInvalidRoomID)
        {
            roomOK = true;
        }
        else
        {
            CTilePt tmpTile(x, y, level);
            for (ObjectIterator i(tmpTile, ObjectIterator::kAll); !i.finished(); ++i)
            {
                if ((*i)->GetType() == kObjTypePortal && (*i)->GetTreeID(kOEP_portal) != 0)
                {
                    cXPortal* portal = (*i)->GetPortal();
                    if (portal)
                    {
                        if (room == portal->GetOtherSide()->GetRoom())
                        {
                            roomOK = true;
                        }
                    }
                }
            }
        }
        return roomOK;
    }
} // namespace

namespace
{
    void CollapsePenaltyRects(eastl::vector<PenaltyRect, eastl::allocator>& partition)
    {
        int i;
        int j;
        int end = partition.size();
        bool bCombine;
        int pass;
        for (pass = 0; pass < 2; pass++)
        {
            for (i = 0; i < end - 1; i++)
            {
                if (partition[i].penalty == 10000)
                {
                    continue;
                }
                for (j = i + 1; end > j;)
                {
                    bCombine = false;
                    if (partition[j].penalty == 10000)
                    {
                        j++;
                        continue;
                    }
                    if (partition[i].bounds.top == partition[j].bounds.top &&
                        partition[i].bounds.bottom == partition[j].bounds.bottom)
                    {
                        if (partition[i].bounds.right >= partition[j].bounds.left &&
                            !(partition[i].bounds.right > partition[j].bounds.right))
                        {
                            partition[i].bounds.right = partition[j].bounds.right;
                            bCombine = true;
                        }
                        else if (partition[i].bounds.left >= partition[j].bounds.left &&
                                 !(partition[i].bounds.left > partition[j].bounds.right))
                        {
                            partition[i].bounds.left = partition[j].bounds.left;
                            bCombine = true;
                        }
                    }
                    if (bCombine)
                    {
                        end--;
                        partition[j] = partition[end];
                        partition.pop_back();
                    }
                    else
                    {
                        j++;
                    }
                }
            }
        }
        for (pass = 0; pass < 2; pass++)
        {
            for (i = 0; i < end - 1; i++)
            {
                if (partition[i].penalty == 10000)
                {
                    continue;
                }
                for (j = i + 1; end > j;)
                {
                    bCombine = false;
                    if (partition[j].penalty == 10000)
                    {
                        j++;
                        continue;
                    }
                    if (partition[i].bounds.left == partition[j].bounds.left &&
                        partition[i].bounds.right == partition[j].bounds.right)
                    {
                        if (partition[i].bounds.bottom >= partition[j].bounds.top &&
                            !(partition[i].bounds.bottom > partition[j].bounds.bottom))
                        {
                            partition[i].bounds.bottom = partition[j].bounds.bottom;
                            bCombine = true;
                        }
                        else if (partition[i].bounds.top >= partition[j].bounds.top &&
                                 !(partition[i].bounds.top > partition[j].bounds.bottom))
                        {
                            partition[i].bounds.top = partition[j].bounds.top;
                            bCombine = true;
                        }
                    }
                    if (bCombine)
                    {
                        end--;
                        partition[j] = partition[end];
                        partition.pop_back();
                    }
                    else
                    {
                        j++;
                    }
                }
            }
        }
    }
} // namespace

EvalTile XRoute::EvalTileForGoal(FTilePt& loc, int facingDirection)
{
    if (GetFixedWorld()->OutOfBounds(CTilePt(loc, 0)))
    {
        return kEvalTileOutOfBounds;
    }
    RoutingSlot* rs = GetRoutingSlot();
    if (!rs->GetIgnoreRooms())
    {
        CTilePt pt(loc, fStart->GetLevel());
        if (GetFixedWorld()->GetRoom(pt) != fStart->GetRoom())
        {
            return kEvalTileRoom;
        }
        if (facingDirection != -1)
        {
            int blockFlags = cXObject::GetWallBlockFlagsAtTile(pt, (facingDirection + 4) & TILE_DIRECTION_MASK);
            if (blockFlags & (1 << kTileDirectionNorth))
            {
                return kEvalTileWallInFront;
            }
            if (facingDirection & 1)
            {
                if ((blockFlags & (1 << kTileDirectionNorthEast)) || (blockFlags & (1 << kTileDirectionNorthWest)))
                {
                    return kEvalTileWallInFront;
                }
            }
        }
    }
    gPlacementConflict = NULL;
    if (!fStart->CanPlace(loc, fStart->GetLevel(), NULL, 0))
    {
        switch (gPlacementError)
        {
            case kPlacementErrorWallInTheWay:
                return kEvalTileWallInFront;
            case kPlacementErrorObjectInTheWay:
                if (gPlacementConflict)
                {
                    if (gPlacementConflict != fIgnore)
                    {
                        fBlockingObjectID = gPlacementConflict->GetID();
                        if (gPlacementConflict->GetType() == kObjTypePerson)
                        {
                            return kEvalTilePersonObstacle;
                        }
                        return kEvalTileObstacle;
                    }
                }
                break;
            case kPlacementErrorOutOfBounds:
                return kEvalTileOutOfBounds;
            default:
                return kEvalTileOutOfBounds;
        }
    }
    return kEvalTileAllClear;
}

XRoute::XRoute() { Construct(NULL, NULL, NULL); }

XRoute::XRoute(cXObject* start, cXObject* dest, const RoutingSlot* slot) { Construct(start, dest, slot); }

void XRoute::Construct(cXObject* start, cXObject* dest, const RoutingSlot* slot)
{
    fStart = start;
    fDest = dest;
    fIgnore = NULL;
    fMoving = NULL;
    if (slot)
    {
        fSlot = *slot;
    }
    fCurGoal = -1;
    fMaxScore = -1;
    fTrapCount = 0;
    fWaitStartTicks = 0;
    if (fStart)
    {
        fStart->GetLocation(&fLastLocation);
    }
    fCurPortal = NULL;
    fValid = true;
    fMoveSuccess = false;
    fResult = kRouteResultSuccess;
    fBlockingObjectID = 0;
    fIgnoreAllPeople = false;
    fFootprintMask = 0;
    if (fStart)
    {
        cXPerson* person = fStart->GetPerson();
        if (person)
        {
            fFootprintMask = person->GetPersonData(cXPerson::kPersonDataFootprintMask);
            person->ClearIgnoringObject();
        }
    }
    fMaxGoalCount = 0x30;
}

bool XRoute::HasCurrentGoal() { return fCurGoal != -1; }

int XRoute::CountGoals() { return size(); }

RouteGoal& XRoute::GetNthGoal(int n) { return (*this)[n]; }

void XRoute::SetCurrentGoal(int goal)
{
    E_ASSERT(goal < 0 || goal < size());
    fCurGoal = goal;
}

void XRoute::ClearCurrentGoal()
{
    if (fCurGoal != -1)
    {
        E_ASSERT(fCurGoal < 0 || fCurGoal < size());
        if (fCurGoal >= 0 && fCurGoal < size())
        {
            (*this)[fCurGoal].score = 0;
        }
        fCurGoal = -1;
        fMaxScore = -1;
    }
}

RoutingSlot* XRoute::GetRoutingSlot() { return &fSlot; }

int XRoute::DebugCountGoals()
{
    int count = 0;
    for (RouteGoal* goal = begin(); goal != end(); ++goal)
    {
        count++;
    }
    return count;
}

void XRoute::AddGoal(const RouteGoal& goal)
{
    push_back(goal);
    if (goal.score > fMaxScore)
    {
        fMaxScore = goal.score;
    }
}

RouteGoal& XRoute::GetCurrentGoal()
{
    E_ASSERT(fCurGoal < 0 || fCurGoal < size());
    return (*this)[fCurGoal];
}

bool XRoute::IsPersonSittingOnChairGoal(cXPerson* person)
{
    for (RouteGoal* i = begin(); i != end(); ++i)
    {
        short chairID = i->chairID;
        if (chairID != 0)
        {
            cXObject* obj = fDest->GetObjectFromID(chairID);
            if (obj && obj->IsChair() && person->GetContainer() == obj)
            {
                return true;
            }
        }
    }
    return false;
}

bool XRoute::ShouldIgnore(cXObject* obj)
{
    if (obj->CanIntersectPeople())
    {
        int penalty = obj->GetData(cXObject::kObjDataRoutePenalty);
        if (penalty == 0)
        {
            return true;
        }
    }
    if (obj->GetContainer())
    {
        return true;
    }
    if (obj->GetType() != kObjTypePerson)
    {
        return obj->RunTree(kOEP_allowIntersection, fStart->GetID(), NULL);
    }
    if (fIgnoreAllPeople)
    {
        return true;
    }
    cXPerson* pers = obj->GetPerson();
    if (pers)
    {
        if (obj == fIgnore)
        {
            return true;
        }
        float dist = fStart->CalcShortDistance(obj);
        if (dist > GetPersonVisibilityRadius())
        {
            return true;
        }
    }
    return false;
}

void XRoute::DoStream(ReconBuffer*, int) {}

void XRoute::ResetGoals()
{
    clear();
    fCurGoal = -1;
    fMaxScore = -1;
}

void BuildRoomPartition(unsigned short inRoom, eastl::vector<PenaltyRect, eastl::allocator>* outPartition, bool)
{
    House* house = GetHouse();
    int inflateSize = cXObject::GetPersonWidth() / 2;
    RoomManager::GetRoomManager()->GetRoom(inRoom);
    int x;
    int y;
    int l = 0, r = 0, t = 0, b = 0;
    bool done;
    cFixedWorld* world = GetFixedWorld();
    int gridXLim = world->GetXSize() - 1;
    int gridYLim = world->GetYSize() - 1;
    outPartition->size();
    x = 1;
    y = 1;
    done = false;
    while (!done)
    {
        CTilePt pt(x, y, 1);
        if (inRoom == world->GetRoom(pt))
        {
            l = r = x;
            t = b = y;
            done = true;
        }
        if (++x >= gridXLim)
        {
            x = 1;
            if (++y >= gridYLim)
            {
                done = true;
            }
        }
    }
    done = false;
    while (!done)
    {
        CTilePt pt(x, y, 1);
        if (inRoom == world->GetRoom(pt))
        {
            if (x < l)
            {
                l = x;
            }
            if (x > r)
            {
                r = x;
            }
            if (y < t)
            {
                t = y;
            }
            if (y > b)
            {
                b = y;
            }
        }
        if (++x >= gridXLim)
        {
            x = 1;
            if (++y >= gridYLim)
            {
                done = true;
            }
        }
    }
    if (l > 1)
    {
        l--;
    }
    if (r < gridXLim - 1)
    {
        r++;
    }
    if (t > 1)
    {
        t--;
    }
    if (b < gridYLim - 1)
    {
        b++;
    }
    {
        PenaltyRect left(l - 1, t - 1, l, b + 2, INT_MAX);
        ConvertToFTileRect(left);
        outPartition->push_back(left);
        left.bounds.Offset((r - l + 2) * 16, 0);
        outPartition->push_back(left);
        PenaltyRect top(l - 1, t - 1, r + 2, t, INT_MAX);
        ConvertToFTileRect(top);
        outPartition->push_back(top);
        top.bounds.Offset(0, (b - t + 2) * 16);
        outPartition->push_back(top);
    }
    x = l;
    for (done = false; !done; done = ++x > r && (x = l, ++t > b))
    {
        if (!TILEROUTABLE(x, t, 1, inRoom, house))
        {
            PenaltyRect rect(x, t, x + 1, t + 1, INT_MAX);
            ConvertToFTileRect(rect);
            int sectNum = FindIntersectingRect(&rect.bounds, outPartition);
            if (sectNum != -1)
            {
                int right = (*outPartition)[sectNum].bounds.right / 16;
                if (x != right)
                {
                    x = right - 1;
                }
            }
            else
            {
                int x2 = x + 1;
                while (x2 <= r && !TILEROUTABLE(x2, t, 1, inRoom, house))
                {
                    x2++;
                }
                int y2 = t + 1;
                int right;
                bool rowclear = true;
                for (;;)
                {
                    for (right = x; right < x2; right++)
                    {
                        if (TILEROUTABLE(right, y2, 1, inRoom, house))
                        {
                            rowclear = false;
                            break;
                        }
                    }
                    if (!(rowclear && y2 <= b))
                    {
                        break;
                    }
                    y2++;
                }
                rect.bounds.bottom = y2 * 16;
                rect.bounds.right = x2 * 16;
                outPartition->push_back(rect);
            }
        }
        else
        {
            CTilePt pt(x, t, 1);
            TileWalls tw = world->GetWall(pt);
            if (tw.HasWall(kBottomLeft))
            {
                bool canWalkThrough = false;
                if (IsDoorlikeStyle(tw.GetStyle(kBottomLeft)))
                {
                    canWalkThrough = true;
                }
                else if (!TILEROUTABLE(x, t + 1, 1, inRoom, house))
                {
                    canWalkThrough = true;
                }
                if (!canWalkThrough)
                {
                    PenaltyRect rect(x, t + 1, x + 1, t + 1, INT_MAX);
                    ConvertToFTileRect(rect);
                    outPartition->push_back(rect);
                }
            }
            if (tw.HasWall(kBottomRight))
            {
                bool canWalkThrough = false;
                if (IsDoorlikeStyle(tw.GetStyle(kBottomRight)))
                {
                    canWalkThrough = true;
                }
                else if (!TILEROUTABLE(x + 1, t, 1, inRoom, house))
                {
                    canWalkThrough = true;
                }
                if (!canWalkThrough)
                {
                    PenaltyRect rect(x + 1, t, x + 1, t + 1, INT_MAX);
                    ConvertToFTileRect(rect);
                    outPartition->push_back(rect);
                }
            }
            if (tw.HasDiagonal())
            {
                PenaltyRect rect1(x, t, x + 1, t + 1, INT_MAX);
                ConvertToFTileRect(rect1);
                PenaltyRect rect2(rect1);
                PenaltyRect rect3(rect1);
                if (tw.HasWall(kHorizDiag))
                {
                    tw.HasWall(kVertDiag);
                    rect1.bounds.right -= 14;
                    rect1.bounds.top += 14;
                    rect2.bounds.left += 14;
                    rect2.bounds.bottom -= 14;
                }
                else
                {
                    tw.HasWall(kVertDiag);
                    rect1.bounds.bottom -= 14;
                    rect1.bounds.right -= 14;
                    rect2.bounds.left += 14;
                    rect2.bounds.top += 14;
                }
                rect3.bounds.Inflate(-7, -7);
                outPartition->push_back(rect1);
                outPartition->push_back(rect2);
                outPartition->push_back(rect3);
            }
        }
    }
    int roomStop = outPartition->size();
    PenaltyRect* i;
    int cnt;
    for (cnt = 0, i = outPartition->begin(); cnt < roomStop; i++, cnt++)
    {
        i->bounds.Inflate(inflateSize, inflateSize);
    }
}

namespace
{
    inline void ConvertToFTileRect(PenaltyRect& r)
    {
        r.bounds.left <<= 4;
        r.bounds.top <<= 4;
        r.bounds.right <<= 4;
        r.bounds.bottom <<= 4;
    }
} // namespace

void BuildRoomPartition(unsigned short inRoom, eastl::vector<PenaltyRect, eastl::allocator>* outPartition)
{ BuildRoomPartition(inRoom, outPartition, true); }

void XRoute::BuildGoalList()
{
    ChooseStartingPoint();
    cXPerson* person = fStart->GetPerson();
    if (person)
    {
        Room* rm = RoomManager::GetRoomManager()->GetRoom(person->GetRoom());
        if (rm)
        {
            if (rm->GetArea() > 250)
            {
                fMaxGoalCount = 8;
            }
        }
    }
    short dir = fStart->GetData(cXObject::kObjDataDirection);
    if (person)
    {
        person->SetPersonData(cXPerson::kPersonDataFootprintExtensions, fFootprintMask);
    }
    ConstructGoals();
    if (person)
    {
        person->SetPersonData(cXPerson::kPersonDataFootprintExtensions, 0);
    }
    fStart->SetData(cXObject::kObjDataDirection, dir);
}

bool XRoute::FindPath(TileList& outTileList, int nMaxIterations)
{
    bool ignoreAllObjects = false;
    bool ignoreRooms = false;
    bool enableTerrainPenalty = true;
    cXPerson* person = fStart->GetPerson();
    if (person && person->IsGhost())
    {
        ignoreAllObjects = true;
        ignoreRooms = true;
    }
    if (fStart->GetData(cXObject::kObjDataWalkRunStyle) != 0)
    {
        enableTerrainPenalty = false;
    }
    if (size() == 0)
    {
        if (GetResult() == kRouteResultCantRoute)
        {
            SetResult(kRouteResultNoValidGoals);
        }
        return false;
    }
    ObjectModule* module = GetObjectModule();
    unsigned short roomID = fStart->GetRoom();
    if (!ignoreRooms && roomID != fDest->GetRoom())
    {
        ClearCurrentGoal();
        return false;
    }
    Room* room = RoomManager::GetRoomManager()->GetRoom(roomID);
    if (room == NULL)
    {
        ClearCurrentGoal();
        return false;
    }
    bool outside = room->IsOutside();
    IPoint ptbegin;
    fStartPt.GetWholePoint(&ptbegin);
    IRect startRect;
    fStart->GetRect().GetWholeRect(&startRect);
    int defaultPenalty;
    if (enableTerrainPenalty && outside)
    {
        defaultPenalty = 3;
    }
    else
    {
        defaultPenalty = 0;
    }
    int inflateSize = cXObject::GetPersonWidth() / 2;
    int personInflateSize = cXObject::GetPersonWidth() / 2;
    s_objPartition.clear();
    if (!ignoreAllObjects)
    {
        for (cXObject* srch = module->GetFirst(); srch != NULL; srch = srch->GetNext())
        {
            if (srch != fStart && srch->GetRoom() == roomID && !ShouldIgnore(srch))
            {
                const FTileRect& srchRect = srch->GetRect();
                int penalty = srch->GetData(cXObject::kObjDataRoutePenalty) != 0 ? 10 : INT_MAX;
                PenaltyRect rect(srchRect.left.whole, srchRect.top.whole, srchRect.right.whole, srchRect.bottom.whole,
                                 penalty);
                if (srch->GetType() == kObjTypePortal)
                {
                    int flags = srch->GetWallBlockFlags();
                    if (flags & (1 << kTileDirectionNorth))
                    {
                        penalty = 10000;
                        rect = PenaltyRect(srchRect.left.whole, srchRect.top.whole, srchRect.right.whole,
                                           srchRect.top.whole + 1, 10000);
                        rect.bounds.Inflate(personInflateSize, personInflateSize);
                    }
                    if (flags & (1 << kTileDirectionEast))
                    {
                        penalty = 10000;
                        rect = PenaltyRect(srchRect.right.whole - 1, srchRect.top.whole, srchRect.right.whole,
                                           srchRect.bottom.whole, 10000);
                        rect.bounds.Inflate(personInflateSize, personInflateSize);
                    }
                    if (flags & (1 << kTileDirectionSouth))
                    {
                        penalty = 10000;
                        rect = PenaltyRect(srchRect.left.whole, srchRect.bottom.whole - 1, srchRect.right.whole,
                                           srchRect.bottom.whole, 10000);
                        rect.bounds.Inflate(personInflateSize, personInflateSize);
                    }
                    if (flags & (1 << kTileDirectionWest))
                    {
                        penalty = 10000;
                        rect = PenaltyRect(srchRect.left.whole, srchRect.top.whole, srchRect.left.whole + 1,
                                           srchRect.bottom.whole, 10000);
                        rect.bounds.Inflate(personInflateSize, personInflateSize);
                    }
                }
                if (srch->GetType() == kObjTypePerson)
                {
                    rect.bounds.Inflate(personInflateSize, personInflateSize);
                }
                else if (penalty == INT_MAX)
                {
                    rect.bounds.Inflate(inflateSize, inflateSize);
                }
                IRect tmp;
                if (!rect.bounds.PointIn(IPoint(fStartPt.x.whole, fStartPt.y.whole)))
                {
                    s_objPartition.push_back(rect);
                }
                else if (srch->GetPerson())
                {
                    rect.bounds.Inflate(-personInflateSize, -personInflateSize);
                    if (!tmp.Intersect(&rect.bounds, &startRect))
                    {
                        s_objPartition.push_back(rect);
                        person->SetIgnoringObject(srch);
                    }
                    else
                    {
                        rect.penalty = 1000;
                        s_objPartition.push_back(rect);
                        rect.bounds.Inflate(personInflateSize, personInflateSize);
                        person->SetIgnoringObject(srch);
                    }
                }
                else if (rect.penalty == INT_MAX)
                {
                    rect.bounds.Inflate(-inflateSize, -inflateSize);
                    if (!tmp.Intersect(&rect.bounds, &startRect))
                    {
                        s_objPartition.push_back(rect);
                    }
                    else
                    {
                        rect.penalty = 10000;
                        s_objPartition.push_back(rect);
                        rect.bounds.Inflate(inflateSize, inflateSize);
                        person->SetIgnoringObject(srch);
                    }
                }
            }
        }
    }
    CollapsePenaltyRects(s_objPartition);
    RoutingParams prs;
    eastl::vector<PenaltyRect, eastl::allocator> overridePartition;
    prs.partition1 = &s_objPartition;
    if (!ignoreRooms)
    {
        prs.partition2 = room->GetPartition();
    }
    prs.defaultPenalty = defaultPenalty;
    eastl::vector<PenaltyRect, eastl::allocator> goalList;
    prs.goalList = &goalList;
    goalList.reserve(CountGoals());
    eastl::vector<int, eastl::allocator> goalMap;
    goalMap.reserve(CountGoals());
    for (int i = 0; i < CountGoals(); i++)
    {
        const RouteGoal& rg = GetNthGoal(i);
        if (rg.score > 0)
        {
            int x = rg.loc.x.whole;
            int y = rg.loc.y.whole;
            PenaltyRect pr(x, y, x + 1, y + 1, (fMaxScore - rg.score) * 16);
            goalList.push_back(pr);
            goalMap.push_back(i);
        }
    }
    if (!ignoreRooms && (room->GetObjectDensity() > 0.2f || room->GetArea() < 100))
    {
        prs.limitFreeRectSize = false;
    }
    else
    {
        prs.limitFreeRectSize = true;
        prs.maxFreeRectSize = 128;
    }
    prs.begin = ptbegin;
    prs.limitFreeRectRatio = false;
    prs.useRealDistance = true;
    prs.smooth = true;
    prs.routeNearDest = false;
    Path thePath;
    if ((int)(goalList.size() * room->GetArea()) + 50 < nMaxIterations)
    {
        nMaxIterations = goalList.size() * room->GetArea() + 50;
    }
    bool unreachable = false;
    m_CollisionGrid = cXPerson::GetStaticCollisionGrid();
    m_CollisionGrid->ClearAllBuckets();
    prs.m_CollisionGrid = m_CollisionGrid;
    if (!ignoreAllObjects)
    {
        m_CollisionGrid->AddRectsToBuckets(s_objPartition);
    }
    if (!ignoreRooms)
    {
        m_CollisionGrid->AddRectsToBuckets(*prs.partition2);
    }
    if (room->GetArea() > 256 && prs.limitFreeRectSize)
    {
        prs.limitFreeRectSize = false;
        thePath.InitPath(&prs);
        while (!thePath.PathComplete())
        {
            if (thePath.GetIterations() > nMaxIterations)
            {
                break;
            }
            thePath.AdvancePath();
        }
        if (thePath.GetFinalPath().size() == 0)
        {
            unreachable = true;
        }
        prs.limitFreeRectSize = true;
        thePath.ClearPath();
    }
    if (unreachable)
    {
        SetResult(kRouteResultPathNotFound);
        return false;
    }
    thePath.InitPath(&prs);
    while (!thePath.PathComplete())
    {
        if (thePath.GetIterations() > nMaxIterations)
        {
            break;
        }
        thePath.AdvancePath();
    }
    if (thePath.GetChosenGoal() == -1)
    {
        ClearCurrentGoal();
    }
    else
    {
        SetCurrentGoal(goalMap[thePath.GetChosenGoal()]);
    }
    const eastl::vector<IPoint, eastl::allocator>& finalPath = thePath.GetFinalPath();
    int numPoints = finalPath.size();
    for (int ct = 0; ct < numPoints; ct++)
    {
        FTilePt fpt;
        fpt.SetWholePoint(finalPath[ct]);
        outTileList.push_back(fpt);
    }
    if (numPoints != 0)
    {
        return true;
    }
    SetResult(kRouteResultPathNotFound);
    return false;
}

void TileList::FindNearestPoint(FTilePt* inOutPt, int minCnt)
{
    int maxCnt = 0;
    int cnt = 0;
    if (minCnt < 0)
    {
        cnt = 0;
        maxCnt = size() - 3;
    }
    else if (minCnt == 0)
    {
        maxCnt = 0;
        cnt = 0;
    }
    else if (minCnt > 0)
    {
        maxCnt = minCnt - 1;
        cnt = maxCnt;
    }
    if (cnt < 0 || cnt > size() - 3 || maxCnt < 0 || maxCnt > size() - 3)
    {
        return;
    }
    {
        FTilePt p(*inOutPt);
        FTilePt best((*this)[cnt]);
        float bestDist = p.SquareDist(best);
        for (; cnt <= maxCnt; cnt++)
        {
            FTilePt a((*this)[cnt]);
            FTilePt b((*this)[cnt + 1]);
            float xdelAB = a.x.whole - b.x.whole;
            float ydelAB = a.y.whole - b.y.whole;
            float xdelPB = p.x.whole - b.x.whole;
            float ydelPB = p.y.whole - b.y.whole;
            float sqDistAB = xdelAB * xdelAB + ydelAB * ydelAB;
            // RETAIL BUG: a and b equal (a zero-length segment) makes this 0 / 0; the NaN point becomes "best"
            float t = (xdelPB * xdelAB + ydelPB * ydelAB) / sqDistAB;
            if (t < 0.0f)
            {
                t = 0.0f;
            }
            else if (t > 1.0f)
            {
                t = 1.0f;
            }
            FTilePt closest(b, a, t);
            float dist = p.SquareDist(closest);
            if (dist < bestDist)
            {
                bestDist = dist;
                best = closest;
            }
        }
        *inOutPt = best;
    }
}

static void SetDirectionForGoalSearch(cXObject* router, short objDir, short scanDir, RoutingSlot* slot)
{
    short dir;
    if (slot->IsOnTopOfObject())
    {
        dir = objDir + 4;
    }
    else if (slot->IsFacingAwayFromObject())
    {
        dir = scanDir;
    }
    else if (slot->IsFacingTowardsObject())
    {
        dir = scanDir + 4;
    }
    else if (!slot->IsAnyFacingAllowed())
    {
        dir = objDir + slot->GetFacingDirection();
    }
    else
    {
        E_ASSERT(slot->GetFacingDirection());
        return;
    }
    router->SetData(cXObject::kObjDataDirection, dir % kTileDirectionCount);
}

void XRoute::ChooseStartingPoint()
{
    FTilePt startLoc;
    fStart->GetLocation(&startLoc);
    SetStartPt(startLoc);
    SetExitDirFlag(0);
    cXObject* container = fStart->GetContainer();
    if (container && container->IsChair())
    {
        short entryFlags = container->GetDef()->chairEntryFlags;
        int bestDist = 0;
        bool distFound = false;
        FTilePt destLoc;
        fDest->GetLocation(&destLoc);
        for (int dir = 0; dir < kTileDirectionCount; dir++)
        {
            if (entryFlags & (1 << dir))
            {
                int checkDir = (dir + container->GetData(cXObject::kObjDataDirection)) % kTileDirectionCount;
                FTilePt checkLoc(startLoc);
                checkLoc += FTilePt(checkDir);
                EvalTile tileResult = EvalTileForGoal(checkLoc, checkDir);
                if (tileResult == kEvalTilePersonObstacle || tileResult == kEvalTileAllClear)
                {
                    int dist = checkLoc.SquareDist(destLoc);
                    if (!distFound || dist < bestDist)
                    {
                        SetStartPt(checkLoc);
                        SetExitDirFlag(1 << dir);
                        bestDist = dist;
                        distFound = true;
                    }
                }
            }
        }
    }
}

inline int RouteBlockers::ComputeRouteResult()
{
    if (fChairOccupied)
    {
        return kRouteResultDestinationChairOccupied;
    }
    if (fTileOccupiedByPerson)
    {
        return kRouteResultDestinationOccupiedByPerson;
    }
    if (fTileOccupied)
    {
        return kRouteResultDestinationTileOccupied;
    }
    if (fWallInTheWay)
    {
        return kRouteResultWallInWay;
    }
    if (fChairOnly)
    {
        return kRouteResultNoChairFound;
    }
    return kRouteResultSuccess;
}

inline void RouteBlockers::ProcessTile(int tileResult)
{
    switch (tileResult)
    {
        case kEvalTileWallInFront:
            fWallInTheWay = true;
            break;
        case kEvalTileRoom:
            fWallInTheWay = true;
            break;
        case kEvalTileObstacle:
            fTileOccupied = true;
            break;
        case kEvalTilePersonObstacle:
            fTileOccupiedByPerson = true;
            break;
        case kEvalTileOutOfBounds:
            fTileGoalOffWorld = true;
            break;
        case kEvalTileAllClear:
            break;
    }
}

inline RouteBlockers::RouteBlockers(bool p0)
{
    fChairOnly = p0;
    fChairOccupied = false;
    fTileGoalOffWorld = false;
    fTileOccupied = false;
    fTileOccupiedByPerson = false;
    fWallInTheWay = false;
}

void XRoute::ConstructGoals()
{
    ResetGoals();
    RoutingSlot* routingSlot = &fSlot;
    cXObject* dest = fDest;
    int simType = fStart->GetPerson()->GetSimType();
    if (routingSlot && dest)
    {
        int objDir = dest->GetData(cXObject::kObjDataDirection);
        if (routingSlot->Absolute())
        {
            objDir = 0;
        }
        FTilePt objLoc;
        fDest->GetLocation(&objLoc);
        if (routingSlot->GetUseAverageObjectLocation())
        {
            if (dest->IsMultiTile() && dest->GetMTObject())
            {
                objLoc = dest->GetMTObject()->GetAverageLocation();
            }
            else
            {
                objLoc = dest->GetAverageLocation();
            }
        }
        if (routingSlot->IsOnTopOfObject())
        {
            RouteGoal rg;
            TransformToWorldCoords(&objLoc, routingSlot->GetXOffset(simType), routingSlot->GetYOffset(simType), objDir,
                                   &rg.loc);
            int wallDir = -1;
            if (objLoc != rg.loc)
            {
                if (objLoc.x.Integer() != rg.loc.x.Integer() || objLoc.y.Integer() != rg.loc.y.Integer())
                {
                    wallDir = objLoc.GetApproximateDirection(rg.loc);
                }
            }
            SetDirectionForGoalSearch(fStart, objDir, 0, routingSlot);
            RouteBlockers block(false);
            EvalTile tileResult = EvalTileForGoal(rg.loc, wallDir);
            block.ProcessTile(tileResult);
            if (tileResult == kEvalTileAllClear)
            {
                rg.score = 100;
                rg.chairID = 0;
                AddGoal(rg);
                return;
            }
            SetResult(block.ComputeRouteResult());
            return;
        }
        int minTileDist = routingSlot->GetMinDist();
        int maxTileDist = routingSlot->GetMaxDist();
        int optimalDist = routingSlot->GetOptimalDist();
        if (minTileDist < 0 || minTileDist > 512 || maxTileDist <= 0 || maxTileDist > 512 ||
            maxTileDist < minTileDist || optimalDist < minTileDist || optimalDist > maxTileDist)
        {
            return;
        }
        {
            int chairBonus = routingSlot->GetMultiplier(RoutingSlot::kVerticalPositionSitting) * 10;
            int standBonus = routingSlot->GetMultiplier(RoutingSlot::kVerticalPositionStanding);
            if (standBonus < routingSlot->GetMultiplier(RoutingSlot::kVerticalPositionUnknown2))
            {
                standBonus = routingSlot->GetMultiplier(RoutingSlot::kVerticalPositionUnknown2);
            }
            int maxSqDist = maxTileDist * maxTileDist;
            int minSqDist = minTileDist * minTileDist;
            standBonus *= 10;
            RouteGoal rg;
            rg.score = 0;
            FTilePt& objectLocation = objLoc;
            int wallBlockFlags = 0;
            if (!routingSlot->GetIgnoreRooms())
            {
                wallBlockFlags = cXObject::GetWallBlockFlagsAtTile(dest->GetCTilePt(), objDir);
            }
            int wallDiminishFlags = 0;
            if (wallBlockFlags != 0)
            {
                for (int i = 0; i < kTileDirectionCount; i++)
                {
                    if (wallBlockFlags & (1 << i))
                    {
                        wallDiminishFlags |=
                            (1 << i) | (1 << ((i + 1) & TILE_DIRECTION_MASK)) | (1 << ((i - 1) & TILE_DIRECTION_MASK));
                    }
                }
            }
            int resolution = routingSlot->GetResolution();
            if (chairBonus != 0)
            {
                resolution = 16;
            }
            float coneMult = 16.0f / resolution;
            RouteBlockers block(chairBonus > 0 && standBonus == 0);
            for (int dirCount = 0; dirCount < kTileDirectionCount; dirCount++)
            {
                if (routingSlot->IsDirectionAllowed(dirCount))
                {
                    if (wallBlockFlags & (1 << dirCount))
                    {
                        block.fWallInTheWay = true;
                    }
                    else
                    {
                        int curDirection = (objDir + dirCount) % kTileDirectionCount;
                        int chairDir = (curDirection + 4) % kTileDirectionCount;
                        int endY = 0.0625f * (coneMult * -maxTileDist);
                        int startY = 0.0625f * (coneMult * -minTileDist);
                        if (chairBonus > 0)
                        {
                            startY++;
                            endY--;
                            if (startY >= 0)
                            {
                                startY = -1;
                            }
                        }
                        SetDirectionForGoalSearch(fStart, objDir, curDirection, routingSlot);
                        bool wallFound = false;
                        for (int y = startY; y >= endY && !wallFound; y--)
                        {
                            int maxX = -y;
                            for (int x = y; x <= maxX; x++)
                            {
                                FTilePt test;
                                TransformToWorldCoords(
                                    &objectLocation, (x * resolution) + routingSlot->GetXOffset(simType),
                                    (y * resolution) + routingSlot->GetYOffset(simType), curDirection, &rg.loc);
                                cXObject* obstacle;
                                for (int entryDir = -1; entryDir <= 8; entryDir++)
                                {
                                    int bonus = 0;
                                    short chairID = 0;
                                    short entryDirFlag = 0;
                                    int finalX = (x * resolution) + routingSlot->GetXOffset(simType);
                                    int finalY = (y * resolution) + routingSlot->GetYOffset(simType);
                                    if (entryDir == -1 || entryDir == 8)
                                    {
                                        bool award = false;
                                        if (standBonus < chairBonus)
                                        {
                                            if (entryDir == 8)
                                            {
                                                award = true;
                                            }
                                        }
                                        else if (entryDir == -1)
                                        {
                                            award = true;
                                        }
                                        if (award)
                                        {
                                            bonus = standBonus;
                                        }
                                        entryDirFlag = 1 << dirCount;
                                    }
                                    else if (chairBonus != 0)
                                    {
                                        OffsetCoordsInDirection(entryDir, finalX, finalY, 16);
                                        int testX = finalX >> 4;
                                        int testY = finalY >> 4;
                                        bool inCone = true;
                                        if (testY == y)
                                        {
                                            inCone = false;
                                            if (testX >= y && testX <= maxX)
                                            {
                                                inCone = true;
                                            }
                                        }
                                        else if (testY > y)
                                        {
                                            inCone = false;
                                            if (testX > y && testX < maxX)
                                            {
                                                inCone = true;
                                            }
                                        }
                                        if (inCone)
                                        {
                                            TransformToWorldCoords(&objectLocation, finalX, finalY, curDirection,
                                                                   &test);
                                            if (!GetFixedWorld()->OutOfBounds(CTilePt(test, 0)))
                                            {
                                                obstacle = dest->GetObstacleAtLocation(test, dest->GetLevel(), false);
                                                if (obstacle && obstacle->IsChair() &&
                                                    chairDir == obstacle->GetData(cXObject::kObjDataDirection))
                                                {
                                                    short chairEntryFlags = obstacle->GetDef()->chairEntryFlags;
                                                    entryDirFlag = 1 << entryDir;
                                                    if (chairEntryFlags & entryDirFlag)
                                                    {
                                                        cXObject* sitter = obstacle->GetContainedObject(0);
                                                        if (sitter == NULL || sitter == fStart)
                                                        {
                                                            bonus = chairBonus;
                                                            chairID = obstacle->GetID();
                                                        }
                                                        else
                                                        {
                                                            block.fChairOccupied = true;
                                                            fBlockingObjectID = sitter->GetID();
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    if (bonus == 0)
                                    {
                                        continue;
                                    }
                                    float sqDist = finalX * finalX + finalY * finalY;
                                    if (sqDist > maxSqDist || sqDist < minSqDist)
                                    {
                                        continue;
                                    }
                                    int dist = fastsqrtf(sqDist);
                                    dist -= optimalDist;
                                    if (dist < 0)
                                    {
                                        dist = -dist;
                                    }
                                    rg.score = 100 - (int)((float)dist * routingSlot->GetGradient());
                                    rg.score += bonus;
                                    if (routingSlot->HasRandomScoring())
                                    {
                                        rg.score += SRand(20);
                                        rg.score -= 10;
                                    }
                                    if ((wallDiminishFlags & (1 << dirCount)) == 0)
                                    {
                                        rg.score += 25;
                                    }
                                    TransformToWorldCoords(&objectLocation, (float)finalX, (float)finalY, curDirection,
                                                           &test);
                                    if (test == GetStartPt())
                                    {
                                        rg.score += 20;
                                    }
                                    EvalTile tileResult = EvalTileForGoal(rg.loc, curDirection);
                                    block.ProcessTile(tileResult);
                                    switch (tileResult)
                                    {
                                        case kEvalTilePersonObstacle:
                                            continue;
                                        case kEvalTileWallInFront:
                                            wallFound = true;
                                            continue;
                                        case kEvalTileOutOfBounds:
                                        case kEvalTileObstacle:
                                        case kEvalTileRoom:
                                            continue;
                                        case kEvalTileAllClear:
                                        default:
                                            if (routingSlot->HasRandomScoring())
                                            {
                                                obstacle = dest->GetObstacleAtLocation(test, dest->GetLevel(), true);
                                                if (obstacle && obstacle->IsDoor())
                                                {
                                                    continue;
                                                }
                                            }
                                            break;
                                    }
                                    rg.chairID = chairID;
                                    rg.entryDirFlag = entryDirFlag;
                                    AddGoal(rg);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (size() > fMaxGoalCount)
            {
                eastl::vector<RouteGoal, eastl::allocator> tempGoals(*this);
                clear();
                for (RouteGoal* it = tempGoals.begin(); it != tempGoals.end(); ++it)
                {
                    if (it->chairID != 0)
                    {
                        push_back(*it);
                        it->score = 0;
                    }
                }
                for (int i = size(); i < fMaxGoalCount; i++)
                {
                    RouteGoal* choice = tempGoals.begin() + SRand(tempGoals.size());
                    for (; choice != tempGoals.end(); ++choice)
                    {
                        if (choice->score != 0)
                        {
                            push_back(*choice);
                            choice->score = 0;
                            break;
                        }
                    }
                }
            }
            if (CountGoals() == 0)
            {
                SetResult(block.ComputeRouteResult());
            }
        }
    }
}

void XRoute::DeallocateAllPathData()
{
    eastl::vector<PenaltyRect, eastl::allocator> temp;
    temp.swap(s_objPartition);
}
