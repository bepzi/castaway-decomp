#include <revolution/SC/scapi.h>
#include <revolution/MIX.h>
#include <revolution/AI.h>
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/engine/ngc/evoice.h"
#include "common/engine/ngc/e_ngcraudiosample.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/ngc/ngcstreaminfo.h"
#include "common/engine/ngc/sdspadpcm.h"

#include "common/engine/ngc/e_ngcstream.h"
#include "common/engine/ngc/e_ngcsamplestream.h"
#include "common/engine/manager/e_audiostreamman.h"
#include "common/base/core/e_automutex.h"
#include "common/base/ngc/dvd_fileinfo.h"
#include "common/base/core/e_file.h"
#include "common/engine/resource/e_raudiostream.h"
#include <string.h>
#include "common/base/e_standard_macros.h"

ENgcAudio _ngcAudio;
static sDSPADPCM dspHeader __attribute__((aligned(32)));
static const size_t kMaxSounds = 64;
static NGCStreamInfo ENgcAudio_streams[kMaxSounds] __attribute__((aligned(32)));
static int ActiveSFXHandles[kMaxSounds];
static ERSampledata* ActiveSFXSamples[kMaxSounds];
static unsigned char ActiveSFXWasPlaying[kMaxSounds];
unsigned int gAudioEnabled = 1;
int gWarmupMilliCount = -1;
unsigned int gAudioInitialised;
EAudio* _pActualAudio;
void (*ENgcAudio::m_fpAudioFrameCB)();
static ENGCAudioStreamer* streamer;
static ENgcSFXStreamer* fx;

EAudio::~EAudio() {}

ENgcAudio::~ENgcAudio() {}

ENgcAudio::ENgcAudio()
{
    m_NgcVolume = 1.0f;
    m_NgcPan = 0.5f;
    _pActualAudio = this;
    m_bPausedDueToDiskError = false;
    m_discErrorCallback = NULL;
    m_fpAudioUpdateCB = NULL;
    m_fpAudioFrameCB = NULL;
}

EPMDesc::EPMDesc(unsigned int id, bool loop)
{
    uAudioStreamID = id;
    sLoopStartOffset = 0;
    sLoopEndOffset = -1;
    bPaused = false;
    bLooping = loop;
}

EPMDesc::EPMDesc(const char* name, bool looping)
{
    uAudioStreamID = EResourceManager::CalcId(name, true);
    sLoopStartOffset = 0;
    sLoopEndOffset = -1;
    bPaused = false;
    bLooping = looping;
}

static void AudioFrameCallback();

void ENgcAudio::InitAudio()
{
    if (!gAudioEnabled || gAudioInitialised)
    {
        return;
    }
    AIInit(NULL);
    AXInit();
    MIXInit();
    AXRegisterCallback(AudioFrameCallback);
    AXSetMode(AX_MODE_DPL2);
    unsigned int soundMode = SCGetSoundMode();
    if (soundMode == 0)
    {
        MIXSetSoundMode(MIX_SOUND_MODE_MONO);
    }
    else
    {
        MIXSetSoundMode(MIX_SOUND_MODE_DPL2);
    }
    if (!fx)
    {
        fx = new ENgcSFXStreamer;
    }
    if (!streamer)
    {
        streamer = new ENGCAudioStreamer;
    }
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        ENgcAudio_streams[i].Reset();
        ActiveSFXHandles[i] = -1;
    }
    m_bMusicPaused = false;
    gAudioInitialised = 1;
}

void ENgcAudio::Shutdown()
{
    if (!gAudioEnabled || !gAudioInitialised)
    {
        return;
    }
    if (streamer)
    {
        SAFE_DELETE(streamer);
    }
    AXRegisterCallback(NULL);
    MIXQuit();
    AXQuit();
    gAudioInitialised = 0;
}

