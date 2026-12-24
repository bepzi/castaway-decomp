#include "target/game/animation/smooth_route_tester.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "target/game/animation/smooth_route_interpolator.h"
#include "target/game/simulator/core/buckets.h"
#include "target/game/simulator/core/xrouting.h"
#include "target/game/simulator/core/person.h"
#include "common/base/e_standard_macros.h"

SmoothRouteInterpolator::SmoothRouteInterpolator(SAnimator2* pAnimator) : m_pAnimator(pAnimator), m_pRouteTester(NULL)
{ m_pRouteTester = new SmoothRouteTester(m_pAnimator); }

SmoothRouteInterpolator::~SmoothRouteInterpolator()
{
    if (m_pRouteTester)
    {
        SAFE_DELETE(m_pRouteTester);
    }
}

bool SmoothRouteInterpolator::CanPlace(EVec2& pt)
{
    CCollisionGrid* grid = cXPerson::GetStaticCollisionGrid();
    FTilePt fpt = SmoothRouteTester::GetFTilePt(pt);
    return !grid->PointIsWithinImpassableRect(&fpt);
}

static const int kMaxTrimmedPoints = 25;
static const int kMinTrimmedListSize = 3;

void SmoothRouteInterpolator::TrimNearPoints(int startIdx, TileList* pTile)
{
    int listSize = pTile->size();
    int curListSize = listSize;
    FTilePt* iter = pTile->begin();
    unsigned int itArr[kMaxTrimmedPoints]; // POTENTIAL RETAIL BUG: no bounds check
    int curIdx;
    int curIterIdx = 0;
    for (curIdx = startIdx; curIdx < listSize - 1; curIdx++)
    {
        if (curListSize <= kMinTrimmedListSize)
        {
            break;
        }

        EVec2 p1 = ConvertFTilePtToEVec2(*(iter + curIdx));
        EVec2 p2 = ConvertFTilePtToEVec2(*(iter + curIdx + 1));
        EVec2 v = p2 - p1;
        if (v.Mag() < 3.0f / kFracsPerTile)
        {
            EVec2 p12 = 0.5f * (p1 + p2);
            if (curIdx > startIdx && curIdx + 2 < listSize - 1)
            {
                EVec2 prevp1 = ConvertFTilePtToEVec2(*(iter + curIdx - 1));
                EVec2 postp2 = ConvertFTilePtToEVec2(*(iter + curIdx + 2));
                p12 = MoveMiddlePoint(prevp1, p12, postp2);
            }

            *(iter + curIdx + 1) = SmoothRouteTester::GetFTilePt(p12);
            itArr[curIterIdx++] = curIdx;
            curListSize--;
        }
    }

    for (int i = curIterIdx - 1; i >= 0; i--)
    {
        pTile->erase(iter + itArr[i]);
    }
}

void SmoothRouteInterpolator::TrimNearLinearSegments(int startIdx, TileList* pTile)
{
    int listSize = pTile->size();
    int curListSize = listSize;
    unsigned int itArr[kMaxTrimmedPoints]; // POTENTIAL RETAIL BUG: no bounds check
    int curIterIdx = 0;
    int idx1 = startIdx;
    int idx2 = startIdx + 1;
    int idx3 = idx2 + 1;
    FTilePt* iter = pTile->begin();

    while (idx3 < curListSize - 1)
    {
        EVec2 p1 = ConvertFTilePtToEVec2(iter[idx1]);
        EVec2 p2 = ConvertFTilePtToEVec2(iter[idx2]);
        EVec2 p3 = ConvertFTilePtToEVec2(iter[idx3]);
        if (ShouldRemoveMiddle(p1, p2, p3))
        {
            itArr[curIterIdx++] = idx2;
            idx2++;
            idx3++;
        }
        else
        {
            iter[idx2] = SmoothRouteTester::GetFTilePt(p2);
            idx1 = idx2;
            idx2 = idx3;
            idx3++;
        }
    }

    for (int i = curIterIdx - 1; i >= 0; i--)
    {
        pTile->erase(iter + itArr[i]);
    }
}

void SmoothRouteInterpolator::TrimTileList(int startIdx, TileList* pTile)
{
    TrimNearPoints(startIdx, pTile);
    TrimNearLinearSegments(startIdx, pTile);
}

