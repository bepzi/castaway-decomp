#ifndef TARGET_GAME_COLLISIONMAP_H
#define TARGET_GAME_COLLISIONMAP_H

#include "target/game/eroom_enums.h"

class EVec2;
class EVec3;
class RaycastLastHit;

class CollisionMap
{
public:
    static void ResetCollisionMap();
    static bool DoesCollideEnvironment(const EVec2& startPos,
                                       const EVec2& endPos,
                                       float radius,
                                       bool doSliding,
                                       bool ignoreWallsAndNotRoutable,
                                       bool lookSubTiles,
                                       EVec2& resultPos,
                                       RaycastLastHit* currentHit);
    static bool IsLocationGood(const EVec2& vPos, bool ignoreWallsAndNotRoutable, bool lookSubTiles);
    static void HandleDiagonalCollision(EVec2& pos, float radius);
    static bool TestForRoutingBoundary(const RaycastLastHit& startPos,
                                       const RaycastLastHit& endPos,
                                       float&,
                                       EVec2& result);
    static void FindRoutingBoundary(int maxDivide,
                                    const RaycastLastHit& startPos,
                                    RaycastLastHit& endPos,
                                    float radius,
                                    const EVec3&,
                                    EVec2& result);
    static bool IsMeshUnroutable(const EVec3& pos);
    static bool IsMoveBlocked(const EVec3& vPos,
                              int x,
                              int y,
                              bool ignoreWallsAndNotRoutable,
                              bool lookSubTiles,
                              bool& subTileCollision,
                              TileWallsSegment segment);
    static bool DoesCollideObject(const EVec2& worldStartPos,
                                  const EVec2& worldEndPos,
                                  float radius,
                                  bool doSliding,
                                  EVec2& resultPos);

    static RaycastLastHit m_lastHit;
};

#endif
