#include "target/game/collisionmap.h"
#include "target/game/intersection.h"
#include "common/engine/graphics/e_submodelshader.h"

#include "target/game/eroom_enums.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/wallstyles.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eorhouse.h"
#include "target/game/global.h"

RaycastLastHit CollisionMap::m_lastHit;

static const float kTileEdgeTolerance = 0.01f;
static const float kSlidePushOut = 1.01f;
static const float kStopShortFactor = 0.9f;
static const int kMaxBoundarySearchSteps = 4;

void CollisionMap::ResetCollisionMap() { m_lastHit.Invalidate(); }

bool CollisionMap::DoesCollideEnvironment(const EVec2& startPos,
                                          const EVec2& endPos,
                                          float radius,
                                          bool doSliding,
                                          bool ignoreWallsAndNotRoutable,
                                          bool lookSubTiles,
                                          EVec2& resultPos,
                                          RaycastLastHit* currentHit)
{
    if (startPos.x == endPos.x && startPos.y == endPos.y)
    {
        return false;
    }

    EVec2 delta = endPos - startPos;
    int xMaxSide;
    int xMinSide;
    int yMaxSide;
    int yMinSide;
    if (delta.y < 0.0f)
    {
        xMaxSide = (int)(startPos.y + radius - kTileEdgeTolerance) + 1;
        xMinSide = (int)(kTileEdgeTolerance + (endPos.y - radius)) - 1;
    }
    else
    {
        xMaxSide = (int)(endPos.y + radius - kTileEdgeTolerance) + 1;
        xMinSide = (int)(kTileEdgeTolerance + (startPos.y - radius)) - 1;
    }

    if (delta.x < 0.0f)
    {
        yMaxSide = (int)(startPos.x + radius - kTileEdgeTolerance) + 1;
        yMinSide = (int)(kTileEdgeTolerance + (endPos.x - radius)) - 1;
    }
    else
    {
        yMaxSide = (int)(endPos.x + radius - kTileEdgeTolerance) + 1;
        yMinSide = (int)(kTileEdgeTolerance + (startPos.x - radius)) - 1;
    }

    bool hasCollision = false;
    bool subTileCollision = false;
    Intersection bestIntersect;
    Intersection testIntersect;
    int x;
    int y;
    bool diagonal_collision = false;
    for (x = xMinSide; x <= xMaxSide && !subTileCollision; x++)
    {
        for (y = yMinSide; y <= yMaxSide && !subTileCollision; y++)
        {
            if (delta.x > 0.0f && !subTileCollision)
            {
                if (IsMoveBlocked(EVec3(endPos), x, y, ignoreWallsAndNotRoutable, lookSubTiles, subTileCollision,
                                  kTopRight))
                {
                    hasCollision = hasCollision || subTileCollision;
                    if (!subTileCollision && GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y, x + 1),
                                                                      EVec2(y, x), testIntersect, false))
                    {
                        hasCollision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
            }
            else if (!subTileCollision)
            {
                if (IsMoveBlocked(EVec3(endPos), x, y, ignoreWallsAndNotRoutable, lookSubTiles, subTileCollision,
                                  kBottomLeft))
                {
                    hasCollision = hasCollision || subTileCollision;
                    if (!subTileCollision && GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y + 1, x),
                                                                      EVec2(y + 1, x + 1), testIntersect, false))
                    {
                        hasCollision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
            }

            if (delta.y > 0.0f && !subTileCollision)
            {
                if (IsMoveBlocked(EVec3(endPos), x, y, ignoreWallsAndNotRoutable, lookSubTiles, subTileCollision,
                                  kTopLeft))
                {
                    hasCollision = hasCollision || subTileCollision;
                    if (!subTileCollision && GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y, x),
                                                                      EVec2(y + 1, x), testIntersect, false))
                    {
                        hasCollision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
            }
            else if (!subTileCollision)
            {
                if (IsMoveBlocked(EVec3(endPos), x, y, ignoreWallsAndNotRoutable, lookSubTiles, subTileCollision,
                                  kBottomRight))
                {
                    hasCollision = hasCollision || subTileCollision;
                    if (!subTileCollision && GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y + 1, x + 1),
                                                                      EVec2(y, x + 1), testIntersect, false))
                    {
                        hasCollision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
            }

            CTilePt location(x, y, 0);
            if (!GetFixedWorld()->OutOfBounds(location) && !ignoreWallsAndNotRoutable)
            {
                TileWalls walls = GetFixedWorld()->GetWall(location);
                if (walls.HasWall(kHorizDiag))
                {
                    if (GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y, x + 1), EVec2(y + 1, x),
                                                 testIntersect, true))
                    {
                        hasCollision = true;
                        diagonal_collision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
                else if (walls.HasWall(kVertDiag))
                {
                    if (GetCircleSegmentClosedIX(startPos, radius, delta, EVec2(y, x), EVec2(y + 1, x + 1),
                                                 testIntersect, true))
                    {
                        hasCollision = true;
                        diagonal_collision = true;
                        bestIntersect.AssignIfCloser(testIntersect);
                    }
                }
            }
        }
    }

    if (hasCollision)
    {
        if (subTileCollision)
        {
            if (currentHit)
            {
                if (currentHit->lastPos.x < cFixedWorld::kMaxWorldSize &&
                    currentHit->lastPos.y < cFixedWorld::kMaxWorldSize)
                {
                    FindRoutingBoundary(kMaxBoundarySearchSteps, *currentHit, m_lastHit, radius, EVec3(delta),
                                        resultPos);
                }
            }
            else
            {
                resultPos = startPos;
            }
        }
        else if (doSliding)
        {
            EVec2 adjustMove =
                bestIntersect.m_vNormal * ((-delta) * bestIntersect.m_vNormal) * (1.0f - bestIntersect.m_fT);
            adjustMove *= kSlidePushOut;
            resultPos = endPos + adjustMove;
            if (diagonal_collision)
            {
                HandleDiagonalCollision(resultPos, radius);
            }
        }
        else
        {
            resultPos = startPos + delta * bestIntersect.m_fT;
            if (diagonal_collision)
            {
                HandleDiagonalCollision(resultPos, radius);
            }
        }
    }

    return hasCollision;
}

