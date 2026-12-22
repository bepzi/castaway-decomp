#include "common/engine/utility/e_memorycard.h"
#include <EABase/eabase.h>
#include <revolution/NAND.h>

#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "common/engine/utility/e_memorycard.h"

#include "common/engine/wii/e_wiimemorycard.h"
#include "common/engine/core/e_language.h"
#include "common/base/core/wcharutil.h"

static const int kNandBlockSize = 16384;
static const int kBannerBlocks = 4;

EMemoryCard* _pMemoryCard;
EWiiMemoryCard _wiiMemCard;
static EA_ALIGNED(NANDBanner, _nandBanner, 32);
static unsigned short _nandBannerComments[2][NAND_BANNER_TITLE_MAX];
static const char* BANNER_BIN_DUT_FILENAME = "/banner_DUT.bin";
static const char* BANNER_BIN_ENG_FILENAME = "/banner_ENG.bin";
static const char* BANNER_BIN_FRE_FILENAME = "/banner_FRE.bin";
static const char* BANNER_BIN_GER_FILENAME = "/banner_GER.bin";
static const char* BANNER_BIN_ITA_FILENAME = "/banner_ITA.bin";
static const char* BANNER_BIN_SPA_FILENAME = "/banner_SPA.bin";
static const char* BANNER_BIN_FILENAME = "banner.bin";
static size_t _nandBannerSize;

static inline bool NandIsBusy(long result) { return result == NAND_RESULT_ALLOC_FAILED || result == NAND_RESULT_BUSY; }

static inline EMC_OpStatus NandResultToStatus(long result)
{
    switch (result)
    {
        case NAND_RESULT_OK:
            return EMC_SUCCESS;
        case NAND_RESULT_ACCESS:
        case NAND_RESULT_EXISTS:
            return EMC_FAILURE;
        case NAND_RESULT_ALLOC_FAILED:
        case NAND_RESULT_BUSY:
            return EMC_OPPENDING;
        case NAND_RESULT_CORRUPT:
        case NAND_RESULT_ECC_CRIT:
            return EMC_CARDDEAD;
        case NAND_RESULT_INVALID:
            return EMC_FAILURE;
        case NAND_RESULT_MAXBLOCKS:
        case NAND_RESULT_MAXFD:
        case NAND_RESULT_MAXFILES:
            return EMC_NOSPACE;
        case NAND_RESULT_NOEXISTS:
            return EMC_NOFILE;
        case NAND_RESULT_OPENFD:
        case NAND_RESULT_AUTHENTICATION:
        case NAND_RESULT_UNKNOWN:
            return EMC_FAILURE;
        case NAND_RESULT_FATAL_ERROR:
            return EMC_NOCARD;
    }
    return EMC_SUCCESS;
}

static inline long NandCreateFile(const char* pFileName)
{
    long result;
    do
    {
        result = NANDCreate(pFileName, NAND_PERM_RUSR | NAND_PERM_WUSR, 0);
    } while (NandIsBusy(result));
    return result;
}

struct NandOperationScope
{
    EWiiMemoryCard* m_pCard;

    NandOperationScope(EWiiMemoryCard* pCard) : m_pCard(pCard) { m_pCard->m_nandOperationCount++; }
    ~NandOperationScope() { m_pCard->m_nandOperationCount--; }
};

