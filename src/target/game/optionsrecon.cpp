#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/global.h"
#include "common/base/core/e_checksum.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/assets/soundevents.h"
#include "target/game/ui/targets/msstarget.h"

static const int kMaxLastLot = 10;
static const int kMaxDelayInitiateFreeWill = 10;

static const int kConfigVersionMusicEnabled = 10;
static const int kConfigVersionLastLot = 11;
static const int kConfigVersionDelayInitiateFreeWill = 12;
static const int kConfigVersionFreeWillClassic = 13;
static const int kConfigReconVersion = kConfigVersionFreeWillClassic;

static const int kConfigBufferAlignment = 32;

static const int kConfigBuildLetter = 'B';
static const int kConfigBuildMajor = 8;
static const int kConfigBuildMinor = 9;

struct EChecksummedConfigBuffer
{
    unsigned int Checksum;
    unsigned int Version;
    char Buffer[MemoryCardCache::s_configCacheSize - 2 * sizeof(unsigned int)];
};

OptionsRecon::OptionsRecon() { ResetToDefaults(); }

OptionsRecon::OptionsRecon(const OptionsRecon& src) { *this = src; }

void OptionsRecon::ResetToDefaults()
{
    int songindex;
    m_bFreeWill = true;
    m_bFreeWillClassic = true;
    m_bRumble = true;
    m_bAutoCenter = true;
    m_bFreeplayUnlocked = false;
    m_bFastForwardToggle = false;

    m_nSFXVolume = 9;
    m_nMusicVolume = 6;
    m_nVOXVolume = kMaxVolume;
    m_nAmbientVolume = 8;
    m_nHeadsetVolume = kMaxVolume;

    m_nScreenAdjustX = 0;
    m_nScreenAdjustY = 0;
    m_nLanguageIndex = -1;
    m_nLastLot = kMaxLastLot;
    m_bSeenNGHDialog = false;
    m_nDelayInitiateFreeWill = kMaxDelayInitiateFreeWill;
#if defined(EA_PLATFORM_REVOLUTION)
    m_nGbaId = 0;
    m_bVisitingGba = false;
    m_bGbaUnlocked = false;
#endif
    m_blCameraAutoDriftZoomOn = true;
    m_blCameraInvertRotation = false;
    m_blCameraInvertRotationDC = false;

    memset(m_MusicEnabled, 0, sizeof(m_MusicEnabled));
    for (int genreindex = 0; genreindex < kNumMusicGenres; genreindex++)
    {
        int songcount = GetMusicGenreSongCount(genreindex);
        for (songindex = 0; songindex < songcount; songindex++)
        {
            SetIsSongEnabled(genreindex, songindex, true);
        }
    }
}

