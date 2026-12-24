#ifndef COMMON_BASE_CORE_FASTALLOCPOOL_H
#define COMMON_BASE_CORE_FASTALLOCPOOL_H

#include "common/base/core/e_mutex.h"
#include "common/base/core/allocblock.h"
#include "common/base/core/e_automutex.h"

struct AllocBlock;

static const int kPoolBufferAlign = 64;

class FastAllocPool
{
public:
    virtual ~FastAllocPool();
    bool BlockIsInPool(const void* p) const;
    void* Alloc();
    void Free(void* p);
    FastAllocPool(char*, void* pPool, int blockSize, int numBlocks);
    void Init(void* pPool, int blockSize, int numBlocks);
    void Reset();

    void* GetStart() const { return m_allocPool; }
    void* GetEnd() const { return m_end; }
    unsigned int GetSize() const { return m_blockSize * m_poolBlocks; }
    unsigned int GetAlignment() const { return m_alignment; }

private:
    AllocBlock* m_allocPool;
    void* m_end;
    AllocBlock* m_freeList;
    unsigned int m_poolBlocks;
    unsigned int m_blockSize;
    unsigned int m_alignment;

    static int ALIGNMENT;
};

class ProtectedAllocPool : public FastAllocPool
{
public:
    virtual ~ProtectedAllocPool();
    ProtectedAllocPool(char* pName = NULL, void* pPool = NULL, int blockSize = 0, int numBlocks = 0);
    void* Alloc()
    {
        EAutoMutex lock(m_poolMutex);
        return FastAllocPool::Alloc();
    }
    void Free(void* p)
    {
        EAutoMutex lock(m_poolMutex);
        FastAllocPool::Free(p);
    }
    void Reset()
    {
        EAutoMutex lock(m_poolMutex);
        FastAllocPool::Reset();
    }

private:
    EMutex m_poolMutex;
};

inline bool FastAllocPool::BlockIsInPool(const void* p) const
{
    bool bIn = false;
    if (p >= m_allocPool && p <= m_end)
    {
        bIn = true;
    }
    return bIn;
}

inline void* FastAllocPool::Alloc()
{
    AllocBlock* p = m_freeList;
    if (p)
    {
        m_freeList = p->m_next;
        p->m_buf = 'DESU';
    }
    return p;
}

inline void FastAllocPool::Free(void* p)
{
    if (p)
    {
        AllocBlock* block = (AllocBlock*)p;
        block->m_buf = 'EERF';
        block->m_next = m_freeList;
        m_freeList = block;
    }
}

#endif
