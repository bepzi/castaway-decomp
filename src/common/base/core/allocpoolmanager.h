#ifndef COMMON_BASE_CORE_ALLOCPOOLMANAGER_H
#define COMMON_BASE_CORE_ALLOCPOOLMANAGER_H

class EAutoMutex;
class EAHeap;

template <class T>
class AllocPoolManager
{
public:
    static const int kNumPools = 16;

public:
    AllocPoolManager() : m_heapPoolBuffer(NULL), m_heapPoolBufferEnd(NULL) {}
    ~AllocPoolManager() {}
    void InitAllocPools(const unsigned int* poolBlockCounts);
    void* AttemptPoolAlloc(unsigned int size, unsigned int align);
    T* FindPoolForBlock(void* p);

private:
    unsigned char* InitPoolByIndex(int index, const unsigned int* poolBlockCounts, unsigned char* address);

    unsigned char* m_heapPoolBuffer;
    unsigned char* m_heapPoolBufferEnd;
    T m_pools[kNumPools];
    unsigned char m_poolSearchIndices[kNumPools];
};

template <class T>
unsigned char* AllocPoolManager<T>::InitPoolByIndex(int index,
                                                    const unsigned int* poolBlockCounts,
                                                    unsigned char* address)
{
    m_pools[index].Init(address, (index + 1) * 8, poolBlockCounts[index]);
    return address + m_pools[index].m_blockSize * m_pools[index].m_poolBlocks;
}

template <class T>
void AllocPoolManager<T>::InitAllocPools(const unsigned int* poolBlockCounts)
{
    int totalSize;
    int pool;
    unsigned char* poolCurrent;
    bool bInitialized[kNumPools];
    int i;
    if (!m_heapPoolBuffer)
    {
        totalSize = 0;
        for (pool = 1; pool <= kNumPools; pool++)
        {
            totalSize += poolBlockCounts[pool - 1] * (pool * 8);
        }
        m_heapPoolBuffer = poolCurrent = (unsigned char*)MainHeap()->MallocAlignedWrapper(totalSize, 64, 0, 0);
        for (i = 0; i < kNumPools; i++)
        {
            bInitialized[i] = false;
        }
        unsigned int nCurrentIndex = 0;
        int nAlign = 64;
        while (nAlign >= 8)
        {
            for (int i = kNumPools - 1; i >= 0; i--)
            {
                int nSize = (i + 1) * 8;
                if (nSize >= nAlign && nSize % nAlign == 0 && !bInitialized[i])
                {
                    poolCurrent = InitPoolByIndex(i, poolBlockCounts, poolCurrent);
                    bInitialized[i] = true;
                    m_poolSearchIndices[nCurrentIndex] = i;
                    nCurrentIndex++;
                }
            }
            nAlign /= 2;
        }
        m_heapPoolBufferEnd = poolCurrent;
    }
}

template <class T>
void* AllocPoolManager<T>::AttemptPoolAlloc(unsigned int size, unsigned int align)
{
    if (size > 128)
    {
        return NULL;
    }
    for (int index = (size - 1) >> 3; index < kNumPools; index++)
    {
        if (align <= m_pools[index].m_alignment)
        {
            void* p = m_pools[index].Alloc();
            if (p)
            {
                return p;
            }
        }
    }
    return NULL;
}

template <class T>
T* AllocPoolManager<T>::FindPoolForBlock(void* p)
{
    if ((unsigned char*)p < m_heapPoolBuffer || (unsigned char*)p >= m_heapPoolBufferEnd)
    {
        return 0;
    }
    int nLeft = 0;
    int nRight = 15;
    while (nLeft <= nRight)
    {
        int nMid = nLeft + (nRight - nLeft) / 2;
        int index = m_poolSearchIndices[nMid];
        if (p > m_pools[index].m_end)
        {
            nLeft = nMid + 1;
        }
        else if (p < m_pools[index].m_allocPool)
        {
            nRight = nMid - 1;
        }
        else
        {
            return &m_pools[index];
        }
    }
    return 0;
}

#endif
