#ifndef COMMON_ENGINE_RESOURCE_E_RESPREFETCHFILE_H
#define COMMON_ENGINE_RESOURCE_E_RESPREFETCHFILE_H

#include "target/game/e_simsdataman_enums.h"
#include "common/base/core/e_file.h"

class EResourceManager;

class EResPrefetchFile : public EFile
{
public:
    EResPrefetchFile();
    virtual ~EResPrefetchFile();
    virtual void Destroy();
    virtual size_t Read(void* pBuf, size_t nSize);
    virtual size_t Write(const void*, size_t);
    virtual size_t Seek(int offset, EFile::SeekType type);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;

protected:
    size_t CopyFromStream(void* pBuf, size_t nSize)
    {
        unsigned char* dst = (unsigned char*)pBuf;
        size_t bytesCopied = 0;
        for (; bytesCopied < nSize; bytesCopied++)
        {
            *dst++ = *m_pStreamPos++;
            m_diskPos++;
        }
        return bytesCopied;
    }

    EResourceManager* m_pResMan;
    unsigned char* m_pStreamPos;
    void* m_pStream;
    size_t m_streamSize;
    unsigned int m_diskPosHead;
    unsigned int m_diskPos;
};

#endif
