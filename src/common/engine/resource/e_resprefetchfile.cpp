#include "common/engine/resource/e_resprefetchfile.h"
#include "common/engine/resource/e_resprefetchfile.h"
#include "common/base/core/e_file.h"

EResPrefetchFile::~EResPrefetchFile()
{
    m_pStreamPos = NULL;
    m_pResMan = NULL;
    m_pStream = NULL;
    m_streamSize = 0;
    m_diskPosHead = 0;
    m_diskPos = 0;
}

void EResPrefetchFile::Destroy() {}

size_t EResPrefetchFile::Read(void* pBuf, size_t nSize)
{
    size_t bytesRead;
    if (nSize == 0)
    {
        return 0;
    }

    unsigned char* pFirstAfterEnd = (unsigned char*)m_pStream + m_streamSize;
    if (m_pStreamPos + nSize >= pFirstAfterEnd)
    {
        size_t bytesLeftInBuffer = pFirstAfterEnd - m_pStreamPos;
        size_t bytesFromDisk = nSize - bytesLeftInBuffer;
        if (bytesLeftInBuffer == 0)
        {
            bytesRead = m_pResMan->ReadData(pBuf, m_diskPos, nSize);
            m_diskPos += nSize;
        }
        else
        {
            unsigned char* dst = (unsigned char*)pBuf;
            bytesRead = 0;
            while (bytesRead < bytesLeftInBuffer)
            {
                *dst++ = *m_pStreamPos++;
                m_diskPos++;
                bytesRead++;
            }

            if (bytesFromDisk != 0)
            {
                // POTENTIAL RETAIL BUG: overwrites pBuf, not dst
                m_pResMan->ReadData(pBuf, m_diskPos, bytesFromDisk);
                bytesRead += bytesFromDisk;
            }
            m_diskPos += bytesFromDisk;
        }
    }
    else
    {
        unsigned char* dst = (unsigned char*)pBuf;
        bytesRead = 0;
        while (bytesRead < nSize)
        {
            *dst++ = *m_pStreamPos++;
            m_diskPos++;
            bytesRead++;
        }
    }

    return bytesRead;
}

size_t EResPrefetchFile::Write(const void*, size_t) { return 0; }

bool EResPrefetchFile::Flush() { return true; }

EFile::ErrorCode EResPrefetchFile::GetLastError() const { return EFile::ER_NONE; }

void* EResPrefetchFile::GetSystemHandle() const { return NULL; }

size_t EResPrefetchFile::Tell() const { return m_diskPos; }

size_t EResPrefetchFile::Seek(int offset, EFile::SeekType type)
{
    // POTENTIAL RETAIL BUG: ST_SET never seeks
    if (type == ST_SET)
    {
        return offset;
    }

    unsigned char* pOffsetPos = m_pStreamPos + offset;
    unsigned char* pFirstAfterEnd = (unsigned char*)m_pStream + m_streamSize;
    if (pOffsetPos >= pFirstAfterEnd)
    {
        if (pFirstAfterEnd - m_pStreamPos == 0)
        {
            m_diskPos += offset;
        }
        else
        {
            m_pStreamPos = pFirstAfterEnd;
            m_diskPos += offset;
        }
    }
    else
    {
        m_pStreamPos = pOffsetPos;
        m_diskPos += offset;
    }

    return m_diskPos;
}
