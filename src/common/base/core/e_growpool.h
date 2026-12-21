#ifndef COMMON_BASE_CORE_E_GROWPOOL_H
#define COMMON_BASE_CORE_E_GROWPOOL_H

class EGrowPool
{
public:
    EGrowPool();
    ~EGrowPool();
    void Init();
    void Reset();
    void FreeUnusedSegments();

protected:
    friend class ENgcScheduler;

    void* m_pFreeObjHead;
    void* m_pSegHead;
    int m_blockSize;
};

#endif
