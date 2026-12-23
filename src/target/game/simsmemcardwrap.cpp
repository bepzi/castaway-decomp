#include "target/game/simsmemcardwrap.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/simulator/core/nghresfile_enums.h"

#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/core/nghresfile_enums.h"
#include "optionsrecon.h"
#include "target/game/simulator/core/nghresfile.h"
#include "global.h"
#include "gamedata.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "hoodmanager.h"
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/wii/e_wiimemorycard.h"
#endif

static void CheckForFileDescriptorLeaks(const char* fileName, const MemoryDevicePort_t& port_)
{ _pMemoryCard->GetFileRefCount(fileName, port_); }

static EMC_OpStatus InvalidatePS2SavedGame(const MemoryDevicePort_t&) { return EMC_SUCCESS; }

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
    GetSpaceRequiredForSave();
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
{ return _pMemoryCard->DoesFileExist(NghResFile::s_saveFileName, port_, bResult); }

EMC_OpStatus SimsMemCardWrap::HasInvalidGame(const MemoryDevicePort_t& port_, bool& bResult)
{
    bool bIsValid = true;
    EMC_OpStatus ErrReturn = NghResFile::IsSaveGameValid(NghResFile::s_saveFileName, port_, bIsValid);
    bResult = !bIsValid;
    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::HasSpaceForSave(MemoryDevice_t device_, bool& bResult, unsigned int* status)
{
    if (status)
    {
        *status = 0;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    bool fileCheckResult = false;
    ((EWiiMemoryCard*)_pMemoryCard)->IsEnoughFiles(device_, 1, fileCheckResult);
#else
    bool fileCheckResult = true;
#endif
    if (!fileCheckResult && status)
    {
        *status |= kSpaceStatusNoFiles;
    }

    bool spaceCheckResult = false;
    EMC_OpStatus ops = _pMemoryCard->IsSpaceAvailable(device_, GetSpaceRequiredForSave(), spaceCheckResult);
    if (!spaceCheckResult && status)
    {
        *status |= kSpaceStatusNoSpace;
    }

    bool r = false;
    if (fileCheckResult && spaceCheckResult)
    {
        r = true;
    }
    bResult = r;
    return ops;
}

EMC_OpStatus SimsMemCardWrap::SaveConfigFile(const MemoryDevicePort_t& port_)
{
    EMC_OpStatus ErrReturn = _globals.m_pOptionsRecon->WriteOut();
    if (ErrReturn != EMC_SUCCESS)
    {
        InvalidatePS2SavedGame(port_);
    }
    return ErrReturn;
}

EMC_OpStatus SimsMemCardWrap::FormatCard(MemoryDevice_t device_) { return _pMemoryCard->FormatCardS(device_); }

EMC_OpStatus SimsMemCardWrap::DeleteFile(const MemoryDevicePort_t& port_)
{ return _pMemoryCard->DeleteDataS(NghResFile::s_saveFileName, port_); }

unsigned int SimsMemCardWrap::GetSpaceRequiredForSave() { return MemoryCardCache::GetTotalSaveGameSize(); }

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

    GetNeighborhood()->Save(GetNghResFile(), Globs::iSaveFileVersion);
    if ((_gd.IsAuthorMode() || bForcePristine_) && !HoodManager::ResetToPristine())
    {
        return EMC_FAILURE;
    }

    EMC_OpStatus ErrReturn = GetNghResFile()->SaveToMemoryCardCache();
    if (ErrReturn == EMC_SUCCESS)
    {
        ErrReturn = SaveConfigFile(port_);
        CheckForFileDescriptorLeaks(NghResFile::s_saveFileName, port_);
        if (bSaveToDevice)
        {
            ErrReturn = MemoryCardCache::SaveMemoryCardCacheToCard(port_);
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
