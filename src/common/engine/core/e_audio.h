#ifndef COMMON_ENGINE_CORE_E_AUDIO_H
#define COMMON_ENGINE_CORE_E_AUDIO_H

class EMsgQueue;

enum EA_EVENT
{
    EA_EVENT_NONE = 0
};

struct EPMDesc;
struct EVoice;
struct EVoiceDesc;

class EAudio
{
public:
    EAudio() {}
    virtual ~EAudio();
    virtual void InitAudio() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual void Flush(bool) = 0;
    virtual void AddEvent(EA_EVENT, EMsgQueue&, unsigned int) = 0;
    virtual void RemoveEvent(EA_EVENT, EMsgQueue&, unsigned int) = 0;
    virtual void PlayMusic(const EPMDesc& desc) = 0;
    virtual void StopMusic() = 0;
    virtual void PauseMusic() = 0;
    virtual void PauseFX() {}
    virtual void ResumeFX() {}
    virtual void ResumeMusic() = 0;
    virtual void SetMusicVolume(float) = 0;
    virtual float GetMusicVolume() = 0;
    virtual void SetMusicPan(float) = 0;
    virtual float GetMusicPan() = 0;
    virtual bool IsPlayingMusic() = 0;
    virtual EVoice* AudioAllocVoice() = 0;
    virtual void FreeVoice(EVoice* voice) = 0;
    virtual void AudioBindVoice(EVoice* voice, unsigned int sampleResID) = 0;
    virtual void UnbindVoice(EVoice* voice) = 0;
    virtual void GetVoiceState(EVoice* voice, EVoiceDesc& desc) = 0;
    virtual void SetVoiceState(EVoice* voice, const EVoiceDesc& desc) = 0;
    virtual unsigned char GetIndexFromVoice(EVoice*) = 0;
    virtual EVoice* GetVoiceFromIndex(unsigned char) = 0;
    bool AdjustMusicVolume(float fDelta)
    {
        bool bClamped = false;
        float vol = GetMusicVolume();
        vol += fDelta;
        if (vol > 1.0f)
        {
            vol = 1.0f;
            bClamped = true;
        }
        else if (vol < 0.0f)
        {
            vol = 0.0f;
            bClamped = true;
        }

        SetMusicVolume(vol);
        return bClamped;
    }
};

struct EVoiceDesc
{
    enum MaskBit
    {
        kMaskLeftVolume = 1 << 0,
        kMaskRightVolume = 1 << 1,
        kMaskPitch = 1 << 2,
        kMaskPlaying = 1 << 3,
        kMaskLooping = 1 << 4
    };

    static const unsigned int kMaskAll = kMaskLeftVolume | kMaskRightVolume | kMaskPitch | kMaskPlaying | kMaskLooping;

    EVoiceDesc() { mask = 0; }
    void SetLeftVolume(float v)
    {
        volumeL = v;
        mask |= kMaskLeftVolume;
    }
    void SetRightVolume(float v)
    {
        volumeR = v;
        mask |= kMaskRightVolume;
    }
    void SetPitch(float p)
    {
        pitch = p;
        mask |= kMaskPitch;
    }
    void SetPlaying(bool b)
    {
        bPlaying = b;
        mask |= kMaskPlaying;
    }

    unsigned int mask;
    float volumeL;
    float volumeR;
    float pitch;
    bool bPlaying;
    bool bLooping;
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

extern EAudio* _pActualAudio;

#endif
