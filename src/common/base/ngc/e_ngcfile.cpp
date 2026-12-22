#include "common/base/ngc/e_ngcfile.h"

static const int kFileReadPriority = 2;

ENgcFile::~ENgcFile() { ResourceHeap()->Free(m_readBuffer); }

EFile* ENgcFile::Creator(EFile*,
                         const char* fileName,
                         const char*,
                         EFile::DeviceType device,
                         EFile::AccessMode access,
                         unsigned int)
{
    ENgcFile* pFile = new ENgcFile;
    pFile->m_readBufferOffset = 0;
    pFile->m_dirty = true;
    pFile->m_fileOffset = 0;

    if (!DVDOpen(fileName, &pFile->m_file))
    {
        delete pFile;
        return NULL;
    }

    pFile->m_eAccess = access;
    pFile->m_eDevice = device;
    pFile->m_eIOMode = EFile::IOM_UNSPECIFIED;
    pFile->m_length = pFile->m_file.length;
    pFile->SetName(fileName);
    return pFile;
}

void ENgcFile::Destroy()
{
    DVDClose(&m_file);
    delete this;
}

size_t ENgcFile::Read(void* pBuffer, size_t nSize)
{
    int bytesToRead = nSize;
    unsigned char* buffer = (unsigned char*)pBuffer;
    while (bytesToRead != 0)
    {
        int bytesRead = BufferReadRequest(buffer, bytesToRead);
        buffer += bytesRead;
        bytesToRead -= bytesRead;
    }
    return nSize;
}

int ENgcFile::BufferReadRequest(unsigned char* pBuffer, int requestSize)
{
    static unsigned int totalRead;
    if (m_dirty)
    {
        m_readBufferOffset = m_fileOffset & (E_NGC_OFFSET_ALIGNMENT - 1);
        int length = E_NGC_READBUFFER_SIZE;
        int fileReadOffset = m_fileOffset - m_readBufferOffset;
        int readSize = m_file.length - fileReadOffset;

        if ((unsigned int)readSize < E_NGC_READBUFFER_SIZE)
        {
            length = (readSize + (E_NGC_READ_ALIGNMENT - 1)) & ~(E_NGC_READ_ALIGNMENT - 1);
        }

        totalRead += length;
        DVDReadPrio(&m_file, m_readBuffer, length, fileReadOffset, kFileReadPriority);
        m_dirty = false;
    }

    if (requestSize > (int)(E_NGC_READBUFFER_SIZE - m_readBufferOffset))
    {
        m_dirty = true;
        requestSize = E_NGC_READBUFFER_SIZE - m_readBufferOffset;
    }

    memcpy(pBuffer, m_readBuffer + m_readBufferOffset, requestSize);
    m_readBufferOffset += requestSize;
    m_fileOffset += requestSize;
    return requestSize;
}

size_t ENgcFile::Write(const void*, size_t) { return 0; }

size_t ENgcFile::Seek(int offset, EFile::SeekType type)
{
    unsigned int oldOffset = m_fileOffset;
    if (type == EFile::ST_CURRENT)
    {
        m_fileOffset = oldOffset + offset;
    }
    else if (type == EFile::ST_SET)
    {
        m_fileOffset = offset;
    }
    else
    {
        m_fileOffset = m_file.length - offset;
    }
    m_readBufferOffset += m_fileOffset - oldOffset;

    if (m_readBufferOffset >= E_NGC_READBUFFER_SIZE)
    {
        m_dirty = true;
    }

    return m_fileOffset;
}

size_t ENgcFile::Tell() const { return m_fileOffset; }

bool ENgcFile::Flush() { return true; }

EFile::ErrorCode ENgcFile::GetLastError() const { return EFile::ER_NONE; }

void* ENgcFile::GetSystemHandle() const { return (void*)&m_file; }
