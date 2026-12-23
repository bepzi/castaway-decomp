#ifndef COMMON_BASE_CORE_E_GROWPOOL_H
#define COMMON_BASE_CORE_E_GROWPOOL_H

struct EGrowPoolObject
{ EGrowPoolObject* pNext; };

struct EGrowPoolSegment
{
    EGrowPoolSegment* pNext;
    EGrowPoolObject* pFreeObjHead;
};

class EGrowPool
{
public:
    EGrowPool();
    ~EGrowPool();
    void Init();
    void* AllocFromNewSegment();
    void Reset();
    void FreeUnusedSegments();

protected:
    EGrowPoolObject* m_pFreeObjHead;
    EGrowPoolSegment* m_pSegHead;
    int m_blockSize;
};

template <class T>
class TGrowPool : public EGrowPool
{
public:
    TGrowPool() { m_blockSize = sizeof(T); }

    T* Alloc()
    {
        EGrowPoolObject* pObj = m_pFreeObjHead;
        if (pObj)
        {
            m_pFreeObjHead = pObj->pNext;
        }
        else
        {
            pObj = (EGrowPoolObject*)AllocFromNewSegment();
        }
        return (T*)pObj;
    }

    void Free(T* p)
    {
        if (p)
        {
            EGrowPoolObject* pObj = (EGrowPoolObject*)p;
            pObj->pNext = m_pFreeObjHead;
            m_pFreeObjHead = pObj;
        }
    }
};

#endif