bool CollisionMap::IsLocationGood(const EVec2& vPos, bool ignoreWallsAndNotRoutable, bool lookSubTiles)
{
    CTilePt location(vPos.x, vPos.y, 0);
    if (!GetFixedWorld()->OutOfBounds(location))
    {
        if (ignoreWallsAndNotRoutable)
        {
            return true;
        }
        if (!(GetFixedWorld()->GetFlags(location) & kTileFlagNotRoutable))
        {
            return true;
        }
        if (lookSubTiles && !IsMeshUnroutable(EVec3(vPos)))
        {
            return true;
        }
    }

    return false;
}

void CollisionMap::HandleDiagonalCollision(EVec2& pos, float radius)
{
    float bounce = floorf(pos.x);
    if (pos.x - radius < bounce)
    {
        pos.x = bounce + radius;
    }
    else if (pos.x + radius > 1.0f + bounce)
    {
        pos.x = (1.0f + bounce) - radius;
    }
    else if (pos.x > 0.5f + bounce && pos.x - radius < 0.5f + bounce)
    {
        pos.x = (0.5f + bounce) + radius;
    }
    else if (pos.x < 0.5f + bounce && pos.x + radius > 0.5f + bounce)
    {
        pos.x = (0.5f + bounce) - radius;
    }

    bounce = floorf(pos.y);
    if (pos.y - radius < bounce)
    {
        pos.y = bounce + radius;
    }
    else if (pos.y + radius > 1.0f + bounce)
    {
        pos.y = (1.0f + bounce) - radius;
    }
    else if (pos.y > 0.5f + bounce && pos.y - radius < 0.5f + bounce)
    {
        pos.y = (0.5f + bounce) + radius;
    }
    else if (pos.y < 0.5f + bounce && pos.y + radius > 0.5f + bounce)
    {
        pos.y = (0.5f + bounce) - radius;
    }
}

