#ifndef TARGET_GAME_SIMULATOR_CORE_BOXX_H
#define TARGET_GAME_SIMULATOR_CORE_BOXX_H

#include <EASTL/map.h>

#if defined(EA_PLATFORM_PS2)
static const float kFrontendMusicVolumeScale = 0.5f;
#else
static const float kFrontendMusicVolumeScale = 1.0f;
#endif

class AmbientScorePlayer;
class ERQuickdata;
class ERSoundEvent;
class EResource;
class ESimsCam;
class EVec3;
struct EVoice;
class cHitTimer;
class cTrack;

class cSoundModeManager
{
public:
    static const int kModeChangeFadeDelta = 60;
    static const int kLoadFadeDelta = 48;
    static const int kStateChangeFadeDelta = 32;

    cSoundModeManager();
    void Pause();
    void Unpause();
    void FadeOutMusic(unsigned int fadeMusicDelta);
    void FadeOutSFX(unsigned int fadeSFXDelta);
    void SetMode(int lMode);
    void UpdateMusicVolume();
    void UpdateSFXVolume();
    void UpdateLoadMusic();
    char* GetFrontEndMusicTrack(bool bCurrent);
    void StartFrontEndMusic(bool bCurrent);
    char* GetDemoMusicTrack(bool bCurrent);
    void NextDemoTrack();
    void StartMusicTrack(const char* trackName, float volumeScalar);
    void StartBuildBuyMusic();
    void StartCASMusic();
    void Update();
    int Mode() { return m_lMode; }
    bool IsFadingMusic() { return m_fadeOutMusic || m_fadeInMusic; }

protected:
    int m_lMode;
    bool m_fadeOutMusic;
    bool m_fadeInMusic;
    unsigned int m_fadeMusicDelta;
    bool m_fadeOutSFX;
    bool m_fadeInSFX;
    float m_musicFadeVol;
    unsigned int m_fadeSFXDelta;
    EVoice* m_loadSfxVoice;
    EResource* m_loadSfxRes;
    unsigned int m_loadSfxResId;
    int m_curFrontEndTrack;
    int m_curDemoTrack;
    int m_curCASTrack;
};

class cBoxX
{
public:
    enum EventType
    {
        kNoEvent = 0,
        kSndobPlay = 1,
        kSndobCancelNote = 19,
        kKillAll = 20,
        kPause = 21,
        kUnpause = 22,
        kKillInstance = 23,
        kTurnOnTv = 30,
        kEnableSound = 34,
        kSetMusicMode = 36,
        kSetOldFXVolume = 37,
        kSetMusicVolume = 38,
        kSetVOXVolume = 39,
        kGetSFXVolume = 40,
        kGetMusicVolume = 41,
        kGetVOXVolume = 42,
        kSetSFXVolume = 43,
        kSetAmbientVolume = 44,
        kGetAmbientVolume = 45,
        kViewChange = 46,
        kPauseAmbient = 47,
        kUnpauseAmbient = 48,
        kPauseSFX = 49,
        kUnpauseSFX = 50,
        kPauseMusic = 51,
        kUnpauseMusic = 52
    };

    virtual ~cBoxX();
    virtual void Update(unsigned int);
    cBoxX();
    bool Init();
    void LoadQdataTables();
    bool Shutdown();
    void UpdateGameMode();
    static bool GetSurroundVol(const AmbientScorePlayer* asp,
                               EVec3& sndPos,
                               float minRad,
                               float maxRad,
                               int& lVol,
                               int& rVol,
                               int& fVol,
                               int& bVol);
    static bool
    GetSurroundVol(EVec3& sndPos, float minRad, float maxRad, int& lVol, int& rVol, int& fVol, int& bVol, int objID);
    static bool CalculateSurroundVol(const EVec3& listenPos,
                                     const EVec3& eyeDir,
                                     const EVec3& sndPos,
                                     float minRad,
                                     float maxRad,
                                     int& lVol,
                                     int& rVol,
                                     int& fVol,
                                     int& bVol);
    static bool GetInstanceSurroundVol(int lInstId,
                                       unsigned char minRange,
                                       unsigned char maxRange,
                                       int& ilVol,
                                       int& irVol,
                                       int& ifVol,
                                       int& ibVol);
    static bool GetInstanceSurroundVol(int lInstId, cTrack* track, int& ilVol, int& irVol, int& ifVol, int& ibVol);
    static bool GetInstanceVolNoPan(int lInstId, cTrack* track, int& lrVol);
    static void ConvertSurroundToVolPan(int lVol, int rVol, int fVol, int bVol, int& vol, int& pan);
    bool MappedEvent(ERSoundEvent* pEvent, int lSourceId, float time_delay, bool isFootStep);
    bool Event(int lEventNum, int iArg1, int lSourceId, ERSoundEvent* sndEvent, float timeToPlay, bool isFootStep);
    void SetAmbientScore(int prevMode);
    void SetAmbientScoreVolume(int vol);
    int GetAmbientScoreVolume();

    typedef eastl::multimap<ERSoundEvent*, int, eastl::less<ERSoundEvent*>, eastl::allocator> InstanceMap;

    InstanceMap::iterator FindSndobInstancePair(ERSoundEvent* sndEvent, int lInstanceId);
    void AddToInstanceMap(ERSoundEvent* sndEvent, int lInstanceId);
    void UpdateAllSndobVolPan();
    void CheckForTooManySounds();
    void KillSource(int lSourceId);
    void UpdateSndobVolPan(ERSoundEvent* sndEvent);
    void UpdateSndobVolPan(const InstanceMap::iterator& itBegin, const InstanceMap::iterator& itEnd);
    bool GetSndobSurroundVols(ERSoundEvent* sndEvent, int& lVol, int& rVol, int& fVol, int& bVol);
    void Pause();
    void Unpause();
    void PauseSFX();
    void UnpauseSFX();
    void PauseAmbient();
    void UnpauseAmbient();
    void PauseMusic();
    void UnpauseMusic();
    static void GetListenerPosAndDir(const ESimsCam* cam, EVec3& listenPos, EVec3& listenDir);

    bool m_bSoundEnabled;
    cHitTimer* m_pSystemTimer;
    eastl::multimap<ERSoundEvent*, int, eastl::less<ERSoundEvent*>, eastl::allocator> m_InstanceIdFromSndobId;
    cSoundModeManager m_soundModeManager;
    AmbientScorePlayer* m_pAmbientScorePlayer;
    ERQuickdata* m_pObjectData;

private:
    int m_sfxPauseCount;
    int m_musicPauseCount;
    int m_ambientPauseCount;
};

bool BoxxGlobalGetSourceParamValue(int lSourceId, int lField, int* plValue);
extern float g_social_duck;
extern float g_cam_height;
extern float g_cam_dist;
extern bool g_bBoxXIsInitted;

#endif