void ENgcAudio::PlayMusic(const EPMDesc& desc)
{
    unsigned int i;
    unsigned int j;
    unsigned int size;
    if (!gAudioEnabled)
    {
        return;
    }
    StopMusic();
    j = kMaxSounds;
    for (i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id == -1)
        {
            break;
        }
    }
    if (i < kMaxSounds)
    {
        for (j = i + 1; j < kMaxSounds; j++)
        {
            if (ENgcAudio_streams[j].file_id == -1)
            {
                break;
            }
        }
    }
    if (j < kMaxSounds)
    {
        ERAudioStream* pStream = _audiostreamman.AddRef(desc.uAudioStreamID, NULL, 0);
        {
            EAutoMutex autoMutex(m_streamAccessMutex);
            ENgcAudio_streams[i].file_id = desc.uAudioStreamID;
            ENgcAudio_streams[i].handle = -1;
        }
        EFile* pFile = pStream->m_pFile;
        size = pStream->m_uEndOffset - pStream->m_uStartOffset + 1;
        pFile->Seek(pStream->m_uStartOffset, EFile::ST_SET);
        pFile->Read(&dspHeader, sizeof(sDSPADPCM));
        ENgcAudio_streams[i].pFile = pFile;
        ENgcAudio_streams[i].offset = pStream->m_uStartOffset + sizeof(sDSPADPCM);
        ENgcAudio_streams[i].length = (dspHeader.num_adpcm_nibbles / 2) & ~0x1F;
        ENgcAudio_streams[i].frq = dspHeader.sample_rate;
        ENgcAudio_streams[i].looped = desc.bLooping;
        memcpy(ENgcAudio_streams[i].adpcmcoef, dspHeader.coef, sizeof(dspHeader.coef));
        ENgcAudio_streams[i].gain = dspHeader.gain;
        ENgcAudio_streams[i].pred_scale = dspHeader.ps;
        ENgcAudio_streams[i].yn1 = dspHeader.yn1;
        ENgcAudio_streams[i].yn2 = dspHeader.yn2;
        int second_size = dspHeader.num_adpcm_nibbles / 2 + sizeof(sDSPADPCM);
        int diff = second_size - size;
        if (diff >= (int)(dspHeader.num_adpcm_nibbles / 2))
        {
            _audiostreamman.AddRef(desc.uAudioStreamID, NULL, 0);
            {
                EAutoMutex autoMutex(m_streamAccessMutex);
                ENgcAudio_streams[j].file_id = desc.uAudioStreamID;
                ENgcAudio_streams[j].handle = -1;
            }
            unsigned int newstart = pStream->m_uStartOffset + size / 2;
            pFile->Seek(newstart, EFile::ST_SET);
            pFile->Read(&dspHeader, sizeof(sDSPADPCM));
            ENgcAudio_streams[j].pFile = pFile;
            ENgcAudio_streams[j].offset = newstart + sizeof(sDSPADPCM);
            ENgcAudio_streams[j].length = (dspHeader.num_adpcm_nibbles / 2) & ~0x1F;
            ENgcAudio_streams[j].frq = dspHeader.sample_rate;
            ENgcAudio_streams[j].looped = desc.bLooping;
            memcpy(ENgcAudio_streams[j].adpcmcoef, dspHeader.coef, sizeof(dspHeader.coef));
            ENgcAudio_streams[j].gain = dspHeader.gain;
            ENgcAudio_streams[j].pred_scale = dspHeader.ps;
            ENgcAudio_streams[j].yn1 = dspHeader.yn1;
            ENgcAudio_streams[j].yn2 = dspHeader.yn2;
            streamer->AllocateStereo(&ENgcAudio_streams[i], &ENgcAudio_streams[j], 0x7F);
        }
        else
        {
            streamer->Allocate(&ENgcAudio_streams[i], 0x7F, 0x40);
        }
    }
    m_bMusicPaused = false;
    SetMusicVolume(m_NgcVolume);
}

unsigned char ENgcAudio::GetIndexFromVoice(EVoice*) { return 0; }

EVoice* ENgcAudio::GetVoiceFromIndex(unsigned char) { return NULL; }

void ENgcAudio::Update()
{
    static bool bWasPlayingWhenPaused;
    if (!gAudioEnabled || !gAudioInitialised)
    {
        return;
    }
    int status = DVDGetDriveStatus();
    switch (status)
    {
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            if (bWasPlayingWhenPaused)
            {
                gWarmupMilliCount = -1;
            }
            if (!m_bPausedDueToDiskError)
            {
                PauseFX();
                if (!m_bMusicPaused)
                {
                    bWasPlayingWhenPaused = true;
                    PauseMusic();
                }
                if (m_discErrorCallback)
                {
                    m_discErrorCallback(true);
                }
                m_bPausedDueToDiskError = true;
            }
            break;
        case DVD_STATE_END:
        case DVD_STATE_WAITING:
        case DVD_STATE_PAUSING:
            break;
        default:
            if (m_bPausedDueToDiskError)
            {
                m_bPausedDueToDiskError = false;
                if (m_discErrorCallback)
                {
                    m_discErrorCallback(false);
                }
                ResumeFX();
                if (bWasPlayingWhenPaused)
                {
                    gWarmupMilliCount = 5000;
                }
            }
            break;
    }
    if (gWarmupMilliCount == 0)
    {
        gWarmupMilliCount = -1;
        bWasPlayingWhenPaused = false;
        ResumeMusic();
    }
    if (m_fpAudioUpdateCB)
    {
        m_fpAudioUpdateCB(this);
    }
    EAutoMutex autoMutex(m_streamAccessMutex);
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1 && ENgcAudio_streams[i].handle != -1 &&
            !streamer->IsActive(ENgcAudio_streams[i].handle))
        {
            _audiostreamman.DelRef(ENgcAudio_streams[i].file_id, EResourceManager::ENABLE_CACHING);
            ENgcAudio_streams[i].file_id = -1;
            for (unsigned int j = i + 1; j < kMaxSounds; j++)
            {
                if (ENgcAudio_streams[j].file_id != -1 && ENgcAudio_streams[i].handle == ENgcAudio_streams[j].handle)
                {
                    _audiostreamman.DelRef(ENgcAudio_streams[j].file_id, EResourceManager::ENABLE_CACHING);
                    ENgcAudio_streams[j].file_id = -1;
                }
            }
        }
    }
}