bool CollisionMap::TestForRoutingBoundary(const RaycastLastHit& startPos,
                                          const RaycastLastHit& endPos,
                                          float&,
                                          EVec2& result)
{
    EVec3 shared[RaycastLastHit::kNumTriangleVerts];
    EVec3 start(startPos.lastPos);
    EVec3 end(endPos.lastPos);
    bool found = false;
    switch (RaycastLastHit::CoincidenceTest(startPos, endPos, shared, _globals._pCurHouse->GetRLevel()))
    {
        default:
        case 0:
            break;

        case 2:
        {
            float x1 = start.x;
            float y1 = start.y;
            float x2 = end.x;
            float y2 = end.y;
            float x3 = shared[0].x;
            float y3 = shared[0].y;
            float x4 = shared[1].x;
            float y4 = shared[1].y;

            float y1minusy3 = y1 - y3;
            float y4minusy3 = y4 - y3;
            float y2minusy1 = y2 - y1;
            float x1minusx3 = x1 - x3;
            float x4minusx3 = x4 - x3;
            float x2minusx1 = x2 - x1;

            float denom = y4minusy3 * x2minusx1 - x4minusx3 * y2minusy1;
            if (denom != 0.0f)
            {
                // POTENTIAL RETAIL BUG: wrong line intersection formula
                float Ua = x4minusx3 * y1minusy3 - (x4minusx3 * x1minusx3) / denom;
                float Ub = x2minusx1 * y1minusy3 - (y2minusy1 * x1minusx3) / denom;
                if (EABS(Ua) >= -kIntersectTolerance && EABS(Ua) < 1.0f + kIntersectTolerance &&
                    EABS(Ub) >= -kIntersectTolerance && EABS(Ub) < 1.0f + kIntersectTolerance)
                {
                    float fScale = Ua < 0.0f ? 0.0f : (Ua > 1.0f ? 1.0f : Ua);
                    float fScale2 = Ub < 0.0f ? 0.0f : (Ub > 1.0f ? 1.0f : Ub);
                    result[0] = x1 + fScale * x2minusx1;
                    result[1] = y1 + fScale2 * y2minusy1;
                    found = true;
                }
            }
            break;
        }

        case 1:
        {
            float m = (end.y - start.y) / (end.x - start.x);
            float b = start.y - m * start.x;
            float d = shared[0].y - (b + m * shared[0].x);
            if (EABS(d) < kIntersectTolerance)
            {
                result[0] = shared[0].x;
                result[1] = shared[1].y; // POTENTIAL RETAIL BUG: reads uninitialized shared[1]
                found = true;
            }
            break;
        }
    }

    if (found)
    {
        EVec2 start2(start.x, start.y);
        EVec2 velocity = result - start2;
        result = start2 + velocity * kStopShortFactor;

        float elevation;
        if (!ERLevel::FindOuterLotIntersectionDown(EVec3(result), kOuterLotRayStartHeight, elevation, &m_lastHit))
        {
            found = false;
        }
    }

    return found;
}

void CollisionMap::FindRoutingBoundary(int maxDivide,
                                       const RaycastLastHit& startPos,
                                       RaycastLastHit& endPos,
                                       float radius,
                                       const EVec3&,
                                       EVec2& result)
{
    result = startPos.lastPos;
    if (!startPos.bReallyHit)
    {
        return;
    }
    if (!endPos.bReallyHit)
    {
        return;
    }
    if (!(startPos.polyFlags & RaycastLastHit::kPolyFlagRoutable))
    {
        return;
    }

    RaycastLastHit lastOOBRaycast(endPos);
    RaycastLastHit lastRaycast(endPos);
    result = startPos.lastPos;
    bool solved = false;
    while (maxDivide != 0 && !solved)
    {
        bool toofar = false;
        if (!(lastRaycast.polyFlags & RaycastLastHit::kPolyFlagRoutable))
        {
            lastOOBRaycast = lastRaycast;
            solved = TestForRoutingBoundary(startPos, endPos, radius, result);
        }
        else
        {
            toofar = true;
        }

        if (solved)
        {
            m_lastHit = lastOOBRaycast;
        }
        else
        {
            EVec3 newTestPosition;
            float elevation;
            if (toofar)
            {
                newTestPosition = (lastRaycast.lastPos + lastOOBRaycast.lastPos) / 2.0f;
            }
            else
            {
                newTestPosition = (startPos.lastPos + lastOOBRaycast.lastPos) / 2.0f;
            }

            ERLevel::FindOuterLotIntersectionDown(newTestPosition, kOuterLotRayStartHeight, elevation, &lastRaycast);
        }

        maxDivide--;
    }
}

