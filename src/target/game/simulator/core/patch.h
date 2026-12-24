#ifndef TARGET_GAME_SIMULATOR_CORE_PATCH_H
#define TARGET_GAME_SIMULATOR_CORE_PATCH_H

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/list.h>
#include <EASTL/map.h>
#include "common/base/core/e_array.h"
#include "target/game/simulator/utility/srand.h"

class ERSoundEvent;
class ERSoundTrackData;
struct SndEvtHitPatch;
union SndInstruction;
class cHitControlGroup;
class cHitMan;
class cHitTimer;
class cIGZSnd;
class cSampleChannel;
class cSamplePatch;
class cSoundCache;
class cTrack;
class TArrayERSoundEventAllocator;

typedef TArray<SndEvtHitPatch, TArrayERSoundEventAllocator> HitPatchList;

class TrackDataReader
{
public:
    TrackDataReader();
    ~TrackDataReader();

    TrackDataReader& operator=(TrackDataReader& r);
    TrackDataReader& operator=(ERSoundTrackData* pData);

    TrackDataReader& operator--();

    TrackDataReader& operator+=(int n);

    SndInstruction& ReadCommand();
    bool IsValid() const;
    void Trace() const;

private:
    ERSoundTrackData* m_trackData;
    unsigned int m_index;
};

enum ControlGroupID
{
    kGroupAll = -1,
    kGroupNone = 0,
    kGroupSfx = 1,
    kGroupMusic = 2,
    kGroupVox = 3
};

enum ArgsType
{
    kArgsNormal = 0,
    kArgsVolPan = 1,
    kArgsIdVolPan = 2,
    kArgsXYZ = 3
};

class cHitControlGroup
{
public:
    cHitControlGroup(int id);
    bool SetVolume(int lVolume);
    int Volume() const { return m_lVolume; }

protected:
    int m_lControlGroupId;
    int m_lVolume;
};

class cHitTimer
{
public:
    bool Init()
    {
        m_lElapsed = 0;
        m_bRunning = false;
        return true;
    }
    bool Shutdown()
    {
        Stop();
        return true;
    }
    bool Start()
    {
        m_bRunning = true;
        return Update();
    }
    bool Stop()
    {
        m_bRunning = false;
        return true;
    }
    bool Update()
    {
        if (m_bRunning)
        {
            m_lElapsed++;
        }
        return true;
    }
    unsigned int GetElapsedTime() const { return m_lElapsed; }
    unsigned int TimeNTicksFromNow(int n) const { return m_lElapsed + n; }

protected:
    bool m_bRunning;
    unsigned int m_lElapsed;
};

class cHitMan
{
public:
    static const int kMinSequenceGroup = -10;
    static const int kMaxSequenceGroup = 1024;

    typedef eastl::list<cTrack*, eastl::allocator> TrackList;
    typedef eastl::map<int, cHitControlGroup*, eastl::less<int>, eastl::allocator> ControlGroupMap;
    typedef eastl::map<cTrack*, int, eastl::less<cTrack*>, eastl::allocator> DuckMap;

public:
    bool RegisterSourceDataRequestHandler(bool (*pfn)(int, int, int*));
    bool GetSourceDataField(int a, int b, int* c);
    cHitControlGroup* ControlGroup(int lControlGroupId);
    cHitMan();
    bool Init();
    ~cHitMan();
    bool Shutdown();
    void UpdateActiveTrackVolumes();
    void SetSequenceGroupTrackId(int group, ERSoundEvent* pEvent);
    ERSoundEvent* SequenceGroupTrackId(int group);
    void TimerCallback();
    bool AddToUpdateList(cTrack* pTrack);
    bool RemoveFromUpdateList(const cTrack* pTrack);
    void DuckMapSetSndobPri(cTrack* pSndob, int lPri);
    int DuckMapMaxPri();
    void DuckMapRemoveAll();
    TrackList& ActiveTrackList() { return m_TrackUpdateList; }
    int NumActiveTracks() const { return m_TrackUpdateList.size(); }
    cHitTimer* Timer() { return &m_Timer; }
    unsigned int Random(int lMax, int lMin) const { return SRand(lMax - lMin) + lMin; }
    cSoundCache* GetSoundCache() { return m_pSoundCache; }

protected:
    TrackList m_TrackUpdateList;
    TrackList::iterator m_itUpdate;
    cHitTimer m_Timer;
    bool m_bCallbackEnabled;
    ControlGroupMap m_ControlGroupMap;
    bool (*m_pfnHandleSourceDataFieldRequest)(int, int, int*);
    DuckMap m_DuckMap;
    cSoundCache* m_pSoundCache;
    ERSoundEvent* m_alSequenceGroupTrackId[kMaxSequenceGroup - kMinSequenceGroup + 1];
};

class cSampleChannel
{
public:
    cSampleChannel(cSamplePatch* pPatch);
    ~cSampleChannel();
    bool SetVolume(int vol);
    bool Shutdown();
    bool SetChannelPatch(cSamplePatch* pPatch);
    bool SetPan(int lPanPos);
    cIGZSnd* GetPatchSnd();
    bool NoteOn();
    bool NoteOff();
    bool IsPlaying();
    bool Pause();
    bool Unpause();

protected:
    cSamplePatch* m_pPatch;
    cIGZSnd* m_pSnd;
};