void ENgcAudio::StopMusic()
{
    if (!gAudioEnabled)
    {
        return;
    }
    EAutoMutex autoMutex(m_streamAccessMutex);
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1)
        {
            if (ENgcAudio_streams[i].handle != -1)
            {
                if (streamer->Free(ENgcAudio_streams[i].handle))
                {
                    _audiostreamman.DelRef(ENgcAudio_streams[i].file_id, EResourceManager::ENABLE_CACHING);
                }
                ENgcAudio_streams[i].file_id = -1;
            }
        }
    }
}

void ENgcAudio::PauseFX()
{
    for (unsigned int j = 0; j < kMaxSounds; j++)
    {
        if (ActiveSFXHandles[j] != -1)
        {
            ActiveSFXWasPlaying[j] = fx->IsPlaying(ActiveSFXHandles[j]);
            fx->Pause(ActiveSFXHandles[j]);
        }
    }
}

void ENgcAudio::ResumeFX()
{
    for (unsigned int j = 0; j < kMaxSounds; j++)
    {
        if (ActiveSFXHandles[j] != -1)
        {
            if (ActiveSFXWasPlaying[j])
            {
                fx->Play(ActiveSFXHandles[j], ActiveSFXSamples[j]);
            }
        }
    }
}

void ENgcAudio::PauseMusic()
{
    if (!gAudioEnabled)
    {
        return;
    }
    m_bMusicPaused = true;
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1)
        {
            if (ENgcAudio_streams[i].handle != -1)
            {
                streamer->Pause(ENgcAudio_streams[i].handle);
            }
        }
    }
}

void ENgcAudio::ResumeMusic()
{
    if (!gAudioEnabled)
    {
        return;
    }
    m_bMusicPaused = false;
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1)
        {
            if (ENgcAudio_streams[i].handle != -1)
            {
                streamer->Resume(ENgcAudio_streams[i].handle);
            }
        }
    }
}

void ENgcAudio::SetMusicVolume(float volume)
{
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    float v = 1.0f - volume;
    volume *= 1.0f + v * v;
    m_NgcVolume = volume;
    if (!gAudioEnabled)
    {
        return;
    }
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1)
        {
            if (ENgcAudio_streams[i].handle != -1)
            {
                streamer->SetVolume(ENgcAudio_streams[i].handle, 127.0f * m_NgcVolume);
            }
        }
    }
}

float ENgcAudio::GetMusicVolume() { return m_NgcVolume; }

void ENgcAudio::SetMusicPan(float pan)
{
    if (pan < -1.0f)
    {
        pan = -2.0f - pan;
    }
    else if (pan > 1.0f)
    {
        pan = 2.0f - pan;
    }
    m_NgcPan = pan;
    if (!gAudioEnabled)
    {
        return;
    }
    float panadjust = 63.5f;
    unsigned char pan127 = panadjust + panadjust * pan;
    for (unsigned int i = 0; i < kMaxSounds; i++)
    {
        if (ENgcAudio_streams[i].file_id != -1)
        {
            if (ENgcAudio_streams[i].handle != -1)
            {
                streamer->SetPan(ENgcAudio_streams[i].handle, pan127);
            }
        }
    }
}

float ENgcAudio::GetMusicPan() { return m_NgcPan; }

bool ENgcAudio::IsPlayingMusic()
{
    if (!gAudioEnabled)
    {
        return false;
    }
    return streamer->AnyIsActive() && !m_bMusicPaused;
}

