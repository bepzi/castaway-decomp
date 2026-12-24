#include "common/base/core/e_filesystem.h"
#include "common/base/core/e_globalmanagerclient.h"
#include "common/base/core/e_fixedstring.h"
#include <string.h>
#include "common/base/core/e_debug.h"

EFileSystem::EFileSystem() : EGlobalManagerClient(3)
{
    m_initialized = false;
    m_hddStatus = HDD_STAT_NO_DRIVER;
    m_hddTmpStatus = HDD_STAT_NO_DRIVER;
    m_hddSaveStatus = HDD_STAT_NO_DRIVER;
}

EFileSystem::~EFileSystem() { ShutdownGlobalManager(); }

void EFileSystem::ManagedShutdown() { m_creators.Deallocate(); }

#pragma auto_inline off
EFileSystem::FileCreator::FileCreator(EFileCreatorFn pfnCreator,
                                      EFile::DeviceType eDevice,
                                      EFile::IOMode eMode,
                                      EFile::AccessMode eAccess,
                                      const char* pszExt)
{
    m_creatorCB = (CreatorFn)pfnCreator;
    m_device = eDevice;
    m_ioMode = eMode;
    m_accMode = eAccess;

    m_ext[0] = 0;
    m_ext[1] = 0;
    m_ext[2] = 0;
    m_ext[3] = 0;
    if (pszExt)
    {
        if (*pszExt == '.')
        {
            pszExt++;
        }
        strncpy(m_ext, pszExt, sizeof(m_ext) - 1);
        m_ext[sizeof(m_ext) - 1] = 0;
    }
}
#pragma auto_inline reset

int EFileSystem::FileCreator::ScoreItem(int mine, int wanted, int matchScore)
{
    if (mine == wanted)
    {
        return matchScore;
    }
    else if (mine == EFile::DT_UNSPECIFIED)
    {
        return 0;
    }
    else
    {
        return SCORE_MISMATCH;
    }
}

int EFileSystem::FileCreator::Score(EFile::DeviceType eDevice,
                                    EFile::IOMode eMode,
                                    EFile::AccessMode eAccess,
                                    const char* pszExt) const
{
    int score = 0;
    score |= ScoreItem(m_device, eDevice, SCORE_DEVICE_MATCH);
    score |= ScoreItem(m_ioMode, eMode, SCORE_IO_MODE_MATCH);
    if (score < 0)
    {
        return score;
    }

    score |= ScoreItem(m_accMode, eAccess, SCORE_ACCESS_MATCH);
    score &= ~SCORE_MISMATCH;

    if (pszExt && *pszExt)
    {
        if (*pszExt == '.')
        {
            pszExt++;
        }
        if (m_ext[0] && strncmp(m_ext, pszExt, sizeof(m_ext) - 1) == 0)
        {
            score |= SCORE_EXT_MATCH;
        }
    }

    return score;
}

EFileSystem::CreatorFn EFileSystem::FindCreator(EFile::DeviceType eDevice,
                                                EFile::IOMode eMode,
                                                EFile::AccessMode eAccess,
                                                const char* pszExt) const
{
    int maxCreator = -1;
    int maxScore = -1;
    eMode = (EFile::IOMode)(eMode & EFile::IOM_USER_MASK);
    int numCreators = m_creators.GetSize();
    for (int curCreator = 0; curCreator < numCreators; curCreator++)
    {
        int curScore = m_creators[curCreator].Score(eDevice, eMode, eAccess, pszExt);
        if (curScore > maxScore)
        {
            maxScore = curScore;
            maxCreator = curCreator;
        }
    }

    if (maxCreator >= 0)
    {
        return m_creators[maxCreator].m_creatorCB;
    }

    EA_DEBUG_BREAK();
    return NULL;
}

static inline EFile::IOMode RemoveModeFlags(int mode, int flags) { return (EFile::IOMode)(mode & ~flags); }

