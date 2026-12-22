#include "common/base/core/e_storage.h"
#include "common/base/core/e_bitarray.h"
#include "common/base/e_standard_heap.h"
#include <string.h>

EBitArray::EBitArray()
{
    m_p = NULL;
    m_allocSize = 0;
    m_size = 0;
    SetGrowBy(4096);
}

void* EBitArray::AllocateMemory(unsigned long size) { return MainHeap()->MallocWrapper(size, 0); }

void EBitArray::FreeMemory(void* ptr) { MainHeap()->Free(ptr); }

void EBitArray::Deallocate()
{
    FreeMemory(m_p);
    m_p = NULL;
    m_allocSize = 0;
    m_size = 0;
}

void EBitArray::SetGrowBy(int growBy) { m_growBy = (growBy + 31) & ~31; }

void EBitArray::SetSize(int size, int allocSize)
{
    if (allocSize == 0)
        allocSize = size;
    allocSize = (allocSize + 31) & ~31;
    if (allocSize == 0)
    {
        Deallocate();
        return;
    }

    if (m_allocSize == allocSize)
    {
        if (m_size < size)
        {
            // POTENTIAL RETAIL BUG: bounds are swapped
            for (int i = size; i < m_size; i++)
            {
                m_p[(unsigned int)i >> 5] &= ~(1 << (i & 31));
            }
        }
        m_size = size;
        return;
    }

    int copySize;
    int heapAllocSize = allocSize / 8;
    unsigned int* pNew = (unsigned int*)AllocateMemory(heapAllocSize);
    if (!pNew)
    {
        return;
    }

    if (m_p)
    {
        copySize = heapAllocSize;
        int oldHeapAllocSize = ((unsigned int)(m_size + 31) >> 5) * sizeof(*m_p);
        if (oldHeapAllocSize < heapAllocSize)
            copySize = oldHeapAllocSize;
        memcpy(pNew, m_p, copySize);
        MainHeap()->Free(m_p);
        memset((char*)pNew + copySize, 0, heapAllocSize - copySize);
    }
    else
    {
        memset(pNew, 0, heapAllocSize);
    }

    m_p = pNew;
    m_size = size;
    m_allocSize = allocSize;
}

void EBitArray::Trim()
{
    EBitArray trimmed;
    trimmed.SetSize(m_size, m_size);
    if (trimmed.m_p)
    {
        memcpy(trimmed.m_p, m_p, GetElementCount() * sizeof(*trimmed.m_p));
        unsigned int* p = m_p;
        m_p = trimmed.m_p;
        trimmed.m_p = p;
        m_allocSize = trimmed.m_allocSize;
    }
}

int EBitArray::GetElementCount() const { return (unsigned int)(m_size + 31) >> 5; }