class NandFile
{
public:
    ~NandFile()
    {
        if (m_valid)
        {
            do
            {
                m_lastResult = NANDClose(&m_info);
            } while (NandIsBusy(m_lastResult));
        }
    }
    void Open(const char* pFileName, unsigned char mode)
    {
        do
        {
            m_lastResult = NANDOpen(pFileName, &m_info, mode);
        } while (NandIsBusy(m_lastResult));
        m_valid = m_lastResult == NAND_RESULT_OK;
    }
    EMC_OpStatus Status() { return NandResultToStatus(m_lastResult); }
    long GetLastResult() const { return m_lastResult; }
    void Seek(unsigned int offset)
    {
        long result;
        do
        {
            result = NANDSeek(&m_info, offset, NAND_SEEK_BEG);
            m_lastResult = result = result >= 0 ? NAND_RESULT_OK : result;
        } while (NandIsBusy(result));
    }
    void Read(void* pData, unsigned int size)
    {
        do
        {
            long result = NANDRead(&m_info, pData, size);
            m_lastResult = result == (long)size ? NAND_RESULT_OK : result;
        } while (NandIsBusy(m_lastResult));
    }
    void Write(const void* pData, unsigned int size)
    {
        do
        {
            long result = NANDWrite(&m_info, pData, size);
            m_lastResult = result == size ? NAND_RESULT_OK : result;
        } while (NandIsBusy(m_lastResult));
    }

private:
    NANDFileInfo m_info;
    bool m_valid;
    int m_lastResult;
};

namespace
{
    void LoadNandBanner(int lang)
    {
        const char* filename = BANNER_BIN_ENG_FILENAME;
        DVDFileInfo file;

        if (lang == kLanguageFrench)
        {
            filename = BANNER_BIN_FRE_FILENAME;
        }
        else if (lang == kLanguageGerman)
        {
            filename = BANNER_BIN_GER_FILENAME;
        }
        else if (lang == kLanguageItalian)
        {
            filename = BANNER_BIN_ITA_FILENAME;
        }
        else if (lang == kLanguageSpanish)
        {
            filename = BANNER_BIN_SPA_FILENAME;
        }
        else if (lang == kLanguageDutch)
        {
            filename = BANNER_BIN_DUT_FILENAME;
        }

        bool ok = DVDOpen(filename, &file);
        if (!ok)
        {
#ifdef FORCE_WII_MATCH
            (void)0;
#endif
        }
        else
        {
            _nandBannerSize = file.length;

            long bytesRead = DVDReadPrio(&file, &_nandBanner, _nandBannerSize, 0, 2);

            DVDClose(&file);

            if (_nandBannerComments[0][0])
            {
                ewcsncpy(_nandBanner.comment[0], _nandBannerComments[0], NAND_BANNER_TITLE_MAX);
                ewcsncpy(_nandBanner.comment[1], _nandBannerComments[1], NAND_BANNER_TITLE_MAX);
            }
        }
    }
} // namespace

EWiiMemoryCard::EWiiMemoryCard() : m_nandOperationCount(0), m_language(kLanguageDefault) { _pMemoryCard = this; }

EWiiMemoryCard::~EWiiMemoryCard() {}

EMC_OpStatus EWiiMemoryCard::InitMemoryCard()
{
    m_nandOperationCount++;
    NANDInit();
    m_nandOperationCount--;
    return EMC_SUCCESS;
}

EMC_OpStatus EWiiMemoryCard::UnInitMemoryCard() { return EMC_SUCCESS; }

EMC_OpStatus EWiiMemoryCard::LoadDataChunkS(const char* pFileName,
                                            const MemoryDevicePort_t&,
                                            unsigned int size,
                                            unsigned int offset,
                                            void* pOutData)
{
    NandOperationScope scope(this);
    NandFile file;
    file.Open(pFileName, NAND_ACCESS_READ);
    EMC_OpStatus status = file.Status();
    if (status != EMC_SUCCESS)
        return status;

    if (offset)
    {
        file.Seek(offset);
        status = file.Status();
        if (status != EMC_SUCCESS)
            return status;
    }

    file.Read(pOutData, size);
    return file.Status();
}

EMC_OpStatus EWiiMemoryCard::LoadDataS(const char* name, const MemoryDevicePort_t& port, unsigned int size, void* buf)
{ return LoadDataChunkS(name, port, size, 0, buf); }

EMC_OpStatus EWiiMemoryCard::OpenForIO(const char*, const MemoryDevicePort_t& port)
{ return (EMC_OpStatus)(port.device == DEVICE_HDD); }

