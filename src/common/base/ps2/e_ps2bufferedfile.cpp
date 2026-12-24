#include "common/base/ps2/e_ps2bufferedfile.h"
#include <string.h>

EPs2BufferedFile::EPs2BufferedFile() : m_position(0), m_bufferPosition(-1), m_bufferedSize(0) { AllocateBuffer(); }

EPs2BufferedFile::~EPs2BufferedFile() {}

void EPs2BufferedFile::Destroy()
{
    FreeBuffer();
    EPs2File::Destroy();
}

size_t EPs2BufferedFile::Read(void* pBuffer, size_t nSize)
{
    size_t totalRead = 0;
    if (nSize)
    {
        unsigned int start = m_position;
        size_t remaining = nSize;
        unsigned char* p = (unsigned char*)pBuffer;
        do
        {
            FillBuffer();
            unsigned int bytesRead = ReadFromBuffer(p, remaining);
            p += bytesRead;
            remaining -= bytesRead;
        } while (remaining && m_bufferedSize == kBufferSize);

        totalRead = m_position - start;
    }

    return totalRead;
}

bool EPs2BufferedFile::FillBuffer()
{
    int bytesRead = 0;
    unsigned int position = m_position & ~(kBufferSize - 1);
    if (m_bufferPosition != position)
    {
        if (EPs2File::Tell() != position)
        {
            EPs2File::Seek(position, EFile::ST_SET);
        }

        bytesRead = EPs2File::Read(m_buffer, kBufferSize);
        if (bytesRead > 0)
        {
            m_bufferPosition = position;
            m_bufferedSize = bytesRead;
        }
    }

    return bytesRead > 0;
}

unsigned int EPs2BufferedFile::ReadFromBuffer(void* pBuffer, unsigned int nSize)
{
    unsigned int offset = m_position & (kBufferSize - 1);
    unsigned int bytesToCopy = m_bufferedSize - offset;
    if (nSize < bytesToCopy)
    {
        bytesToCopy = nSize;
    }

    if (bytesToCopy)
    {
        memcpy(pBuffer, m_buffer + offset, bytesToCopy);
        m_position += bytesToCopy;
    }

    return bytesToCopy;
}

size_t EPs2BufferedFile::Write(const void*, size_t) { return 0; }

size_t EPs2BufferedFile::Seek(int offset, EFile::SeekType type)
{
    switch (type)
    {
        case EFile::ST_SET:
            m_position = offset;
            break;
        case EFile::ST_CURRENT:
            m_position += offset;
            break;
        case EFile::ST_END:
            m_position = m_length + offset;
            break;
    }

    return m_position;
}

bool EPs2BufferedFile::Flush() { return false; }

bool EPs2BufferedFile::AllocateBuffer()
{
    m_buffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(kBufferSize, 64, 0, 0);
    return m_buffer != NULL;
}

void EPs2BufferedFile::FreeBuffer() { MainHeap()->Free(m_buffer); }
