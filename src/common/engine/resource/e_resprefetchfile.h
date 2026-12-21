#ifndef COMMON_ENGINE_RESOURCE_E_RESPREFETCHFILE_H
#define COMMON_ENGINE_RESOURCE_E_RESPREFETCHFILE_H

#include "target/game/e_simsdataman_enums.h"
#include "common/base/core/e_file.h"

class EResourceManager;

class EResPrefetchFile : public EFile
{
public:
    EResPrefetchFile()
    {
        m_pStreamPos = NULL;
        m_pResMan = NULL;
        m_pStream = NULL;
        m_streamSize = 0;
        m_diskPosHead = 0;
        m_diskPos = 0;
    }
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
    EResourceManager* m_pResMan;
    unsigned char* m_pStreamPos;
    void* m_pStream;
    size_t m_streamSize;
    unsigned int m_diskPosHead;
    unsigned int m_diskPos;
};

#endif
