#ifndef TARGET_GAME_SIMULATOR_CORE_IGZSNDSYS_H
#define TARGET_GAME_SIMULATOR_CORE_IGZSNDSYS_H

class cIGZSnd
{
public:
    bool m_IsFootStep;
    float m_timeToPlayAt;

    virtual bool Init() = 0;
    virtual unsigned int AddRef() = 0;
    virtual unsigned int Release() = 0;
    virtual bool Play() = 0;
    virtual bool IsPlaying() = 0;
    virtual bool Stop() = 0;
    virtual bool Pause() = 0;
    virtual bool Unpause() = 0;
    virtual bool Load() = 0;
    virtual bool Unload() = 0;
    virtual int GetVolume() = 0;
    virtual bool SetVolume(int) = 0;
    virtual bool FadeVolume(int, int, unsigned int) = 0;
    virtual int GetPan() = 0;
    virtual bool SetPan(int) = 0;
    virtual int GetFrequency() = 0;
    virtual bool SetFrequency(int) = 0;
    virtual bool SetPosition(unsigned int) = 0;
    float GetTimeToPlayAt() { return m_timeToPlayAt; }
    void SetTimeToPlayAt(float t)
    {
        if (t != -1.0f)
            m_timeToPlayAt = t;
    }
};

class cIGZSndSys
{
public:
    virtual ~cIGZSndSys();
    virtual bool Initialize() = 0;
    virtual void Update() = 0;
    virtual cIGZSnd* CreateSoundEffect(unsigned int sampleID, float timeToPlayAt, bool isFootStep) = 0;
    virtual cIGZSnd* CreateAudioStream(unsigned int audioStreamID, bool loop, float timeToPlayAt) = 0;
    static cIGZSndSys* CreateInstance();
};

#endif
