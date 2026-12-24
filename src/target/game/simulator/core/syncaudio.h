#ifndef TARGET_GAME_SIMULATOR_CORE_SYNCAUDIO_H
#define TARGET_GAME_SIMULATOR_CORE_SYNCAUDIO_H

#include "target/game/simulator/core/object_enums.h"
#include "common/engine/utility/e_clock.h"
#include "common/base/core/e_mutex.h"
#include "common/base/e_standard_macros.h"

class EResource;
struct EVoice;
struct QueuedPlayCommand;

struct ChannelMap
{
    signed short objectID;
    signed short channel;
};

struct QueuedPlayCommand
{
    unsigned int resNumber;
    int channelNumber;
    float leftVolume;
    float rightVolume;
};

struct SampleStatus
{
    int sampleID;
    signed short refCount;
    bool loaded;
};

struct SyncSoundSample
{
    virtual ~SyncSoundSample() {}
    SyncSoundSample()
    {
        sampleID = 0;
        pResource = NULL;
    }

    unsigned int sampleID;
    EResource* pResource;
};

struct SyncSoundChannel
{
    virtual ~SyncSoundChannel() {}
    SyncSoundChannel()
    {
        pVoice = NULL;
        bind = false;
        leftVolume = 1.0f;
        rightVolume = 1.0f;
    }

    EVoice* pVoice;
    bool bind;
    float leftVolume;
    float rightVolume;
};

class SyncAudio
{
public:
    static const int kCommandQueueSize = 6;
    static const int kNumChannels = 12;

    enum SyncCommand
    {
        kSyncCommandReserveChannel = 0,
        kSyncCommandPreloadSample = 1,
        kSyncCommandIsSampleLoaded = 2,
        kSyncCommandPlaySample = 3,
        kSyncCommandUnloadSample = 4,
        kSyncCommandReleaseChannel = 5
    };

public:
    virtual ~SyncAudio();
    SyncAudio();
    int ReserveSoundChannel();
    void ReleaseSoundChannel(int channelNumber);
    bool IsSoundChannelBound(int channelNumber);
    EVoice* GetSoundChannelVoice(int channelNumber);
    void SetSoundChannelVolume(int channelNumber, float leftVolume, float rightVolume);
    bool PreloadSyncSample(unsigned int resNumber);
    bool IsLoadedSyncSample(unsigned int resNumber);
    void UnloadSyncSample(unsigned int resNumber);
    void ClearCommandQueue();
    void SetQueueActive(bool active);
    void QueueSyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume);
    int ReleaseAbandonedChannels();
    void UpdateCommandQueue();
    void SwapCommandQueues();
    void PlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume);
    void ActuallyPlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume);
    void CleanUpAllChannelsAndSamples();
    TreeReturnCode TrySyncAudio(short command, int sampleID, short objectID, short& channel);
    void ClearEdithTrackingData();
    int GetErrorCode();
    static SyncAudio* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new SyncAudio;
        }
        return s_pInstance;
    }
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static SyncAudio* s_pInstance;

private:
    SyncSoundChannel m_voices[kNumChannels];
    SyncSoundSample m_samples[kNumChannels];
    QueuedPlayCommand mLastCommandQueue[kCommandQueueSize];
    QueuedPlayCommand mCommandQueue0[kCommandQueueSize];
    QueuedPlayCommand mCommandQueue1[kCommandQueueSize];
    QueuedPlayCommand* mPlayCommandQueue;
    QueuedPlayCommand* mCachedCommandQueue;
    int mLastCommandQueueLength;
    int mPlayCommandQueueLength;
    int mCachedCommandQueueLength;
    int mPlayVoiceToggle;
    float mNextPlayCommandTime;
    EClock mQueueTimer;
    bool mQueueActive;
    bool mSignalEdithSemaphore;
    int mSyncMeasure;
    float mTimeSinceLastPlay;
    EMutex mSyncAudioMutex;
    ChannelMap mChannelMap[kNumChannels];
    SampleStatus mSampleStatus[kNumChannels];
    int mErrorCode;
};

#endif
