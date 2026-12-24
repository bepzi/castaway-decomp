#include "common/base/core/e_memorystream.h"

int EMemoryReadStream::Read(void* pDest, int size)
{
    if (pDest == NULL)
    {
        return 0;
    }

    unsigned char* src = m_pData + m_pos;
    unsigned char* dest = (unsigned char*)pDest;
    m_pos += size;

    switch (size)
    {
        default:
            memcpy(dest, src, size);
            break;
        case 4:
            *dest++ = *src++;
        case 3:
            *dest++ = *src++;
        case 2:
            *dest++ = *src++;
        case 1:
            *dest = *src;
        case 0:
            break;
    }

    return size;
}

int EMemoryBufferWriteStream::Write(const void* pSrc, int size)
{
    unsigned char* dest = m_pData + m_pos;
    unsigned char* src = (unsigned char*)pSrc;
    m_pos += size;

    switch (size)
    {
        default:
            memcpy(dest, src, size);
            break;
        case 4:
            *dest++ = *src++;
        case 3:
            *dest++ = *src++;
        case 2:
            *dest++ = *src++;
        case 1:
            *dest = *src;
        case 0:
            break;
    }

    return size;
}

EMemoryWriteStream::~EMemoryWriteStream() { m_blocks.FreeAll(); }

int EMemoryWriteStream::Write(const void* pSrc, int size)
{
    if (size == 0)
    {
        return 0;
    }

    if (m_pos + size > m_blocks.GetSize() * kBlockSize)
    {
        int written = 0;
        unsigned char* pSeg = m_pos ? m_blocks[m_blocks.GetSize() - 1] : NULL;
        for (int i = 0; i < size; i++)
        {
            int offset = m_pos & (kBlockSize - 1);
            if (offset == 0)
            {
                pSeg = (unsigned char*)MainHeap()->MallocWrapper(kBlockSize, 0);
                if (pSeg)
                {
                    m_blocks.Add(pSeg);
                }
                else
                {
                    return written;
                }
            }
            pSeg[offset] = ((unsigned char*)pSrc)[i];
            m_pos++;
            written++;
        }
    }
    else
    {
        unsigned char* pDest = m_blocks[m_blocks.GetSize() - 1] + (m_pos & (kBlockSize - 1));
        unsigned char* src = (unsigned char*)pSrc;
        m_pos += size;

        switch (size)
        {
            default:
                memcpy(pDest, src, size);
                break;
            case 4:
                *pDest++ = *src++;
            case 3:
                *pDest++ = *src++;
            case 2:
                *pDest++ = *src++;
            case 1:
                *pDest = *src;
            case 0:
                break;
        }
    }

    return size;
}

unsigned char EMemoryWriteStream::operator[](unsigned int i) const
{
    const unsigned char* p = m_blocks[(int)i / kBlockSize];
    return p[i & (kBlockSize - 1)];
}
