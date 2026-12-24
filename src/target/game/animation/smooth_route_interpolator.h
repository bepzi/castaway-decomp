#ifndef SMOOTH_ROUTE_INTERPOLATOR_H
#define SMOOTH_ROUTE_INTERPOLATOR_H
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"

class FTilePt;
class SAnimator2;
class SmoothRouteTester;
class TileList;

class SmoothRouteInterpolator
{
public:
    virtual ~SmoothRouteInterpolator();
    SmoothRouteInterpolator(SAnimator2* pAnimator);
    bool CanPlace(EVec2& pt);
    void TrimNearPoints(int startIdx, TileList* pTile);
    void TrimNearLinearSegments(int startIdx, TileList* pTile);
    void TrimTileList(int startIdx, TileList* pTile);
    EVec2 MoveMiddlePoint(EVec2& p1, EVec2& p2, EVec2& p3);
    bool ShouldRemoveMiddle(EVec2& p1, EVec2& p2, EVec2& p3);
    bool ClearPathBetweenEndPoints(EVec2& orig, EVec2& dest, float segmentRatio);
    bool ClearPathBetweenEndPointsApproximateTest(EVec2& orig, EVec2& dest, float tileResolution);
    EVec2 FindIntermediateUnitVector(EVec2& v12, EVec2& v1);
    void SmoothRouteList(TileList* pTile, eastl::vector<int, eastl::allocator>& noSmoothArr, int beginIdx);
    void SmoothRouteList(TileList* pTile);
    EVec2 ConvertFTilePtToEVec2(FTilePt& pt);
    int GetNoSmoothIdx(int i);
    bool SmoothThisSegment(int i);
    int GetNumNoSmoothIdx() { return m_NoSmoothIdxArr.size(); }

private:
    SAnimator2* m_pAnimator;
    SmoothRouteTester* m_pRouteTester;
    eastl::vector<int, eastl::allocator> m_NoSmoothIdxArr;
};
#endif
