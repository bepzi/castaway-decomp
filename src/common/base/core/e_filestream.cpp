#include "common/base/core/e_storage.h"
#include "common/base/core/e_platformfilesystem.h"

enum FSReadWriteMode
{
    FS_READ = 0,
    FS_WRITE = 1
};

class EFileStream : public EStream
{
public:
    EFileStream();
    EFileStream(EFile* pFile, FSReadWriteMode mode, bool bOwn);
    virtual ~EFileStream();
    virtual EFile* GetFile();
    virtual int GetPos() const;
    virtual int Read(void* p, int size);
    virtual int Write(const void* p, int n);
    void Open(EFile* pFile, FSReadWriteMode mode, bool bOwn);
    bool Open(const char* pszFileName, FSReadWriteMode mode);
    void Close();

protected:
    EFile* m_pEorFile;
    FSReadWriteMode m_mode;
    bool m_bOwn;
};

#if defined(EA_PLATFORM_REVOLUTION)
ENgcFileSystem _eorFileSys;
#elif defined(EA_PLATFORM_PS2)
EPs2FileSystem _eorFileSys;
#else
#error "_eorFileSys is not defined for this platform"
#endif

EFileStream::EFileStream() : m_pEorFile(NULL) {}

EFileStream::~EFileStream() { Close(); }

EFileStream::EFileStream(EFile* pFile, FSReadWriteMode mode, bool bOwn) { Open(pFile, mode, bOwn); }

void EFileStream::Open(EFile* pFile, FSReadWriteMode mode, bool bOwn)
{
    m_pEorFile = pFile;
    m_mode = mode;
    m_bOwn = bOwn;
}

void EFileStream::Close()
{
    if (m_bOwn && m_pEorFile)
    {
        _eorFileSys.Destroy(m_pEorFile);
    }
    m_pEorFile = NULL;
}

int EFileStream::Read(void* p, int size)
{
    int read;
    if (m_pEorFile)
    {
        if (p)
        {
            read = m_pEorFile->Read(p, size);
        }
        // POTENTIAL RETAIL BUG: Seek returns the position
        else if (m_pEorFile->Seek(size, EFile::ST_CURRENT))
        {
            read = 0;
        }
        else
        {
            read = size;
        }
    }
    else
    {
        read = 0;
    }

    return read;
}

int EFileStream::Write(const void* p, int n)
{
    if (!m_pEorFile)
    {
        return 0;
    }
    return m_pEorFile->Write(p, n);
}

bool EFileStream::Open(const char* pszFileName, FSReadWriteMode mode)
{
    Close();

    EFile* pFile = NULL;
    if (!_eorFileSys.Create(pFile, pszFileName, mode == FS_READ ? "rb" : "wb", EFile::DT_UNSPECIFIED,
                            EFile::AM_UNSPECIFIED, 0))
    {
        return false;
    }

    Open(pFile, mode, true);
    return true;
}

EFile* EFileStream::GetFile() { return m_pEorFile; }

int EFileStream::GetPos() const
{
    if (m_pEorFile)
    {
        return m_pEorFile->Tell();
    }
    return 0;
}
