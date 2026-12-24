#include "target/game/simulator/core/portal.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/wallstyles.h"
#include <stdio.h>

static const float UNDEFINED = 10001.0f;
static const float kUnreachableScore = 10000.0f;
static const float kMaxDistanceScore = 1000.0f;
static const float kFirstAttemptScore = 1001.0f;
static const float kLastAttemptScore = 1100.0f;
static const float kFailedScore = 1101.0f;

static const int kMaxRouteIDs = 10000;

cXPortal::cXPortal(ObjSelector* sel, cXMTObject* leader, ObjectModule* module) : cXMTObject(sel, leader, module)
{ setPortal(this); }

cXPortal::~cXPortal() {}

void cXPortal::Initialize() { cXMTObject::Initialize(); }

void cXPortal::SetRouteScore(short routeID, float score)
{
    while (routeID > fRouteScoreTable.size())
    {
        fRouteScoreTable.push_back(UNDEFINED);
    }
    fRouteScoreTable[routeID - 1] = score;
}

void cXPortal::Place(const FTilePt& loc, int inLevel, cXObject* ontop, int slotNum)
{
    cXMTObject::Place(loc, inLevel, ontop, slotNum);
    ApplyWallStyle(true);
    DirtyAllRoutes(fModule);
}

void cXPortal::ApplyWallStyle(bool)
{
    cFixedWorld* world = GetFixedWorld();
    cXMTObject* obj = GetFirstMultiTileObject();
    for (; obj != NULL; obj = obj->GetNextMultiTileObject())
    {
        cXPortal* portal = obj->GetPortal();
        WallStyle portalWallStyle = portal->GetWallStyle();
        if (portalWallStyle == kNoStyle)
        {
            continue;
        }

        TileWallsSegment seg = portal->GetRequiredSegment();
        if (seg == kNoWalls)
        {
            continue;
        }

        CTilePt loc = portal->GetCTilePt();
        if (!world->OutOfBounds(loc))
        {
            TileWalls walls = world->GetWall(loc);
            if (walls.HasWall(seg))
            {
                switch (walls.GetStyle(seg))
                {
                    case kFenceStyle1:
                        portalWallStyle = kGateStyle1;
                        break;
                    case kFenceStyle2:
                        portalWallStyle = kGateStyle2;
                        break;
                    case kFenceStyle3:
                        portalWallStyle = kGateStyle3;
                        break;
                    case kFenceStyle4:
                        portalWallStyle = kGateStyle4;
                        break;
                    case kFenceStyle5:
                        portalWallStyle = kGateStyle5;
                        break;
                    case kGateStyle1:
                        portalWallStyle = kGateStyle1;
                        break;
                    case kGateStyle2:
                        portalWallStyle = kGateStyle2;
                        break;
                    case kGateStyle3:
                        portalWallStyle = kGateStyle3;
                        break;
                    case kGateStyle4:
                        portalWallStyle = kGateStyle4;
                        break;
                    case kGateStyle5:
                        portalWallStyle = kGateStyle5;
                        break;
                    default:
                        break;
                }

                walls.SetStyle(portalWallStyle, seg);
                world->SetWall(loc, walls);
            }
        }
    }
}

bool cXPortal::CanPlace(const FTilePt& newLoc, int inLevel, cXObject* ontop, int slotNum)
{
    if (fLeadObject)
    {
        FTilePt leadLoc(newLoc);
        leadLoc -= FTilePt(fXOff, fYOff);
        return fLeadObject->CanPlace(leadLoc, inLevel - fLevelOff, ontop, slotNum);
    }

    if (!cXMTObject::CanPlace(newLoc, inLevel, ontop, slotNum))
    {
        return false;
    }

    cFixedWorld* world = GetFixedWorld();
    cXMTObject* obj = GetFirstMultiTileObject();
    for (; obj != NULL; obj = obj->GetNextMultiTileObject())
    {
        cXPortal* portal = obj->GetPortal();
        if (portal->GetWallStyle() == kNoStyle)
        {
            continue;
        }

        TileWallsSegment seg = portal->GetRequiredSegment();
        if (seg == kNoWalls)
        {
            continue;
        }

        CTilePt loc(newLoc, inLevel);
        loc.SetX(loc.GetX() + portal->fXOff);
        loc.SetY(loc.GetY() + portal->fYOff);
        loc.SetLevel(inLevel + portal->fLevelOff);
        if (!world->OutOfBounds(loc))
        {
            TileWalls walls = world->GetWall(loc);
            WallStyle style = walls.GetStyle(seg);
            E_ASSERT(style == kNormalStyle || IsFenceStyle(style));
        }
    }

    FTilePt center(newLoc);
    center.CenterOnTile();
    if (newLoc != center)
    {
        gPlacementError = kPlacementErrorNotCentered;
        return false;
    }

    return true;
}

