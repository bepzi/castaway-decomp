#ifndef COMMON_BASE_CORE_ALLOCPOOLMANAGER_H
#define COMMON_BASE_CORE_ALLOCPOOLMANAGER_H

#include "common/base/core/e_debug.h"
#include "common/base/e_standard_heap.h"

class EAutoMutex;

template <class T>
class AllocPoolManager
{
public:
    static const int kNumPools = 16;
    static const int kBlockSizeStep = 8;
    static const int kMaxBlockSize = kNumPools * kBlockSizeStep;
    static const int kMaxAlignment = 64;

public:
    AllocPoolManager() : m_heapPoolBuffer(NULL), m_heapPoolBufferEnd(NULL) {}
    ~AllocPoolManager() {}
    void InitAllocPools(const unsigned int* poolBlockCounts);
    void* AttemptPoolAlloc(unsigned int size, unsigned int align);
    T* FindPoolForBlock(void* p);
    void ResetPools(const unsigned int* poolBlockCounts);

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
    m_pools[index].Init(address, (index + 1) * kBlockSizeStep, poolBlockCounts[index]);
    return address + m_pools[index].GetSize();
}

template <class T>
void AllocPoolManager<T>::InitAllocPools(const unsigned int* poolBlockCounts)
{
    int totalSize;
    int pool;
    unsigned char* poolCurrent;
    bool bInitialized[kNumPools];
    int i;

    if (m_heapPoolBuffer)
    {
        return;
    }

    totalSize = 0;
    for (pool = 1; pool <= kNumPools; pool++)
    {
        totalSize += poolBlockCounts[pool - 1] * (pool * kBlockSizeStep);
    }

    poolCurrent = m_heapPoolBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(totalSize, kMaxAlignment, 0, 0);

    for (i = 0; i < kNumPools; i++)
    {
        bInitialized[i] = false;
    }

    unsigned int nCurrentIndex = 0;
    int nAlign = kMaxAlignment;
    while (nAlign >= kBlockSizeStep)
    {
        for (int i = kNumPools - 1; i >= 0; i--)
        {
            int nSize = (i + 1) * kBlockSizeStep;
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

    for (int i = 0; i < kNumPools; i++)
    {
        E_ASSERT(bInitialized[i]);
    }

    m_heapPoolBufferEnd = poolCurrent;
}

template <class T>
void* AllocPoolManager<T>::AttemptPoolAlloc(unsigned int size, unsigned int align)
{
    if (size > kMaxBlockSize)
    {
        return NULL;
    }

    for (int index = (size - 1) / kBlockSizeStep; index < kNumPools; index++)
    {
        if (align > m_pools[index].GetAlignment())
        {
            continue;
        }

        void* p = m_pools[index].Alloc();
        if (p)
        {
            return p;
        }
    }

    return NULL;
}

template <class T>
T* AllocPoolManager<T>::FindPoolForBlock(void* p)
{
    if ((unsigned char*)p < m_heapPoolBuffer || (unsigned char*)p >= m_heapPoolBufferEnd)
    {
        return NULL;
    }

    int nLeft = 0;
    int nRight = kNumPools - 1;
    while (nLeft <= nRight)
    {
        int nMid = (nRight - nLeft) / 2 + nLeft;
        int index = m_poolSearchIndices[nMid];

        if (p > m_pools[index].GetEnd())
        {
            nLeft = nMid + 1;
        }
        else if (p < m_pools[index].GetStart())
        {
            nRight = nMid - 1;
        }
        else
        {
            return &m_pools[index];
        }
    }

    return NULL;
}

template <class T>
void AllocPoolManager<T>::ResetPools(const unsigned int* poolBlockCounts)
{
    for (int i = 0; i < kNumPools; i++)
    {
        T& pool = m_pools[i];
        pool.Init(pool.GetStart(), (i + 1) * kBlockSizeStep, poolBlockCounts[i]);
    }
}

#endif