void OptionsRecon::DoStream(ReconBuffer* r, int version)
{
    r->ReconBool(&m_bFreeWill);
    r->ReconBool(&m_bRumble);
    r->ReconBool(&m_bAutoCenter);
    r->ReconBool(&m_bFreeplayUnlocked);
    r->ReconBool(&m_bFastForwardToggle);

    r->Recon8(&m_nSFXVolume, 1);
    if (r->IsReading())
    {
        if (m_nSFXVolume < 0)
        {
            m_nSFXVolume = 0;
        }
        if (m_nSFXVolume > kMaxVolume)
        {
            m_nSFXVolume = kMaxVolume;
        }
    }

    r->Recon8(&m_nMusicVolume, 1);
    if (r->IsReading())
    {
        if (m_nMusicVolume < 0)
        {
            m_nMusicVolume = 0;
        }
        if (m_nMusicVolume > kMaxVolume)
        {
            m_nMusicVolume = kMaxVolume;
        }
    }

    r->Recon8(&m_nHeadsetVolume, 1);
    if (r->IsReading())
    {
        if (m_nHeadsetVolume < 0)
        {
            m_nHeadsetVolume = 0;
        }
        if (m_nHeadsetVolume > kMaxVolume)
        {
            m_nHeadsetVolume = kMaxVolume;
        }
    }

    r->Recon8(&m_nScreenAdjustX, 1);
    r->Recon8(&m_nScreenAdjustY, 1);

#if defined(EA_PLATFORM_REVOLUTION)
    if (r->IsReading())
    {
        signed char DummyNum;
        r->Recon8(&DummyNum, 1);
    }
    else
    {
        r->Recon8(&m_nLanguageIndex, 1);
    }

    r->Recon32(&m_nGbaId, 1);
    r->ReconBool(&m_bVisitingGba);
    r->ReconBool(&m_bGbaUnlocked);
#else
    r->Recon8(&m_nLanguageIndex, 1);
#endif

    r->ReconBool(&m_blCameraAutoDriftZoomOn);
    r->ReconBool(&m_blCameraInvertRotation);

    r->Recon8(&m_nVOXVolume, 1);
    if (r->IsReading())
    {
        if (m_nVOXVolume < 0)
        {
            m_nVOXVolume = 0;
        }
        if (m_nVOXVolume > kMaxVolume)
        {
            m_nVOXVolume = kMaxVolume;
        }
    }

    r->Recon8(&m_nAmbientVolume, 1);
    if (r->IsReading())
    {
        if (m_nAmbientVolume < 0)
        {
            m_nAmbientVolume = 0;
        }
        if (m_nAmbientVolume > kMaxVolume)
        {
            m_nAmbientVolume = kMaxVolume;
        }
    }

    r->ReconBool(&m_blCameraInvertRotationDC);

    if (version >= kConfigVersionMusicEnabled)
    {
        r->Recon32((int*)m_MusicEnabled, kNumMusicGenres);
    }

    if (version >= kConfigVersionLastLot)
    {
        r->Recon8(&m_nLastLot, 1);
        if (r->IsReading())
        {
            if (m_nLastLot < 1)
            {
                m_nLastLot = 1;
            }
            if (m_nLastLot > kMaxLastLot)
            {
                m_nLastLot = kMaxLastLot;
            }
        }

        r->ReconBool(&m_bSeenNGHDialog);
    }
    else
    {
        m_nLastLot = kMaxLastLot;
        m_bSeenNGHDialog = false;
    }

    if (version >= kConfigVersionDelayInitiateFreeWill)
    {
        r->Recon8(&m_nDelayInitiateFreeWill, 1);
        if (r->IsReading())
        {
            if (m_nDelayInitiateFreeWill < 1)
            {
                m_nDelayInitiateFreeWill = 1;
            }
            if (m_nDelayInitiateFreeWill > kMaxDelayInitiateFreeWill)
            {
                m_nDelayInitiateFreeWill = kMaxDelayInitiateFreeWill;
            }
        }
    }
    else
    {
        m_nDelayInitiateFreeWill = kMaxDelayInitiateFreeWill;
    }

    if (version >= kConfigVersionFreeWillClassic)
    {
        r->ReconBool(&m_bFreeWillClassic);
    }
}

EMC_OpStatus OptionsRecon::WriteOut()
{
    EMC_OpStatus ErrReturn;
    EChecksummedConfigBuffer* cb =
        (EChecksummedConfigBuffer*)ResourceHeap()->MallocAlignedWrapper(sizeof(*cb), kConfigBufferAlignment, 0, 0);

    memset(cb->Buffer, 0, sizeof(cb->Buffer));
    Memory::HandleNode* handle = ReconSaveObject<OptionsRecon>(this, 0, kConfigReconVersion);
    memcpy(cb->Buffer, Memory::HLock(handle), Memory::HGetSize(handle));
    Memory::HUnlock(handle);
    Memory::HFree(handle);

    cb->Checksum = EChecksum::Compute(cb->Buffer, sizeof(cb->Buffer));
    cb->Version = MemoryCardCache::GetCurrentBuildVerNum(kConfigBuildLetter, kConfigBuildMajor, kConfigBuildMinor, 0);

    ErrReturn = GetNghResFile()->GetMemoryCardCache()->PutConfig((const char*)cb, sizeof(*cb));
    _pCtrlMan->Flush();
    ResourceHeap()->Free(cb);

    return ErrReturn;
}

