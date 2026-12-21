#ifndef TARGET_GAME_SIMULATOR_CORE_GZSNDSYS_H
#define TARGET_GAME_SIMULATOR_CORE_GZSNDSYS_H

#include <stddef.h>
#include "target/game/simulator/core/igzsndsys.h"
#include "common/base/e_standard_heap.h"

struct EVoice;
struct EVoiceDesc;
class cGZMusic;
class cGZSnd;
class cIGZSnd;

class cGZSnd : public cIGZSnd
{
public:
    virtual bool Init();
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool Play();
    virtual bool IsPlaying();
    virtual bool Stop();
    virtual bool Pause();
    virtual bool Unpause();
    virtual bool Load();
    virtual bool Unload();
    virtual int GetVolume();
    virtual bool SetVolume(int lNewVolume);
    virtual bool FadeVolume(int lStartingVolume, int lEndingVolume, unsigned int lMilliseconds);
    virtual int GetPan();
    virtual bool SetPan(int lNewPan);
    virtual int GetFrequency();
    virtual bool SetFrequency(int);
    virtual bool SetPosition(unsigned int);
    virtual ~cGZSnd();
    cGZSnd();
    void SyncPitchWithSimulate(EVoiceDesc& desc);
    bool setVolume(int lNewVolume);
    void reset();
    void getLRVolume(int volume, float& lVol, float& rVol);
    void* operator new(size_t size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }

    friend class cGZSndSys;

private:
    unsigned int m_uRefCount;
    bool m_bAddedRef;
    bool m_bWaitingToStart;
    bool m_bPlayRequested;
    bool m_bPauseRequested;
    unsigned int m_uResID;
    EVoice* m_voice;
    int m_volume;
    int m_pan;
    float m_lvol;
    float m_rvol;
    int m_iFadeTicks;
    int m_iVolumeLastSet;
    cGZSnd* m_pNext;
};

class cGZMusic : public cIGZSnd
{
public:
    virtual bool Init();
    virtual unsigned int AddRef();
    virtual unsigned int Release();
    virtual bool Play();
    virtual bool IsPlaying();
    virtual bool Stop();
    virtual bool Pause();
    virtual bool Unpause();
    virtual bool Load();
    virtual bool Unload();
    virtual int GetVolume();
    virtual bool SetVolume(int lNewVolume);
    virtual bool FadeVolume(int lStartingVolume, int lEndingVolume, unsigned int lMilliseconds);
    virtual int GetPan();
    virtual bool SetPan(int lNewPan);
    virtual int GetFrequency();
    virtual bool SetFrequency(int);
    virtual bool SetPosition(unsigned int);
    virtual ~cGZMusic();
    cGZMusic();
    bool setVolume(int lNewVolume);
    void reset();
    float getLRVolume();
    float getPanSetting();
    void* operator new(size_t size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }

    friend class cGZSndSys;

private:
    unsigned int m_uRefCount;
    bool m_bPlaying;
    bool m_loop;
    unsigned int m_uResID;
    int m_volume;
    int m_pan;
    float m_timeToPlayAt;
    int m_iFadeTicks;
    cGZMusic* m_pNext;
};

class cGZSndSys : public cIGZSndSys
{
public:
    virtual ~cGZSndSys();
    virtual bool Initialize();
    virtual void Update();
    virtual cIGZSnd* CreateSoundEffect(unsigned int sampleID, float timeToPlayAt, bool isFootStep);
    virtual cIGZSnd* CreateAudioStream(unsigned int audioStreamID, bool loop, float timeToPlayAt);
    cGZSndSys();
    void addToList(cGZSnd* pSnd);
    void removeFromList(const cGZSnd* pSnd);
    void addToList(cGZMusic* pMusic);
    void removeFromList(const cGZMusic* pMusic);
    static void FreeUnusedSounds();
    void killDeadSounds();
    void StartLoadingNextSound();
    void preloadMusic();
    void unloadMusic();

    cGZSnd* m_pSndList;
    cGZMusic* m_pMusicList;
    cGZMusic* m_pCurrentMusic;
    int m_iFadeTicks;
    bool m_bStopLoadLoopRequested;
    bool m_bMusicPaused;
    signed char m_simSpeed;

    static cGZSnd* g_soundThatIsLoading;
};
extern cIGZSndSys* g_pSndSys;

#endif
