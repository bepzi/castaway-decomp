#include "common/engine/ps2/e_ps2memorycard.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/core/wcharutil.h"
#include "common/base/ps2/e_ps2filesystem.h"
#include "common/engine/manager/e_binaryman.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/resource/e_rbinary.h"
#include <errno.h>
#include <sifdev.h>

static const char* const kHDDDevice = "pfs1:";
static const int kGameCodeLength = 12;
static const int kMaxTitleLength = 32;
static const unsigned int kSaveFileAttributes = 0x8497;
static const unsigned int kSaveDirectoryAttributes = 0xC4AF;
static const int kSaveDirectoryMode = 0777;
static const unsigned int kSaveDirectoryFlag = 0x4000;
static const unsigned int kSaveFolderOwnerId = 0xFFFF;
static const unsigned int kDmaAlignment = 64;
static const int kMaxDirectoryResults = 2;
static const int kNumCardInfoRequests = 2;
static const int kMaxDirectoryEntries = 1024;

EMemoryCard* _pMemoryCard = NULL;
EPs2MemoryCard _ps2MemCard;

static inline sceMcTblGetDir* AlignEntries(char* pBuffer)
{ return (sceMcTblGetDir*)(((unsigned int)pBuffer + kDmaAlignment - 1) & ~(kDmaAlignment - 1)); }

static inline bool IsHDDReady() { return _eorFileSys.HDDInitialized() && _eorFileSys.HDDSaveInitialized(); }

static inline bool IsMemoryCard(MemoryDevice_t device)
{ return device == DEVICE_MEMCARD1 || device == DEVICE_MEMCARD2; }

EPs2MemoryCard::EPs2MemoryCard()
{
    _pMemoryCard = this;
    m_initialized = false;
    m_unknown3028 = 0;
    m_directoryName[0] = 0;

    int i;
    for (i = 0; i < kNumSaveTypes; i++)
    {
        m_saveTypes[i].m_size = 0;
        m_saveTypes[i].m_sizeKB = 0;
        m_saveTypes[i].m_type = (EMC_SaveType)i;
        memset(m_saveTypes[i].m_iconIds, 0, sizeof(m_saveTypes[i].m_iconIds) + sizeof(m_saveTypes[i].m_iconSizes));
        memset(&m_saveTypes[i].m_iconSys, 0, sizeof(m_saveTypes[i].m_iconSys));
        m_saveTypes[i].m_iconSys.OffsLF = kMaxTitleLength;
    }

    m_unknown3024 = -1;
    m_unknown3032 = 0;
    m_unknown3036 = 0;
    m_unknown3040 = 0;

    for (i = 0; i < kMaxOpenFiles; i++)
    {
        m_openFiles[i].m_path[0] = 0;
        m_openFiles[i].m_handle = -1;
        m_openFiles[i].m_port.Reset();
        m_openFiles[i].m_refCount = 0;
    }

    for (i = 0; i < kNumCardStates; i++)
    {
        m_cardStates[i] = kCardStateNone;
    }
}

EMC_OpStatus EPs2MemoryCard::IsSpaceAvailable(MemoryDevice_t device, unsigned int size, bool& available)
{ return EMC_SUCCESS; }

unsigned int EPs2MemoryCard::BytesToKB(unsigned int size) { return (size + 1023) >> 10; }

EPs2MemoryCard::~EPs2MemoryCard() {}

EMC_OpStatus EPs2MemoryCard::ResultToStatus(int result)
{
    if (result >= 0)
    {
        return EMC_SUCCESS;
    }

    switch (result)
    {
        case sceMcResSucceed:
            return EMC_SUCCESS;
        case sceMcResNoFormat:
            return EMC_NOTFORMATED;
        case sceMcResFullDevice:
            return EMC_NOSPACE;
        case sceMcResNoEntry:
            return EMC_NOFILE;
        case sceMcResDeniedPermit:
        case sceMcResUpLimitHandle:
        case sceMcResFailReplace:
            return EMC_FAILURE;
        case sceMcIniErrKernel:
            return EMC_FAILURE;
        case sceMcIniErrOldMcserv:
            return EMC_FAILURE;
        case sceMcIniErrOldMcman:
            return EMC_FAILURE;
        default:
            return EMC_NOCARD;
    }
}

