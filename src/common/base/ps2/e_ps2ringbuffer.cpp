#include "common/base/ps2/e_ps2ringbuffer.h"
#include "common/base/core/e_singlelock.h"
#include "common/base/ps2/e_ps2memory.h"
#include <string.h>

static inline void* ToUncached(void* p) { return (void*)(((unsigned int)p & kPhysicalAddressMask) | kUncached); }

void EPs2RingBuffer::Write(const void* pData, int size)
{
    EScopedLock lock(&m_mutex);
    char* pDest = m_pBuffer + (m_readPos + m_numUsed) % m_size;
    int overflow = (pDest + size) - (m_pBuffer + m_size);
    if (overflow > 0)
    {
        int firstSize = size - overflow;
        memcpy(pDest, pData, firstSize);
        memcpy(m_pBuffer, (const char*)pData + firstSize, overflow);
    }
    else
    {
        memcpy(pDest, pData, size);
    }

    m_numUsed += size;
}

void EPs2RingBuffer::WriteUncached(const void* pData, int size)
{
    EScopedLock lock(&m_mutex);
    char* pDest = m_pBuffer + (m_readPos + m_numUsed) % m_size;
    int overflow = (pDest + size) - (m_pBuffer + m_size);
    if (overflow > 0)
    {
        int firstSize = size - overflow;
        memcpy(ToUncached(pDest), pData, firstSize);
        memcpy(ToUncached(m_pBuffer), (const char*)pData + firstSize, overflow);
    }
    else
    {
        memcpy(ToUncached(pDest), pData, size);
    }

    m_numUsed += size;
}