EMC_OpStatus EWiiMemoryCard::CloseForIO(const char*, const MemoryDevicePort_t& port)
{ return (EMC_OpStatus)(port.device == DEVICE_HDD); }

EMC_OpStatus EWiiMemoryCard::SaveDataChunkS(const char* pFileName,
                                            const MemoryDevicePort_t&,
                                            unsigned int size,
                                            unsigned int offset,
                                            const void* pInData)
{
    NandOperationScope scope(this);
    NandFile file;
    file.Open(pFileName, NAND_ACCESS_RW);
    EMC_OpStatus status = file.Status();
    if (status != EMC_SUCCESS)
        return status;

    if (offset)
    {
        file.Seek(offset);
        status = file.Status();
        if (status != EMC_SUCCESS)
            return status;
    }

    file.Write(pInData, size);
    return file.Status();
}

EMC_OpStatus EWiiMemoryCard::SaveDataS(const char* name,
                                       const MemoryDevicePort_t& port,
                                       unsigned int size,
                                       const void* buf)
{ return SaveDataChunkS(name, port, size, 0, buf); }

EMC_OpStatus EWiiMemoryCard::CreateFileS(const char* pFileName, const MemoryDevicePort_t&, unsigned int size)
{
    static char block[1024];
    NandOperationScope scope(this);
    int result = NandCreateFile(pFileName);
    if (result != NAND_RESULT_OK && result != NAND_RESULT_EXISTS)
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus status;
    {
        NandFile file;
        file.Open(pFileName, NAND_ACCESS_RW);
        status = NandResultToStatus(file.GetLastResult());
        if (status != EMC_SUCCESS)
            return status;

        while (size != 0)
        {
            size_t bytesToWrite = size;
            if (size > sizeof(block))
            {
                bytesToWrite = sizeof(block);
            }
            file.Write(block, bytesToWrite);
            status = NandResultToStatus(file.GetLastResult());
            if (status != EMC_SUCCESS)
                return status;
            size -= bytesToWrite;
        }
    }

    if (!_nandBannerSize)
    {
        LoadNandBanner(m_language);
    }

    if (_nandBannerSize)
    {
        result = NandCreateFile(BANNER_BIN_FILENAME);
        NandFile banner;
        banner.Open(BANNER_BIN_FILENAME, NAND_ACCESS_RW);
        status = NandResultToStatus(banner.GetLastResult());
        if (status != EMC_SUCCESS)
            return status;

        banner.Write(&_nandBanner, _nandBannerSize);
        status = NandResultToStatus(banner.GetLastResult());
    }
    return status;
}

EMC_OpStatus EWiiMemoryCard::DeleteDataS(const char* pFileName, const MemoryDevicePort_t&)
{
    m_nandOperationCount++;
    long result;
    do
    {
        result = NANDDelete(pFileName);
    } while (NandIsBusy(result));
    EMC_OpStatus status = NandResultToStatus(result);
    if (status != EMC_SUCCESS)
    {
        m_nandOperationCount--;
        return status;
    }

    pFileName = BANNER_BIN_FILENAME;
    do
    {
        result = NANDDelete(pFileName);
    } while (NandIsBusy(result));
    status = NandResultToStatus(result);
    m_nandOperationCount--;
    return status;
}

EMC_OpStatus EWiiMemoryCard::FormatCardS(MemoryDevice_t) { return EMC_SUCCESS; }

EMC_OpStatus EWiiMemoryCard::UnFormatCardS(MemoryDevice_t) { return EMC_SUCCESS; }

EMC_OpStatus EWiiMemoryCard::IsSpaceAvailable(MemoryDevice_t, unsigned int size, bool& available)
{
    m_nandOperationCount++;
    unsigned long answer = 0;
    unsigned long blocks = (size + kNandBlockSize - 1) / kNandBlockSize;

    int result;
    do
    {
        result = NANDCheck(blocks + kBannerBlocks, 2, &answer);
    } while (NandIsBusy(result));
    EMC_OpStatus status = NandResultToStatus(result);
    if (status != EMC_SUCCESS)
    {
        available = false;
        m_nandOperationCount--;
        return status;
    }

    available = !((answer & NAND_CHECK_TOO_MANY_APP_BLOCKS) == NAND_CHECK_TOO_MANY_APP_BLOCKS ||
                  (answer & NAND_CHECK_TOO_MANY_USER_BLOCKS) == NAND_CHECK_TOO_MANY_USER_BLOCKS);
    m_nandOperationCount--;
    return status;
}

