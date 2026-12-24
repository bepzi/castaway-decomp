#include "common/engine/resource/e_resprefetchfile.h"
#include "common/base/core/e_file.h"

EResPrefetchFile::EResPrefetchFile()
{
    m_pStreamPos = NULL;
    m_pResMan = NULL;
    m_pStream = NULL;
    m_streamSize = 0;
    m_diskPosHead = 0;
    m_diskPos = 0;
}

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
    size_t bytesRead = 0;
    if (nSize == 0)
    {
        return 0;
    }

    unsigned char* pOffsetPos = m_pStreamPos + nSize;
    unsigned char* pFirstAfterEnd = (unsigned char*)m_pStream + m_streamSize;
    if (pOffsetPos >= pFirstAfterEnd)
    {
        size_t bytesLeftInBuffer = pFirstAfterEnd - m_pStreamPos;
        size_t bytesFromDisk = nSize - bytesLeftInBuffer;
        if (bytesLeftInBuffer == 0)
        {
            bytesRead += m_pResMan->ReadData(pBuf, m_diskPos, nSize);
            m_diskPos += nSize;
        }
        else
        {
            bytesRead += CopyFromStream((unsigned char*)pBuf, bytesLeftInBuffer);

            if (bytesFromDisk != 0)
            {
                // POTENTIAL RETAIL BUG: overwrites the start of pBuf, which was just filled
                m_pResMan->ReadData(pBuf, m_diskPos, bytesFromDisk);
                bytesRead += bytesFromDisk;
            }
            m_diskPos += bytesFromDisk;
        }
    }
    else
    {
        bytesRead += CopyFromStream((unsigned char*)pBuf, nSize);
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
