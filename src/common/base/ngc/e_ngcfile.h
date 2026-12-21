#ifndef COMMON_BASE_NGC_E_NGCFILE_H
#define COMMON_BASE_NGC_E_NGCFILE_H

#include "common/base/core/e_file.h"
#include "common/base/ngc/e_ngcsemaphore.h"
#include "common/base/core/e_thread.h"
#include <revolution/DVD.h>
#include <string.h>

#include "common/base/ngc/dvd_fileinfo.h"

class ENgcFile : public EFile
{
public:
    static const unsigned int E_NGC_READ_ALIGNMENT = 0x20;
    static const unsigned int E_NGC_OFFSET_ALIGNMENT = 0x800;
    static const unsigned int E_NGC_READBUFFER_SIZE = 0x1000;

public:
    virtual ~ENgcFile();
    virtual void Destroy();
    virtual size_t Read(void* pBuffer, size_t nSize);
    virtual size_t Write(const void*, size_t);
    virtual size_t Seek(int offset, EFile::SeekType type);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;
    static EFile* Creator(EFile*,
                          const char* fileName,
                          const char*,
                          EFile::DeviceType device,
                          EFile::AccessMode access,
                          unsigned int);
    int BufferReadRequest(unsigned char* pBuffer, int requestSize);
    ENgcFile()
    {
        m_readBuffer =
            (unsigned char*)ResourceHeap()->MallocAlignedWrapper(E_NGC_READBUFFER_SIZE, E_NGC_OFFSET_ALIGNMENT, 0, 0);
    }

protected:
    DVDFileInfo m_file;
    size_t m_fileOffset;
    unsigned char* m_readBuffer;
    unsigned int m_readBufferOffset;
    bool m_dirty;
};

#endif
