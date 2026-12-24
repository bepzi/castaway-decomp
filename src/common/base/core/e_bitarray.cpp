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

EBitArray::EBitArray(const EBitArray& src)
{
    m_p = NULL;
    m_allocSize = 0;
    m_size = 0;
    SetGrowBy(src.m_growBy);
    *this = src;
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

void EBitArray::SetAllBits(bool bit) { memset(m_p, bit ? 0xFF : 0, GetElementCount() * sizeof(*m_p)); }

void EBitArray::Add(bool bit)
{
    int pos = m_size;
    if (pos == m_allocSize)
    {
        SetSize(pos, pos + m_growBy);
    }
    m_size++;
    SetBit(pos, bit);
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
    EBitArray trimmed(*this);
    if (trimmed.m_p)
    {
        unsigned int* p = m_p;
        m_p = trimmed.m_p;
        trimmed.m_p = p;
        m_allocSize = trimmed.m_allocSize;
    }
}

void EBitArray::SetRange(int pos, int nBits, bool bit)
{
    int end = pos + nBits;
    for (int i = pos; i < end; i++)
    {
        SetBit(i, bit);
    }
}

void EBitArray::Copy(int pos, const EBitArray& src, int srcPos, int nBits)
{
    if (pos + nBits > m_size)
    {
        SetSize(pos + nBits);
    }
    for (int i = 0; i < nBits; i++)
    {
        SetBit(pos + i, src.GetBit(srcPos + i));
    }
}

void EBitArray::Insert(int pos, const EBitArray& src)
{
    EBitArray tail;
    tail.Copy(0, *this, pos, m_size - pos);
    SetSize(m_size + src.m_size);
    Copy(pos, src, 0, src.m_size);
    Copy(pos + src.m_size, tail, 0, tail.m_size);
}

void EBitArray::Remove(int pos, int nBits)
{
    EBitArray tail;
    tail.Copy(0, *this, pos + nBits, m_size - pos - nBits);
    SetSize(pos);
    Copy(pos, tail, 0, tail.m_size);
}

int EBitArray::GetElementCount() const { return (unsigned int)(m_size + kBitsPerElement - 1) / kBitsPerElement; }

bool EBitArray::operator==(const EBitArray& src) const
{
    if (m_size != src.m_size)
    {
        return false;
    }

    for (int i = 0; i < m_size; i++)
    {
        if (GetBit(i) != src.GetBit(i))
        {
            return false;
        }
    }
    return true;
}

EBitArray& EBitArray::operator=(const EBitArray& src)
{
    SetSize(src.m_size, src.m_size);
    memcpy(m_p, src.m_p, GetElementCount() * sizeof(*m_p));
    return *this;
}

void EBitArray::Write(EStream& s) const
{
    s << m_size;
    int n = GetElementCount();
    for (int i = 0; i < n; i++)
    {
        s << m_p[i];
    }
}

void EBitArray::Read(EStream& s)
{
    int size;
    s >> size;
    SetSize(size, size);
    int n = GetElementCount();
    for (int i = 0; i < n; i++)
    {
        s >> m_p[i];
    }
}

int EBitArray::GetBitsRequired(unsigned int value)
{
    int nBits = kBitsPerElement;
    while (nBits > 1 && (value & (1 << (nBits - 1))) == 0)
    {
        nBits--;
    }
    return nBits;
}

int EBitArray::GetSignedBitsRequired(int value)
{
    int nBits = kBitsPerElement;
    int sign = (value >> (kBitsPerElement - 1)) & 1;
    while (nBits > 1 && ((value >> (nBits - 2)) & 1) == sign)
    {
        nBits--;
    }
    return nBits;
}

void EBitArray::Invert()
{
    int elementCount = GetElementCount();
    for (int i = 0; i < elementCount; i++)
    {
        m_p[i] = ~m_p[i];
    }
}

EBitArray EBitArray::operator~() const
{
    EBitArray result(*this);
    for (int i = 0; i < GetElementCount(); i++)
    {
        result.m_p[i] = ~m_p[i];
    }
    return result;
}

EBitArray EBitArray::operator&(const EBitArray& src) const
{
    EBitArray result(*this);
    for (int i = 0; i < m_size; i++)
    {
        result.SetBit(i, GetBit(i) && src.GetBit(i));
    }
    return result;
}

EBitArray EBitArray::operator|(const EBitArray& src) const
{
    EBitArray result(*this);
    for (int i = 0; i < m_size; i++)
    {
        result.SetBit(i, GetBit(i) || src.GetBit(i));
    }
    return result;
}

void EBitArray::Replace(int pos, int nBits, const EBitArray& src)
{
    Remove(pos, nBits);
    Insert(pos, src);
}
