#include "common/base/ps2/e_ps2filesystem.h"
#include "common/base/core/e_globalmanager.h"
#include "common/base/core/e_string.h"
#include "common/base/ps2/e_ps2cdfile.h"
#include "common/base/ps2/e_ps2file.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/core/e_app.h"
#include "common/engine/ps2/ps2discfileman.h"

static const int kMaxDiscFiles = 30;
static const int kMaxDiscRequests = 50;

static const char* s_pathFormats[EFile::_DT_COUNT] = { "pfs0:%s%s",     "pfs1:%s%s", "cdrom0:%s%s;1",
                                                       "cdrom0:%s%s;1", "mc00:%s%s", "mc10:%s%s" };

EPs2FileSystem::EPs2FileSystem() {}

EPs2FileSystem::~EPs2FileSystem() { ShutdownGlobalManager(); }

bool EPs2FileSystem::InitHDDFileSystem() { return false; }

void EPs2FileSystem::MakeHostPath(EFixedString& path, const char* fileName)
{
    Sprintf(path, "host0:p:%s%s", *fileName == '\\' || *fileName == '/' ? "" : "/", fileName);
    EString::BackToForwardSlashes(path);
}

void EPs2FileSystem::MakePath(EFixedString& path, const char* fileName, EFile::DeviceType device)
{
    const char* separator = "";
    if (*fileName != '\\' && *fileName != '/')
    {
        separator = "/";
    }

    TString<kMaxFileNameLength> name(fileName);
    if (!strstr(fileName, "/Your Saves"))
    {
        name.MakeUpper();
    }

    Sprintf(path, s_pathFormats[device], separator, (char*)name);

    if (device == EFile::DT_HD0 || device == EFile::DT_HD1)
    {
        EString::BackToForwardSlashes(path);
    }
    else
    {
        EString::ForwardToBackSlashes(path);
    }
}

bool EPs2FileSystem::Init(EFile::DeviceType eDefaultType)
{
    if (!_discFileMan.Init(kMaxDiscFiles, kMaxDiscRequests))
    {
        return false;
    }

    bool result = EFileSystem::Init(eDefaultType == EFile::DT_UNSPECIFIED ? EFile::DT_DVD : eDefaultType);
    if (result)
    {
        RegisterFileCreator(EFile::DT_UNSPECIFIED, EFile::IOM_UNSPECIFIED, EFile::AM_UNSPECIFIED, NULL,
                            EPs2CdFile::Creator);
        RegisterFileCreator(EFile::DT_UNSPECIFIED, EFile::IOM_WRITE, EFile::AM_UNSPECIFIED, NULL, EPs2File::Creator);
        RegisterFileCreator(EFile::DT_UNSPECIFIED, EFile::IOM_READ_WRITE, EFile::AM_UNSPECIFIED, NULL,
                            EPs2File::Creator);
    }

    return result;
}

bool EPs2FileSystem::HDDIsUnformatted() { return m_hddStatus == HDD_STAT_UNFORMATTED; }

FILE* efopen(const char* fileName, const char* mode)
{
    EFile* pFile = NULL;
    _eorFileSys.Create(pFile, fileName, mode, EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
    return (FILE*)pFile;
}

int efclose(FILE* stream)
{
    EFile* pFile = (EFile*)stream;
    _eorFileSys.Destroy(pFile);
    return 0;
}

size_t efread(void* ptr, size_t size, size_t count, FILE* stream) { return ((EFile*)stream)->Read(ptr, size * count); }

int efseek(FILE* stream, long offset, int whence)
{
    static EFile::SeekType lutSeekType[] = { EFile::ST_SET, EFile::ST_CURRENT, EFile::ST_END };

    EFile* pFile = (EFile*)stream;
    pFile->Seek(offset, lutSeekType[whence]);
    return pFile->GetLastError();
}

long eftell(FILE* stream) { return ((EFile*)stream)->Tell(); }

char* efgets(char* s, int n, FILE* stream)
{
    EFile* pFile = (EFile*)stream;
    char* p = s;
    char c;
    while (--n > 0 && pFile->Read(&c, 1) == 1)
    {
        *p++ = c;
        if (c == '\n')
        {
            break;
        }
    }

    *p = 0;
    return p == s ? NULL : s;
}