static void AudioFrameCallback()
{
    if (gAudioEnabled)
    {
        if (ENgcAudio::m_fpAudioFrameCB)
        {
            ENgcAudio::m_fpAudioFrameCB();
        }
        MIXUpdateSettings();
        streamer->Update();
        fx->Update();
    }
}

EVoice* ENgcAudio::AudioAllocVoice() { return new EVoice; }

void ENgcAudio::FreeVoice(EVoice* voice)
{
    UnbindVoice(voice);
    delete voice;
}

void ENgcAudio::AudioBindVoice(EVoice* voice, unsigned int sampleResID)
{
    if (!gAudioEnabled)
    {
        voice->bIsSilent = true;
        voice->bInUse = true;
        voice->voiceHandle = 0xFFFFFFFF;
        return;
    }
    if (voice->voiceHandle != 0xFFFFFFFF)
    {
        UnbindVoice(voice);
    }
    EAutoMutex autoMutex(m_voiceAccessMutex);
    ERSampledata* pSample = sampleResID ? _pAudiosampleman->AddRef(sampleResID, NULL, 0) : NULL;
    if (pSample && pSample->aram_location)
    {
        voice->voiceHandle = fx->Allocate(pSample, 0x7F);
    }
    voice->pSampleRes = pSample;
    if (voice->voiceHandle == 0xFFFFFFFF)
    {
        voice->bIsSilent = true;
    }
    else
    {
        voice->bIsSilent = false;
        for (unsigned int i = 0; i < kMaxSounds; i++)
        {
            if (ActiveSFXHandles[i] == -1)
            {
                ActiveSFXHandles[i] = voice->voiceHandle;
                ActiveSFXSamples[i] = voice->pSampleRes;
                break;
            }
        }
    }
    voice->bInUse = true;
}

void ENgcAudio::UnbindVoice(EVoice* voice)
{
    EAutoMutex autoMutex(m_voiceAccessMutex);
    if (voice->voiceHandle != 0xFFFFFFFF)
    {
        fx->Free(voice->voiceHandle);
        _pAudiosampleman->DelRef(voice->pSampleRes, EResourceManager::ENABLE_CACHING);
        for (unsigned int i = 0; i < kMaxSounds; i++)
        {
            if ((int)voice->voiceHandle == ActiveSFXHandles[i])
            {
                ActiveSFXHandles[i] = -1;
                break;
            }
        }
        voice->voiceHandle = 0xFFFFFFFF;
    }
}

void ENgcAudio::GetVoiceState(EVoice* voice, EVoiceDesc& desc)
{
    voice->bIsPlaying = false;
    if (voice->voiceHandle != 0xFFFFFFFF)
    {
        voice->bIsPlaying = fx->IsPlaying(voice->voiceHandle);
    }
    desc.mask = EVoiceDesc::kMaskAll;
    if (voice->pSampleRes)
    {
        desc.bLooping = voice->pSampleRes->bLooping;
    }
    else
    {
        desc.bLooping = false;
    }
    desc.bPlaying = voice->bIsPlaying;
    desc.pitch = voice->pitch;
    desc.volumeL = voice->volumeL;
    desc.volumeR = voice->volumeR;
}

void ENgcAudio::SetVoiceState(EVoice* voice, const EVoiceDesc& desc)
{
    float pan;
    if (voice->bIsSilent)
    {
        return;
    }
    if (desc.mask & EVoiceDesc::kMaskPlaying)
    {
        if (desc.bPlaying)
        {
            fx->Play(voice->voiceHandle, voice->pSampleRes);
        }
        else
        {
            fx->Pause(voice->voiceHandle);
        }
    }
    if (desc.mask & EVoiceDesc::kMaskPitch)
    {
        fx->SetPitchBend(voice->voiceHandle, desc.pitch);
    }
    if (desc.mask & EVoiceDesc::kMaskLeftVolume)
    {
        float lVol = desc.volumeL;
        if (lVol < 0.0f)
        {
            lVol = -lVol;
        }
        float rVol = desc.volumeR;
        if (rVol < 0.0f)
        {
            rVol = -rVol;
        }
        if (rVol > lVol)
        {
            pan = 1.0f - lVol / rVol;
        }
        else if (lVol > rVol)
        {
            pan = -1.0f + rVol / lVol;
        }
        else
        {
            pan = 0.0f;
        }
        float vol = lVol > rVol ? lVol : rVol;
        fx->SetVolume(voice->voiceHandle, vol);
        fx->SetPan(voice->voiceHandle, pan);
    }
}

void ENgcAudio::SetDiscErrorCallback(void (*cb)(bool)) { m_discErrorCallback = cb; }
