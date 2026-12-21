#include "target/game/simulator/core/syncaudio.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_automutex.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/utility/e_clock.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/treesim_enums.h"
#include "common/engine/core/e_audio.h"

#include "common/engine/manager/e_resourceman.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/ngc/e_ngcaudio.h"

SyncAudio* SyncAudio::s_pInstance;

SyncAudio::SyncAudio()
{
    EAutoMutex am(mSyncAudioMutex);
    ClearEdithTrackingData();
    ClearCommandQueue();
}

SyncAudio::~SyncAudio() { CleanUpAllChannelsAndSamples(); }

int SyncAudio::ReserveSoundChannel()
{
    EAutoMutex am(mSyncAudioMutex);
    int rc = -1;
    int i = 0;
    // RETAIL BUG: i counts pairs but runs to the number of voices; from the seventh pair on, rec and rec2 are past
    // m_voices, in m_samples and the command queues
    do
    {
        SyncSoundChannel* rec = &m_voices[i * 2];
        SyncSoundChannel* rec2 = &m_voices[i * 2 + 1];
        if (rec->pVoice == NULL && rec2->pVoice == NULL)
        {
            rec->pVoice = _pActualAudio->AudioAllocVoice();
            rec2->pVoice = _pActualAudio->AudioAllocVoice();
            if (rec->pVoice && rec2->pVoice)
            {
                rc = i;
            }
            else
            {
                if (rec->pVoice)
                    _pActualAudio->FreeVoice(rec->pVoice);
                if (rec2->pVoice)
                    _pActualAudio->FreeVoice(rec2->pVoice);
            }
        }
        i++;
    } while (i < kNumChannels && rc == -1);
    return rc;
}

void SyncAudio::ReleaseSoundChannel(int channelNumber)
{
    EAutoMutex am(mSyncAudioMutex);
    // RETAIL BUG: pair 6 is past m_voices
    if (channelNumber >= 0 && channelNumber <= 6)
    {
        SyncSoundChannel* rec = &m_voices[channelNumber * 2];
        SyncSoundChannel* rec2 = &m_voices[channelNumber * 2 + 1];
        if (rec->pVoice)
        {
            if (rec->bind)
            {
                _pActualAudio->UnbindVoice(rec->pVoice);
                rec->bind = false;
            }
            _pActualAudio->FreeVoice(rec->pVoice);
            rec->pVoice = NULL;
            rec->leftVolume = 1.0f;
            rec->rightVolume = 1.0f;
        }
        // RETAIL BUG: the second block frees rec again where rec2 was meant; rec2's voice is never freed
        if (rec2->pVoice)
        {
            if (rec->bind)
            {
                _pActualAudio->UnbindVoice(rec->pVoice);
                rec->bind = false;
            }
            _pActualAudio->FreeVoice(rec->pVoice);
            rec->pVoice = NULL;
            rec->leftVolume = 1.0f;
            rec->rightVolume = 1.0f;
        }
    }
}

bool SyncAudio::PreloadSyncSample(unsigned int resNumber)
{
    SyncSoundSample* rec;
    EAutoMutex am(mSyncAudioMutex);
    bool rc = false;
    if (resNumber == 0)
    {
        return false;
    }
    rec = m_samples;
    int i = 0;
    do
    {
        if (rec->sampleID == 0)
        {
            rec->sampleID = resNumber;
            EResource* pRes = _pAudiosampleman->AddRefAsync(resNumber);
            rec->pResource = NULL;
            if (pRes)
            {
                rec->pResource = pRes;
            }
            rc = true;
        }
        i++;
        rec++;
    } while (i < kNumChannels && !rc);
    return rc;
}

bool SyncAudio::IsLoadedSyncSample(unsigned int resNumber)
{
    EAutoMutex am(mSyncAudioMutex);
    SyncSoundSample* foundRec = NULL;
    int requestCount = 0;
    int loadCount = 0;
    EResource* pResourceFound = NULL;
    for (int i = 0; i < kNumChannels; i++)
    {
        SyncSoundSample* rec = &m_samples[i];
        if (rec->sampleID == resNumber)
        {
            foundRec = rec;
            requestCount++;
            if (rec->pResource)
            {
                pResourceFound = rec->pResource;
                loadCount++;
            }
        }
    }
    if (requestCount > 0 && requestCount == loadCount)
    {
        return true;
    }
    if (foundRec == NULL)
    {
        return false;
    }
    if (pResourceFound == NULL)
    {
        pResourceFound = _pAudiosampleman->GetRef(foundRec->sampleID);
        if (pResourceFound == NULL)
        {
            return false;
        }
    }
    for (int i = 0; i < kNumChannels; i++)
    {
        SyncSoundSample* rec = &m_samples[i];
        if (rec->sampleID == resNumber)
        {
            rec->pResource = pResourceFound;
        }
    }
    return true;
}

