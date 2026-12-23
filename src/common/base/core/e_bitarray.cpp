#include "common/base/core/e_storage.h"
#include "common/base/core/e_bitarray.h"
#include "common/base/core/bittricks.h"
#include "common/base/e_standard_heap.h"
#include <string.h>

EBitArray::EBitArray()
{
    m_p = NULL;
    m_allocSize = 0;
    m_size = 0;
    SetGrowBy(kDefaultGrowBy);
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

void EBitArray::SetBit(unsigned int pos, bool bit)
{
    unsigned int mask = 1 << (pos % kBitsPerElement);
    unsigned int& element = m_p[pos / kBitsPerElement];
    if (bit)
    {
        element |= mask;
    }
    else
    {
        element &= ~mask;
    }
}

void EBitArray::SetGrowBy(int growBy) { m_growBy = EA::RoundUpTo<unsigned int, kBitsPerElement>(growBy); }

void EBitArray::SetSize(int size, int allocSize)
{
    if (allocSize == 0)
    {
        allocSize = size;
    }
    allocSize = EA::RoundUpTo<unsigned int, kBitsPerElement>(allocSize);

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
                ClearBit(i);
            }
        }
        m_size = size;
        return;
    }

    int heapAllocSize = allocSize / kBitsPerByte;
    unsigned int* pNew = (unsigned int*)AllocateMemory(heapAllocSize);
    if (!pNew)
    {
        return;
    }

    if (m_p)
    {
        int oldHeapAllocSize = EA::RoundUpTo<unsigned int, kBitsPerElement>(m_size) / kBitsPerByte;
        int copyBytes = oldHeapAllocSize < heapAllocSize ? oldHeapAllocSize : heapAllocSize;
        memcpy(pNew, m_p, copyBytes);
        MainHeap()->Free(m_p);
        memset((char*)pNew + copyBytes, 0, heapAllocSize - copyBytes);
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

int EBitArray::GetElementCount() const { return (unsigned int)(m_size + kBitsPerElement - 1) / kBitsPerElement; }