void cXPortal::Pickup()
{
    cFixedWorld* world = GetFixedWorld();
    cXMTObject* obj = GetFirstMultiTileObject();
    for (; obj != NULL; obj = obj->GetNextMultiTileObject())
    {
        cXPortal* portal = obj->GetPortal();
        if (portal->GetWallStyle() == kNoStyle)
        {
            continue;
        }

        TileWallsSegment seg = portal->GetRequiredSegment();
        if (seg == kNoWalls)
        {
            continue;
        }

        CTilePt loc(portal->fLocation, portal->GetLevel());
        if (!world->OutOfBounds(loc))
        {
            TileWalls walls = world->GetWall(loc);
            if (walls.HasWall(seg))
            {
                walls.RemoveWall(seg);
                world->SetWall(loc, walls);
            }
        }
    }

    cXMTObject::Pickup();
    DirtyAllRoutes(fModule);
}

cXPortal* cXPortal::GetOtherSide()
{
    E_ASSERT(GetTreeID(kOEP_portal));
    cXPortal* opposite = this;
    do
    {
        cXMTObject* o = opposite->fMultiNext ? opposite->fMultiNext : opposite->fLeadObject;
        E_ASSERT(o);
        opposite = o->GetPortal();
        if (opposite == this)
        {
            return NULL;
        }
    } while (opposite->GetTreeID(kOEP_portal) == 0);
    return opposite;
}

int cXPortal::ReconType() { return 'DOOR'; }

void cXPortal::ReconStream(ReconBuffer* r, int version, bool b)
{
    cXMTObject::ReconStream(r, version, b);
    if (version < 15)
    {
        return;
    }

    int size = fRouteScoreTable.size();
    r->ReconInt(&size, 1);

    while (size < fRouteScoreTable.size())
    {
        fRouteScoreTable.erase(fRouteScoreTable.end() - 1);
    }
    while (size > fRouteScoreTable.size())
    {
        fRouteScoreTable.push_back(0.0f);
    }

    if (version > 37)
    {
        r->ReconFloat(fRouteScoreTable.begin(), size);
    }
    else
    {
        for (int i = 0; i < size; i++)
        {
            int t = 0;
            r->ReconInt(&t, 1);
        }
    }
}

signed short cXPortal::FindAvailRouteID(ObjectModule* module)
{
    int iNumPeople = module->GetNumPeople();
    int iNumPortals = module->GetNumPortals();
    short routeID = 1;

    for (; routeID < kMaxRouteIDs; routeID++)
    {
        for (int i = 0; i < iNumPeople; i++)
        {
            cXPerson* person = module->GetPeople(i);
            if (((cXObject*)person)->GetData(kObjDataRouteID) == routeID)
            {
                goto next;
            }
        }

        for (int i = 0; i < iNumPortals; i++)
        {
            cXPortal* portal = module->GetPortal(i);
            if (portal->GetData(kObjDataRouteID) == routeID)
            {
                goto next;
            }
        }

        return routeID;
    next:;
    }

    return 0;
}

void cXPortal::DirtyAllRoutes(ObjectModule* module)
{
    int iNumPortals = module->GetNumPortals();
    for (int i = 0; i < iNumPortals; i++)
    {
        cXPortal* portal = module->GetPortal(i);
        eastl::vector<float, eastl::allocator>& rt = portal->fRouteScoreTable;
        for (float* j = rt.begin(); j != rt.end(); j++)
        {
            *j = UNDEFINED;
        }
    }
}

