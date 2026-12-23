#include "target/game/simulator/core/buckets.h"
#include "routing.h"
#include "target/game/simulator/utility/irect.h"
#include "tiles.h"
#include <limits.h>
#include "common/base/e_standard_macros.h"

int g_CollisionBucketSize = 100;
int g_CollisionGridSize = 1000;

CCollisionGrid::CCollisionGrid()
{
    m_BucketSize = g_CollisionBucketSize;
    m_WorldSize = g_CollisionGridSize;
    m_BucketsPerSide = 0;
    m_Buckets = NULL;
    m_bInitialized = false;
    m_BucketsPerSide = m_WorldSize / m_BucketSize;
}

CCollisionGrid::~CCollisionGrid()
{
    if (m_Buckets)
    {
        SAFE_DELETE_ARR(m_Buckets);
    }
}

void CCollisionGrid::Initialize(int bucketSize, int worldSize)
{
    m_BucketSize = bucketSize;
    m_WorldSize = worldSize;
    if (m_Buckets)
    {
        SAFE_DELETE_ARR(m_Buckets);
    }

    m_BucketsPerSide = m_WorldSize / m_BucketSize;
    int n = (m_BucketsPerSide + 1) * (m_BucketsPerSide + 1);
    m_Buckets = new CBucket[n];
    m_bInitialized = true;
}

void CCollisionGrid::ClearAllBuckets()
{
    if (!m_Buckets)
    {
        return;
    }

    for (int x = 0; x < m_BucketsPerSide; x++)
    {
        for (int y = 0; y < m_BucketsPerSide; y++)
        {
            CBucket* current_bucket = &m_Buckets[x * m_BucketsPerSide + y];
            current_bucket->m_PenaltyRectList.clear();
        }
    }
}

void CCollisionGrid::AddRectsToBuckets(const eastl::vector<PenaltyRect, eastl::allocator>& rects)
{
    PenaltyRect* current = NULL;
    int x_start = 0;

    for (const PenaltyRect* i = rects.begin(); i != rects.end(); i++)
    {
        current = (PenaltyRect*)i;
        x_start = i->bounds.left / m_BucketSize;
        int x_end = i->bounds.right / m_BucketSize;
        int y_start = i->bounds.top / m_BucketSize;
        int y_end = i->bounds.bottom / m_BucketSize;

        if (x_start < 0)
        {
            x_start = 0;
        }
        if (x_end < 0)
        {
            x_end = 0;
        }
        if (y_start < 0)
        {
            y_start = 0;
        }
        if (y_end < 0)
        {
            y_end = 0;
        }

        for (int x = x_start; x <= x_end; x++)
        {
            for (int y = y_start; y <= y_end; y++)
            {
                int index = x * m_BucketsPerSide + y;
                int num_buckets = m_BucketsPerSide * m_BucketsPerSide;
                if (index < 0 || index >= num_buckets)
                {
                    index = num_buckets - 1;
                }
                m_Buckets[index].m_PenaltyRectList.push_back(current);
            }
        }
    }
}

PenaltyRect* CCollisionGrid::GetIntersectingRect(const IRect* rect)
{
    int x_start = rect->left / m_BucketSize;
    int x_end = rect->right / m_BucketSize;
    int y_start = rect->top / m_BucketSize;
    int y_end = rect->bottom / m_BucketSize;

    int x;
    int y;
    PenaltyRect** i;
    CBucket* current_bucket;

    if (x_start < 0)
    {
        x_start = 0;
    }
    if (x_end < 0)
    {
        x_end = 0;
    }
    if (y_start < 0)
    {
        y_start = 0;
    }
    if (y_end < 0)
    {
        y_end = 0;
    }

    PenaltyRect* final_rect = NULL;
    for (x = x_start; x <= x_end; x++)
    {
        for (y = y_start; y <= y_end; y++)
        {
            int index = x * m_BucketsPerSide + y;
            int num_buckets = m_BucketsPerSide * m_BucketsPerSide;
            if (index < 0 || index >= num_buckets)
            {
                index = num_buckets - 1;
            }

            current_bucket = &m_Buckets[index];
            for (i = current_bucket->m_PenaltyRectList.begin(); i != current_bucket->m_PenaltyRectList.end(); i++)
            {
                if (rect->top < (*i)->bounds.bottom && rect->bottom > (*i)->bounds.top &&
                    rect->left < (*i)->bounds.right && rect->right > (*i)->bounds.left)
                {
                    if ((*i)->penalty == INT_MAX)
                    {
                        return *i;
                    }

                    final_rect = *i;
                }
            }
        }
    }

    return final_rect;
}

bool CCollisionGrid::PointIsWithinImpassableRect(FTilePt* pt)
{
    PenaltyRect** i;
    int x = pt->x.whole;
    int y = pt->y.whole;
    if (x < 0 || y < 0)
    {
        return true;
    }

    int column = x / m_BucketSize;
    int row = y / m_BucketSize;
    int index = column * m_BucketsPerSide + row;
    if (index >= m_BucketsPerSide * m_BucketsPerSide)
    {
        return true;
    }

    CBucket* current_bucket = &m_Buckets[index];
    for (i = current_bucket->m_PenaltyRectList.begin(); i != current_bucket->m_PenaltyRectList.end(); i++)
    {
        if (y < (*i)->bounds.bottom && y >= (*i)->bounds.top && x >= (*i)->bounds.left && x < (*i)->bounds.right &&
            (*i)->penalty == INT_MAX)
        {
            return true;
        }
    }

    return false;
}
