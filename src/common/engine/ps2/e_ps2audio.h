#ifndef COMMON_ENGINE_PS2_E_PS2AUDIO_H
#define COMMON_ENGINE_PS2_E_PS2AUDIO_H

#include "common/base/core/e_automutex.h"
#include "common/base/core/e_msgqueue.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_thread.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/utility/e_clock.h"

class EFile;
class EPs2Movie;
class ERSampledata;

extern EPs2Movie* _pCurrentMovie;

struct EVoiceMessage
{
    EVoiceMessage()
    {
        voiceIndex = -1;
        bUnbind = false;
        pSample = NULL;
    }

    int voiceIndex;
    EVoiceDesc desc;
    bool bUnbind;
    ERSampledata* pSample;
};

struct EVoice
{
    static const int kNoChannel = -1;

    EVoice()
    {
        pSample = NULL;
        pPendingMessage = NULL;
        Reset();
    }

    void Reset();

    bool bInUse;
    ERSampledata* pSample;
    float volumeL;
    float volumeR;
    float pitch;
    bool bIsPlaying;
    bool bIsSilent;
    EVoiceMessage* pPendingMessage;
    int channel;
};

struct EReleasedSample
{
    static const int kNumUpdatesToKeep = 4;

    ~EReleasedSample() { Release(); }
    void Release();

    EReleasedSample* pNext;
    ERSampledata* pSample;
    int numUpdatesLeft;
};

struct EAudioEventClient
{
    void* operator new(size_t size);
    void operator delete(void* p);

    EAudioEventClient* pNext;
    EA_EVENT event;
    EMsgQueue* pMsgQueue;
    unsigned int message;
};

class EPs2Audio : public EAudio, public EThread
{
public:
    static const int kNumVoices = 46;

    EPs2Audio();
    virtual ~EPs2Audio();
    virtual void InitAudio();
    virtual void Shutdown();
    virtual void Update();
    virtual void Flush(bool);
    virtual void AddEvent(EA_EVENT, EMsgQueue&, unsigned int);
    virtual void RemoveEvent(EA_EVENT, EMsgQueue&, unsigned int);
    virtual void PlayMusic(const EPMDesc& desc);
    virtual void StopMusic();
    virtual void PauseMusic();
    virtual void ResumeMusic();
    virtual void SetMusicVolume(float volume);
    virtual float GetMusicVolume();
    virtual void SetMusicPan(float pan);
    virtual float GetMusicPan();
    virtual bool IsPlayingMusic();
    virtual EVoice* AudioAllocVoice();
    virtual void FreeVoice(EVoice* voice);
    virtual void AudioBindVoice(EVoice* voice, unsigned int sampleResID);
    virtual void UnbindVoice(EVoice* voice);
    virtual void GetVoiceState(EVoice* voice, EVoiceDesc& desc);
    virtual void SetVoiceState(EVoice* voice, const EVoiceDesc& desc);
    virtual unsigned char GetIndexFromVoice(EVoice* voice);
    virtual EVoice* GetVoiceFromIndex(unsigned char index);
    virtual void Main();

    void EnterMovieMode()
    {
        if (_pCurrentMovie)
        {
            StopMusic();
            m_movieMode = true;
        }
    }

    void ExitMovieMode()
    {
        EAutoMutex lock(m_musicMutex);
        m_movieMode = false;
    }

private:
    enum MessageType
    {
        kMessageVoice = 0,
        kMessageMusicVolume = 1 << 0,
        kMessage_Unknown2 = 1 << 1,
        kMessageStopMusic = 1 << 2
    };

    static const int kMsgQueueSize = 256;
    static const int kThreadPriority = 94;
    static const int kThreadStackSize = 16384;

    static const int kStoppingMusicPriority = 1;
    static const int kMusicPriority = 29;
    static const int kResumedMusicPriority = 35;

    void UpdateMusicVolume();
    void ProcessStopMusic();
    void ProcessVoiceMessage(EVoiceMessage* pMessage);
    void SendMessage(MessageType type, EVoiceMessage* pVoiceMessage);
    bool SetMessagePending(MessageType type);
    void ClearMessagePending(MessageType type);
    void CountDownReleasedSamples();

    int GetNumMessages();

    EMutex m_unknownMutex28;
    EMutex m_threadMutex;
    EMutex m_voiceMutex;
    EMutex m_sendMutex;
    EMutex m_musicMutex;
    EClock m_clock;
    int m_unknownA8;
    bool m_bInitialized;
    int m_unknownB0[4];
    unsigned int m_musicVolume;
    float m_musicPan;
    int m_musicVolumeLeft;
    int m_musicVolumeRight;
    EAudioEventClient* m_pEventClients;
    EReleasedSample* m_pReleasedSamples;
    unsigned int m_pendingMessages;
    EVoice m_voices[kNumVoices];
    int m_lastVoiceIndex;

public:
    int m_unknown758;

private:
    EFile* m_pMusicFile;
    unsigned int m_musicLoopStart;
    unsigned int m_musicLoopEnd;
    unsigned int m_musicStart;
    unsigned int m_musicEnd;
    bool m_bMusicLooping;
    bool m_bMusicPlaying : 1;
    bool m_movieMode;
    int m_unknown77C;
    EMsgQueue m_msgQueue;
};

extern EPs2Audio _ps2Audio;

#endif
