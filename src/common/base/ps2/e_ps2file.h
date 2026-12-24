#ifndef COMMON_BASE_PS2_E_PS2FILE_H
#define COMMON_BASE_PS2_E_PS2FILE_H

#include "common/base/core/e_file.h"
#include "common/base/ps2/e_ps2filesystem.h"
#include "common/base/core/e_semaphore.h"
#include "common/base/core/e_thread.h"

class EPs2File : public EFile
{
public:
    EPs2File() : m_fd(-1), m_lastError(0) {}
    virtual ~EPs2File();
    virtual void Destroy();
    virtual size_t Read(void* pBuffer, size_t nSize);
    virtual size_t Write(const void* pBuffer, size_t nSize);
    virtual size_t Seek(int offset, EFile::SeekType type);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;
    virtual bool Allocate(unsigned int& size);
    static EFile* Creator(EFile* pFile,
                          const char* fileName,
                          const char* mode,
                          EFile::DeviceType device,
                          EFile::AccessMode access,
                          unsigned int fileAttr);
    bool Open(const char* fileName,
              const char* mode,
              EFile::DeviceType device,
              EFile::AccessMode access,
              unsigned int fileAttr);
    void Close();

protected:
    void SetLastError(int result) const { m_lastError = result < 0 ? -result : 0; }

protected:
    int m_fd;
    mutable int m_lastError;
};

#endif
