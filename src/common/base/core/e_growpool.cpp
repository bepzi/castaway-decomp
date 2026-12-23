#include "common/base/core/e_growpool.h"

static const int kSegmentSize = 4096;
static const int kSegmentAlignment = 16;
static const int kSegmentDataSize = kSegmentSize - (int)sizeof(EGrowPoolSegment);
static const int kMaxSegmentBlockSize = kSegmentDataSize / 2;

EGrowPool::EGrowPool() { Init(); }

EGrowPool::~EGrowPool() { Reset(); }

void EGrowPool::Init()
{
    m_pFreeObjHead = NULL;
    m_pSegHead = NULL;
    m_blockSize = 0;
}

void* EGrowPool::AllocFromNewSegment()
{
    void* pObj;
    if (m_blockSize > kMaxSegmentBlockSize)
    {
        pObj = MainHeap()->MallocAlignedWrapper(m_blockSize, kSegmentAlignment, 0, 0);
    }
    else
    {
        EGrowPoolSegment* pSeg =
            (EGrowPoolSegment*)MainHeap()->MallocAlignedWrapper(kSegmentSize, kSegmentAlignment, 0, 0);
        if (pSeg)
        {
            pSeg->pNext = m_pSegHead;
            m_pSegHead = pSeg;

            int nTs = kSegmentDataSize / m_blockSize;
            pObj = (char*)pSeg + kSegmentSize - nTs * m_blockSize;
            for (int i = 1; i < nTs; i++)
            {
                EGrowPoolObject* pFreeObj = (EGrowPoolObject*)((char*)pSeg + kSegmentSize - i * m_blockSize);
                pFreeObj->pNext = m_pFreeObjHead;
                m_pFreeObjHead = pFreeObj;
            }
        }
        else
        {
            pObj = NULL;
        }
    }

    return pObj;
}

void EGrowPool::Reset()
{
    if (m_blockSize > kMaxSegmentBlockSize)
    {
        FreeUnusedSegments();
        return;
    }

    m_pFreeObjHead = NULL;
    EGrowPoolSegment* pSeg = m_pSegHead;
    while (pSeg)
    {
        EGrowPoolSegment* pNextSeg = pSeg->pNext;
        MainHeap()->Free(pSeg);
        pSeg = pNextSeg;
    }
    m_pSegHead = NULL;
}

void EGrowPool::FreeUnusedSegments()
{
    if (m_blockSize == 0)
    {
        return;
    }

    if (m_blockSize > kMaxSegmentBlockSize)
    {
        while (m_pFreeObjHead)
        {
            EGrowPoolObject* pFree = m_pFreeObjHead;
            if (pFree)
            {
                m_pFreeObjHead = pFree->pNext;
                MainHeap()->Free(pFree);
            }
        }
        return;
    }

    EGrowPoolSegment* pHighestUnalignedSeg = NULL;
    EGrowPoolSegment* pSeg = m_pSegHead;
    while (pSeg)
    {
        if (((unsigned int)pSeg & (kSegmentSize - 1)) && pSeg > pHighestUnalignedSeg)
        {
            pHighestUnalignedSeg = pSeg;
        }
        pSeg->pFreeObjHead = NULL;
        pSeg = pSeg->pNext;
    }

    void* pLowestAlignedAddress = (char*)pHighestUnalignedSeg + kSegmentSize;
    EGrowPoolSegment* pUnalignedSegHead = NULL;
    EGrowPoolSegment* pUnalignedSegTail = NULL;
    EGrowPoolSegment* pAlignedSegHead = NULL;

    pSeg = m_pSegHead;
    while (pSeg)
    {
        EGrowPoolSegment* pNextSeg = pSeg->pNext;
        if (pSeg >= pLowestAlignedAddress)
        {
            pSeg->pNext = pAlignedSegHead;
            pAlignedSegHead = pSeg;
        }
        else
        {
            pSeg->pNext = pUnalignedSegHead;
            pUnalignedSegHead = pSeg;
            if (!pUnalignedSegTail)
            {
                pUnalignedSegTail = pSeg;
            }
        }
        pSeg = pNextSeg;
    }

    EGrowPoolObject* pObj = m_pFreeObjHead;
    while (pObj)
    {
        EGrowPoolObject* pNext = pObj->pNext;
        if (pObj >= pLowestAlignedAddress)
        {
            pSeg = (EGrowPoolSegment*)((unsigned int)pObj & ~(kSegmentSize - 1));
        }
        else
        {
            pSeg = pUnalignedSegHead;
            while (pSeg)
            {
                if ((char*)pObj >= (char*)pSeg && (char*)pObj < (char*)pSeg + kSegmentSize)
                {
                    break;
                }
                pSeg = pSeg->pNext;
            }
        }

        pObj->pNext = pSeg->pFreeObjHead;
        pSeg->pFreeObjHead = pObj;
        pObj = pNext;
    }

    EGrowPoolSegment* pAllSegsHead = pAlignedSegHead;
    if (pUnalignedSegTail)
    {
        pUnalignedSegTail->pNext = pAllSegsHead;
        pAllSegsHead = pUnalignedSegHead;
    }

    pSeg = pAllSegsHead;
    m_pFreeObjHead = NULL;
    m_pSegHead = NULL;
    int nTs = kSegmentDataSize / m_blockSize;

    while (pSeg)
    {
        EGrowPoolSegment* pNextSeg = pSeg->pNext;
        int nFree = 0;
        pObj = pSeg->pFreeObjHead;
        while (pObj)
        {
            nFree++;
            pObj = pObj->pNext;
        }

        if (nFree == nTs)
        {
            MainHeap()->Free(pSeg);
        }
        else
        {
            pObj = pSeg->pFreeObjHead;
            while (pObj)
            {
                EGrowPoolObject* pNextObj = pObj->pNext;
                pObj->pNext = m_pFreeObjHead;
                m_pFreeObjHead = pObj;
                pObj = pNextObj;
            }
            pSeg->pNext = m_pSegHead;
            m_pSegHead = pSeg;
        }
        pSeg = pNextSeg;
    }
}