bool cXPortal::InitPortalRoute(ObjectModule* module, cXObject* from, cXObject*)
{
    short routeID = from->GetData(kObjDataRouteID);
    if (routeID == 0)
    {
        routeID = FindAvailRouteID(module);
        from->SetData(kObjDataRouteID, routeID);
    }
    ClearRoute(module, routeID, UNDEFINED);
    return true;
}

float cXPortal::GetDistToPortal(cXPortal* other)
{
    short routeID = GetData(kObjDataRouteID);
    if (routeID == 0)
    {
        routeID = FindAvailRouteID(fModule);
        SetData(kObjDataRouteID, routeID);
        ClearRoute(fModule, routeID, UNDEFINED);
    }

    if (routeID > fRouteScoreTable.size() || GetRouteScore(routeID) == UNDEFINED)
    {
        ClearRoute(fModule, routeID, kUnreachableScore);
        SetRouteScore(routeID, 0.0f);

        eastl::vector<cXPortal*, eastl::allocator> open;
        open.push_back(this);
        while (open.size() != 0)
        {
            cXPortal* p;
            int i = open.size() - 1;
            int s = i;
            for (i--; i >= 0; i--)
            {
                if (open[i]->GetRouteScore(routeID) < open[s]->GetRouteScore(routeID))
                {
                    s = i;
                }
            }

            p = open[s];
            open.erase(&open[s]);

            cXPortal* opp = p->GetOtherSide();
            int iNumPortals = fModule->GetNumPortals();
            for (int i = 0; i < iNumPortals; i++)
            {
                cXPortal* portal = fModule->GetPortal(i);
                if (portal->GetRoom() != p->GetRoom() && portal != opp)
                {
                    continue;
                }

                float dist = portal->GetRouteScore(routeID);
                if (dist > p->GetRouteScore(routeID))
                {
                    dist = 1.0f + (p->GetRouteScore(routeID) + p->CalcShortDistance(portal));
                    if (dist < portal->GetRouteScore(routeID))
                    {
                        portal->SetRouteScore(routeID, dist);
                        open.push_back(portal);
                    }
                }
            }
        }
    }

    return other->GetRouteScore(routeID);
}

void cXPortal::ClearRoute(ObjectModule* module, short routeID, float score)
{
    int iNumPortals = module->GetNumPortals();
    for (int i = 0; i < iNumPortals; i++)
    {
        cXPortal* portal = module->GetPortal(i);
        portal->SetRouteScore(routeID, score);
    }
}

void cXPortal::ClearRouteScores(ObjectModule* module, short routeID)
{
    int iNumPortals = module->GetNumPortals();
    for (int i = 0; i < iNumPortals; i++)
    {
        cXPortal* portal = module->GetPortal(i);
        float oldScore = portal->GetRouteScore(routeID);
        if (oldScore >= 0.0f && oldScore <= kLastAttemptScore)
        {
            portal->SetRouteScore(routeID, UNDEFINED);
        }
    }
}

