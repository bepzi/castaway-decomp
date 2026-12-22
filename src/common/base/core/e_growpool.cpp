#include "common/base/core/e_growpool.h"

static const int kSegmentSize = 4096;
static const int kSegmentDataSize = kSegmentSize - 2 * (int)sizeof(void*);
static const int kMaxSegmentBlockSize = kSegmentDataSize / 2;

EGrowPool::EGrowPool() { Init(); }

EGrowPool::~EGrowPool() { Reset(); }

void EGrowPool::Init()
{
    m_pFreeObjHead = NULL;
    m_pSegHead = NULL;
    m_blockSize = 0;
}

void EGrowPool::Reset()
{
    if (m_blockSize > kMaxSegmentBlockSize)
    {
        FreeUnusedSegments();
        return;
    }

    m_pFreeObjHead = NULL;
    void* pSeg = m_pSegHead;
    while (pSeg)
    {
        void* pNextSeg = *(void**)pSeg;
        MainHeap()->Free(pSeg);
        pSeg = pNextSeg;
    }
    m_pSegHead = NULL;
}

#define SEG_NEXT(p) (*(void**)(p))
#define SEG_FREE(p) (((void**)(p))[1])
#define OBJ_NEXT(p) (*(void**)(p))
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
            void* pFree = m_pFreeObjHead;
            if (pFree)
            {
                m_pFreeObjHead = OBJ_NEXT(pFree);
                MainHeap()->Free(pFree);
            }
        }
        return;
    }

    void* pHighestUnalignedSeg = NULL;
    void* pSeg = m_pSegHead;
    while (pSeg)
    {
        if (((unsigned int)pSeg & (kSegmentSize - 1)) && pSeg > pHighestUnalignedSeg)
        {
            pHighestUnalignedSeg = pSeg;
        }
        SEG_FREE(pSeg) = NULL;
        pSeg = SEG_NEXT(pSeg);
    }

    void* pLowestAlignedAddress = (char*)pHighestUnalignedSeg + kSegmentSize;
    void* pUnalignedSegHead = NULL;
    void* pUnalignedSegTail = NULL;
    void* pAlignedSegHead = NULL;

    pSeg = m_pSegHead;
    while (pSeg)
    {
        void* NextpSeg = SEG_NEXT(pSeg);
        if (pSeg >= pLowestAlignedAddress)
        {
            SEG_NEXT(pSeg) = pAlignedSegHead;
            pAlignedSegHead = pSeg;
        }
        else
        {
            SEG_NEXT(pSeg) = pUnalignedSegHead;
            pUnalignedSegHead = pSeg;
            if (!pUnalignedSegTail)
            {
                pUnalignedSegTail = pSeg;
            }
        }
        pSeg = NextpSeg;
    }

    void* pObj = m_pFreeObjHead;
    while (pObj)
    {
        void* pNext = OBJ_NEXT(pObj);
        if (pObj >= pLowestAlignedAddress)
        {
            pSeg = (void*)((unsigned int)pObj & ~(kSegmentSize - 1));
        }
        else
        {
            pSeg = pUnalignedSegHead;
            while (pSeg)
            {
                if (pObj >= pSeg && pObj < (char*)pSeg + kSegmentSize)
                {
                    break;
                }
                pSeg = SEG_NEXT(pSeg);
            }
        }

        OBJ_NEXT(pObj) = SEG_FREE(pSeg);
        SEG_FREE(pSeg) = pObj;
        pObj = pNext;
    }

    void* pAllSegsHead = pAlignedSegHead;
    if (pUnalignedSegTail)
    {
        SEG_NEXT(pUnalignedSegTail) = pAllSegsHead;
        pAllSegsHead = pUnalignedSegHead;
    }

    m_pFreeObjHead = NULL;
    m_pSegHead = NULL;
    int nTs = kSegmentDataSize / m_blockSize;

    while (pAllSegsHead)
    {
        void* pNextSeg = SEG_NEXT(pAllSegsHead);
        int nFree = 0;
        pObj = SEG_FREE(pAllSegsHead);
        while (pObj)
        {
            nFree++;
            pObj = OBJ_NEXT(pObj);
        }

        if (nFree == nTs)
        {
            MainHeap()->Free(pAllSegsHead);
        }
        else
        {
            pObj = SEG_FREE(pAllSegsHead);
            while (pObj)
            {
                void* pNextObj = OBJ_NEXT(pObj);
                OBJ_NEXT(pObj) = m_pFreeObjHead;
                m_pFreeObjHead = pObj;
                pObj = pNextObj;
            }
            SEG_NEXT(pAllSegsHead) = m_pSegHead;
            m_pSegHead = pAllSegsHead;
        }
        pAllSegsHead = pNextSeg;
    }
}
#undef SEG_NEXT
#undef SEG_FREE
#undef OBJ_NEXT