bool EFileSystem::Access(const char* pszFileName,
                         const char* pszMode,
                         EFile::DeviceType eDevice,
                         EFile::AccessMode eAccess)
{
    bool bResult;
    CreatorFn pfnCreator;
    EFile::IOMode eMode;

    if (!m_initialized)
    {
        Init(EFile::DT_UNSPECIFIED);
    }

    bResult = false;
    if (ParseMode(pszMode, eMode))
    {
        EFile* pFile = NULL;
        if (eDevice == EFile::DT_UNSPECIFIED)
        {
            eDevice = m_eDefaultDeviceType;
        }

        eMode = RemoveModeFlags(eMode, EFile::IOM_APPEND);
        TString<kMaxFileNameLength> filename(pszFileName);
        pfnCreator = FindCreator(eDevice, eMode, EFile::AM_CHECK_ACCESS, filename.ExtractExtension());
        pFile = NULL;

        if (pfnCreator)
        {
            pFile = pfnCreator(NULL, (char*)pszFileName, (char*)pszMode, eDevice, EFile::AM_CHECK_ACCESS, 0);
            bResult = pFile != NULL;
            if (pFile)
            {
                Destroy(pFile);
            }
        }
    }

    return bResult;
}

bool EFileSystem::Create(EFile*& pFile,
                         const char* pszFileName,
                         const char* pszMode,
                         EFile::DeviceType eDevice,
                         EFile::AccessMode eAccess,
                         unsigned int uiFileAttr)
{
    CreatorFn pfnCreator;
    EFile::IOMode eMode;

    if (!m_initialized)
    {
        Init(EFile::DT_UNSPECIFIED);
    }

    bool bResult = false;
    if (ParseMode(pszMode, eMode))
    {
        if (eDevice == EFile::DT_UNSPECIFIED)
        {
            eDevice = m_eDefaultDeviceType;
        }

        eMode = RemoveModeFlags(eMode, EFile::IOM_APPEND);
        TString<kMaxFileNameLength> filename(pszFileName);
        pfnCreator = FindCreator(eDevice, eMode, eAccess, filename.ExtractExtension());
        pFile = NULL;
        // POTENTIAL RETAIL BUG: FindCreator can return NULL
        pFile = pfnCreator(NULL, (char*)pszFileName, (char*)pszMode, eDevice, eAccess, uiFileAttr);
        bResult = pFile != NULL;
    }

    return bResult;
}

void EFileSystem::Destroy(EFile*& pFile)
{
    pFile->Destroy();
    pFile = NULL;
}

bool EFileSystem::Init(EFile::DeviceType eDefaultType)
{
    if (!m_initialized)
    {
        if (!EGlobalManager::m_startupComplete)
        {
            EGlobalManager::Startup();
        }
        m_eDefaultDeviceType = eDefaultType;
        m_initialized = true;
        return true;
    }
    return false;
}

bool EFileSystem::InitHDDFileSystem() { return true; }

bool EFileSystem::InitHDD(bool, const char*) { return false; }

bool EFileSystem::HDDInitialized() { return m_hddStatus == HDD_STAT_READY; }

HDDStatusFlags EFileSystem::GetHDDStatus() { return m_hddStatus; }

bool EFileSystem::HDDTmpInitialized() { return m_hddTmpStatus == HDD_STAT_READY; }

bool EFileSystem::HDDSaveInitialized() { return m_hddSaveStatus == HDD_STAT_READY; }

bool EFileSystem::HDDIsUnformatted() { return false; }

bool EFileSystem::RegisterFileCreator(EFile::DeviceType eDevice,
                                      EFile::IOMode eMode,
                                      EFile::AccessMode eAccess,
                                      const char* pszExt,
                                      EFileCreatorFn pfnCreator)
{
    FileCreator creator(pfnCreator, eDevice, eMode, eAccess, pszExt);
    for (int cur = 0; cur < m_creators.GetSize(); cur++)
    {
        if (creator == m_creators[cur])
        {
            return true;
        }
    }
    m_creators.Add(creator);
    return true;
}

bool EFileSystem::ParseMode(const char* pszMode, EFile::IOMode& eMode)
{
    int mymode = EFile::IOM_MODE_NULL;
    if (strchr(pszMode, 'r'))
    {
        mymode |= EFile::IOM_READ;
    }
    if (strchr(pszMode, 'w'))
    {
        mymode |= EFile::IOM_WRITE | EFile::IOM_DESTROY;
    }
    if (strchr(pszMode, 'a'))
    {
        mymode |= EFile::IOM_WRITE_APPEND;
    }
    if (strchr(pszMode, '+'))
    {
        mymode |= EFile::IOM_READ_WRITE;
    }
    eMode = (EFile::IOMode)mymode;
    return true;
}
