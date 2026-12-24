#include "target/game/simsmemcardwrap.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "common/engine/utility/e_memorycard_enums.h"
#include "optionsrecon.h"
#include "target/game/simulator/core/nghresfile.h"
#include "global.h"
#include "gamedata.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "hoodmanager.h"
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#if defined(EA_PLATFORM_PS2)
#include <libmc.h>
#include <sifdev.h>
#include "common/engine/manager/e_binaryman.h"
#include "common/engine/ps2/e_ps2memorycard.h"
#include "common/engine/resource/e_rbinary.h"
#include "target/game/assets/binaries.h"
#elif defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/wii/e_wiimemorycard.h"
#endif

#if defined(EA_PLATFORM_PS2)
#define ICON_FILE_NAME "icon.sys"
#define BLOCKS(size, blockSize) (((size) + (blockSize) - 1) / (blockSize))

static const unsigned int kClusterSize = 1024;
static const unsigned int kNumDirectoryClusters = 8;
static const unsigned int kNumHDDDirectoryZones = 12;
static const unsigned int kNumIconFiles = 3;
static const int kMaxSaveTitleLength = 32;

static unsigned int s_iconFilesSize = 0;
#endif

static void CheckForFileDescriptorLeaks(const char* fileName, const MemoryDevicePort_t& port_)
{ E_ASSERT(_pMemoryCard->GetFileRefCount(fileName, port_) == 0); }

#if defined(EA_PLATFORM_PS2)
static void SetSaveIconTitle(const MemoryDevicePort_t& port_)
{
    unsigned short title[kMaxSaveTitleLength + 1];
    ewcsncpy(title, GetEORGlobals()->GetMemCardString("ps2_browser_filename"), kMaxSaveTitleLength);
    title[kMaxSaveTitleLength] = 0;

    int lineBreakPos = ewcslen(title);
    bool bFoundLineBreak = false;
    for (int i = 0; i < kMaxSaveTitleLength; i++)
    {
        if (title[i] == '\r' && title[i + 1] == '\n')
        {
            if (!bFoundLineBreak)
            {
                lineBreakPos = i;
                bFoundLineBreak = true;
            }

            int j;
            for (j = i; j < kMaxSaveTitleLength - 2; j++)
            {
                title[j] = title[j + 2];
            }
            title[j + 1] = 0;
            title[j + 2] = 0;

            i--;
        }
    }

    unsigned short titleShiftJIS[kMaxSaveTitleLength + 1];
    memset(titleShiftJIS, 0, sizeof(titleShiftJIS));
    GetEORGlobals()->ConvertToShiftJIS(title, titleShiftJIS, sizeof(titleShiftJIS));
    _ps2MemCard.SetIconTitle(port_, EMC_SAVETYPE_SAVEGAME, titleShiftJIS, lineBreakPos);
}

static EMC_OpStatus InvalidatePS2SavedGame(const MemoryDevicePort_t& port_)
{
    EMC_OpStatus ErrReturn = _ps2MemCard.DeleteDataS(ICON_FILE_NAME, port_);
    if (ErrReturn == EMC_NOFILE)
    {
        ErrReturn = EMC_SUCCESS;
    }

    return ErrReturn;
}
#else
static EMC_OpStatus InvalidatePS2SavedGame(const MemoryDevicePort_t&) { return EMC_SUCCESS; }
#endif

static bool IsConfigFileValid(const MemoryDevicePort_t& port_, OptionsRecon& opts)
{
    EMC_OpStatus ErrReturn = opts.ReadIn(port_);
    return ErrReturn == EMC_SUCCESS;
}

