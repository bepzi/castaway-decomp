#ifndef COMMON_BASE_CORE_E_FILESYSTEM_H
#define COMMON_BASE_CORE_E_FILESYSTEM_H

#include "common/base/core/e_file.h"
#include <stdio.h>
#include <string.h>
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_array.h"
#include "common/base/core/e_globalmanagerclient.h"

class EFile;
class TArrayDefaultAllocator;

enum HDDStatusFlags
{
    HDD_STAT_NO_SPACE_FOR_YOURSAVE_FILES = 0,
    HDD_STAT_NO_SPACE_FOR_YOURSAVE_DIR = 1,
    HDD_STAT_NO_SPACE_FOR_YOURSAVE_ZONES = 2,
    HDD_STAT_UNFORMATTED = 3,
    HDD_STAT_NO_DRIVER = 4,
    HDD_STAT_NO_DEVICE = 5,
    HDD_STAT_HDD_LOCKED = 6,
    HDD_STAT_IO_ERROR = 7,
    HDD_STAT_FILESYSTEM_CORRUPT = 8,
    HDD_STAT_NO_SPACE = 9,
    HDD_STAT_NO_FILES = 10,
    HDD_STAT_READY = 11
};
typedef EFile* (*EFileCreatorFn)(EFile*, const char*, const char*, EFile::DeviceType, EFile::AccessMode, unsigned int);

class EFileSystem : public EGlobalManagerClient
{
public:
    typedef EFile* (*CreatorFn)(EFile*, char*, char*, EFile::DeviceType, EFile::AccessMode, unsigned int);

    class FileCreator
    {
    public:
        FileCreator() { memset(this, 0, 4); }

        bool operator==(const FileCreator& o) const
        {
            return m_creatorCB == o.m_creatorCB && m_device == o.m_device && m_ioMode == o.m_ioMode &&
                   m_accMode == o.m_accMode && m_ext[0] == o.m_ext[0] && m_ext[1] == o.m_ext[1] &&
                   m_ext[2] == o.m_ext[2] && m_ext[3] == o.m_ext[3];
        }

        FileCreator(EFileCreatorFn pfnCreator,
                    EFile::DeviceType eDevice,
                    EFile::IOMode eMode,
                    EFile::AccessMode eAccess,
                    const char* pszExt);

        friend class EFileSystem;

        enum ScoreFlags
        {
            SCORE_EXT_MATCH = 1 << 0,
            SCORE_ACCESS_MATCH = 1 << 1,
            SCORE_IO_MODE_MATCH = 1 << 2,
            SCORE_DEVICE_MATCH = 1 << 3,
            SCORE_MISMATCH = 1 << 31
        };

        static int ScoreItem(int mine, int wanted, int matchScore)
        {
            int score;
            if (mine == wanted)
            {
                score = matchScore;
            }
            else if (mine == EFile::DT_UNSPECIFIED)
            {
                score = 0;
            }
            else
            {
                score = SCORE_MISMATCH;
            }
            return score;
        }

        int Score(EFile::DeviceType eDevice, EFile::IOMode eMode, EFile::AccessMode eAccess, const char* pszExt) const
        {
            int score = ScoreItem(m_device, eDevice, SCORE_DEVICE_MATCH);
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

    private:
        CreatorFn m_creatorCB;
        EFile::DeviceType m_device;
        EFile::IOMode m_ioMode;
        EFile::AccessMode m_accMode;
        char m_ext[4];
    };

    virtual ~EFileSystem();
    virtual void ManagedShutdown();
    virtual bool Access(const char* pszFileName,
                        const char* pszMode,
                        EFile::DeviceType eDevice,
                        EFile::AccessMode eAccess);
    virtual bool Create(EFile*& pFile,
                        const char* pszFileName,
                        const char* pszMode,
                        EFile::DeviceType eDevice,
                        EFile::AccessMode eAccess,
                        unsigned int uiFileAttr);
    virtual bool Init(EFile::DeviceType eDefaultType);
    virtual bool InitHDD(bool, const char*);
    virtual bool InitHDDFileSystem();
    virtual bool HDDIsUnformatted();
    virtual void InitResetFileList() {}
    virtual void AddFileToResetList(EFile*) {}
    virtual void DeleteFileFromResetList(EFile*) {}
    virtual void ShutdownResetList() {}
    EFileSystem();

    CreatorFn FindCreator(EFile::DeviceType eDevice,
                          EFile::IOMode eMode,
                          EFile::AccessMode eAccess,
                          const char* pszExt) const;
    void Destroy(EFile*& pFile);
    bool HDDInitialized();
    HDDStatusFlags GetHDDStatus();
    bool HDDTmpInitialized();
    bool HDDSaveInitialized();
    bool RegisterFileCreator(EFile::DeviceType eDevice,
                             EFile::IOMode eMode,
                             EFile::AccessMode eAccess,
                             const char* pszExt,
                             EFileCreatorFn pfnCreator);
    bool ParseMode(const char* pszMode, EFile::IOMode& eMode);

protected:
    TArray<EFileSystem::FileCreator, TArrayDefaultAllocator> m_creators;
    EFile::DeviceType m_eDefaultDeviceType;
    bool m_initialized;
    HDDStatusFlags m_hddStatus;
    HDDStatusFlags m_hddTmpStatus;
    HDDStatusFlags m_hddSaveStatus;
    eastl::vector<EFile*>* m_pFilesToCloseOnReset;
};

extern "C"
{
    FILE* efopen(const char* fileName, const char* mode);
    int efclose(FILE* stream);
    size_t efread(void* ptr, size_t size, size_t count, FILE* stream);
    int efseek(FILE* stream, long offset, int whence);
    long eftell(FILE* stream);
}

#endif