class cSamplePatch
{
public:
    cSamplePatch(const SndEvtHitPatch* pPatch, float timeToPlayAt, bool isFootStep);
    ~cSamplePatch();
    bool NoteOn();
    bool NoteOff();
    void SetLooped(int isLooped);
    bool CreateSnd();
    bool FreeSnd();
    cSampleChannel* CreateChannel();
    cIGZSnd* TempGetSnd() { return m_pSnd; }

protected:
    cSampleChannel* m_pDefaultChannel;
    unsigned int m_sampleID;
    unsigned int m_musicID;
    int m_isLooped;

public:
    float m_timeToPlayAt;
    bool m_isFootStep;
    cIGZSnd* m_pSnd;
};

class cSoundCache
{
public:
    static const int kMaxTracks = 64;

public:
    cSoundCache();
    ~cSoundCache();
    void onTrackDelete(const cTrack* pTrack);
    void Shutdown();
    void CleanupIdleTracks();
    void UpdateDuckingPriorities();
    void KillAll();
    void PauseGroup(int group);
    void UnpauseGroup(int group);
    cTrack* GetTrackObject(ERSoundEvent* id, bool create);
    bool IsInMemory(const cTrack* pTrack) const;
    bool IsInMemory(const ERSoundEvent* pEvent) const;
    void printTrackList();

private:
    cTrack* m_vTracks[kMaxTracks];
    int m_iTrackHead;
};

class cTrack
{
public:
    enum TrackRegister
    {
        kTrackRegisterArgInstId = 1,
        kTrackRegisterArgVol = 2,
        kTrackRegisterArgPan = 3,
        kTrackRegisterArg4 = 4,
        kTrackRegisterV1 = 5,
        kTrackRegisterV2 = 6,
        kTrackRegisterV3 = 7,
        kTrackRegisterV4 = 8,
        kTrackRegisterVolume = 9,
        kTrackRegisterPan = 10,
        kTrackRegisterPatch = 11,
        kTrackRegisterFadeOn = 12,
        kTrackRegisterKillAfterFade = 13,
        kTrackRegisterFadeVar = 14,
        kTrackRegisterFadeDest = 15,
        kTrackRegisterFadeSpeed = 16,
        kTrackRegisterDuckPri = 17
    };

private:
    friend class cSoundCache;

public:
    virtual ~cTrack();
    void HandleTrackFlowError(char*);
    cTrack(ERSoundEvent* pEvent);
    bool OnStartPlaying();
    bool OnEndPlaying();
    ERSoundTrackData* StartPos();
    void HandleTimerCallback();
    bool PlayPause(int argInstId, int argVol, int argPan, float timeToPlayAt);
    bool Pause();
    bool Unpause();
    bool Stop();
    bool Kill();
    int RegisterVal(int lRegisterId);
    bool SetRegister(int lRegisterId, int lValue);
    int GetVHitList(int list);
    bool DoCommand();
    void SetCompareFlags(int a, int b);
    bool NoteOn();
    bool SetPatch(SndEvtHitPatch* pSndHitPatch, float timeToPlayAt);
    bool NoteOff();
    bool SetVolume(int lValue);
    bool SetPan(int lPanPos);
    int CalculateCurrentVolume();
    bool UpdateVolPan();
    unsigned char GetMinRange();
    unsigned char GetMaxRange();
    int GetControlGroup();
    int GetArgsType();
    bool SetInstanceId(int id)
    {
        m_lSource = id;
        return true;
    }
    bool IsPlaying() const { return m_bIsPlaying; }

    bool IsPaused() const { return m_lPauseRefs; }

private:
    ERSoundEvent* m_soundEvent;
    int m_lSource;
    bool m_bIsPaused;
    cSamplePatch* m_pCurrentPatch;
    HitPatchList* m_pCurrentList;
    unsigned int m_lTimeNextCommand;
    TrackDataReader m_tdrPlayPos;
    TrackDataReader m_tdrLoopPos;
    TrackDataReader m_tdrCurrentInstructionPos;
    bool m_bIsPlaying;
    int m_lPauseRefs;
    bool m_bCompareFlagEqual;
    bool m_bCompareFlagGreater;
    bool m_bCompareFlagLess;

public:
    bool m_isFootStep;

private:
    int m_lLastChooseValue;
    float m_timeToPlayAt;
    cSampleChannel* m_pChannel;
    int m_regs[8];
    int m_lVolume;
    int m_lPan;
    SndEvtHitPatch* m_lPatchId;
    int m_fadeOn;
    int m_killAfterFade;
    int m_fadeVar;
    int m_fadeDest;
    int m_fadeSpeed;

public:
    static bool s_superDuckEnabled;
    static unsigned char s_maxSfxDuckPri;
    static unsigned char s_maxVoxDuckPri;
    static unsigned char s_maxMusicDuckPri;
};

extern float g_musicMinVolume;
extern cHitMan* g_pHitMan;

#endif