cXPortal* cXPortal::FindBestPortal(ObjectModule* module, cXObject* start, cXObject* goal)
{
    short routeID = start->GetData(kObjDataRouteID);
    if (routeID == 0)
    {
        return NULL;
    }

    cXPortal* bestPortal = NULL;
    int iNumPortals = module->GetNumPortals();
    int i;
    int j;
    unsigned short startRoom = start->GetRoom();
    unsigned short goalRoom = goal->GetRoom();

    for (i = 0; i < iNumPortals; i++)
    {
        cXPortal* p1 = module->GetPortal(i);
        if (p1->GetRoom() != startRoom)
        {
            continue;
        }

        float dist = p1->GetRouteScore(routeID);
        if (dist == UNDEFINED)
        {
            float distStartToI;
            p1->SetRouteScore(routeID, kUnreachableScore);
            if (startRoom == Room::kOutsideRoomID)
            {
                distStartToI = start->CalcDistanceWithPentalties(p1);
            }
            else
            {
                distStartToI = start->CalcShortDistance(p1);
            }

            for (j = 0; j < iNumPortals; j++)
            {
                cXPortal* p2 = module->GetPortal(j);
                if (p2->GetRoom() != goalRoom)
                {
                    continue;
                }

                float p2RouteScore = p2->GetRouteScore(routeID);
                if (p2RouteScore != UNDEFINED && p2RouteScore > kMaxDistanceScore)
                {
                    continue;
                }

                float distItoJ = p1->GetDistToPortal(p2);
                if (distItoJ == kUnreachableScore)
                {
                    continue;
                }

                float distOtherSideToJ = p1->GetOtherSide()->GetDistToPortal(p2);
                if (distOtherSideToJ > distItoJ)
                {
                    continue;
                }

                float distJToGoal;
                if (goalRoom == Room::kOutsideRoomID)
                {
                    distJToGoal = p2->CalcDistanceWithPentalties(goal);
                }
                else
                {
                    distJToGoal = p2->CalcShortDistance(goal);
                }

                dist = distStartToI + distItoJ + distJToGoal;
                if (dist > kMaxDistanceScore)
                {
                    dist = kMaxDistanceScore;
                }

                if (dist < p1->GetRouteScore(routeID))
                {
                    p1->SetRouteScore(routeID, dist);
                }
            }

            dist = p1->GetRouteScore(routeID);
        }

        if (dist != kUnreachableScore && dist != kFailedScore &&
            (bestPortal == NULL || dist < bestPortal->GetRouteScore(routeID)))
        {
            bestPortal = p1;
        }
    }

    return bestPortal;
}

void cXPortal::FailedPortalTree(ObjectModule* module, cXObject* from, cXPortal* to)
{
    short routeID = from->GetData(kObjDataRouteID);
    to->SetRouteScore(routeID, kFailedScore);
    to->GetOtherSide()->SetRouteScore(routeID, kFailedScore);
    ClearRouteScores(module, routeID);
}

void cXPortal::BeginningPortalTree(ObjectModule* module, cXObject* from, cXPortal* to)
{
    short routeID = from->GetData(kObjDataRouteID);
    float score = to->GetRouteScore(routeID);
    if (score >= kFirstAttemptScore && score <= kLastAttemptScore)
    {
        to->SetRouteScore(routeID, kFailedScore);
        to->GetOtherSide()->SetRouteScore(routeID, kFailedScore);
        return;
    }

    if (score == kFailedScore)
    {
        return;
    }

    unsigned short room = from->GetRoom();
    int iNumPortals = module->GetNumPortals();
    float newDist = kFirstAttemptScore;
    for (int i = 0; i < iNumPortals; i++)
    {
        cXPortal* portal = module->GetPortal(i);
        if (portal->GetRoom() != room)
        {
            continue;
        }

        float dist = portal->GetRouteScore(routeID);
        if (dist >= kFirstAttemptScore && dist <= kLastAttemptScore && dist >= newDist)
        {
            newDist = 1.0f + dist;
        }
    }

    to->SetRouteScore(routeID, newDist);
    to->GetOtherSide()->SetRouteScore(routeID, newDist);
}

void cXPortal::DumpRouteScores(ObjectModule* module, short routeID)
{
    FILE* pFile = fopen("PortalScores.txt", "a");
    if (!pFile)
    {
        return;
    }

    fprintf(pFile, "Scores for route id %d\n", routeID);
    int iNumPortals = module->GetNumPortals();
    for (int i = 0; i < iNumPortals; i++)
    {
        cXPortal* portal = module->GetPortal(i);
        fprintf(pFile, "%04d : %d", portal->GetID(), (int)portal->GetRouteScore(routeID));
        if (portal->GetTreeID(kOEP_portal) == 0)
        {
            fprintf(pFile, " (no portal)");
        }
        fprintf(pFile, "\n");
    }

    fprintf(pFile, "\n\n");
    fclose(pFile);
}

int cXPortal::GetCustomWallStyleID() { return GetDef()->customWallStyleID; }

void cXPortal::PostLoad(int version, Globs::TransitionType type)
{
    cXMTObject::PostLoad(version, type);
    if (version < 52)
    {
        ApplyWallStyle(true);
    }
}
