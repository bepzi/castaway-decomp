#include "common/base/core/fastallocpool.h"

FastAllocPool::FastAllocPool(char*, void* pPool, int blockSize, int numBlocks)
    : m_allocPool(NULL), m_freeList(NULL), m_poolBlocks(0), m_blockSize(0), m_alignment(0)
{
    if (pPool && blockSize && numBlocks)
    {
        Init(pPool, blockSize, numBlocks);
    }
}

FastAllocPool::~FastAllocPool() {}

void FastAllocPool::Init(void* pPool, int blockSize, int numBlocks)
{
    m_allocPool = (AllocBlock*)pPool;
    m_poolBlocks = numBlocks;
    m_blockSize = blockSize;
    unsigned int alignBits = blockSize | ((unsigned int)pPool & 0xFFFFFF);
    m_alignment = alignBits & ~(alignBits - 1);
    m_end = (char*)pPool + blockSize * numBlocks - 1;
    m_freeList = NULL;

    AllocBlock* p = (AllocBlock*)pPool;
    union
    {
        char* pc;
        AllocBlock* pBlock;
    } walk;
    walk.pBlock = p;
    for (unsigned int i = 0; i < m_poolBlocks; i++)
    {
        Free(p);
        p = (AllocBlock*)(walk.pc += blockSize);
    }
}

ProtectedAllocPool::ProtectedAllocPool(char* pName, void* pPool, int blockSize, int numBlocks)
    : FastAllocPool(pName, pPool, blockSize, numBlocks)
{
}

ProtectedAllocPool::~ProtectedAllocPool() {}