EVec2 SmoothRouteInterpolator::MoveMiddlePoint(EVec2& p1, EVec2& p2, EVec2& p3)
{
    EVec2 v1 = p2 - p1;
    EVec2 v2 = p3 - p2;
    EVec2 v3 = FindIntermediateUnitVector(v1, v2);
    if (v3.MagSq() > 0.0f)
    {
        EVec2 tstpt;
        tstpt = p2 + v3 * 0.5f;
        if (CanPlace(tstpt))
        {
            v1.Normalize();
            tstpt = p2 + v1;
            if (CanPlace(tstpt))
            {
                tstpt = p2 + v3 * 0.1f;
                EVec2 v = tstpt - p1;
                float nextTheta = atan2f(-v.y, v.x);
                SmoothRouteTester::FixAngle(nextTheta);

                bool shouldMoveMiddle = true;
                m_pRouteTester->SimulateWalk(tstpt, p3, nextTheta, shouldMoveMiddle, 0.2f);
                if (shouldMoveMiddle)
                {
                    return tstpt;
                }
            }
        }

        return p2;
    }
    return p2;
}

bool SmoothRouteInterpolator::ShouldRemoveMiddle(EVec2& p1, EVec2& p2, EVec2& p3)
{
    EVec2 v1 = p2 - p1;
    EVec2 v2 = p3 - p2;
    float v1Mag = v1.Mag();
    float v2Mag = v2.Mag();
    float lengthRatio = v1Mag / (v1Mag + v2Mag);
    v1 /= v1Mag;
    v2 /= v2Mag;
    float costheta = v1 * v2;
    float theta = acosf(costheta);

    if (theta < PI / 30.0f && ClearPathBetweenEndPoints(p1, p3, lengthRatio))
    {
        return true;
    }

    if (ClearPathBetweenEndPointsApproximateTest(p1, p3, 0.25f))
    {
        return true;
    }

    if (theta > PI / 4.0f)
    {
        p2 = MoveMiddlePoint(p1, p2, p3);
    }

    return false;
}

static const float kSegmentRatioMargin = 0.1f;
static const float kSegmentRatioStep = 0.02f;
static const int kNumSegmentSteps = 10;

bool SmoothRouteInterpolator::ClearPathBetweenEndPoints(EVec2& orig, EVec2& dest, float segmentRatio)
{
    EVec2 dir = dest - orig;
    segmentRatio = segmentRatio < kSegmentRatioMargin ? kSegmentRatioMargin : segmentRatio;
    float startRatio = segmentRatio - kSegmentRatioMargin;

    for (int i = 0; i <= kNumSegmentSteps; i++)
    {
        EVec2 tstPt = orig + (startRatio + kSegmentRatioStep * i) * dir;
        if (!CanPlace(tstPt))
        {
            return false;
        }
    }

    return true;
}

bool SmoothRouteInterpolator::ClearPathBetweenEndPointsApproximateTest(EVec2& orig, EVec2& dest, float tileResolution)
{
    EVec2 dir = dest - orig;
    float length = dir.Mag();
    int totalDisplacementInBigTiles = length / tileResolution;
    dir /= length;

    for (int i = 1; i < totalDisplacementInBigTiles; i++)
    {
        EVec2 tstPt = orig + (i * tileResolution) * dir;
        if (!CanPlace(tstPt))
        {
            return false;
        }
    }

    return true;
}

EVec2 SmoothRouteInterpolator::FindIntermediateUnitVector(EVec2& v12, EVec2& v1)
{
    EVec2 v = v12 + (-v1);
    if (v12.MagSq() > 0.0f)
    {
        v.Normalize();
    }
    return v;
}

void SmoothRouteInterpolator::SmoothRouteList(TileList* pTile,
                                              eastl::vector<int, eastl::allocator>& noSmoothArr,
                                              int beginIdx)
{
    noSmoothArr.clear();
    TrimTileList(beginIdx, pTile);
    m_pRouteTester->MomentumSmooth(pTile, noSmoothArr, beginIdx);
}

void SmoothRouteInterpolator::SmoothRouteList(TileList* pTile)
{ SmoothRouteList(pTile, m_NoSmoothIdxArr, m_pAnimator->GetMinMovementIndex()); }

inline EVec2 SmoothRouteInterpolator::ConvertFTilePtToEVec2(FTilePt& pt)
{ return EVec2(pt.x.ToFloat(), pt.y.ToFloat()); }

int SmoothRouteInterpolator::GetNoSmoothIdx(int i) { return m_NoSmoothIdxArr[i]; }

bool SmoothRouteInterpolator::SmoothThisSegment(int i)
{
    int listSize = m_NoSmoothIdxArr.size();
    for (int j = 0; j < listSize; j++)
    {
        if (m_NoSmoothIdxArr[j] == i)
        {
            return false;
        }
    }

    return true;
}
