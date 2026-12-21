#include "target/game/ui/core/uiaudio.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"

UIAUDIO* UIAUDIO::s_pInstance;

UIAUDIO::UIAUDIO() : m_head(NULL), m_tail(NULL), m_freelist(NULL), m_nextVoice(0)
{
    UIAUDIORecord* prev = NULL;
    for (int i = 0; i < 70; i++)
    {
        UIAUDIORecord* pRec = new UIAUDIORecord;
        if (!m_freelist)
        {
            m_freelist = pRec;
        }
        else
        {
            prev->next = pRec;
            pRec->prev = prev;
        }
        prev = pRec;
    }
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

UIAUDIO::~UIAUDIO()
{
    UIAUDIO::UIAUDIORecord* record = m_freelist;
    if (m_head)
    {
        m_tail->next = m_freelist;
        m_freelist->prev = m_tail;
        record = m_head;
    }
    do
    {
        UIAUDIO::UIAUDIORecord* next = record->next;
        delete record;
        record = next;
    } while (record);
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

void UIAUDIO::AddEntry(const char* flashName, unsigned int sampleId, const char* className)
{
    UIAUDIORecord* record = m_freelist;
    m_freelist = record->next;
    if (m_freelist)
    {
        m_freelist->prev = NULL;
    }
    if (!m_head)
    {
        m_head = record;
        record->prev = NULL;
        m_tail = record;
        record->next = NULL;
    }
    else
    {
        m_tail->next = record;
        record->prev = m_tail;
        m_tail = record;
        record->next = NULL;
    }
    record->entry.flashName = flashName;
    record->entry.sampleId = sampleId;
    record->entry.className = className;
}

void UIAUDIO::RemoveEntry(UIAUDIO::UIAUDIORecord* record)
{
    if (record->prev)
    {
        record->prev->next = record->next;
    }
    if (record->next)
    {
        record->next->prev = record->prev;
    }
    if (m_head == record)
    {
        m_head = record->next;
    }
    if (m_tail == record)
    {
        m_tail = record->prev;
    }
    record->next = record->prev = NULL;
    if (!m_freelist)
    {
        m_freelist = record;
    }
    else
    {
        record->next = m_freelist;
        m_freelist->prev = record;
        m_freelist = record;
    }
    m_freelist->entry.flashName = NULL;
    m_freelist->entry.sampleId = 0;
    m_freelist->entry.className = NULL;
}

bool UIAUDIO::InstallEntry(const char* flashName, unsigned int sampleId, const char* className)
{
    if (m_freelist)
    {
        UIAUDIORecord* record = m_head;
        bool done = false;
        while (record && !done)
        {
            if (!strcmp(record->entry.flashName, flashName))
            {
                RemoveEntry(record);
                done = true;
            }
            record = record->next;
        }
        AddEntry(flashName, sampleId, className);
        return true;
    }
    return false;
}

bool UIAUDIO::UnInstallEntry(const char* flashName)
{
    for (UIAUDIORecord* record = m_head; record; record = record->next)
    {
        if (record->entry.flashName == flashName || !strcmp(record->entry.flashName, flashName))
        {
            RemoveEntry(record);
            return true;
        }
    }
    return false;
}

bool UIAUDIO::UnInstallAllEntries(const char* className)
{
    bool rc = false;
    UIAUDIORecord* record = m_head;
    while (record)
    {
        UIAUDIORecord* next = record->next;
        if (record->entry.className == className)
        {
            RemoveEntry(record);
            rc = true;
        }
        record = next;
    }
    return rc;
}

unsigned int UIAUDIO::GetSound(const char* flashName)
{
    UIAUDIORecord* record = m_head;
    while (record)
    {
        if (!strcmp(record->entry.flashName, flashName))
        {
            if (record != m_head)
            {
                if (record == m_tail)
                {
                    m_tail = record->prev;
                }
                else
                {
                    record->next->prev = record->prev;
                }
                record->prev->next = record->next;
                record->prev = NULL;
                record->next = m_head;
                m_head->prev = record;
                m_head = record;
            }
            return record->entry.sampleId;
        }
        record = record->next;
    }
    return 0;
}

void UIAUDIO::PlaySound(unsigned int sampleId)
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
            UpdateAudioLoad(m_nextVoice);
            m_nextVoice = (++m_nextVoice < kNumVoices) ? m_nextVoice : 0;
            StopSound(m_nextVoice);
        }
    }
}

void UIAUDIO::Update()
{
    for (int index = 0; index < kNumVoices; index++)
    {
        UpdateAudioLoad(index);
    }
}

void UIAUDIO::UpdateAudioLoad(int index)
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

void UIAUDIO::StopSound(int voiceIndex)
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
