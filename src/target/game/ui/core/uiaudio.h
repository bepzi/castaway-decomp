#ifndef TARGET_GAME_UI_CORE_UIAUDIO_H
#define TARGET_GAME_UI_CORE_UIAUDIO_H

#include "common/base/e_standard_macros.h"

class EResource;
struct EVoice;

class UIAUDIOEntry
{
public:
    const char* flashName;
    unsigned int sampleId;
    const char* className;
};

class UIAUDIO
{
public:
    static const int kNumRecords = 70;
    static const int kNumVoices = 5;

public:
    class UIAUDIORecord;
    class UIAUDIORecord
    {
    public:
        virtual ~UIAUDIORecord() {}
        UIAUDIORecord()
        {
            prev = NULL;
            next = NULL;
            entry.flashName = NULL;
            entry.sampleId = 0;
            entry.className = NULL;
        }

        UIAUDIO::UIAUDIORecord* prev;
        UIAUDIO::UIAUDIORecord* next;
        UIAUDIOEntry entry;
    };

    virtual ~UIAUDIO();
    static UIAUDIO* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UIAUDIO;
        }
        return s_pInstance;
    }
    UIAUDIO();
    void AddEntry(const char* flashName, unsigned int sampleId, const char* className);
    void RemoveEntry(UIAUDIO::UIAUDIORecord* record);
    bool InstallEntry(const char* flashName, unsigned int sampleId, const char* className);
    bool UnInstallEntry(const char* flashName);
    bool UnInstallAllEntries(const char* className);
    unsigned int GetSound(const char* flashName);
    void PlaySound(unsigned int sampleId);
    void Update();
    void UpdateAudioLoad(int index);
    void StopSound(int voiceIndex);
    static void Shutdown()
    {
        if (s_pInstance)
        {
            SAFE_DELETE(s_pInstance);
        }
    }

    static UIAUDIO* s_pInstance;

private:
    UIAUDIO::UIAUDIORecord* m_head;
    UIAUDIO::UIAUDIORecord* m_tail;
    UIAUDIO::UIAUDIORecord* m_freelist;
    int m_nextVoice;
    EVoice* m_voice[kNumVoices];
    EResource* m_voiceLastPlayedSampleRes[kNumVoices];
    unsigned int m_voiceLastPlayedSample[kNumVoices];
    float m_voiceLeftVolume[kNumVoices];
    float m_voiceRightVolume[kNumVoices];
    bool m_voiceBind[kNumVoices];
};

#endif