void SimsMemCardWrap::Init()
{
#if defined(VERSION_NA)
    _pMemoryCard->SetGameCode("BASLUS-21664");
#elif defined(VERSION_EU)
    _pMemoryCard->SetGameCode("BESLES-54903");
#else
    _pMemoryCard->SetGameCode("BACUST-00000");
#endif

    _pMemoryCard->SetupSaveTypes(EMC_SAVETYPE_CONFIG, MemoryCardCache::s_configCacheSize);
    _pMemoryCard->SetupSaveTypes(EMC_SAVETYPE_SAVEGAME, MemoryCardCache::GetTotalSaveGameSize());

#if defined(EA_PLATFORM_PS2)
    ERBinary* pIconSys = _binaryman.AddRef(kBinary_icon_sys, NULL, 0);
    if (pIconSys)
    {
        const sceMcIconSys* pIconSysData = (const sceMcIconSys*)pIconSys->GetData();
        ERBinary* pView = (ERBinary*)_binaryman.EResourceManager::AddRef((const char*)pIconSysData->FnameView, NULL, 0);
        ERBinary* pCopy = (ERBinary*)_binaryman.EResourceManager::AddRef((const char*)pIconSysData->FnameCopy, NULL, 0);
        ERBinary* pDelete =
            (ERBinary*)_binaryman.EResourceManager::AddRef((const char*)pIconSysData->FnameDel, NULL, 0);
        if (pView && pCopy && pDelete)
        {
            s_iconFilesSize = (BLOCKS(pView->GetDataSize(), kClusterSize) + BLOCKS(pCopy->GetDataSize(), kClusterSize) +
                               BLOCKS(pDelete->GetDataSize(), kClusterSize) + kNumDirectoryClusters) *
                              kClusterSize;

            _ps2MemCard.SetIconData(EMC_SAVETYPE_SAVEGAME, pIconSys, pView, pCopy, pDelete);
            _ps2MemCard.SetIconData(EMC_SAVETYPE_CONFIG, pIconSys, pView, pCopy, pDelete);

            pView->DelRef();
            pCopy->DelRef();
            pDelete->DelRef();
        }

        pIconSys->DelRef();
    }
#endif

    E_ASSERT(GetSpaceRequiredForSave());
}

EMC_OpStatus SimsMemCardWrap::IsCardInSlot(MemoryDevice_t device_, bool& bResult)
{
    bResult = _pMemoryCard->IsCardAvailable(device_);
    return EMC_SUCCESS;
}

EMC_OpStatus SimsMemCardWrap::IsWrongDevice(MemoryDevice_t device_, bool& bResult)
{
    bResult = _pMemoryCard->IsWrongDevice(device_);
    return EMC_SUCCESS;
}

EMC_OpStatus SimsMemCardWrap::IsCardFormatted(MemoryDevice_t device_, bool& bResult)
{ return _pMemoryCard->IsCardFormated(device_, bResult); }

EMC_OpStatus SimsMemCardWrap::IsCardCorrupted(const MemoryDevicePort_t& port_, bool& bCorrupted)
{
    bool bTemp;
    bCorrupted = false;
    EMC_OpStatus ErrReturn = _pMemoryCard->IsCardFormated(port_.device, bTemp);
    if (ErrReturn == EMC_DATACORRUPTED)
    {
        bCorrupted = true;
    }
#if defined(EA_PLATFORM_PS2)
    else
    {
        bool bHasIcon = false;
        ErrReturn = _pMemoryCard->DoesFileExist(ICON_FILE_NAME, port_, bHasIcon);
        if (ErrReturn != EMC_SUCCESS)
        {
            bCorrupted = true;
        }
        else
        {
            bool bHasSavedGame = false;
            ErrReturn = _pMemoryCard->DoesFileExist(NghResFile::s_saveFileName, port_, bHasSavedGame);
            if (ErrReturn != EMC_SUCCESS)
            {
                bCorrupted = true;
            }
            else if (bHasIcon ^ bHasSavedGame)
            {
                bCorrupted = true;
            }
        }
    }
#endif

    return EMC_SUCCESS;
}

EMC_OpStatus SimsMemCardWrap::IsCardDamaged(const MemoryDevicePort_t& port_, bool& bResult)
{
    bool bTemp;
    EMC_OpStatus ErrReturn = _pMemoryCard->IsCardFormated(port_.device, bTemp);
    switch (ErrReturn)
    {
        case EMC_CARDDEAD:
            bResult = true;
            break;
        default:
            bResult = false;
            break;
    }

    return EMC_SUCCESS;
}

