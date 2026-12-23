#ifndef TARGET_GAME_UI_CORE_UIAMBIENT_H
#define TARGET_GAME_UI_CORE_UIAMBIENT_H

#include "common/base/e_standard_macros.h"

class EResource;
struct EVoice;

class UIAMBIENT
{
public:
    static const int kNumVoices = 3;
    static const int kNumFrontendSounds = 47;
    static const int kNumCasSounds = 24;
    static const int kStrobeFrames = 4;

    enum eUIAMBIENT_screen
    {
        eUIAMBIENT_screen_frontend = 0,
        eUIAMBIENT_screen_cas = 1,

        eUIAMBIENT_screen_cardinal
    };

    static const unsigned int UIAMBIENT_frontend[kNumFrontendSounds];
    static const unsigned int UIAMBIENT_cas[kNumCasSounds];

public:
    virtual ~UIAMBIENT();
    UIAMBIENT();
    void PlaySound(unsigned int sampleId);
    void Update();
    void UpdateAmbientAudioLoad(int index);
    void StopSound(int voiceIndex);
    void InitAmbientSounds(UIAMBIENT::eUIAMBIENT_screen screen);
    void UpdateAmbientSounds();
    static UIAMBIENT* Instance()
    {
        if (!s_pInstance)
        {
            s_pInstance = new UIAMBIENT;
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

    static UIAMBIENT* s_pInstance;
    static unsigned int AMBIENT_Store_lengths[eUIAMBIENT_screen_cardinal];

private:
    int m_nextVoice;
    EVoice* m_voice[kNumVoices];
    EResource* m_voiceLastPlayedSampleRes[kNumVoices];
    unsigned int m_voiceLastPlayedSample[kNumVoices];
    float m_voiceLeftVolume[kNumVoices];
    float m_voiceRightVolume[kNumVoices];
    bool m_voiceBind[kNumVoices];
    bool m_active;
    float m_fDelayToNextSound;
    UIAMBIENT::eUIAMBIENT_screen m_store;
    const unsigned int* m_soundTable;
    unsigned int m_soundTableCount;
    unsigned int m_strobe;
    unsigned int m_lastIndex;
};

extern char* Widget_ModelessDialog[134];
extern char* Widget_Motives[274];
extern char* Widget_Pause[323];
extern char* Widget_PRGTarget[57];
extern char* Widget_RewardMomentDialog[306];
extern char* Widget_Skills[961];
extern char* Widget_SimSwitcherHide[8];
extern char* Widget_TRC[315];
extern char* Widget_WantsAndFears[553];
extern char* Widget_PetPointsConversionDialog[463];
extern char* Widget_PetKennelDialog[440];

#endif
