#ifndef COMMON_BASE_PS2_E_PS2RINGBUFFER_H
#define COMMON_BASE_PS2_E_PS2RINGBUFFER_H

#include "common/base/core/e_automutex.h"
#include "common/base/core/e_mutex.h"
#include "common/base/e_standard_heap.h"

class EPs2RingBuffer
{
public:
    static const int kAlignment = 64;

    EPs2RingBuffer() : m_pHeap(NULL), m_pBuffer(NULL), m_size(0), m_numUsed(0), m_readPos(0) {}

    ~EPs2RingBuffer()
    {
        if (!m_pHeap)
        {
            MainHeap()->Free(m_pBuffer);
        }
        else
        {
            m_pHeap->Free(m_pBuffer);
        }
    }

    void Init(EAHeap* pHeap, unsigned int size)
    {
        if (!pHeap)
        {
            m_pBuffer = (char*)MainHeap()->MallocAlignedWrapper(size, kAlignment, 0, 0);
        }
        else
        {
            m_pBuffer = (char*)pHeap->MallocAlignedWrapper(size, kAlignment, 0, 0);
        }

        m_size = size;
        m_pHeap = pHeap;
    }

    char* GetBuffer() const { return m_pBuffer; }
    unsigned int GetSize() const { return m_size; }

    unsigned int GetNumUsed()
    {
        EAutoMutex lock(m_mutex);
        return m_numUsed;
    }

    unsigned int GetNumFree()
    {
        EAutoMutex lock(m_mutex);
        return m_size - m_numUsed;
    }

    void GetReadRegion(char*& pData, unsigned int& size, unsigned int& wrappedSize)
    {
        EAutoMutex lock(m_mutex);
        pData = m_pBuffer + m_readPos;
        size = m_numUsed;

        if (m_readPos + size > m_size)
        {
            wrappedSize = m_readPos + size - m_size;
            size -= wrappedSize;
        }
        else
        {
            wrappedSize = 0;
        }
    }

    void AdvanceRead(unsigned int size)
    {
        EAutoMutex lock(m_mutex);
        m_readPos = (m_readPos + size) % m_size;
        m_numUsed -= size;
    }

    void GetWriteRegion(char*& pData, unsigned int& size)
    {
        EAutoMutex lock(m_mutex);
        pData = m_pBuffer + (m_readPos + m_numUsed) % m_size;
        size = m_size - m_numUsed;

        int overflow = (pData + size) - (m_pBuffer + m_size);
        if (overflow > 0)
        {
            size -= overflow;
        }
    }

    void AdvanceWrite(unsigned int size)
    {
        EAutoMutex lock(m_mutex);
        m_numUsed += size;
    }

    void Write(const void* pData, int size);
    void WriteUncached(const void* pData, int size);

private:
    EAHeap* m_pHeap;
    char* m_pBuffer;
    unsigned int m_size;
    unsigned int m_numUsed;
    unsigned int m_readPos;
    EMutex m_mutex;
};

#endif