EMC_OpStatus EWiiMemoryCard::IsEnoughFiles(MemoryDevice_t, unsigned int numFiles, bool& available)
{
    m_nandOperationCount++;
    unsigned long answer = 0;
    unsigned long inodes = numFiles + 1;

    int result;
    do
    {
        result = NANDCheck(kBannerBlocks + 1, inodes, &answer);
    } while (NandIsBusy(result));
    EMC_OpStatus status = NandResultToStatus(result);
    if (status != EMC_SUCCESS)
    {
        available = false;
        m_nandOperationCount--;
        return status;
    }

    available = !((answer & NAND_CHECK_TOO_MANY_APP_FILES) == NAND_CHECK_TOO_MANY_APP_FILES ||
                  (answer & NAND_CHECK_TOO_MANY_USER_FILES) == NAND_CHECK_TOO_MANY_USER_FILES);
    m_nandOperationCount--;
    return status;
}

EMC_OpStatus EWiiMemoryCard::IsSpaceAvailable(MemoryDevice_t, EMC_SaveType, bool& available)
{
    available = false;
    return EMC_SUCCESS;
}

bool EWiiMemoryCard::IsCardAvailable(MemoryDevice_t device) { return device == DEVICE_HDD; }

EMC_OpStatus EWiiMemoryCard::IsCardFormated(MemoryDevice_t device, bool& formatted)
{
    if (device == DEVICE_HDD)
    {
        formatted = true;
        return EMC_SUCCESS;
    }
    return EMC_FAILURE;
}

void EWiiMemoryCard::SetupSaveTypes(EMC_SaveType, unsigned int) {}

void EWiiMemoryCard::SetGameCode(const char*) {}

EMC_OpStatus EWiiMemoryCard::DoesFileExist(const char* pFileName, const MemoryDevicePort_t&, bool& bExists)
{
    bool exists = false;
    m_nandOperationCount++;
    unsigned char type = 0;
    if (NANDGetType(pFileName, &type) == NAND_RESULT_OK && type == 1)
    {
        exists = true;
    }
    bExists = exists;
    m_nandOperationCount--;
    return EMC_SUCCESS;
}

EMC_OpStatus EWiiMemoryCard::GetSectorSize(unsigned int, unsigned int& size)
{
    size = kNandBlockSize;
    return EMC_SUCCESS;
}

bool EWiiMemoryCard::ValidatePort(const MemoryDevicePort_t& port_)
{
    bool bValid = false;
    if (ValidateDevice(port_.device) &&
        ((port_.savenum >= SAVENUM_1 && port_.savenum < SAVENUM_MAX) || port_.savenum == SAVENUM_EXCLUSIVE))
    {
        bValid = true;
    }
    return bValid;
}

bool EWiiMemoryCard::ValidateDevice(MemoryDevice_t device) { return device == DEVICE_HDD; }

void EWiiMemoryCard::SetLanguage(int language) { m_language = language; }

void EWiiMemoryCard::SetComments(const unsigned short* title, const unsigned short* comment2)
{
    if (_nandBannerSize == 0)
    {
        ewcsncpy(_nandBannerComments[0], title, NAND_BANNER_TITLE_MAX);
        ewcsncpy(_nandBannerComments[1], comment2, NAND_BANNER_TITLE_MAX);
    }
    else
    {
        ewcsncpy(_nandBanner.comment[0], title, NAND_BANNER_TITLE_MAX);
        ewcsncpy(_nandBanner.comment[1], comment2, NAND_BANNER_TITLE_MAX);
    }
}
