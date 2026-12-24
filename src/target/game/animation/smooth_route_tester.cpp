#include "target/game/animation/smooth_route_tester.h"
#include "common/base/core/e_debug.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/animation/sanimator2.h"
#include "common/base/core/e_math.h"
#include <math.h>
#include "common/base/e_standard_macros.h"

SmoothRouteTester::SmoothRouteTester(SAnimator2* pAnimator) { m_pAnimator = pAnimator; }

SmoothRouteTester::~SmoothRouteTester() { m_pAnimator = NULL; }

bool SmoothRouteTester::CanPlace(EVec2& pt)
{
    CCollisionGrid* grid = cXPerson::GetStaticCollisionGrid();
    FTilePt fpt = GetFTilePt(pt);
    bool is_blocked = grid->PointIsWithinImpassableRect(&fpt);
    return !is_blocked;
}

FTilePt SmoothRouteTester::GetFTilePt(EVec2& pt)
{
    FInt x;
    FInt y;
    x.SetFromFloat(pt.x);
    y.SetFromFloat(pt.y);

    FTilePt fpt;
    fpt.Set(x, y);
    return fpt;
}

float SmoothRouteTester::GetDeltaDir(EVec2& dirVec, float curDir)
{
    float desiredDir = atan2f(-dirVec.y, dirVec.x);
    FixAngle(desiredDir);
    float deltaDir = desiredDir - curDir;
    FixAngle(deltaDir);
    return deltaDir;
}

bool SmoothRouteTester::MomentumSmooth(TileList* pTile,
                                       eastl::vector<int, eastl::allocator>& noSmoothList,
                                       int firstIdx)
{
    int listSize = pTile->size() - 1;
    if (listSize - firstIdx < 2)
    {
        return false;
    }

    EVec2 p1 = ConvertFTilePtToEVec2((*pTile)[firstIdx]);
    EVec2 p2 = ConvertFTilePtToEVec2((*pTile)[firstIdx + 1]);
    EVec2 v1 = p2 - p1;
    float nextTheta = atan2f(-v1.y, v1.x);
    FixAngle(nextTheta);

    for (int i = firstIdx + 1; i < listSize - 1; i++)
    {
        p1 = ConvertFTilePtToEVec2((*pTile)[i]);
        p2 = ConvertFTilePtToEVec2((*pTile)[i + 1]);
        v1 = p2 - p1;
        bool shouldSmooth = true;
        nextTheta = SimulateWalk(p1, p2, nextTheta, shouldSmooth, 0.1f);
        if (!shouldSmooth)
        {
            noSmoothList.push_back(i - 1);
            nextTheta = atan2f(-v1.y, v1.x);
        }
    }

    return true;
}

float SmoothRouteTester::SimulateWalk(EVec2& origin, EVec2& dest, float currentDir, bool& shouldContinue, float deltaT)
{
    float velocity = m_pAnimator->GetMovementVelocityFromStyle(m_pAnimator->GetWalkRunStyle()) *
                     m_pAnimator->GetTrackScaleVelocityFactor();
    velocity *= 1.0f / kFracsPerTile;

    EVec2 curPos(origin);
    EVec2 v = dest - origin;
    float curDir = currentDir;
    FixAngle(curDir);

    EVec2 dirVec = dest - curPos;
    float desiredDir = atan2f(-dirVec.y, dirVec.x);
    FixAngle(desiredDir);
    float deltaDir = desiredDir - curDir;
    FixAngle(deltaDir);

    bool canRotate = true;
    float angularVelocity = GetAngularVelocity(velocity, v.Mag(), deltaDir, canRotate);
    if (!canRotate)
    {
        shouldContinue = false;
        return curDir;
    }

    float deltaMovement = deltaT * velocity;
    float deltaAngle = 0.0f;
    float rotateDir = 0.0f;
    if (deltaDir != 0.0f)
    {
        deltaAngle = deltaT * angularVelocity;
        rotateDir = deltaDir < 0.0f ? -1.0f : 1.0f;
    }

    float remainingDeltaDir = deltaDir;
    while (true)
    {
        float dist = dirVec.Mag();
        if (deltaMovement > dist && deltaMovement > 0.0f)
        {
            curPos.x = dest.x;
            curPos.y = dest.y;
            break;
        }

        curPos.x += cosf(curDir) * deltaMovement;
        curPos.y += sinf(-curDir) * deltaMovement;
        if (!CanPlace(curPos))
        {
            shouldContinue = false;
            break;
        }

        if (deltaAngle >= fabsf(remainingDeltaDir))
        {
            curDir = desiredDir;
        }
        else
        {
            curDir += rotateDir * deltaAngle;
        }
        FixAngle(curDir);

        remainingDeltaDir = desiredDir - curDir;
        FixAngle(remainingDeltaDir);
        rotateDir = remainingDeltaDir < 0.0f ? -1.0f : 1.0f;

        dirVec = dest - curPos;
        desiredDir = atan2f(-dirVec.y, dirVec.x);
        FixAngle(desiredDir);
    }

    return curDir;
}

float SmoothRouteTester::GetAngularVelocity(float uniformVelocity, float distance, float theta, bool& canRotate)
{
    float cos2Theta = 1.0f - cosf(2.0f * theta);
    float maxRadiusToTarget;
    if (cos2Theta > 0.01f)
    {
        maxRadiusToTarget = distance / fastsqrtf(2.0f * cos2Theta);
    }
    else
    {
        return TWO_PI;
    }

    float minAngularVelocity = uniformVelocity / maxRadiusToTarget;
    E_ASSERT(m_pAnimator->GetWalkRunStyle());
    float minActualVelocity = PI;

    if (minAngularVelocity > TWO_PI)
    {
        canRotate = false;
        return minAngularVelocity;
    }

    if (minAngularVelocity < minActualVelocity)
    {
        return minActualVelocity;
    }

    return minAngularVelocity + 0.1f;
}

inline EVec2 SmoothRouteTester::ConvertFTilePtToEVec2(FTilePt& pt) { return EVec2(pt.x.ToFloat(), pt.y.ToFloat()); }

void SmoothRouteTester::FixAngle(float& angle)
{
    while (angle > PI)
    {
        angle -= TWO_PI;
    }
    while (angle <= -PI)
    {
        angle += TWO_PI;
    }
}
