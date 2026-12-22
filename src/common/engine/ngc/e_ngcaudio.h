#ifndef COMMON_ENGINE_NGC_E_NGCAUDIO_H
#define COMMON_ENGINE_NGC_E_NGCAUDIO_H

#include <revolution/OS/OSAlarm.h>
#include "common/engine/core/e_audio.h"
#include "common/base/core/e_mutex.h"

struct EPMDesc;
struct EVoice;
struct EVoiceDesc;

static const int kMixSilence = -904;
static const float kDspSampleRate = 32028.66f;

class EAudio;
extern EAudio* _pActualAudio;

class ENgcAudio : public EAudio
{
public:
    ENgcAudio();
    virtual ~ENgcAudio();
    virtual void InitAudio();
    virtual void Shutdown();
    virtual void Update();
    virtual void Flush(bool) {}
    virtual void AddEvent(EA_EVENT, EMsgQueue&, unsigned int) {}
    virtual void RemoveEvent(EA_EVENT, EMsgQueue&, unsigned int) {}
    virtual void PlayMusic(const EPMDesc& desc);
    virtual void StopMusic();
    virtual void PauseMusic();
    virtual void PauseFX();
    virtual void ResumeFX();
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
    virtual unsigned char GetIndexFromVoice(EVoice*);
    virtual EVoice* GetVoiceFromIndex(unsigned char);
    void SetDiscErrorCallback(void (*cb)(bool));

    static void (*m_fpAudioFrameCB)();

private:
    float m_NgcVolume;
    float m_NgcPan;
    bool m_bMusicPaused;
    OSAlarm m_AudioAlarm;
    bool m_bPausedDueToDiskError;
    void (*m_discErrorCallback)(bool);
    EMutex m_streamAccessMutex;
    EMutex m_voiceAccessMutex;
    void (*m_fpAudioUpdateCB)(ENgcAudio*);
};

struct EPMDesc
{
    EPMDesc(unsigned int id, bool loop);
    EPMDesc(const char* name, bool looping);

    unsigned int uAudioStreamID;
    int sLoopStartOffset;
    int sLoopEndOffset;
    bool bLooping;
    bool bPaused;
};

extern unsigned int gAudioEnabled;
extern int gWarmupMilliCount;
extern unsigned int gAudioInitialised;
extern ENgcAudio _ngcAudio;

#endif
