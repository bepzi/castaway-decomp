#include <EASTL/vector.h>

#include "common/base/ngc/e_ngcfilesystem.h"
#include "common/base/core/e_globalmanager.h"
#include <revolution/DVD.h>
#include "common/base/e_standard_macros.h"

ENgcFileSystem::ENgcFileSystem() {}

ENgcFileSystem::~ENgcFileSystem()
{
    if (!EGlobalManager::m_shutdownComplete)
    {
        EGlobalManager::Shutdown();
    }
}

bool ENgcFileSystem::Init(EFile::DeviceType eDefaultType)
{
    DVDInit();
    if (eDefaultType == EFile::DT_UNSPECIFIED)
    {
        eDefaultType = EFile::DT_DVD;
    }
    bool result = EFileSystem::Init(eDefaultType);
    if (result)
    {
        RegisterFileCreator(EFile::DT_UNSPECIFIED, EFile::IOM_UNSPECIFIED, EFile::AM_UNSPECIFIED, NULL,
                            ENgcFile::Creator);
    }
    RegisterFileCreator(EFile::DT_UNSPECIFIED, EFile::IOM_WRITE, EFile::AM_UNSPECIFIED, NULL, EWiicorderFile::Creator);
    RegisterFileCreator(EFile::DT_HOST, EFile::IOM_READ, EFile::AM_UNSPECIFIED, NULL, ENgcFile::Creator);
    InitResetFileList();
    return result;
}

_FILE* efopen(const char* fileName, const char* mode)
{
    EFile* pFile = NULL;
    _eorFileSys.Create(pFile, fileName, mode, EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
    return (_FILE*)pFile;
}

int efclose(_FILE* stream)
{
    EFile* pFile = (EFile*)stream;
    _eorFileSys.Destroy(pFile);
    return 0;
}

size_t efread(void* ptr, size_t size, size_t count, _FILE* stream) { return ((EFile*)stream)->Read(ptr, size * count); }

int efseek(_FILE* stream, long offset, int whence)
{
    static EFile::SeekType lutSeekType[] = { EFile::ST_SET, EFile::ST_CURRENT, EFile::ST_END };
    EFile* pFile = (EFile*)stream;
    pFile->Seek(offset, lutSeekType[whence]);
    return pFile->GetLastError();
}

long eftell(_FILE* stream) { return ((EFile*)stream)->Tell(); }

void ENgcFileSystem::InitResetFileList()
{
    if (!m_pFilesToCloseOnReset)
    {
        m_pFilesToCloseOnReset = new eastl::vector<EFile*>;
    }
    m_pFilesToCloseOnReset->clear();
}

void ENgcFileSystem::AddFileToResetList(EFile* pFile)
{
    if (m_pFilesToCloseOnReset)
    {
        if (eastl::find(m_pFilesToCloseOnReset->begin(), m_pFilesToCloseOnReset->end(), pFile) ==
            m_pFilesToCloseOnReset->end())
        {
            m_pFilesToCloseOnReset->push_back(pFile);
        }
    }
}

void ENgcFileSystem::DeleteFileFromResetList(EFile* pFile)
{
    if (m_pFilesToCloseOnReset)
    {
        eastl::vector<EFile*>::iterator it =
            eastl::find(m_pFilesToCloseOnReset->begin(), m_pFilesToCloseOnReset->end(), pFile);
        if (it != m_pFilesToCloseOnReset->end())
        {
            m_pFilesToCloseOnReset->erase(it);
        }
    }
}

void ENgcFileSystem::ShutdownResetList()
{
    if (m_pFilesToCloseOnReset)
    {
        for (eastl::vector<EFile*>::iterator iter = m_pFilesToCloseOnReset->begin();
             iter != m_pFilesToCloseOnReset->end(); ++iter)
        {
            EFile* pFile = *iter;
            Destroy(pFile);
        }
        m_pFilesToCloseOnReset->clear();
        SAFE_DELETE(m_pFilesToCloseOnReset);
    }
}

template void eastl::vector<EFile*>::DoInsertValue(EFile** position, EFile* const& value);
