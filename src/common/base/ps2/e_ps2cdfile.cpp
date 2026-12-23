#include "common/base/ps2/e_ps2cdfile.h"
#include "common/base/ps2/e_ps2filesystem.h"
#include "common/engine/ps2/ps2discfileman.h"

EPs2CdFile::~EPs2CdFile() {}

EFile* EPs2CdFile::Creator(EFile* pFile,
                           const char* fileName,
                           const char* mode,
                           EFile::DeviceType device,
                           EFile::AccessMode access,
                           unsigned int)
{
    bool bCreated = pFile == NULL;
    EPs2CdFile* pCdFile = (EPs2CdFile*)pFile;
    if (bCreated)
    {
        pCdFile = new EPs2CdFile;
    }

    if (pCdFile && !pCdFile->Open(fileName, mode, device, access))
    {
        if (bCreated)
        {
            delete pCdFile;
        }

        pCdFile = NULL;
    }

    return pCdFile;
}

void EPs2CdFile::Destroy()
{
    Close();
    delete this;
}

unsigned int EPs2CdFile::GetLSN() { return _discFileMan.GetLSN(m_handle); }

bool EPs2CdFile::Open(const char* fileName, const char* mode, EFile::DeviceType device, EFile::AccessMode access)
{
    bool bResult = false;
    TString<EPs2FileSystem::kMaxPathLength> path;
    EPs2FileSystem::MakePath(path, fileName, device);

    EFile::IOMode eMode;
    _eorFileSys.ParseMode(mode, eMode);
    m_handle = _discFileMan.Open(path);
    if (m_handle)
    {
        m_eDevice = device;
        m_eAccess = access;
        m_eIOMode = eMode;
        SetName(path);
        m_length = _discFileMan.GetFileInfo(m_handle, true).m_fileSize;
        bResult = true;
    }

    return bResult;
}

void EPs2CdFile::Close()
{
    _discFileMan.Close(m_handle);
    m_handle = 0;
    SetName("");
}

size_t EPs2CdFile::Read(void* pBuffer, size_t nSize)
{
    size_t bytesRead = 0;
    if (nSize)
    {
        bytesRead = _discFileMan.Read(m_handle, nSize, pBuffer, m_position);
        m_position += bytesRead;
    }

    return bytesRead;
}

size_t EPs2CdFile::Write(const void*, size_t) { return 0; }

size_t EPs2CdFile::Seek(int offset, EFile::SeekType type)
{
    switch (type)
    {
        case EFile::ST_SET:
            m_position = offset;
            break;
        case EFile::ST_END:
            m_position = m_length + offset;
            break;
        case EFile::ST_CURRENT:
            m_position += offset;
            break;
    }

    return m_position;
}

bool EPs2CdFile::Flush() { return false; }

size_t EPs2CdFile::Tell() const { return m_position; }

EFile::ErrorCode EPs2CdFile::GetLastError() const { return EFile::ER_NONE; }

void* EPs2CdFile::GetSystemHandle() const { return (void*)m_handle; }
