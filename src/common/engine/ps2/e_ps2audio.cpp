#include <eekernel.h>
#include <stdlib.h>
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/ps2/e_ps2shader.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2retainedrc.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/core/e_app.h"
#include "common/engine/ps2/e_ps2audio.h"
#include "common/engine/ps2/e_ps2audiosampleman.h"
#include "common/engine/ps2/e_ps2raudiosample.h"
#include "common/engine/ps2/e_ps2movie.h"
#include "common/engine/ps2/ps2discfileman.h"
#include "common/engine/manager/e_audiostreamman.h"
#include "common/base/core/e_chunkpool.h"
#include "common/base/core/e_file.h"

static const int kEventClientsPerChunk = 8;

static TChunkPool<EAudioEventClient, kEventClientsPerChunk> s_eventClientPool;
static int s_unknownThreadId;

EPs2Audio _ps2Audio;
EAudio* _pActualAudio = NULL;

inline void* EAudioEventClient::operator new(size_t) { return s_eventClientPool.Alloc(); }

inline void EAudioEventClient::operator delete(void* p)
{
    if (p)
    {
        s_eventClientPool.Free(p);
    }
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

void EReleasedSample::Release()
{
    if (pSample)
    {
        pSample->DelRef();
        pSample = NULL;
    }
}

void EVoice::Reset()
{
    bInUse = false;
    pitch = 1.0f;
    volumeR = 1.0f;
    volumeL = 1.0f;
    bIsPlaying = false;
    bIsSilent = false;
}

EAudio::~EAudio() {}

EPs2Audio::EPs2Audio()
{
    _pActualAudio = this;
    m_unknownA8 = 0;
    m_bInitialized = false;
    m_unknown758 = 0;
    m_pMusicFile = NULL;
    m_bMusicPlaying = false;

    m_unknownB0[1] = 0;
    m_unknownB0[0] = 0;
    m_unknownB0[3] = 0;
    m_unknownB0[2] = 0;

    m_pendingMessages = 0;
    m_pEventClients = NULL;
    m_pReleasedSamples = NULL;
    m_musicPan = 0.0f;
    m_movieMode = false;
    m_lastVoiceIndex = kNumVoices - 1;
    m_musicVolumeLeft = SOUND_MAX_VOLUME;
    m_musicVolumeRight = SOUND_MAX_VOLUME;
}

EPs2Audio::~EPs2Audio() {}

void EPs2Audio::Shutdown()
{
    if (!m_bInitialized)
    {
        return;
    }

    Flush(true);
    if (s_unknownThreadId)
    {
        TerminateThread(s_unknownThreadId);
        DeleteThread(s_unknownThreadId);
    }
    Suspend();
    Destroy();
    m_bInitialized = false;
}

void EPs2Audio::InitAudio()
{
    m_bInitialized = true;
    m_msgQueue.Create(kMsgQueueSize);
    m_clock.Start();

    SetName("Audio");
    if (Create(kThreadPriority, kThreadStackSize, NULL))
    {
        Start();
    }
}

unsigned char EPs2Audio::GetIndexFromVoice(EVoice* voice) { return voice - m_voices; }

EVoice* EPs2Audio::GetVoiceFromIndex(unsigned char index) { return &m_voices[index]; }

static void Trace(const char*, ...) {}

void EPs2Audio::Update()
{
    CountDownReleasedSamples();
    if (m_pReleasedSamples)
    {
        m_voiceMutex.Acquire(ESyncObject::kWaitForever);

        EReleasedSample* pExpiredSamples = NULL;
        EReleasedSample* pPrevious = NULL;
        EReleasedSample* pReleased = m_pReleasedSamples;
        while (pReleased)
        {
            if (pReleased->numUpdatesLeft <= 0)
            {
                if (pPrevious)
                {
                    pPrevious->pNext = pReleased->pNext;
                }
                else
                {
                    m_pReleasedSamples = pReleased->pNext;
                }

                pReleased->pNext = pExpiredSamples;
                pExpiredSamples = pReleased;
                pReleased = pPrevious ? pPrevious->pNext : m_pReleasedSamples;
            }
            else
            {
                pPrevious = pReleased;
                pReleased = pReleased->pNext;
            }
        }

        m_voiceMutex.Release();

        for (pReleased = pExpiredSamples; pReleased; pReleased = pReleased->pNext)
        {
            pReleased->Release();
        }

        m_voiceMutex.Acquire(ESyncObject::kWaitForever);
        pReleased = pExpiredSamples;
        while (pExpiredSamples)
        {
            pExpiredSamples = pExpiredSamples->pNext;
            delete pReleased;
            pReleased = pExpiredSamples;
        }
        m_voiceMutex.Release();
    }

    for (int i = 0; i < kNumVoices; i++)
    {
        if (m_voices[i].bIsPlaying && m_voices[i].bInUse && m_voices[i].channel >= 0)
        {
            m_voices[i].bIsPlaying = _discFileMan.IsChannelPlaying(m_voices[i].channel);
        }
    }

    if (m_bMusicPlaying && m_pMusicFile)
    {
        EPs2DiscFileInfo info;
        info = _discFileMan.GetFileInfo((unsigned int)m_pMusicFile->GetSystemHandle(), false);
        if (info.m_state != EPs2DiscFileInfo::kStatePlaying)
        {
            if (m_bMusicPlaying)
            {
                Trace("EPs2Audio::Update() -- Music is now flagged as not playing (thread %x) \n", GetThreadId());
            }
            m_bMusicPlaying = false;
        }
        else if (!m_bMusicPlaying)
        {
            Trace("EPs2Audio::Update() -- Music is playing however m_bPlaying is false (thread %x)\n", GetThreadId());
        }
    }
}

inline int GetMagnitude(int volume) { return volume < 0 ? -volume : volume; }

inline bool IsPhaseInverted(int volumeLeft, int volumeRight)
{
    bool bInverted = false;
    if (GetMagnitude(volumeRight) < GetMagnitude(volumeLeft))
    {
        if (volumeLeft < 0)
        {
            bInverted = true;
        }
    }
    else if (volumeRight < 0)
    {
        bInverted = true;
    }
    return bInverted;
}

void EPs2Audio::UpdateMusicVolume()
{
    bool bSurround = false;
    int volumeRight = m_musicVolume;
    int volumeLeft = volumeRight;
    float pan = m_musicPan;
    if (pan < -1.0f)
    {
        bSurround = true;
        pan = -2.0f - pan;
    }
    else if (pan > 1.0f)
    {
        bSurround = true;
        pan = 2.0f - pan;
    }

    if (pan <= 0.0f)
    {
        volumeRight += (int)(volumeRight * pan);
    }
    else
    {
        volumeLeft = volumeRight - (int)(volumeRight * pan);
    }

    if (bSurround)
    {
        if (m_musicVolumeLeft < 0 || (m_musicVolumeRight >= 0 && volumeRight >= volumeLeft))
        {
            volumeLeft = -volumeLeft;
        }
        else
        {
            volumeRight = -volumeRight;
        }
    }
    else if (IsPhaseInverted(m_musicVolumeLeft, m_musicVolumeRight))
    {
        volumeLeft = -volumeLeft;
        volumeRight = -volumeRight;
    }

    m_musicVolumeLeft = volumeLeft;
    m_musicVolumeRight = volumeRight;

    volumeLeft &= SOUND_VOLUME_MASK;
    volumeRight &= SOUND_VOLUME_MASK;
    if (m_pMusicFile)
    {
        _discFileMan.SetVolume(volumeLeft, volumeRight, (int)m_pMusicFile->GetSystemHandle());
    }
    else
    {
        _discFileMan.SetVolume(volumeLeft, volumeRight, EPs2DiscFileManager::kDefaultVolumeHandle);
    }
}

void EPs2Audio::Main()
{
    unsigned int message;
    while (true)
    {
        while (m_msgQueue.Receive(&message, true))
        {
            switch (message)
            {
                case kMessageVoice:
                    break;
                case kMessageMusicVolume:
                    ClearMessagePending(kMessageMusicVolume);
                    UpdateMusicVolume();
                    break;
                case kMessage_Unknown2:
                    ClearMessagePending(kMessage_Unknown2);
                    break;
                case kMessageStopMusic:
                    ClearMessagePending(kMessageStopMusic);
                    ProcessStopMusic();
                    break;

                default:
                {
                    EAutoMutex threadLock(m_threadMutex);
                    EVoiceMessage* pVoiceMessage = (EVoiceMessage*)message;
                    ProcessVoiceMessage(pVoiceMessage);

                    EAutoMutex voiceLock(m_voiceMutex);
                    delete pVoiceMessage;
                    break;
                }
            }
        }
    }
}

void EPs2Audio::ProcessStopMusic()
{
    EAutoMutex lock(m_musicMutex);
    if (m_bMusicPlaying && m_pMusicFile)
    {
        EPs2DiscFileInfo info;
        info.m_structSize = sizeof(info);
        info.m_fields = EPs2DiscFileInfo::kFieldPriority;
        info.m_priority = kStoppingMusicPriority;
        info.m_handle = (unsigned int)m_pMusicFile->GetSystemHandle();
        _discFileMan.SetFileInfo(info, true, true);
    }
    if (m_pMusicFile)
    {
        _discFileMan.Stop((unsigned int)m_pMusicFile->GetSystemHandle(), true);
    }

    m_bMusicPlaying = false;
    Trace("EPs2Audio::StopMusic() -- m_bPlaying is now set to false. (thread %x)\n", GetThreadId());
    m_pMusicFile = NULL;
}

void EPs2Audio::PlayMusic(const EPMDesc& desc)
{
    EAutoMutex lock(m_musicMutex);
    m_unknown758 = 0;
    m_pMusicFile = NULL;
    m_bMusicPlaying = false;

    unsigned int pos;
    unsigned int len;
    if (_audiostreamman.LookupId(desc.uAudioStreamID, pos, len))
    {
        m_pMusicFile = _audiostreamman.GetArchiveFile();
        m_bMusicLooping = desc.bLooping;
        m_musicStart = pos;
        m_musicEnd = pos + len - 1;

        m_musicLoopStart = desc.sLoopStartOffset + pos;
        if (desc.sLoopEndOffset < 0)
        {
            m_musicLoopEnd = m_musicEnd;
        }
        else
        {
            m_musicLoopEnd = desc.sLoopEndOffset + pos;
        }

        EPs2DiscFileInfo info;
        info.m_structSize = sizeof(info);
        info.m_fields = EPs2DiscFileInfo::kFieldMode | EPs2DiscFileInfo::kFieldPriority |
                        EPs2DiscFileInfo::kFieldOffset | EPs2DiscFileInfo::kFieldLooping |
                        EPs2DiscFileInfo::kFieldLoopStart | EPs2DiscFileInfo::kFieldLoopEnd;
        info.m_priority = kMusicPriority;
        info.m_mode = EPs2DiscFileInfo::kModeToIop;
        info.m_looping = m_bMusicLooping;
        info.m_loopStart = m_musicLoopStart;
        info.m_loopEnd = m_musicLoopEnd;
        info.m_offset = m_musicStart;
        info.m_handle = (unsigned int)m_pMusicFile->GetSystemHandle();
        _discFileMan.SetFileInfo(info, true, true);

        EPs2DiscReadRequest request;
        request.m_structSize = sizeof(request);
        request.m_fields = EPs2DiscFileInfo::kFieldMode;
        request.m_mode = EPs2DiscFileInfo::kModeFastLoad;
        request.m_flags = EPs2DiscReadRequest::kFlag_Unknown1;
        request.m_handle = (unsigned int)m_pMusicFile->GetSystemHandle();
        _discFileMan.Play(request, 0, 0);
        m_bMusicPlaying = !desc.bPaused;
    }
}

void EPs2Audio::StopMusic()
{
    EAutoMutex lock(m_musicMutex);
    if (SetMessagePending(kMessageStopMusic))
    {
        SendMessage(kMessageStopMusic, NULL);
    }
}

void EPs2Audio::PauseMusic()
{
    m_bMusicPlaying = false;
    Trace("EPs2Audio::PauseMusic() -- m_bPlaying is now set to false. (thread %x)\n", GetThreadId());
    if (m_pMusicFile)
    {
        _discFileMan.Pause((unsigned int)m_pMusicFile->GetSystemHandle());
    }
}

void EPs2Audio::ResumeMusic()
{
    EAutoMutex lock(m_musicMutex);
    if (m_pMusicFile && m_bMusicPlaying == false)
    {
        EPs2DiscFileInfo info;
        info.m_structSize = sizeof(info);
        info.m_fields = EPs2DiscFileInfo::kFieldPriority;
        info.m_priority = kResumedMusicPriority;
        info.m_handle = (unsigned int)m_pMusicFile->GetSystemHandle();
        _discFileMan.SetFileInfo(info, true, true);

        m_bMusicPlaying = true;
        Trace("EPs2Audio::ResumeMusic() -- m_bPlaying is now set to true. (thread %x)\n", GetThreadId());
        if (m_pMusicFile)
        {
            _discFileMan.Resume((unsigned int)m_pMusicFile->GetSystemHandle());
        }
    }
}

void EPs2Audio::SetMusicVolume(float volume)
{
    EAutoMutex lock(m_musicMutex);
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    m_musicVolume = (int)(volume * SOUND_MAX_VOLUME);

    if (SetMessagePending(kMessageMusicVolume))
    {
        SendMessage(kMessageMusicVolume, NULL);
    }
}

float EPs2Audio::GetMusicVolume() { return m_musicVolume * (1.0f / SOUND_MAX_VOLUME); }

void EPs2Audio::SetMusicPan(float pan)
{
    EAutoMutex lock(m_musicMutex);
    m_musicPan = pan;
    if (SetMessagePending(kMessageMusicVolume))
    {
        SendMessage(kMessageMusicVolume, NULL);
    }
}

float EPs2Audio::GetMusicPan() { return m_musicPan; }

bool EPs2Audio::IsPlayingMusic() { return m_bMusicPlaying; }

int EPs2Audio::GetNumMessages()
{
    EAutoMutex lock(m_voiceMutex);
    int numMessages = m_msgQueue.GetCount();
    return numMessages;
}

void EPs2Audio::SendMessage(MessageType type, EVoiceMessage* pVoiceMessage)
{
    EAutoMutex lock(m_sendMutex);
    m_msgQueue.Send(pVoiceMessage ? (unsigned int)pVoiceMessage : type, true);
    m_msgQueue.Send(0, true);
}

bool EPs2Audio::SetMessagePending(MessageType type)
{
    EAutoMutex lock(m_voiceMutex);
    unsigned int pendingMessages = m_pendingMessages;
    m_pendingMessages |= type;
    return !(pendingMessages & type);
}

void EPs2Audio::ClearMessagePending(MessageType type)
{
    EAutoMutex lock(m_voiceMutex);
    m_pendingMessages &= ~type;
}

void EPs2Audio::Flush(bool bWait)
{
    if (bWait)
    {
        while (GetNumMessages())
        {
            EAutoMutex lock(m_threadMutex);
        }
    }
}

void EPs2Audio::AddEvent(EA_EVENT event, EMsgQueue& msgQueue, unsigned int message)
{
    EAutoMutex lock(m_voiceMutex);
    EAudioEventClient* pClient = new EAudioEventClient;
    pClient->pMsgQueue = &msgQueue;
    pClient->pNext = m_pEventClients;
    pClient->message = message;
    pClient->event = event;
    m_pEventClients = pClient;
}

void EPs2Audio::RemoveEvent(EA_EVENT event, EMsgQueue& msgQueue, unsigned int message)
{
    EAutoMutex lock(m_voiceMutex);
    EAudioEventClient* pPrevious = NULL;
    for (EAudioEventClient* pClient = m_pEventClients; pClient; pClient = pClient->pNext)
    {
        if (pClient->event == event && pClient->pMsgQueue == &msgQueue && pClient->message == message)
        {
            if (pPrevious)
            {
                pPrevious->pNext = pClient->pNext;
            }
            else
            {
                m_pEventClients = pClient->pNext;
            }
            delete pClient;
            break;
        }
        pPrevious = pClient;
    }
}

void EPs2Audio::CountDownReleasedSamples()
{
    if (!m_pReleasedSamples)
    {
        return;
    }

    EAutoMutex lock(m_voiceMutex);
    for (EReleasedSample* pReleased = m_pReleasedSamples; pReleased; pReleased = pReleased->pNext)
    {
        if (pReleased->numUpdatesLeft > 0)
        {
            pReleased->numUpdatesLeft--;
        }
    }
}

void EPs2Audio::ProcessVoiceMessage(EVoiceMessage* pMessage)
{
    int volumeLeft = 0;
    int volumeRight = 0;
    int pitch = 0;
    EPs2VagHeader header;
    int index = pMessage->voiceIndex;

    m_voiceMutex.Acquire(ESyncObject::kWaitForever);
    ERSampledata* pSample = pMessage->pSample;

    if (pMessage->desc.mask & EVoiceDesc::kMaskPlaying)
    {
        m_voices[index].bIsPlaying = pMessage->desc.bPlaying;
    }
    if (pMessage->desc.mask & EVoiceDesc::kMaskLeftVolume)
    {
        m_voices[index].volumeL = pMessage->desc.volumeL;
    }
    if (pMessage->desc.mask & EVoiceDesc::kMaskRightVolume)
    {
        m_voices[index].volumeR = pMessage->desc.volumeR;
    }
    if (pMessage->desc.mask & EVoiceDesc::kMaskPitch)
    {
        m_voices[index].pitch = pMessage->desc.pitch;
    }

    if (m_voices[index].pPendingMessage == pMessage)
    {
        m_voices[index].pPendingMessage = NULL;
    }

    EVoice voice = m_voices[index];
    if (pSample)
    {
        m_voices[index].pSample = pSample;
    }
    else
    {
        pSample = m_voices[index].pSample;
    }

    float leftMagnitude;
    float rightMagnitude;
    if (!pSample)
    {
        leftMagnitude = 0.0f;
        rightMagnitude = 0.0f;
    }
    else
    {
        header = *pSample->m_pHeader;
        m_voices[index].bIsSilent = header.m_spuAddress == EPs2AudioSampleManager::kNoSampleAddress;

        leftMagnitude = voice.volumeL;
        if (leftMagnitude < 0.0f)
        {
            leftMagnitude = -leftMagnitude;
        }
        volumeLeft = (int)(leftMagnitude * header.m_volumeLeft);

        rightMagnitude = voice.volumeR;
        if (rightMagnitude < 0.0f)
        {
            rightMagnitude = -rightMagnitude;
        }
        volumeRight = (int)(rightMagnitude * header.m_volumeRight);

        pitch = (int)(voice.pitch * header.m_pitch);

        if ((unsigned int)volumeLeft > SOUND_MAX_VOLUME)
        {
            volumeLeft = SOUND_MAX_VOLUME;
        }
        if ((unsigned int)volumeRight > SOUND_MAX_VOLUME)
        {
            volumeRight = SOUND_MAX_VOLUME;
        }

        if (voice.volumeR < 0.0f)
        {
            volumeRight = SOUND_VOLUME_MASK - volumeRight;
        }
        if (voice.volumeL < 0.0f)
        {
            volumeLeft = SOUND_VOLUME_MASK - volumeLeft;
        }
    }

    m_voiceMutex.Release();

    if (!m_voices[index].bIsSilent)
    {
        if (pSample)
        {
            m_voices[index].channel = index;
            _discFileMan.SetChannelVolume(index, volumeLeft, volumeRight);
            _discFileMan.SetChannelPitch(m_voices[index].channel, pitch);
            if (pMessage->pSample)
            {
                _discFileMan.SetSampleAddress(index, header.m_spuAddress);
            }
        }

        if (pMessage->desc.mask & EVoiceDesc::kMaskPlaying)
        {
            if (pSample)
            {
                _ps2AudioSampleMan.LogSamplePlay(pSample);
            }

            if (pMessage->desc.bPlaying)
            {
                if (pSample)
                {
                    if (m_voices[index].channel == EVoice::kNoChannel)
                    {
                        m_voices[index].channel = _discFileMan.AllocChannel();
                    }
                    _discFileMan.PlaySample(index, m_voices[index].channel, pSample->m_bLooping, volumeLeft,
                                            volumeRight, pitch, 0, 0);
                    m_clock.Start();
                }
            }
            else if (m_voices[index].channel >= 0)
            {
                _discFileMan.StopChannel(m_voices[index].channel);
                m_voices[index].channel = index;
            }
        }
    }

    if (pMessage->bUnbind)
    {
        m_voiceMutex.Acquire(ESyncObject::kWaitForever);
        if (pSample)
        {
            EReleasedSample* pReleased = new EReleasedSample;
            pReleased->pNext = m_pReleasedSamples;
            m_pReleasedSamples = pReleased;
            pReleased->numUpdatesLeft = EReleasedSample::kNumUpdatesToKeep;
            pReleased->pSample = pSample;

            m_voices[index].pSample = NULL;
            m_voices[index].channel = index;
            _discFileMan.RemoveSample(index);
        }
        m_voiceMutex.Release();
    }
}

EVoice* EPs2Audio::AudioAllocVoice()
{
    int numChecked = 0;
    EVoice* pVoice = NULL;
    EAutoMutex lock(m_voiceMutex);

    int index = m_lastVoiceIndex + 1;
    if (index < kNumVoices)
    {
        do
        {
            if (!m_voices[index].bInUse)
            {
                pVoice = &m_voices[index];
                goto found;
            }
            index++;
            numChecked++;
        } while (index < kNumVoices);
    }

    index = 0;
    if (numChecked < kNumVoices)
    {
        do
        {
            if (!m_voices[index].bInUse)
            {
                pVoice = &m_voices[index];
                break;
            }
            index++;
            numChecked++;
        } while (index < kNumVoices && numChecked < kNumVoices);
    }

found:
    if (pVoice)
    {
        pVoice->bInUse = true;
        pVoice->pitch = 1.0f;
        pVoice->volumeR = 1.0f;
        pVoice->volumeL = 1.0f;
        pVoice->channel = index;
        m_lastVoiceIndex = index;
    }

    return pVoice;
}

void EPs2Audio::FreeVoice(EVoice* voice)
{
    UnbindVoice(voice);
    voice->bInUse = false;
}

void EPs2Audio::UnbindVoice(EVoice* volatile voice)
{
    int index = voice - m_voices;
    EVoiceMessage* pMessage = new EVoiceMessage;
    EVoiceDesc& desc = pMessage->desc;
    pMessage->voiceIndex = index;
    desc.SetPlaying(false);
    pMessage->bUnbind = true;
    voice->pPendingMessage = NULL;
    SendMessage(kMessageVoice, pMessage);
}

void EPs2Audio::AudioBindVoice(EVoice* voice, unsigned int sampleResID)
{
    int index = voice - m_voices;
    ERSampledata* pSample = sampleResID ? _pAudiosampleman->AddRef(sampleResID, NULL, 0) : NULL;
    UnbindVoice(voice);

    EVoiceMessage* pMessage = new EVoiceMessage;
    pMessage->voiceIndex = index;
    pMessage->pSample = pSample;
    SendMessage(kMessageVoice, pMessage);
}

void EPs2Audio::GetVoiceState(EVoice* voice, EVoiceDesc& desc)
{
    desc.mask = EVoiceDesc::kMaskAll;
    if (voice->pSample)
    {
        desc.bLooping = voice->pSample->m_bLooping;
    }
    else
    {
        desc.bLooping = false;
    }

    desc.bPlaying = voice->bIsPlaying;
    if (!desc.bPlaying)
    {
        m_voiceMutex.Acquire(ESyncObject::kWaitForever);
        EVoiceMessage* pMessage = voice->pPendingMessage;
        desc.bPlaying = pMessage && (pMessage->desc.mask & EVoiceDesc::kMaskPlaying) && pMessage->desc.bPlaying;
        if (!desc.bPlaying && voice->channel >= 0)
        {
            desc.bPlaying = _discFileMan.IsChannelPlaying(voice->channel);
        }
        m_voiceMutex.Release();
    }

    desc.pitch = voice->pitch;
    desc.volumeL = voice->volumeL;
    desc.volumeR = voice->volumeR;
}

void EPs2Audio::SetVoiceState(EVoice* voice, const EVoiceDesc& desc)
{
    int index = voice - m_voices;
    EVoiceMessage* pMessage;
    {
        EAutoMutex lock(m_voiceMutex);
        pMessage = voice->pPendingMessage;
        if (pMessage)
        {
            if (desc.mask & EVoiceDesc::kMaskLeftVolume)
            {
                pMessage->desc.mask |= EVoiceDesc::kMaskLeftVolume;
                pMessage->desc.volumeL = desc.volumeL;
            }
            if (desc.mask & EVoiceDesc::kMaskRightVolume)
            {
                pMessage->desc.mask |= EVoiceDesc::kMaskRightVolume;
                pMessage->desc.volumeR = desc.volumeR;
            }
            if (desc.mask & EVoiceDesc::kMaskPitch)
            {
                pMessage->desc.mask |= EVoiceDesc::kMaskPitch;
                pMessage->desc.pitch = desc.pitch;
            }
            if (desc.mask & EVoiceDesc::kMaskPlaying)
            {
                pMessage->desc.mask |= EVoiceDesc::kMaskPlaying;
                pMessage->desc.bPlaying = desc.bPlaying;
            }
        }
    }

    if (pMessage)
    {
        return;
    }

    pMessage = new EVoiceMessage;
    pMessage->voiceIndex = index;
    pMessage->desc = desc;
    pMessage->pSample = NULL;
    voice->pPendingMessage = pMessage;
    SendMessage(kMessageVoice, pMessage);
}
