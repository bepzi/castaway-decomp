#include "target/game/ui/core/uiambient.h"
#include <stdlib.h>
#include "common/engine/core/e_engine.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "target/game/assets/samples.h"

const unsigned int UIAMBIENT::UIAMBIENT_frontend[47] = {
    kSample_amb_chimp2,          kSample_amb_chimp4,          kSample_amb_chimp7,        kSample_amb_cicada1,
    kSample_amb_cicada2,         kSample_amb_cicada4,         kSample_amb_crkt1,         kSample_amb_crkt3,
    kSample_amb_daybird6,        kSample_amb_daybird7,        kSample_amb_frog12,        kSample_amb_frog13,
    kSample_amb_katydid1,        kSample_amb_med_wind_exp1,   kSample_amb_med_wind_exp2, kSample_amb_mornbird1,
    kSample_amb_mornbird8,       kSample_amb_nightbird2,      kSample_amb_nightbird5,    kSample_amb_nightbird12,
    kSample_amb_seabird1,        kSample_amb_seabird3,        kSample_amb_seabird5,      kSample_amb_seabird6,
    kSample_amb_seabird7,        kSample_amb_seabird9,        kSample_amb_seabird10,     kSample_amb_wave_big3,
    kSample_amb_wave_big5,       kSample_amb_wave_small1,     kSample_amb_wave_small3,   kSample_amb_jung_bird5,
    kSample_amb_jung_bird11,     kSample_amb_jung_bird13,     kSample_amb_jung_bird15,   kSample_amb_jung_bird19,
    kSample_amb_jung_bird28,     kSample_amb_jung_bird32,     kSample_amb_jung_bird34,   kSample_amb_jung_bird41,
    kSample_amb_jung_bird_rev12, kSample_amb_jung_bird_rev18, kSample_amb_katydid2,      kSample_amb_leaf_rustle4,
    kSample_amb_leaf_rustle2,    kSample_amb_seabird16,       kSample_amb_shrub_rustle2
};
const unsigned int UIAMBIENT::UIAMBIENT_cas[24] = {
    kSample_amb_med_wind_exp1, kSample_amb_med_wind_exp2, kSample_amb_mornbird1,   kSample_amb_mornbird8,
    kSample_amb_seabird1,      kSample_amb_seabird3,      kSample_amb_seabird5,    kSample_amb_seabird6,
    kSample_amb_seabird7,      kSample_amb_seabird9,      kSample_amb_seabird10,   kSample_amb_wave_big3,
    kSample_amb_wave_big5,     kSample_amb_wave_small1,   kSample_amb_wave_small3, kSample_amb_wave_small2,
    kSample_amb_wave_small4,   kSample_amb_wave_small5,   kSample_amb_wave_small6, kSample_amb_wave_small7,
    kSample_amb_seabird16,     kSample_amb_boatcreak1,    kSample_amb_boatcreak3,  kSample_amb_boatcreak5
};
unsigned int UIAMBIENT::AMBIENT_Store_lengths[eUIAMBIENT_screen_cardinal] = { 47, 24 };
UIAMBIENT* UIAMBIENT::s_pInstance;

UIAMBIENT::UIAMBIENT()
    : m_nextVoice(0)
    , m_active(false)
    , m_fDelayToNextSound(0.0f)
    , m_store(eUIAMBIENT_screen_cardinal)
    , m_soundTable(NULL)
    , m_soundTableCount(0)
    , m_strobe(0)
    , m_lastIndex(0)
{
    for (int i = 0; i < kNumVoices; i++)
    {
        m_voice[i] = NULL;
        m_voice[i] = _pActualAudio->AudioAllocVoice();
        m_voiceLastPlayedSampleRes[i] = NULL;
        m_voiceLastPlayedSample[i] = 0;
        m_voiceLeftVolume[i] = 0.0f;
        m_voiceRightVolume[i] = 0.0f;
        m_voiceBind[i] = 0;
    }
}

UIAMBIENT::~UIAMBIENT()
{
    for (int i = 0; i < kNumVoices; i++)
    {
        if (m_voice[i])
        {
            StopSound(i);
            _pActualAudio->FreeVoice(m_voice[i]);
            m_voice[i] = NULL;
        }
    }
}

void UIAMBIENT::PlaySound(unsigned int sampleId)
{
    if (_globals.Cheats.m_audioEnableSound)
    {
        if (m_voice[m_nextVoice])
        {
            if (m_voiceLastPlayedSample[m_nextVoice])
            {
                _pAudiosampleman->DelRefAsync(m_voiceLastPlayedSample[m_nextVoice], EResourceManager::ENABLE_CACHING);
                m_voiceLastPlayedSampleRes[m_nextVoice] = NULL;
            }
            m_voiceLastPlayedSample[m_nextVoice] = sampleId;
            _pAudiosampleman->AddRefAsync(m_voiceLastPlayedSample[m_nextVoice]);
            UpdateAmbientAudioLoad(m_nextVoice);
            m_nextVoice = (++m_nextVoice < 3) ? m_nextVoice : 0;
            StopSound(m_nextVoice);
        }
    }
}