void SyncAudio::UnloadSyncSample(unsigned int resNumber)
{
    EAutoMutex am(mSyncAudioMutex);
    SyncSoundSample* rec;
    int i = 0;
    bool found = false;
    do
    {
        rec = &m_samples[i];
        if (rec->sampleID == resNumber)
        {
            found = true;
        }
        i++;
    } while (i < kNumChannels && !found);
    if (found)
    {
        _pAudiosampleman->DelRefAsync(rec->sampleID, EResourceManager::ENABLE_CACHING);
        rec->sampleID = 0;
        rec->pResource = NULL;
    }
}

void SyncAudio::ClearCommandQueue()
{
    for (int i = 0; i < kCommandQueueSize; i++)
    {
        mCommandQueue0[i].channelNumber = -1;
        mCommandQueue0[i].leftVolume = 0.0f;
        mCommandQueue0[i].rightVolume = 0.0f;
        mCommandQueue0[i].resNumber = 0;
        mCommandQueue1[i].channelNumber = -1;
        mCommandQueue1[i].leftVolume = 0.0f;
        mCommandQueue1[i].rightVolume = 0.0f;
        mCommandQueue1[i].resNumber = 0;
        mLastCommandQueue[i].channelNumber = -1;
        mLastCommandQueue[i].leftVolume = 0.0f;
        mLastCommandQueue[i].rightVolume = 0.0f;
        mLastCommandQueue[i].resNumber = 0;
    }
    mPlayCommandQueue = mCommandQueue0;
    mCachedCommandQueue = mCommandQueue1;
    mPlayCommandQueueLength = 0;
    mCachedCommandQueueLength = 0;
    mLastCommandQueueLength = 0;
    mPlayVoiceToggle = 0;
    mSignalEdithSemaphore = false;
    mQueueActive = false;
    mTimeSinceLastPlay = 0.0f;
}

void SyncAudio::PlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume)
{
    EAutoMutex am(mSyncAudioMutex);
    ActuallyPlaySyncSample(resNumber, channelNumber * 2, leftVolume, rightVolume);
}

void SyncAudio::RestartQueueTimer(EClock& timer)
{
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalHour, 0);
    E_ASSERT(timer.GetSec());
    timer.Start();
    GetObjectModule();
}

void SyncAudio::ActuallyPlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume)
{
    SyncSoundSample* p;
    SyncSoundSample* sampleRec;
    if (_globals.Cheats.m_audioEnableSound)
    {
        SyncSoundChannel* channelRec = &m_voices[channelNumber];
        if (channelRec->pVoice)
        {
            p = m_samples;
            int i = 0;
            bool found = false;
            do
            {
                sampleRec = p;
                if (sampleRec->sampleID == resNumber && sampleRec->pResource)
                {
                    found = true;
                }
                i++;
                p++;
            } while (i < kNumChannels && !found);
            if (found)
            {
                if (channelRec->bind)
                {
                    _pActualAudio->UnbindVoice(channelRec->pVoice);
                }
                _pActualAudio->AudioBindVoice(channelRec->pVoice, sampleRec->sampleID);
                channelRec->bind = true;
                if (leftVolume >= 0.0f && leftVolume <= 1.0f)
                {
                    channelRec->leftVolume = leftVolume;
                }
                else
                {
                    channelRec->leftVolume = 1.0f;
                }
                if (rightVolume >= 0.0f && rightVolume <= 1.0f)
                {
                    channelRec->rightVolume = rightVolume;
                }
                else
                {
                    channelRec->rightVolume = 1.0f;
                }
                channelRec->leftVolume *= _globals.m_pOptionsRecon->m_nSFXVolume / 10.0f;
                channelRec->rightVolume *= _globals.m_pOptionsRecon->m_nSFXVolume / 10.0f;
                EVoiceDesc desc;
                desc.SetPlaying(true);
                desc.SetLeftVolume(channelRec->leftVolume);
                desc.SetRightVolume(channelRec->rightVolume);
                desc.SetPitch(1.0f);
                _pActualAudio->SetVoiceState(channelRec->pVoice, desc);
            }
        }
    }
}

void SyncAudio::CleanUpAllChannelsAndSamples()
{
    EAutoMutex am(mSyncAudioMutex);
    for (int i = 0; i < kNumChannels; i++)
    {
        SyncSoundChannel* rec = &m_voices[i];
        if (rec->pVoice)
        {
            if (rec->bind)
            {
                _pActualAudio->UnbindVoice(rec->pVoice);
                rec->bind = false;
            }
            _pActualAudio->FreeVoice(rec->pVoice);
            rec->pVoice = NULL;
            rec->leftVolume = 1.0f;
            rec->rightVolume = 1.0f;
        }
    }
    for (int i = 0; i < kNumChannels; i++)
    {
        SyncSoundSample* srec = &m_samples[i];
        if (srec->sampleID != 0)
        {
            _pAudiosampleman->DelRefAsync(srec->sampleID, EResourceManager::ENABLE_CACHING);
            srec->sampleID = 0;
            srec->pResource = NULL;
        }
    }
    ClearEdithTrackingData();
    ClearCommandQueue();
}

