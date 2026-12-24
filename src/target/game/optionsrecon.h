#ifndef TARGET_GAME_OPTIONSRECON_H
#define TARGET_GAME_OPTIONSRECON_H

#include "target/game/simulator/core/nghresfile_enums.h"

class MemoryDevicePort_t;
class ReconBuffer;

enum MusicGenre
{
    kMusicGenreNone = 0,
    kMusicGenrePop = 1,
    kMusicGenreReggae = 2,
    kMusicGenreSurf = 3,
    kMusicGenreWorld = 4,
    kMusicGenreBigBand = 5
};

class OptionsRecon
{
public:
    static const int kNumMusicGenres = 6;
    static const size_t kMaxSongsPerGenre = 16;
    static const int kMaxVolume = 10;
    static const int kMaxScreenAdjust = 25;

public:
    OptionsRecon();
    OptionsRecon(const OptionsRecon& src);
    void ResetToDefaults();
    void DoStream(ReconBuffer* r, int version);
    EMC_OpStatus WriteOut();
    EMC_OpStatus ReadIn(const MemoryDevicePort_t& port);
    void SetAllSongsEnabled(bool enabled);
    int GetMusicGenreIndex(unsigned int id) const;
    int GetMusicGenreSongCount(int genre) const;
    bool GetIsMusicGenreEnabled(int genreindex) const;
    bool SetIsSongEnabled(int genre, int song, bool enabled);
    bool GetIsSongEnabledByIndex(int genre, int song) const;
    bool GetIsSongEnabledByResourceID(int genre, unsigned int id) const;

    bool m_bFreeWill;
    bool m_bFreeWillClassic;
    bool m_bRumble;
    bool m_bAutoCenter;
    bool m_bFreeplayUnlocked;
    bool m_bFastForwardToggle;
    bool m_blCameraAutoDriftZoomOn;
    bool m_blCameraInvertRotation;
    signed char m_nSFXVolume;
    signed char m_nMusicVolume;
    signed char m_nHeadsetVolume;
    signed char m_nScreenAdjustX;
    signed char m_nScreenAdjustY;
    bool m_blCameraInvertRotationDC;
    signed char m_nVOXVolume;
    signed char m_nAmbientVolume;
    signed char m_nDelayInitiateFreeWill;
    bool m_bFreeWillPreserved;
    bool m_bFreeWillClassicPreserved;
    bool m_bRumblePreserved;
    bool m_bAutoCenterPreserved;
    bool m_bFastForwardTogglePreserved;
    bool m_blCameraAutoDriftZoomOnPreserved;
    bool m_blCameraInvertRotationPreserved;
    bool m_blCameraInvertRotationDCPreserved;
    signed char m_nSFXVolumePreserved;
    signed char m_nMusicVolumePreserved;
    signed char m_nHeadsetVolumePreserved;
    signed char m_nScreenAdjustXPreserved;
    signed char m_nScreenAdjustYPreserved;
    signed char m_nVOXVolumePreserved;
    signed char m_nAmbientVolumePreserved;
    signed char m_nDelayInitiateFreeWillPreserved;
    signed char m_nLanguageIndex;
    signed char m_nLastLot;
    bool m_bSeenNGHDialog;
#if defined(EA_PLATFORM_REVOLUTION)
    int m_nGbaId;
    bool m_bVisitingGba;
    bool m_bGbaUnlocked;
#endif
    unsigned int m_MusicEnabled[kNumMusicGenres];
    unsigned int m_MusicEnabledPreserved[kNumMusicGenres];
};

#endif