void UIAMBIENT::Update()
{
    for (int index = 0; index < kNumVoices; index++)
    {
        UpdateAmbientAudioLoad(index);
    }
    if (m_strobe)
    {
        m_strobe--;
        if (m_strobe == 0)
        {
            m_active = false;
        }
    }
    if (m_active)
    {
        if (m_fDelayToNextSound > 0.0f)
        {
            m_fDelayToNextSound -= _dt;
            if (m_fDelayToNextSound <= 0.0f)
            {
                unsigned int nextIndex;
                int failsafe = 3;
                do
                {
                    nextIndex = m_lastIndex + (rand() >> 2);
                    nextIndex %= m_soundTableCount;
                    failsafe--;
                } while (nextIndex == m_lastIndex && failsafe > 0);
                m_lastIndex = nextIndex;
                PlaySound(m_soundTable[nextIndex]);
                m_fDelayToNextSound = 5.0f;
                m_fDelayToNextSound += ((rand() >> 2) % 500) / 100.0f;
            }
        }
    }
}

void UIAMBIENT::UpdateAmbientAudioLoad(int index)
{
    if (m_voiceLastPlayedSample[index])
    {
        if (!m_voiceLastPlayedSampleRes[index])
        {
            m_voiceLastPlayedSampleRes[index] = _pAudiosampleman->GetRef(m_voiceLastPlayedSample[index]);
            if (m_voiceLastPlayedSampleRes[index])
            {
                if (!m_voiceBind[index])
                {
                    m_voiceLeftVolume[index] = 1.0f;
                    m_voiceRightVolume[index] = 1.0f;
                    m_voiceLeftVolume[index] *= _globals.m_pOptionsRecon->m_nSFXVolume / 10.0f;
                    m_voiceRightVolume[index] *= _globals.m_pOptionsRecon->m_nSFXVolume / 10.0f;
                    int pan = rand() >> 2;
                    float otherChannelVolume = (pan % 751) / 1000.0f;
                    otherChannelVolume += 0.25f;
                    if (pan % 2)
                    {
                        m_voiceRightVolume[index] *= otherChannelVolume;
                    }
                    else
                    {
                        m_voiceLeftVolume[index] *= otherChannelVolume;
                    }
                    _pActualAudio->AudioBindVoice(m_voice[index], m_voiceLastPlayedSample[index]);
                    m_voiceBind[index] = 1;
                    EVoiceDesc desc;
                    desc.SetPlaying(true);
                    desc.SetLeftVolume(m_voiceLeftVolume[index]);
                    desc.SetRightVolume(m_voiceRightVolume[index]);
                    desc.SetPitch(1.0f);
                    _pActualAudio->SetVoiceState(m_voice[index], desc);
                }
            }
        }
    }
}

void UIAMBIENT::StopSound(int voiceIndex)
{
    if (_globals.Cheats.m_audioEnableSound)
    {
        if (m_voice[voiceIndex] && m_voiceLastPlayedSample[voiceIndex])
        {
            _pAudiosampleman->DelRefAsync(m_voiceLastPlayedSample[voiceIndex], EResourceManager::ENABLE_CACHING);
            m_voiceLastPlayedSample[voiceIndex] = 0;
            m_voiceLastPlayedSampleRes[voiceIndex] = NULL;
            if (m_voiceBind[voiceIndex])
            {
                _pActualAudio->UnbindVoice(m_voice[voiceIndex]);
                m_voiceBind[voiceIndex] = 0;
            }
        }
    }
}

void UIAMBIENT::InitAmbientSounds(UIAMBIENT::eUIAMBIENT_screen screen)
{
    m_store = screen;
    if (screen > eUIAMBIENT_screen_cardinal)
    {
        m_store = eUIAMBIENT_screen_cardinal;
    }
    m_active = true;
    m_strobe = 4;
    m_fDelayToNextSound = 0.5f;
    m_soundTableCount = AMBIENT_Store_lengths[m_store];
    switch (m_store)
    {
        case eUIAMBIENT_screen_frontend:
            m_soundTable = UIAMBIENT_frontend;
            break;
        case eUIAMBIENT_screen_cas:
            m_soundTable = UIAMBIENT_cas;
            break;
        case eUIAMBIENT_screen_cardinal:
            m_active = false;
            m_soundTable = NULL;
            m_soundTableCount = 0;
            m_strobe = 0;
            break;
    }
}

void UIAMBIENT::UpdateAmbientSounds() { m_strobe = 4; }
