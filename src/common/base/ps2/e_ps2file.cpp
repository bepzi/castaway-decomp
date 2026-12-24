#include "common/base/ps2/e_ps2file.h"
#include "common/base/ps2/e_ps2filesystem.h"
#include "common/base/core/e_string.h"
#include <errno.h>
#include <sifdev.h>

static const int kOpenFlags[EFile::_IOM_COUNT] = { 0,
                                                   SCE_RDONLY,
                                                   SCE_WRONLY | SCE_CREAT | SCE_TRUNC,
                                                   SCE_RDWR | SCE_CREAT,
                                                   SCE_WRONLY | SCE_APPEND | SCE_CREAT,
                                                   SCE_RDWR | SCE_APPEND | SCE_CREAT,
                                                   SCE_WRONLY | SCE_APPEND | SCE_CREAT,
                                                   SCE_RDWR | SCE_APPEND | SCE_CREAT };

EPs2File::~EPs2File() {}

EFile* EPs2File::Creator(EFile* pFile,
                         const char* fileName,
                         const char* mode,
                         EFile::DeviceType device,
                         EFile::AccessMode access,
                         unsigned int fileAttr)
{
    bool bCreated = pFile == NULL;
    EPs2File* pPs2File = (EPs2File*)pFile;
    if (bCreated)
    {
        pPs2File = new EPs2File;
    }

    if (!pPs2File->Open(fileName, mode, device, access, fileAttr))
    {
        if (bCreated)
        {
            delete pPs2File;
        }

        pPs2File = NULL;
    }

    return pPs2File;
}

void EPs2File::Destroy()
{
    Close();
    delete this;
}

bool EPs2File::Open(const char* fileName,
                    const char* mode,
                    EFile::DeviceType device,
                    EFile::AccessMode access,
                    unsigned int fileAttr)
{
    static const int kPermissions = 0666;

    bool bResult = false;
    TString<EPs2FileSystem::kMaxPathLength> path;
    EPs2FileSystem::MakePath(path, fileName, device);

    EFile::IOMode eMode;
    _eorFileSys.ParseMode(mode, eMode);
    int flags = kOpenFlags[eMode & IOM_USER_MASK];
    if (eMode & IOM_DESTROY)
    {
        flags |= SCE_TRUNC;
    }

    int fd = sceOpen(path, flags, kPermissions);
    SetLastError(fd);
    m_length = sceLseek(fd, 0, SCE_SEEK_END);

    if (GetLastError() == ER_NONE)
    {
        TString<kMaxFileNameLength> name(fileName);
        name.MakeUpper();

        m_fd = fd;
        m_eDevice = device;
        m_eAccess = access;
        m_eIOMode = eMode;
        SetName(name);
        sceLseek(m_fd, 0, SCE_SEEK_SET);

        if (fileAttr)
        {
            sce_stat stat;
            stat.st_attr = fileAttr;
            sceChstat(path, &stat, SCE_CST_ATTR);
        }

        bResult = true;
    }

    return bResult;
}

void EPs2File::Close()
{
    int result = sceClose(m_fd);
    SetLastError(result);
}

size_t EPs2File::Read(void* pBuffer, size_t nSize)
{
    int bytesRead;
    do
    {
        bytesRead = sceRead(m_fd, pBuffer, nSize);
        SetLastError(bytesRead);
    } while (bytesRead < 0);

    return bytesRead < 0 ? 0 : bytesRead;
}

size_t EPs2File::Write(const void* pBuffer, size_t nSize)
{
    int bytesWritten = sceWrite(m_fd, pBuffer, nSize);
    SetLastError(bytesWritten);
    return bytesWritten < 0 ? 0 : bytesWritten;
}

size_t EPs2File::Seek(int offset, EFile::SeekType type)
{
    int where;
    switch (type)
    {
        case EFile::ST_END:
            where = SCE_SEEK_END;
            break;
        case EFile::ST_CURRENT:
            where = SCE_SEEK_CUR;
            break;
        case EFile::ST_SET:
        default:
            where = SCE_SEEK_SET;
            break;
    }

    int position = sceLseek(m_fd, offset, where);
    SetLastError(position);
    return position < 0 ? 0 : position;
}

size_t EPs2File::Tell() const
{
    int position = sceLseek(m_fd, 0, SCE_SEEK_CUR);
    SetLastError(position);
    return position < 0 ? 0 : position;
}

bool EPs2File::Flush()
{
    if (m_eDevice == EFile::DT_HD0)
    {
        return sceSync("pfs0:", 0) >= 0;
    }
    if (m_eDevice == EFile::DT_HD1)
    {
        return sceSync("pfs1:", 0) >= 0;
    }

    return false;
}

bool EPs2File::Allocate(unsigned int& size) { return sceIoctl2(m_fd, PIOCALLOC, &size, sizeof(size), NULL, 0) >= 0; }

void* EPs2File::GetSystemHandle() const { return (void*)m_fd; }

EFile::ErrorCode EPs2File::GetLastError() const
{
    switch (m_lastError)
    {
        case 0:
            return ER_NONE;
        case EBADF:
            return ER_INVALID_HANDLE;
        case EINVAL:
            return ER_INVALID_ARGUMENT;
        case EIO:
            return ER_IO_FAULT;
        case ENOMEM:
            return ER_OUTOFMEMORY;
        case EACCES:
            return ER_ACCESS_DENIED;
        case EEXIST:
            return ER_FILE_EXISTS;
        case ENOENT:
            return ER_FILE_NOT_FOUND;
        case ENODEV:
            return ER_DEVICE_NOT_FOUND;
        case EROFS:
            return ER_WRITE_PROTECT;
        case EMFILE:
            return ER_TOO_MANY_OPEN_FILES;
        case ENOSPC:
            return ER_DEVICE_FULL;
        default:
            return ER_UNKNOWN;
    }
}
