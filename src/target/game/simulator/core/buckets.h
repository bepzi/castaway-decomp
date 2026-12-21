#ifndef TARGET_GAME_SIMULATOR_CORE_BUCKETS_H
#define TARGET_GAME_SIMULATOR_CORE_BUCKETS_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class PenaltyRect;

struct CBucket
{ eastl::vector<PenaltyRect*, eastl::allocator> m_PenaltyRectList; };
class FTilePt;
class IRect;
class PenaltyRect;

class CCollisionGrid
{
public:
    bool IsInitialized() const { return m_bInitialized; }
    CCollisionGrid();
    ~CCollisionGrid();
    void Initialize(int bucketSize, int worldSize);
    void ClearAllBuckets();
    void AddRectsToBuckets(const eastl::vector<PenaltyRect, eastl::allocator>& rects);
    PenaltyRect* GetIntersectingRect(const IRect* rect);
    bool PointIsWithinImpassableRect(FTilePt* pt);

    int m_BucketSize;
    int m_WorldSize;
    int m_BucketsPerSide;
    CBucket* m_Buckets;
    bool m_bInitialized;
};

extern int g_CollisionBucketSize;
extern int g_CollisionGridSize;

#endif
