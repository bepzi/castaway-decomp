#ifndef TARGET_GAME_ANIMATION_SMOOTH_ROUTE_TESTER_H
#define TARGET_GAME_ANIMATION_SMOOTH_ROUTE_TESTER_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/animation/sanimator2.h"
#include "common/base/core/e_math.h"
#include <math.h>

class EVec2;
class FTilePt;
class SAnimator2;
class TileList;

class SmoothRouteTester
{
public:
    virtual ~SmoothRouteTester();
    SmoothRouteTester(SAnimator2*);
    bool CanPlace(EVec2& pt);
    static FTilePt GetFTilePt(EVec2& pt);
    float GetDeltaDir(EVec2& dirVec, float curDir);
    bool MomentumSmooth(TileList* pTile, eastl::vector<int, eastl::allocator>& noSmoothList, int firstIdx);
    float SimulateWalk(EVec2& origin, EVec2& dest, float currentDir, bool& shouldContinue, float deltaT);
    float GetAngularVelocity(float uniformVelocity, float distance, float theta, bool& canRotate);
    EVec2 ConvertFTilePtToEVec2(FTilePt& pt);
    static void FixAngle(float& angle);

private:
    SAnimator2* m_pAnimator;
};

#endif