bool CollisionMap::IsMeshUnroutable(const EVec3& pos)
{
    float elevation;
    if (ERLevel::FindOuterLotIntersectionDown(pos, kOuterLotRayStartHeight, elevation, &m_lastHit) &&
        (m_lastHit.polyFlags & RaycastLastHit::kPolyFlagRoutable))
    {
        return false;
    }
    return true;
}

bool CollisionMap::IsMoveBlocked(const EVec3& vPos,
                                 int x,
                                 int y,
                                 bool ignoreWallsAndNotRoutable,
                                 bool lookSubTiles,
                                 bool& subTileCollision,
                                 TileWallsSegment segment)
{
    CTilePt location(x, y, 0);
    if (GetFixedWorld()->OutOfBounds(location))
    {
        return true;
    }

    if ((GetFixedWorld()->GetFlags(location) & kTileFlagNotRoutable) && !ignoreWallsAndNotRoutable)
    {
        if (lookSubTiles)
        {
            subTileCollision = IsMeshUnroutable(vPos);
            return subTileCollision;
        }
        return true;
    }

    if (!ignoreWallsAndNotRoutable)
    {
        TileWalls walls = GetFixedWorld()->GetWall(location);
        if (walls.HasWall(segment) && !IsDoorlikeStyle(walls.GetStyle(segment)))
        {
            return true;
        }
    }

    return false;
}

bool CollisionMap::DoesCollideObject(const EVec2& worldStartPos,
                                     const EVec2& worldEndPos,
                                     float radius,
                                     bool doSliding,
                                     EVec2& resultPos)
{
    EVec2 startPos(worldStartPos.y, worldStartPos.x);
    EVec2 endPos(worldEndPos.y, worldEndPos.x);

    EVec2 ourMin;
    EVec2 ourMax;
    if (startPos.x < endPos.x)
    {
        ourMin.x = startPos.x - radius;
        ourMax.x = endPos.x + radius;
    }
    else
    {
        ourMin.x = endPos.x - radius;
        ourMax.x = startPos.x + radius;
    }

    if (startPos.y < endPos.y)
    {
        ourMin.y = startPos.y - radius;
        ourMax.y = endPos.y + radius;
    }
    else
    {
        ourMin.y = endPos.y - radius;
        ourMax.y = startPos.y + radius;
    }

    ObjectModule* objMod = GetObjectModule();
    bool hasCollision = false;
    Intersection bestIntersect;
    Intersection result;
    EVec2 itemMin;
    EVec2 itemMax;
    for (int x = ourMin.x; x <= (int)ourMax.x; x++)
    {
        for (int y = (int)ourMin.y; y <= (int)ourMax.y; y++)
        {
            CTilePt location(x, y, 0);
            short firstObjId = objMod->GetTileObjectID(location);
            for (cXObject* obj = objMod->GetObjectFromID(firstObjId); obj != NULL; obj = obj->GetNextObjectSibling())
            {
                if (obj->CanIntersectPeople() || !obj->IsInWorld() || obj->IsPerson() || obj->IsDoor())
                {
                    continue;
                }

                FTileRect objRect;
                obj->ComputeRect(obj->GetLocation(), &objRect);

                itemMin.x = (float)objRect.left.whole;
                itemMin.x *= 1.0f / kFracsPerTile;
                itemMin.y = (float)objRect.top.whole;
                itemMin.y *= 1.0f / kFracsPerTile;
                itemMax.x = objRect.right.whole;
                itemMax.x *= 1.0f / kFracsPerTile;
                itemMax.y = objRect.bottom.whole;
                itemMax.y *= 1.0f / kFracsPerTile;

                if (GetCircleRectangleIX(startPos, radius, endPos - startPos, itemMin, itemMax, result))
                {
                    hasCollision = true;
                    bestIntersect.AssignIfCloser(result);
                }
            }
        }
    }

    if (hasCollision)
    {
        EVec2 delta = worldEndPos - worldStartPos;
        if (doSliding)
        {
            EVec2 worldNormal(bestIntersect.m_vNormal.y, bestIntersect.m_vNormal.x);
            EVec2 adjustMove = worldNormal * ((-delta) * worldNormal) * (1.0f - bestIntersect.m_fT);
            adjustMove *= kSlidePushOut;
            resultPos = worldEndPos + adjustMove;
        }
        else
        {
            resultPos = worldStartPos + delta * bestIntersect.m_fT;
        }
    }

    return hasCollision;
}