EMC_OpStatus SimsMemCardWrap::HasSavedGame(const MemoryDevicePort_t& port_, bool& bResult)
{
    EMC_OpStatus ErrReturn = _pMemoryCard->DoesFileExist(NghResFile::s_saveFileName, port_, bResult);
    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::HasInvalidGame(const MemoryDevicePort_t& port_, bool& bResult)
{
    EMC_OpStatus ErrReturn = EMC_SUCCESS;
    bool bIsValid = true;

#if defined(EA_PLATFORM_PS2)
    bool bHasIcon = false;
    ErrReturn = _pMemoryCard->DoesFileExist(ICON_FILE_NAME, port_, bHasIcon);
    if (ErrReturn != EMC_SUCCESS)
    {
        return ErrReturn;
    }

    if (!bHasIcon)
    {
        bResult = true;
        return ErrReturn;
    }
#endif

    ErrReturn = NghResFile::IsSaveGameValid(NghResFile::s_saveFileName, port_, bIsValid);
    bResult = !bIsValid;
    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::HasSpaceForSave(MemoryDevice_t device_, bool& bResult, unsigned int* status)
{
    EMC_OpStatus ops = EMC_SUCCESS;
    if (status)
    {
        *status = 0;
    }

#if defined(EA_PLATFORM_PS2)
    unsigned int spaceRequired = device_ == DEVICE_HDD ? GetHDDSpaceRequiredForSave() : GetSpaceRequiredForSave();

    unsigned int spaceStatus = 0;
    ops = ((EPs2MemoryCard*)_pMemoryCard)->IsSpaceAvailable(device_, spaceRequired, bResult, spaceStatus);
    if (status)
    {
        *status = spaceStatus;
    }
#elif defined(EA_PLATFORM_REVOLUTION)
    bool fileCheckResult = false;
    ((EWiiMemoryCard*)_pMemoryCard)->IsEnoughFiles(device_, 1, fileCheckResult);
    if (!fileCheckResult && status)
    {
        *status |= kSpaceStatusNoFiles;
    }

    bool spaceCheckResult = false;
    ops = _pMemoryCard->IsSpaceAvailable(device_, GetSpaceRequiredForSave(), spaceCheckResult);
    if (!spaceCheckResult && status)
    {
        *status |= kSpaceStatusNoSpace;
    }

    bResult = fileCheckResult && spaceCheckResult;
#else
    ops = _pMemoryCard->IsSpaceAvailable(device_, GetSpaceRequiredForSave(), bResult);
    if (!bResult && status)
    {
        *status = kSpaceStatusNoSpace;
    }
#endif

    return ops;
}

EMC_OpStatus SimsMemCardWrap::SaveConfigFile(const MemoryDevicePort_t& port_)
{
    EMC_OpStatus ErrReturn;
    do
    {
        ErrReturn = _globals.m_pOptionsRecon->WriteOut();
        if (ErrReturn != EMC_SUCCESS)
        {
            InvalidatePS2SavedGame(port_);
            break;
        }
    } while (0);

    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::FormatCard(MemoryDevice_t device_)
{
#if defined(EA_PLATFORM_PS2)
    _pEngine->SetResetAllowed(false);
#endif
    EMC_OpStatus status = _pMemoryCard->FormatCardS(device_);
#if defined(EA_PLATFORM_PS2)
    _pEngine->SetResetAllowed(true);
#endif
    return status;
}

EMC_OpStatus SimsMemCardWrap::DeleteFile(const MemoryDevicePort_t& port_)
{ return _pMemoryCard->DeleteDataS(NghResFile::s_saveFileName, port_); }

unsigned int SimsMemCardWrap::GetSpaceRequiredForSave()
{
#if defined(EA_PLATFORM_PS2)
    unsigned int numClusters = BLOCKS(MemoryCardCache::GetTotalSaveGameSize(), kClusterSize) + kNumDirectoryClusters;
    return numClusters * kClusterSize + s_iconFilesSize;
#else
    return MemoryCardCache::GetTotalSaveGameSize();
#endif
}

EMC_OpStatus SimsMemCardWrap::LoadGame(const MemoryDevicePort_t& port_)
{
    EMC_OpStatus ErrReturn = MemoryCardCache::LoadMemoryCardToCache(port_);
    if (ErrReturn == EMC_SUCCESS)
    {
        OptionsRecon tempOptions;
        if (IsConfigFileValid(port_, tempOptions))
        {
            ErrReturn = GetNghResFile()->LoadFromMemoryCardCache();
            if (ErrReturn == EMC_SUCCESS)
            {
                *_globals.m_pOptionsRecon = tempOptions;
            }
        }
        else
        {
            ErrReturn = EMC_DATACORRUPTED;
        }

        CheckForFileDescriptorLeaks(NghResFile::s_saveFileName, port_);
    }

    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::SaveGame(const MemoryDevicePort_t& port_, bool bForcePristine_)
{
    bool bSaveToDevice = false;
    if (port_.device != DEVICE_CACHE)
    {
        bSaveToDevice = true;
    }

    EMC_OpStatus ErrReturn = EMC_SUCCESS;

#if defined(EA_PLATFORM_PS2)
    if (bSaveToDevice && !port_.IsHDD())
    {
        ErrReturn = InvalidatePS2SavedGame(port_);
        if (ErrReturn != EMC_SUCCESS)
        {
            return ErrReturn;
        }
    }

    SetSaveIconTitle(port_);
#endif

    GetNeighborhood()->Save(GetNghResFile(), Globs::iSaveFileVersion);
    if ((_gd.IsAuthorMode() || bForcePristine_) && !HoodManager::ResetToPristine())
    {
        return EMC_FAILURE;
    }

    ErrReturn = GetNghResFile()->SaveToMemoryCardCache();
    if (ErrReturn == EMC_SUCCESS)
    {
        ErrReturn = SaveConfigFile(port_);
        CheckForFileDescriptorLeaks(NghResFile::s_saveFileName, port_);
        if (bSaveToDevice)
        {
            ErrReturn = MemoryCardCache::SaveMemoryCardCacheToCard(port_);
#if defined(EA_PLATFORM_PS2)
            if (ErrReturn == EMC_SUCCESS)
            {
                ErrReturn = _ps2MemCard.SaveIcons(port_, EMC_SAVETYPE_SAVEGAME, NghResFile::s_saveFileName);
            }
#endif
        }
    }

    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::LoadHouse(int houseNum_)
{
    EMC_OpStatus ErrReturn = EMC_FAILURE;
    switch (_pApp->GetGameState())
    {
        case GAME_STATE_SINGLE_PLAYER:
            if (!_gd.IsAuthorMode())
            {
                GetNghResFile()->FlushAllHouseContents();
            }

            ErrReturn = GetNghResFile()->LoadHouseContents(houseNum_, NULL, false);
            break;
        default:
            break;
    }

    _pEngine->SetResetAllowed(true);
    return ErrReturn;
}

#if defined(EA_PLATFORM_PS2)
unsigned int SimsMemCardWrap::GetHDDSpaceRequiredForSave()
{
    unsigned int zoneSize = sceDevctl("pfs1:", PDIOC_ZONESZ, NULL, 0, NULL, 0);
    unsigned int numZones = BLOCKS(MemoryCardCache::GetTotalSaveGameSize(), zoneSize);
    numZones += BLOCKS(MemoryCardCache::s_configCacheSize, zoneSize);
    numZones += BLOCKS(sizeof(sceMcIconSys), zoneSize);
    numZones += kNumIconFiles * BLOCKS(_binaryman.GetSize(kBinary_house_ico), zoneSize);
    return (numZones + kNumHDDDirectoryZones) * zoneSize;
}
#endif