EMC_OpStatus OptionsRecon::ReadIn(const MemoryDevicePort_t& port)
{
    bool csumOk;
    EMC_OpStatus ErrReturn;
    EChecksummedConfigBuffer* cb =
        (EChecksummedConfigBuffer*)ResourceHeap()->MallocAlignedWrapper(sizeof(*cb), kConfigBufferAlignment, 0, 0);
    Memory::HandleNode handle;

    memset(cb->Buffer, 0, sizeof(cb->Buffer));
    do
    {
        ErrReturn = GetNghResFile()->GetMemoryCardCache()->GetConfig((char*)cb, sizeof(*cb), port);
        if (ErrReturn != EMC_SUCCESS)
        {
            break;
        }

        csumOk = cb->Checksum == EChecksum::Compute(cb->Buffer, sizeof(cb->Buffer));
        bool verOk = cb->Version == MemoryCardCache::GetCurrentBuildVerNum(kConfigBuildLetter, kConfigBuildMajor,
                                                                           kConfigBuildMinor, 0);
        if (csumOk && (verOk || _globals.Cheats.m_debugDontCheckSavegameVersion))
        {
            int version;
            handle.ptr = cb->Buffer;
            handle.owned = false;
            handle.allocSize = MemoryCardCache::s_configCacheSize;
            ReconLoadObject<OptionsRecon>(this, &handle, 0, &version);
        }
        else
        {
            ErrReturn = EMC_DATACORRUPTED;
        }
    } while (0);

    ResourceHeap()->Free(cb);
    _pCtrlMan->Flush();

    return ErrReturn;
}

void OptionsRecon::SetAllSongsEnabled(bool enabled)
{
    for (int genreindex = 0; genreindex < kNumMusicGenres; genreindex++)
    {
        int songcount = GetMusicGenreSongCount(genreindex);
        for (int songindex = 0; songindex < songcount; songindex++)
        {
            SetIsSongEnabled(genreindex, songindex, enabled);
        }
    }
}

int OptionsRecon::GetMusicGenreIndex(unsigned int id) const
{
    if (id == kSoundEvent_music_stereo_pop)
    {
        return kMusicGenrePop;
    }
    if (id == kSoundEvent_music_stereo_reggae)
    {
        return kMusicGenreReggae;
    }
    if (id == kSoundEvent_music_stereo_surf)
    {
        return kMusicGenreSurf;
    }
    if (id == kSoundEvent_music_stereo_world)
    {
        return kMusicGenreWorld;
    }
    if (id == kSoundEvent_music_stereo_bigband)
    {
        return kMusicGenreBigBand;
    }

    return kMusicGenreNone;
}

int OptionsRecon::GetMusicGenreSongCount(int genre) const
{
    switch (genre)
    {
        case kMusicGenreNone:
            return 0;
        case kMusicGenrePop:
            return 5;
        case kMusicGenreReggae:
            return 6;
        case kMusicGenreSurf:
            return 5;
        case kMusicGenreWorld:
            return 6;
        case kMusicGenreBigBand:
            return 4;
    }

    return 0;
}

bool OptionsRecon::GetIsMusicGenreEnabled(int genreindex) const
{
    int songcount = GetMusicGenreSongCount(genreindex);
    for (int songindex = 0; songindex < songcount; songindex++)
    {
        if (GetIsSongEnabledByIndex(genreindex, songindex))
        {
            return true;
        }
    }

    return false;
}

bool OptionsRecon::SetIsSongEnabled(int genre, int song, bool enabled)
{
    if (genre < 0)
    {
        return false;
    }
    if (genre >= kNumMusicGenres)
    {
        return false;
    }

    if (enabled)
    {
        m_MusicEnabled[genre] |= 1 << song;
    }
    else
    {
        m_MusicEnabled[genre] &= ~(1 << song);
    }

    return true;
}

bool OptionsRecon::GetIsSongEnabledByIndex(int genre, int song) const
{
    if (genre < 0)
    {
        return false;
    }
    if (genre >= kNumMusicGenres)
    {
        return false;
    }

    return (m_MusicEnabled[genre] & (1u << song)) != 0;
}

bool OptionsRecon::GetIsSongEnabledByResourceID(int genre, unsigned int id) const
{
    if (genre < 0)
    {
        return false;
    }
    if (genre >= kNumMusicGenres)
    {
        return false;
    }

    for (size_t songindex = 0; songindex < kMaxSongsPerGenre; songindex++)
    {
        if (gMSSMusicIDs[genre][songindex] == id)
        {
            return GetIsSongEnabledByIndex(genre, songindex);
        }
    }

    return false;
}
