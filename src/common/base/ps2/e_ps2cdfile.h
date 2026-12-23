#ifndef COMMON_BASE_PS2_E_PS2CDFILE_H
#define COMMON_BASE_PS2_E_PS2CDFILE_H

#include "common/base/core/e_file.h"

class EPs2CdFile : public EFile
{
public:
    EPs2CdFile() : m_handle(0), m_position(0) {}
    virtual ~EPs2CdFile();
    virtual void Destroy();
    virtual size_t Read(void* pBuffer, size_t nSize);
    virtual size_t Write(const void* pBuffer, size_t nSize);
    virtual size_t Seek(int offset, EFile::SeekType type);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;
    virtual unsigned int GetLSN();
    static EFile* Creator(EFile* pFile,
                          const char* fileName,
                          const char* mode,
                          EFile::DeviceType device,
                          EFile::AccessMode access,
                          unsigned int fileAttr);
    bool Open(const char* fileName, const char* mode, EFile::DeviceType device, EFile::AccessMode access);
    void Close();

protected:
    unsigned int m_handle;
    int64_t m_position;
};

#endif