EMC_OpStatus EPs2MemoryCard::InitMemoryCard()
{
    if (m_initialized)
    {
        return EMC_SUCCESS;
    }

    if (!_ps2Engine.LoadModule("mcman") || !_ps2Engine.LoadModule("mcserv"))
    {
        return EMC_FAILURE;
    }

    int result = sceMcInit();
    if (result < 0)
    {
        return ResultToStatus(result);
    }
    m_initialized = true;
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::UnInitMemoryCard()
{
    if (!m_initialized)
    {
        return EMC_SUCCESS;
    }

    if (_ps2Engine.UnloadModule("mcserv") && _ps2Engine.UnloadModule("mcman"))
    {
        m_initialized = false;
        m_unknown3024 = -1;
        m_unknown3028 = 0;
        sceMcEnd();
        return EMC_SUCCESS;
    }
    return EMC_FAILURE;
}

void EPs2MemoryCard::GetFilePath(char* pPath, const char* pFileName, const MemoryDevicePort_t& port)
{
    if (pFileName[0] == '/')
    {
        strcpy(pPath, pFileName);
    }
    else
    {
        GetSaveDirectory(pPath, port);
        strcat(pPath, "/");
        strcat(pPath, pFileName);
    }
}

void EPs2MemoryCard::GetSaveDirectory(char* pPath, const MemoryDevicePort_t& port)
{
    pPath[0] = 0;
    if (port.IsHDD())
    {
        char suffix[] = "-0";
        suffix[1] = '0' + port.savenum;
        strcpy(pPath, "/Your Saves");
        strcat(pPath, m_directoryName);
        strcat(pPath, suffix);
    }
    else
    {
        strcpy(pPath, m_directoryName);
    }
}

void EPs2MemoryCard::GetMainFilePath(char* pPath, const MemoryDevicePort_t& port)
{
    GetSaveDirectory(pPath, port);
    strcat(pPath, m_directoryName);
    if (port.IsHDD())
    {
        char suffix[] = "-0";
        suffix[1] = '0' + port.savenum;
        strcat(pPath, suffix);
    }
}

EPs2MemoryCard::OpenFile* EPs2MemoryCard::FindOpenFile(const char* pFileName, const MemoryDevicePort_t& port)
{
    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    OpenFile* pOpenFile = NULL;
    for (int i = 0; i < kMaxOpenFiles; i++)
    {
        if (m_openFiles[i].m_refCount > 0 && m_openFiles[i].m_port == port &&
            strncmp(m_openFiles[i].m_path, path, kMaxPathLength) == 0)
        {
            pOpenFile = &m_openFiles[i];
            break;
        }
    }
    return pOpenFile;
}

EMC_SaveType EPs2MemoryCard::FindSaveType(unsigned int size)
{
    for (int i = EMC_SAVETYPE_CONFIG; i < kNumSaveTypes; i++)
    {
        if (size == m_saveTypes[i].m_size)
        {
            return m_saveTypes[i].m_type;
        }
    }
    return EMC_SAVETYPE_NONE;
}

EMC_OpStatus EPs2MemoryCard::GetPortStatus(const MemoryDevicePort_t& port)
{
    EMC_OpStatus status = GetCardStatus(port.device);
    if (status == EMC_WRONGCARDTYPE)
    {
        status = GetCardStatus(port.device);
    }
    return status;
}

EMC_OpStatus EPs2MemoryCard::OpenForIO(const char* pFileName, const MemoryDevicePort_t& port)
{
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    int i;
    for (i = 0; i < kMaxOpenFiles; i++)
    {
        if (m_openFiles[i].m_port == port && strncmp(m_openFiles[i].m_path, path, kMaxPathLength) == 0)
        {
            m_openFiles[i].m_refCount++;
            return EMC_SUCCESS;
        }
    }

    WaitForCard();
    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    for (i = 0; i < kMaxOpenFiles; i++)
    {
        if (m_openFiles[i].m_refCount == 0)
        {
            break;
        }
    }
    if (i == kMaxOpenFiles)
    {
        return EMC_FAILURE;
    }

    int handle;
    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (!_eorFileSys.Create(pFile, path, "r+b", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            return EMC_FAILURE;
        }
        handle = (int)pFile;
        pFile->Flush();
    }
    else
    {
        int result = sceMcOpen(port.device, 0, path, SCE_RDWR);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }
        handle = result;
    }

    OpenFile* pOpenFile = &m_openFiles[i];
    strncpy(pOpenFile->m_path, path, kMaxPathLength);
    pOpenFile->m_handle = handle;
    pOpenFile->m_port.device = port.device;
    pOpenFile->m_port.savenum = port.savenum;
    pOpenFile->m_refCount = 1;
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::CloseForIO(const char* pFileName, const MemoryDevicePort_t& port)
{
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    OpenFile* pOpenFile = FindOpenFile(pFileName, port);
    if (!pOpenFile)
    {
        return EMC_FAILURE;
    }

    if (--pOpenFile->m_refCount <= 0)
    {
        int handle = pOpenFile->m_handle;
        WaitForCard();
        pOpenFile->m_refCount = 0;
        pOpenFile->m_path[0] = 0;
        pOpenFile->m_handle = -1;

        if (port.IsHDD())
        {
            if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
            {
                return EMC_NOCARD;
            }

            EFile* pFile = (EFile*)handle;
            pFile->Flush();
            _eorFileSys.Destroy(pFile);
        }
        else
        {
            int result = sceMcClose(handle);
            sceMcSync(0, NULL, &result);
            if (result < 0)
            {
                return ResultToStatus(result);
            }
        }
    }
    return EMC_SUCCESS;
}

unsigned char EPs2MemoryCard::GetFileRefCount(const char* pFileName, const MemoryDevicePort_t& port)
{
    if (!ValidatePort(port))
    {
        return 0;
    }
    if (!m_initialized)
    {
        return 0;
    }

    OpenFile* pOpenFile = FindOpenFile(pFileName, port);
    return pOpenFile ? pOpenFile->m_refCount : 0;
}

EMC_OpStatus EPs2MemoryCard::LoadDataChunkS(const char* pFileName,
                                            const MemoryDevicePort_t& port,
                                            unsigned int size,
                                            unsigned int offset,
                                            void* pOutData)
{
    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    OpenFile* pOpenFile = FindOpenFile(pFileName, port);
    if (!pOpenFile)
    {
        return EMC_FAILURE;
    }

    int handle = pOpenFile->m_handle;
    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile = (EFile*)handle;
        if (pFile->Seek(offset, EFile::ST_SET) != offset || pFile->Read(pOutData, size) != size)
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int seekResult = sceMcSeek(handle, offset, SCE_SEEK_SET);
        sceMcSync(0, NULL, &seekResult);
        if (seekResult < 0)
        {
            return ResultToStatus(seekResult);
        }

        int bytesRead = sceMcRead(handle, pOutData, size);
        sceMcSync(0, NULL, &bytesRead);
        if (bytesRead < 0)
        {
            return ResultToStatus(bytesRead);
        }
        if (bytesRead != size)
        {
            return EMC_FAILURE;
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::LoadDataS(const char* pFileName,
                                       const MemoryDevicePort_t& port,
                                       unsigned int size,
                                       void* pOutData)
{
    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (_eorFileSys.Create(pFile, path, "rb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, 0))
        {
            unsigned int bytesRead = pFile->Read(pOutData, size);
            pFile->Flush();
            _eorFileSys.Destroy(pFile);
            if (bytesRead == size)
            {
                return EMC_SUCCESS;
            }
        }
        return EMC_FAILURE;
    }

    int result = sceMcOpen(port.device, 0, path, SCE_RDONLY);
    sceMcSync(0, NULL, &result);
    int file = result;
    if (file < 0)
    {
        return ResultToStatus(file);
    }

    int bytesRead = sceMcRead(file, pOutData, size);
    sceMcSync(0, NULL, &bytesRead);
    int closeResult = sceMcClose(file);
    sceMcSync(0, NULL, &closeResult);
    if (bytesRead < 0)
    {
        return ResultToStatus(bytesRead);
    }
    if (closeResult < 0)
    {
        return ResultToStatus(closeResult);
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveDataS(const char* pFileName,
                                       const MemoryDevicePort_t& port,
                                       unsigned int size,
                                       const void* pInData)
{
    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    if (pFileName[0] != '/')
    {
        EMC_SaveType saveType = FindSaveType(size);
        if (!DoesSaveDirectoryExist(port, saveType, pFileName))
        {
            status = CreateSaveDirectory(saveType, port, pFileName);
            if (status != EMC_SUCCESS)
            {
                return status;
            }
        }
    }

    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (_eorFileSys.Create(pFile, path, "wb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            unsigned int bytesWritten = pFile->Write(pInData, size);
            pFile->Flush();
            _eorFileSys.Destroy(pFile);
            if (bytesWritten == size)
            {
                return EMC_SUCCESS;
            }
        }
        return EMC_FAILURE;
    }

    int result = sceMcOpen(port.device, 0, path, SCE_WRONLY | SCE_CREAT);
    sceMcSync(0, NULL, &result);
    int file = result;
    if (file < 0)
    {
        return ResultToStatus(file);
    }

    int bytesWritten = sceMcWrite(file, pInData, size);
    sceMcSync(0, NULL, &bytesWritten);
    int closeResult = sceMcClose(file);
    sceMcSync(0, NULL, &closeResult);
    if (bytesWritten < 0)
    {
        return ResultToStatus(bytesWritten);
    }
    if (closeResult < 0)
    {
        return ResultToStatus(closeResult);
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveDataChunkS(const char* pFileName,
                                            const MemoryDevicePort_t& port,
                                            unsigned int size,
                                            unsigned int offset,
                                            const void* pInData)
{
    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    OpenFile* pOpenFile = FindOpenFile(pFileName, port);
    if (!pOpenFile)
    {
        return EMC_FAILURE;
    }

    int handle = pOpenFile->m_handle;
    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile = (EFile*)handle;
        if (pFile->Seek(offset, EFile::ST_SET) != offset || pFile->Write(pInData, size) != size)
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int result = sceMcSeek(handle, offset, SCE_SEEK_SET);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }

        result = sceMcWrite(handle, pInData, size);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }
        if (result != size)
        {
            return EMC_FAILURE;
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::DeleteDataS(const char* pFileName, const MemoryDevicePort_t& port)
{
    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_FAILURE;
        }

        char hddPath[kMaxPathLength];
        strcpy(hddPath, kHDDDevice);
        strcat(hddPath, path);
        if (sceRemove(hddPath) < 0)
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int result = sceMcDelete(port.device, 0, path);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::CreateFileS(const char* pFileName, const MemoryDevicePort_t& port, unsigned int size)
{
    static const unsigned int kBufferSize = 64 * 1024;
    static const unsigned int kBufferAlignment = 64;

    WaitForCard();
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    if (pFileName[0] != '/')
    {
        EMC_SaveType saveType = FindSaveType(size);
        if (!DoesSaveDirectoryExist(port, saveType, pFileName))
        {
            status = CreateSaveDirectory(saveType, port, pFileName);
            if (status != EMC_SUCCESS)
            {
                return status;
            }
        }
    }

    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    EFile* pFile = NULL;
    int file = 0;
    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }
        if (!_eorFileSys.Create(pFile, path, "wb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int openResult = sceMcOpen(port.device, 0, path, SCE_WRONLY | SCE_CREAT);
        sceMcSync(0, NULL, &openResult);
        if (openResult < 0)
        {
            return ResultToStatus(openResult);
        }
        file = openResult;
    }

    int result;
    unsigned int bytesLeft = size;
    void* pBuffer = MainHeap()->MallocAlignedWrapper(kBufferSize, kBufferAlignment, 0, 0);
    memset(pBuffer, 0, kBufferSize);
    while (bytesLeft)
    {
        unsigned int bytesToWrite = bytesLeft > kBufferSize ? kBufferSize : bytesLeft;
        if (port.IsHDD())
        {
            result = pFile->Write(pBuffer, bytesToWrite);
        }
        else
        {
            result = sceMcWrite(file, pBuffer, bytesToWrite);
            sceMcSync(0, NULL, &result);
        }
        if (result < 0 || result != bytesToWrite)
        {
            break;
        }
        bytesLeft -= bytesToWrite;
    }
    MainHeap()->Free(pBuffer);

    if (port.IsHDD())
    {
        pFile->Flush();
        _eorFileSys.Destroy(pFile);
    }
    else
    {
        result = sceMcClose(file);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }
    }
    return bytesLeft == 0 ? EMC_SUCCESS : EMC_FAILURE;
}

EMC_OpStatus EPs2MemoryCard::FormatCardS(MemoryDevice_t device)
{
    WaitForCard();
    if (!ValidateDevice(device))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }
    if (device == DEVICE_HDD)
    {
        return EMC_SUCCESS;
    }
    else
    {
        int cardType;
        int format;
        int result = sceMcGetInfo(device, 0, &cardType, NULL, &format);
        sceMcSync(0, NULL, &result);
        if (cardType == sceMcTypePS2)
        {
            if (format)
            {
                return EMC_SUCCESS;
            }

            result = sceMcFormat(device, 0);
            sceMcSync(0, NULL, &result);
            if (result >= 0)
            {
                return EMC_SUCCESS;
            }
            return EMC_FAILURE;
        }
        else if (cardType == sceMcTypeNoCard)
        {
            return EMC_NOCARD;
        }
        else
        {
            return EMC_WRONGCARDTYPE;
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::UnFormatCardS(MemoryDevice_t device)
{
    WaitForCard();
    if (!ValidateDevice(device))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }
    if (device == DEVICE_HDD)
    {
        return EMC_SUCCESS;
    }
    else
    {
        int cardType;
        int format;
        int result = sceMcGetInfo(device, 0, &cardType, NULL, &format);
        sceMcSync(0, NULL, &result);
        if (cardType == sceMcTypePS2)
        {
            if (!format)
            {
                return EMC_SUCCESS;
            }

            result = sceMcUnformat(device, 0);
            sceMcSync(0, NULL, &result);
            if (result >= 0)
            {
                return EMC_SUCCESS;
            }
            return EMC_FAILURE;
        }
        else if (cardType == sceMcTypeNoCard)
        {
            return EMC_NOCARD;
        }
        else
        {
            return EMC_WRONGCARDTYPE;
        }
    }
    return EMC_SUCCESS;
}

static const char* s_pHDDSaveDirectory = "pfs1:/Your Saves";

EMC_OpStatus EPs2MemoryCard::IsSpaceAvailable(MemoryDevice_t device,
                                              unsigned int size,
                                              bool& available,
                                              unsigned int& status)
{
    status = 0;
    available = false;
    if (!ValidateDevice(device))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }
    if (size == 0)
    {
        available = true;
        return EMC_SUCCESS;
    }

    if (device == DEVICE_HDD)
    {
        bool bHasSpace = true;
        int directory = sceDopen(s_pHDDSaveDirectory);
        if (directory >= 0)
        {
            sceDclose(directory);
            int numFolders = GetNumSaveFolders(s_pHDDSaveDirectory);
            if (numFolders != -1)
            {
                if (numFolders + 1 >= kMaxDirectoryEntries - 1)
                {
                    status = kSpaceStatusNoFiles;
                    bHasSpace = false;
                }
            }
            else
            {
                status = kSpaceStatusNoSpace;
                bHasSpace = false;
            }
        }

        if (bHasSpace)
        {
            unsigned int zoneSize = sceDevctl(kHDDDevice, PDIOC_ZONESZ, NULL, 0, NULL, 0);
            unsigned int numFreeZones = sceDevctl(kHDDDevice, PDIOC_ZONEFREE, NULL, 0, NULL, 0);
            if (zoneSize * numFreeZones < size)
            {
                bHasSpace = false;
                status = kSpaceStatusNoSpace;
            }
        }
        available = bHasSpace;
        return EMC_SUCCESS;
    }

    int cardType = sceMcTypeNoCard;
    int freeKB = 0;
    int result = sceMcGetInfo(device, 0, &cardType, &freeKB, NULL);
    sceMcSync(0, NULL, &result);
    if (result < sceMcResChangedCard)
    {
        return ResultToStatus(result);
    }
    if (cardType != sceMcTypePS2)
    {
        return EMC_WRONGCARDTYPE;
    }
    if ((unsigned int)freeKB >= BytesToKB(size))
    {
        available = true;
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::PollCards(bool bWait)
{
    static unsigned char s_device = 0;
    static int s_cardType = 0;

    int function;
    int result;
    int status = sceMcSync(1, &function, &result);
    if (function != sceMcFuncNoCardInfo && status != sceMcExecIdle)
    {
        return EMC_FAILURE;
    }
    if (status == sceMcExecRun)
    {
        return EMC_SUCCESS;
    }

    if (status > 0)
    {
        if (status == sceMcExecFinish)
        {
            switch (s_cardType)
            {
                case sceMcTypePS1:
                default:
                    m_cardStates[s_device] = kCardStateWrongType;
                    break;
                case sceMcTypeNoCard:
                case sceMcTypePS2:
                    switch (result)
                    {
                        case sceMcResSucceed:
                            m_cardStates[s_device] = kCardStateReady;
                            break;
                        case sceMcResChangedCard:
                            m_cardStates[s_device] = kCardStateReady;
                            break;
                        case sceMcResNoFormat:
                            m_cardStates[s_device] = kCardStateReady;
                            break;
                        case sceMcResDeniedPermit:
                            m_cardStates[s_device] = kCardStateWrongType;
                            break;
                        default:
                            m_cardStates[s_device] = kCardStateNone;
                            break;
                    }
                    break;
            }
        }
    }

    if (!bWait)
    {
        s_device = 1 - s_device;
        sceMcGetInfo(s_device, 0, &s_cardType, NULL, NULL);
    }
    return EMC_SUCCESS;
}

bool EPs2MemoryCard::IsCardAvailable(MemoryDevice_t device)
{
    if (!m_initialized)
    {
        return false;
    }
    if (device == DEVICE_HDD)
    {
        return IsHDDReady();
    }
    if (IsMemoryCard(device))
    {
        WaitForCard();
        int cardType;
        int result;
        sceMcGetInfo(device, 0, &cardType, NULL, NULL);
        sceMcSync(0, NULL, &result);
        switch (cardType)
        {
            case sceMcTypePS1:
            default:
                m_cardStates[device] = kCardStateWrongType;
                return false;
            case sceMcTypeNoCard:
            case sceMcTypePS2:
                switch (result)
                {
                    case sceMcResSucceed:
                        m_cardStates[device] = kCardStateReady;
                        return true;
                    case sceMcResChangedCard:
                        m_cardStates[device] = kCardStateReady;
                        return true;
                    case sceMcResNoFormat:
                        m_cardStates[device] = kCardStateReady;
                        return true;
                    case sceMcResDeniedPermit:
                        m_cardStates[device] = kCardStateWrongType;
                        return false;
                    default:
                        m_cardStates[device] = kCardStateNone;
                        return false;
                }
        }
    }
    return false;
}

EMC_OpStatus EPs2MemoryCard::DoesFileExist(const char* pFileName, const MemoryDevicePort_t& port, bool& bExists)
{
    bExists = false;
    char path[kMaxPathLength];
    GetFilePath(path, pFileName, port);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }
        bExists = _eorFileSys.Access(path, "r", EFile::DT_HD1, EFile::AM_CHECK_ACCESS);
    }
    else
    {
        char entryBuffer[(kMaxDirectoryResults + 1) * sizeof(sceMcTblGetDir)];
        sceMcTblGetDir* pEntries = AlignEntries(entryBuffer);
        int result = sceMcGetDir(port.device, 0, path, 0, kMaxDirectoryResults, pEntries);
        sceMcSync(0, NULL, &result);
        if (result == 0 || result == sceMcResNoEntry)
        {
            bExists = false;
        }
        else if (result > 0)
        {
            bExists = true;
        }
        else
        {
            return ResultToStatus(result);
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::CreateSaveDirectory(EMC_SaveType saveType,
                                                 const MemoryDevicePort_t& port,
                                                 const char* pFileName)
{
    char path[kMaxPathLength];
    GetSaveDirectory(path, port);

    if (port.IsHDD())
    {
        char hddPath[2 * kMaxPathLength];
        Sprintf(hddPath, "%s%s", kHDDDevice, path);
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        int result = sceMkdir(hddPath, kSaveDirectoryMode);
        if (result < 0 && result != -EEXIST)
        {
            return EMC_FAILURE;
        }
        if (result != -EEXIST)
        {
            sce_stat stat;
            stat.st_attr = kSaveDirectoryAttributes;
            sceChstat(hddPath, &stat, SCE_CST_ATTR);
        }
        return EMC_SUCCESS;
    }

    int result = sceMcMkdir(port.device, 0, path);
    sceMcSync(0, NULL, &result);
    if (result != sceMcResSucceed && result != sceMcResNoEntry)
    {
        return ResultToStatus(result);
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveMainFile(EMC_SaveType saveType, const MemoryDevicePort_t& port, const char* pFileName)
{
    if (!DoesSaveDirectoryExist(port, saveType, pFileName))
    {
        EMC_OpStatus status = CreateSaveDirectory(saveType, port, pFileName);
        if (status != EMC_SUCCESS)
        {
            return status;
        }
    }

    char path[kMaxPathLength];
    GetMainFilePath(path, port);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (!_eorFileSys.Create(pFile, path, "wb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            return EMC_FAILURE;
        }
        int data = 1;
        data = pFile->Write(&data, sizeof(data));
        _eorFileSys.Destroy(pFile);
        if (data != sizeof(data))
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int result = sceMcOpen(port.device, 0, path, SCE_RDWR | SCE_CREAT);
        sceMcSync(0, NULL, &result);
        int file = result;
        if (file < 0)
        {
            return ResultToStatus(file);
        }

        int data = 1;
        result = sceMcWrite(file, &data, sizeof(data));
        sceMcSync(0, NULL, &result);
        int closeResult = sceMcClose(file);
        sceMcSync(0, NULL, &closeResult);
        if (result == 0)
        {
            return EMC_FAILURE;
        }
        if (result < 0)
        {
            return ResultToStatus(result);
        }
        if (closeResult < 0)
        {
            return ResultToStatus(closeResult);
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveIconSys(EMC_SaveType saveType, const MemoryDevicePort_t& port)
{
    if (!ValidatePort(port) || !m_initialized)
    {
        return EMC_FAILURE;
    }

    char path[kMaxPathLength];
    GetSaveDirectory(path, port);
    strcat(path, "/icon.sys");

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (!_eorFileSys.Create(pFile, path, "wb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            return EMC_FAILURE;
        }
        unsigned int bytesWritten = pFile->Write(&m_saveTypes[saveType].m_iconSys, sizeof(sceMcIconSys));
        pFile->Flush();
        _eorFileSys.Destroy(pFile);
        if (bytesWritten != sizeof(sceMcIconSys))
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int result = sceMcOpen(port.device, 0, path, SCE_RDWR | SCE_CREAT);
        sceMcSync(0, NULL, &result);
        int file = result;
        if (file < 0)
        {
            return ResultToStatus(file);
        }

        int bytesWritten = sceMcWrite(file, &m_saveTypes[saveType].m_iconSys, sizeof(sceMcIconSys));
        sceMcSync(0, NULL, &bytesWritten);
        result = sceMcClose(file);
        sceMcSync(0, NULL, &result);
        if (bytesWritten < 0)
        {
            return ResultToStatus(bytesWritten);
        }
        if (bytesWritten != sizeof(sceMcIconSys))
        {
            return EMC_FAILURE;
        }
        if (result < 0)
        {
            return ResultToStatus(result);
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveIcon(EMC_SaveType saveType, const MemoryDevicePort_t& port, unsigned int icon)
{
    char path[kMaxPathLength];
    GetSaveDirectory(path, port);
    strcat(path, "/");

    const char* pIconName = NULL;
    switch (icon)
    {
        case kIconView:
            pIconName = (const char*)m_saveTypes[saveType].m_iconSys.FnameView;
            break;
        case kIconCopy:
            pIconName = (const char*)m_saveTypes[saveType].m_iconSys.FnameCopy;
            break;
        case kIconDelete:
            pIconName = (const char*)m_saveTypes[saveType].m_iconSys.FnameDel;
            break;
    }
    strcat(path, pIconName);

    if (port.IsHDD())
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }

        EFile* pFile;
        if (!_eorFileSys.Create(pFile, path, "wb", EFile::DT_HD1, EFile::AM_UNSPECIFIED, kSaveFileAttributes))
        {
            return EMC_FAILURE;
        }
        ERBinary* pIcon = _binaryman.AddRef(m_saveTypes[saveType].m_iconIds[icon], NULL, 0);
        unsigned int size = pIcon->GetDataSize();
        unsigned int bytesWritten = pFile->Write(pIcon->GetData(), size);
        _binaryman.DelRef(pIcon, EResourceManager::ENABLE_CACHING);
        _eorFileSys.Destroy(pFile);
        if (bytesWritten != size)
        {
            return EMC_FAILURE;
        }
    }
    else
    {
        int result = sceMcOpen(port.device, 0, path, SCE_RDWR | SCE_CREAT);
        sceMcSync(0, NULL, &result);
        if (result < 0)
        {
            return ResultToStatus(result);
        }

        ERBinary* pIcon = _binaryman.AddRef(m_saveTypes[saveType].m_iconIds[icon], NULL, 0);
        int file = result;
        unsigned int size = pIcon->GetDataSize();
        result = sceMcWrite(file, pIcon->GetData(), size);
        sceMcSync(0, NULL, &result);
        _binaryman.DelRef(pIcon, EResourceManager::ENABLE_CACHING);
        int closeResult = sceMcClose(file);
        sceMcSync(0, NULL, &closeResult);
        if (result < 0)
        {
            return ResultToStatus(result);
        }
        if (result != size)
        {
            return EMC_FAILURE;
        }
        if (closeResult < 0)
        {
            return ResultToStatus(closeResult);
        }
    }
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::GetCardStatus(MemoryDevice_t device)
{
    if (device == DEVICE_HDD)
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }
        sceSync("pfs0:", 0);
        return EMC_SUCCESS;
    }
    else
    {
        int cardType;
        int format;
        int result = sceMcGetInfo(device, 0, &cardType, NULL, &format);
        sceMcSync(0, NULL, &result);
        if (cardType == sceMcTypePS2)
        {
            switch (result)
            {
                case sceMcResSucceed:
                case sceMcResChangedCard:
                    return format ? EMC_SUCCESS : EMC_NOTFORMATED;
                case sceMcResNoFormat:
                    return EMC_NOTFORMATED;
                default:
                    return EMC_FAILURE;
            }
        }
        else if (cardType == sceMcTypeNoCard)
        {
            return EMC_NOCARD;
        }
        else
        {
            return EMC_WRONGCARDTYPE;
        }
    }
    return EMC_SUCCESS;
}

bool EPs2MemoryCard::DoesSaveDirectoryExist(const MemoryDevicePort_t& port,
                                            EMC_SaveType saveType,
                                            const char* pFileName)
{
    char path[kMaxPathLength];
    GetSaveDirectory(path, port);

    if (port.IsHDD())
    {
        if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDSaveInitialized())
        {
            char hddPath[kMaxPathLength];
            strcpy(hddPath, kHDDDevice);
            strcat(hddPath, path);
            int directory = sceDopen(hddPath);
            if (directory < 0)
            {
                return false;
            }
            sceDclose(directory);
        }
        return true;
    }

    char entryBuffer[(kMaxDirectoryResults + 1) * sizeof(sceMcTblGetDir)];
    sceMcTblGetDir* pEntries = AlignEntries(entryBuffer);
    int result = sceMcGetDir(port.device, 0, path, 0, kMaxDirectoryResults, pEntries);
    sceMcSync(0, NULL, &result);
    return result > 0;
}

EMC_OpStatus EPs2MemoryCard::IsSpaceAvailable(MemoryDevice_t device, EMC_SaveType saveType, bool& available)
{
    available = false;
    unsigned int size = GetRequiredSize(saveType, true);
    return IsSpaceAvailable(device, size, available);
}

bool EPs2MemoryCard::IsPolledCardAvailable(const MemoryDevicePort_t& port)
{
    if (!ValidatePort(port))
    {
        return false;
    }
    if (!m_initialized)
    {
        return false;
    }
    if (port.IsHDD())
    {
        return IsHDDReady();
    }
    if (m_cardStates[port.device] == kCardStateNone || m_cardStates[port.device] == kCardStateWrongType)
    {
        return false;
    }
    return true;
}

EMC_OpStatus EPs2MemoryCard::IsCardFormated(MemoryDevice_t device, bool& formatted)
{
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }
    if (device == DEVICE_HDD)
    {
        if (!_eorFileSys.HDDInitialized() || !_eorFileSys.HDDSaveInitialized())
        {
            return EMC_NOCARD;
        }
        formatted = true;
        return EMC_SUCCESS;
    }
    if (IsMemoryCard(device))
    {
        int cardType;
        int format;
        int result;
        for (int i = 0; i < kNumCardInfoRequests; i++)
        {
            result = sceMcGetInfo(device, 0, &cardType, NULL, &format);
            sceMcSync(0, NULL, &result);
        }
        if (result >= sceMcResNoFormat)
        {
            if (cardType == sceMcTypePS2)
            {
                formatted = format == 1;
                return EMC_SUCCESS;
            }
            formatted = false;
            return EMC_WRONGCARDTYPE;
        }
        formatted = false;
        return EMC_NOCARD;
    }
    return EMC_FAILURE;
}

void EPs2MemoryCard::SetGameCode(const char* pGameCode)
{
    memcpy(&m_directoryName[1], pGameCode, kGameCodeLength + 1);
    m_directoryName[0] = '/';
}

void EPs2MemoryCard::SetupSaveTypes(EMC_SaveType saveType, unsigned int size)
{
    m_saveTypes[saveType].m_type = saveType;
    m_saveTypes[saveType].m_size = size;
    m_saveTypes[saveType].m_sizeKB = BytesToKB(size);
}

void EPs2MemoryCard::SetIconData(EMC_SaveType saveType,
                                 ERBinary* pIconSys,
                                 ERBinary* pView,
                                 ERBinary* pCopy,
                                 ERBinary* pDelete)
{
    m_saveTypes[saveType].m_iconIds[kIconView] = pView->GetResId();
    m_saveTypes[saveType].m_iconIds[kIconCopy] = pCopy->GetResId();
    m_saveTypes[saveType].m_iconIds[kIconDelete] = pDelete->GetResId();
    m_saveTypes[saveType].m_iconSizes[kIconView] = pView->GetDataSize();
    m_saveTypes[saveType].m_iconSizes[kIconCopy] = pCopy->GetDataSize();
    m_saveTypes[saveType].m_iconSizes[kIconDelete] = pDelete->GetDataSize();
    m_saveTypes[saveType].m_iconSys = *(sceMcIconSys*)pIconSys->GetData();
}

EMC_OpStatus EPs2MemoryCard::SetIconTitle(const MemoryDevicePort_t& port,
                                          EMC_SaveType saveType,
                                          const unsigned short* pTitle,
                                          int lineBreakPos)
{
    unsigned short* pTitleName = (unsigned short*)m_saveTypes[saveType].m_iconSys.TitleName;
    m_saveTypes[saveType].m_iconSys.OffsLF = lineBreakPos * sizeof(unsigned short);
    memset(pTitleName, 0, sizeof(m_saveTypes[saveType].m_iconSys.TitleName));
    ewcsncpy(pTitleName, pTitle, kMaxTitleLength);
    pTitleName[kMaxTitleLength] = 0;
    return EMC_SUCCESS;
}

EMC_OpStatus EPs2MemoryCard::SaveIconFiles(EMC_SaveType saveType, const MemoryDevicePort_t& port)
{
    EMC_OpStatus status = SaveIcon(saveType, port, kIconView);
    if (status == EMC_SUCCESS)
    {
        status = SaveIcon(saveType, port, kIconCopy);
    }
    if (status == EMC_SUCCESS)
    {
        status = SaveIcon(saveType, port, kIconDelete);
    }
    return status;
}

EMC_OpStatus EPs2MemoryCard::SaveIcons(const MemoryDevicePort_t& port, EMC_SaveType saveType, const char* pFileName)
{
    if (!ValidatePort(port))
    {
        return EMC_FAILURE;
    }
    if (!m_initialized)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status = GetPortStatus(port);
    if (status <= 0)
    {
        return status;
    }

    char directory[kMaxPathLength];
    char path[kMaxPathLength];
    bool bExists;
    strcpy(directory, m_directoryName);
    strcat(directory, "/");

    strcpy(path, directory);
    strcat(path, m_directoryName);
    if (DoesFileExist(path, port, bExists) == EMC_SUCCESS && bExists == true)
    {
        DeleteDataS(path, port);
    }

    strcpy(path, directory);
    strcat(path, "icon.sys");
    if (DoesFileExist(path, port, bExists) == EMC_SUCCESS && bExists == true)
    {
        DeleteDataS(path, port);
    }

    strcpy(path, directory);
    strcat(path, (const char*)m_saveTypes[saveType].m_iconSys.FnameView);
    if (DoesFileExist(path, port, bExists) == EMC_SUCCESS && bExists == true)
    {
        DeleteDataS(path, port);
    }

    strcpy(path, directory);
    strcat(path, (const char*)m_saveTypes[saveType].m_iconSys.FnameCopy);
    if (DoesFileExist(path, port, bExists) == EMC_SUCCESS && bExists == true)
    {
        DeleteDataS(path, port);
    }

    strcpy(path, directory);
    strcat(path, (const char*)m_saveTypes[saveType].m_iconSys.FnameDel);
    if (DoesFileExist(path, port, bExists) == EMC_SUCCESS && bExists == true)
    {
        DeleteDataS(path, port);
    }

    EMC_OpStatus mainStatus = SaveMainFile(saveType, port, pFileName);
    if (mainStatus != EMC_SUCCESS)
    {
        return mainStatus;
    }
    EMC_OpStatus iconStatus = SaveIconFiles(saveType, port);
    if (iconStatus != EMC_SUCCESS)
    {
        return iconStatus;
    }
    EMC_OpStatus iconSysStatus = SaveIconSys(saveType, port);
    if (iconSysStatus != EMC_SUCCESS)
    {
        return iconSysStatus;
    }
    return iconStatus;
}

int EPs2MemoryCard::GetNumSaveFolders(const char* pPath)
{
    static sce_dirent s_entry;

    int numFolders = 0;
    int result = sceDopen(pPath);
    if (result < 0)
    {
        return -1;
    }
    int directory = result;

    for (int i = 0; i < kMaxDirectoryEntries; i++)
    {
        result = sceDread(directory, &s_entry);
        if (result <= 0)
        {
            break;
        }

        if (strcmp(s_entry.d_name, ".") == 0 || strcmp(s_entry.d_name, "..") == 0)
        {
            continue;
        }
        if ((s_entry.d_stat.st_mode & SCE_STM_FMT) == SCE_STM_FDIR && !(s_entry.d_stat.st_attr & kSaveDirectoryFlag))
        {
            continue;
        }
        if (strchr(s_entry.d_name, ':') && (s_entry.d_stat.st_mode & SCE_STM_FMT) == SCE_STM_FREG)
        {
            continue;
        }
        if ((s_entry.d_stat.st_mode & SCE_STM_FMT) == SCE_STM_FLNK)
        {
            continue;
        }
        if (s_entry.d_stat.st_private[0] == kSaveFolderOwnerId && s_entry.d_stat.st_private[1] == kSaveFolderOwnerId)
        {
            numFolders++;
        }
    }

    int closeResult = sceDclose(directory);
    if (result >= 0)
    {
        result = closeResult;
    }
    return result < 0 ? -1 : numFolders;
}

bool EPs2MemoryCard::ValidateDevice(MemoryDevice_t device)
{ return device == DEVICE_HDD || IsMemoryCard(device) || device == DEVICE_CACHE; }

bool EPs2MemoryCard::ValidatePort(const MemoryDevicePort_t& port)
{
    return ValidateDevice(port.device) &&
           ((unsigned int)port.savenum < SAVENUM_MAX || port.savenum == SAVENUM_EXCLUSIVE);
}

unsigned int EPs2MemoryCard::GetRequiredSize(EMC_SaveType saveType, bool bWithIcons)
{
    unsigned int numFiles = 0;
    unsigned int iconsSize = 0;
    unsigned int numEntries = 2;
    unsigned int saveSize = m_saveTypes[saveType].m_sizeKB;
    if (bWithIcons)
    {
        iconsSize = GetIconsSize(saveType, numFiles);
        numEntries = numFiles + 2;
    }
    unsigned int directorySize = (numEntries + 1) / 2 + 2;
    return (directorySize + iconsSize + saveSize) * 1024;
}

unsigned int EPs2MemoryCard::GetIconsSize(EMC_SaveType saveType, unsigned int& numFiles)
{
    unsigned int size = BytesToKB(m_saveTypes[saveType].m_iconSizes[kIconView]);
    numFiles = 1;
    if (m_saveTypes[saveType].m_iconSizes[kIconView] != m_saveTypes[saveType].m_iconSizes[kIconCopy])
    {
        size += BytesToKB(m_saveTypes[saveType].m_iconSizes[kIconCopy]);
        numFiles = 2;
    }
    if (m_saveTypes[saveType].m_iconSizes[kIconView] != m_saveTypes[saveType].m_iconSizes[kIconDelete] &&
        m_saveTypes[saveType].m_iconSizes[kIconCopy] != m_saveTypes[saveType].m_iconSizes[kIconDelete])
    {
        size += BytesToKB(m_saveTypes[saveType].m_iconSizes[kIconDelete]);
        numFiles++;
    }
    numFiles++;
    return size + 1;
}

void EPs2MemoryCard::WaitForCard()
{
    int result;
    while (sceMcSync(0, NULL, &result) != sceMcExecIdle) {}
}

void EPs2MemoryCard::SetMemCardCopyProtection(const MemoryDevicePort_t& port)
{
    if (port.IsHDD())
    {
        return;
    }

    char path[kMaxPathLength];
    GetSaveDirectory(path, port);

    sceMcTblGetDir info;
    info.AttrFile = sceMcFileAttrReadable | sceMcFileAttrWriteable | sceMcFileAttrExecutable |
                    sceMcFileAttrDupProhibit | sceMcFileAttrSubdir;
    int result;
    sceMcSetFileInfo(port.device, 0, path, (const char*)&info, sceMcFileInfoAttr);
    sceMcSync(0, NULL, &result);
}