TreeReturnCode SyncAudio::TrySyncAudio(short command, int sampleID, short objectID, short& channel)
{
    int i;
    switch (command)
    {
        case 0:
            if (objectID == 0)
            {
                mErrorCode = kTreeErrorUnknown51;
                return kError;
            }
            for (i = 0; i < kNumChannels; i++)
            {
                if (mChannelMap[i].objectID == 0)
                    break;
            }
            if (i == kNumChannels)
            {
                mErrorCode = kTreeErrorNoSyncChannel;
                return kError;
            }
            channel = ReserveSoundChannel();
            if (channel == -1)
            {
                mErrorCode = kTreeErrorNoSyncChannel;
                return kError;
            }
            mChannelMap[i].channel = channel;
            mChannelMap[i].objectID = objectID;
            break;
        case 1:
            if (sampleID == 0)
            {
                mErrorCode = kTreeErrorNoSyncSample;
                return kError;
            }
            for (i = 0; i < kNumChannels; i++)
            {
                if (sampleID == mSampleStatus[i].sampleID)
                {
                    if (mSampleStatus[i].refCount > 0)
                    {
                        mSampleStatus[i].refCount++;
                        return kTrueComplete;
                    }
                    mSampleStatus[i].sampleID = 0;
                    break;
                }
            }
            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID == 0)
                    break;
            }
            if (i == kNumChannels)
            {
                mErrorCode = kTreeErrorTooManySyncSamples;
                return kError;
            }
            if (PreloadSyncSample(sampleID))
            {
                mSampleStatus[i].sampleID = sampleID;
                mSampleStatus[i].refCount += 1;
                return kTrueComplete;
            }
            return kFalseComplete;
        case 2:
            for (i = 0; i < kNumChannels; i++)
            {
                if (sampleID == mSampleStatus[i].sampleID)
                {
                    if (mSampleStatus[i].loaded)
                    {
                        return kTrueComplete;
                    }
                    if (IsLoadedSyncSample(sampleID))
                    {
                        mSampleStatus[i].loaded = true;
                        return kTrueComplete;
                    }
                    return kFalseComplete;
                }
            }
            mErrorCode = kTreeErrorSyncSampleNotLoaded;
            return kError;
        case 3:
            if (channel < 0)
            {
                if (channel < 0)
                {
                    mErrorCode = kTreeErrorBadSyncChannel;
                    return kError;
                }
                return kFalseComplete;
            }
            if (sampleID == 0)
            {
                if (sampleID == 0)
                {
                    mErrorCode = kTreeErrorNoSyncSample;
                    return kError;
                }
            }
            for (i = 0; i < kNumChannels; i++)
            {
                if (sampleID == mSampleStatus[i].sampleID)
                {
                    if (!mSampleStatus[i].loaded)
                    {
                        if (!IsLoadedSyncSample(sampleID))
                        {
                            mErrorCode = kTreeErrorSyncSampleNotLoaded;
                            return kError;
                        }
                        mSampleStatus[i].loaded = true;
                    }
                    break;
                }
            }
            if (i == kNumChannels)
            {
                mErrorCode = kTreeErrorSyncSampleNotLoaded;
                return kError;
            }
            {
                float leftVolume = 1.0f;
                float rightVolume = 1.0f;
                PlaySyncSample(sampleID, channel, leftVolume, rightVolume);
            }
            return kTrueComplete;
        case 4:
            if (sampleID == 0)
            {
                if (sampleID == 0)
                {
                    mErrorCode = kTreeErrorNoSyncSample;
                    return kError;
                }
                return kTrueComplete;
            }
            for (i = 0; i < kNumChannels; i++)
            {
                if (sampleID == mSampleStatus[i].sampleID)
                {
                    if (mSampleStatus[i].refCount > 0)
                    {
                        mSampleStatus[i].refCount -= 1;
                        if (mSampleStatus[i].refCount <= 0)
                        {
                            UnloadSyncSample(sampleID);
                            mSampleStatus[i].sampleID = 0;
                            mSampleStatus[i].loaded = false;
                        }
                    }
                    break;
                }
            }
            return kTrueComplete;
        case 5:
            if (channel < 0)
            {
                if (channel < 0)
                {
                    mErrorCode = kTreeErrorBadSyncChannel;
                    return kError;
                }
                return kTrueComplete;
            }
            if (channel == mChannelMap[0].channel)
            {
                if (mChannelMap[0].channel != -1)
                {
                    ReleaseSoundChannel(channel);
                    mChannelMap[0].channel = -1;
                    mChannelMap[0].objectID = 0;
                }
            }
            else
            {
                return kTrueComplete;
            }
    }
    return kTrueComplete;
}

void SyncAudio::ClearEdithTrackingData()
{
    for (int i = 0; i < kNumChannels; i++)
    {
        mChannelMap[i].objectID = 0;
        mChannelMap[i].channel = -1;
    }
    for (int i = 0; i < kNumChannels; i++)
    {
        mSampleStatus[i].loaded = false;
        mSampleStatus[i].refCount = 0;
        mSampleStatus[i].sampleID = 0;
    }
    mErrorCode = 0;
}

int SyncAudio::GetErrorCode()
{
    int errorCode = mErrorCode;
    mErrorCode = 0;
    return errorCode;
}
