#ifndef COMMON_BASE_PS2_E_PS2BUFFEREDFILE_H
#define COMMON_BASE_PS2_E_PS2BUFFEREDFILE_H

#include "common/base/ps2/e_ps2file.h"

class EPs2BufferedFile : public EPs2File
{
public:
    static const int kBufferSize = 4096;

public:
    EPs2BufferedFile();
    virtual ~EPs2BufferedFile();
    virtual void Destroy();
    virtual size_t Read(void* pBuffer, size_t nSize);
    virtual size_t Write(const void* pBuffer, size_t nSize);
    virtual size_t Seek(int offset, EFile::SeekType type);
    virtual size_t Tell() const { return m_position; }
    virtual bool Flush();
    bool FillBuffer();
    unsigned int ReadFromBuffer(void* pBuffer, unsigned int nSize);
    bool AllocateBuffer();
    void FreeBuffer();

protected:
    unsigned char* m_buffer;
    unsigned int m_position;
    unsigned int m_bufferPosition;
    unsigned int m_bufferedSize;
};

#endif
