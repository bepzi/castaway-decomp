#ifndef TARGET_GAME_SIMULATOR_CORE_GAMESOUND_H
#define TARGET_GAME_SIMULATOR_CORE_GAMESOUND_H

#include <EASTL/allocator.h>
#include <EASTL/list.h>

class cBoxX;
class cIGZSndSys;

namespace snd
{
    enum eMode
    {
        kNoMode = 0,
        kLive = 1,
        kFrontEnd = 2,
        kLoad = 3,
        kCAS = 4,
        kDiskOpen = 5,
        kBuildBuy = 6
    };
} // namespace snd

static const int kFullVolume = 1024;
static const int kCenterPan = 512;
static const int kPanRange = 1024;

struct SoundEventInfo
{
    SoundEventInfo()
    {
        m_objectID = 0;
        m_EventID = 0;
        m_time_call = 0.0f;
        m_delay_mod = 0;
        m_isFootstep = false;
    }

    int m_objectID;
    int m_EventID;
    float m_time_call;
    int m_delay_mod;
    bool m_isFootstep;
};

class cSoundPlayer
{
public:
    static const int kPreLoadTimeMS = 400;
    static const int kSilentSourceID = -2;

    bool IsPaused() { return m_SoundPaused; }
    cSoundPlayer();
    ~cSoundPlayer();
    void Initialize();
    void Shutdown();
    void KillSourceEvent(int sourceID);
    void KillAllEvent();
    void Update();
    void SetGameMode(snd::eMode mode);
    snd::eMode GetGameMode();
    void EnableSound(bool bEnable);
    void QuietAll();
    void PlayBySource(unsigned int eventID, short sourceID, int preLoadMod, bool isFootStep);
    void PlayBySource(const char* eventName, short sourceID, int preLoadMod, bool isFootStep);
    void PlayImmediate(const char* eventName, short sourceID);
    void PerhapsPlayFootstep(const char* eventName, short sourceID);
    void QuietBySourceID(int sourceID);
    void PauseSFX();
    void ResumeSFX();
    void PauseMusic();
    void ResumeMusic();
    void PauseSounds();
    void ResumeSounds();
    void NotifyViewChange();
    void TurnOnTv(int sourceID);
    int GetSFXVolume();
    int GetMusicVolume();
    void SetOldFXVolume(int lVolume);
    void SetMusicVolume(int vol);
    void SetSFXVolume(int vol);
    void SetVOXVolume(int vol);
    void SetAmbientVolume(int vol);

private:
    bool fInitialized;
    cIGZSndSys* fTheSystem;
    bool m_SoundOn;
    bool m_SoundPaused;
    eastl::list<SoundEventInfo, eastl::allocator>::iterator m_kill_index;
    bool m_kill;
    eastl::list<SoundEventInfo, eastl::allocator> m_event_list;
};

void DiscErrorCallback(bool bError);
extern cBoxX* g_pBoxX;

#endif
