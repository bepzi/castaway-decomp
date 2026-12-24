#include "target/game/simulator/core/syncaudio.h"
#include "target/game/simulator/core/objectmodule.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_automutex.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/utility/e_clock.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/treesim_enums.h"
#include "common/engine/core/e_audio.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/resource/e_redithtreeset.h"
#include "common/engine/core/e_app.h"

#define SYNC_ERROR(error)     \
    do                        \
    {                         \
        mErrorCode = (error); \
        return kError;        \
    } while (0)

#define SYNC_ERROR_IF(condition, error) \
    do                                  \
    {                                   \
        if (condition)                  \
        {                               \
            mErrorCode = (error);       \
            return kError;              \
        }                               \
    } while (0)

SyncAudio* SyncAudio::s_pInstance = NULL;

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

    // RETAIL BUG: i counts pairs but runs to the number of voices, past the end of m_voices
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
                {
                    _pActualAudio->FreeVoice(rec->pVoice);
                }
                if (rec2->pVoice)
                {
                    _pActualAudio->FreeVoice(rec2->pVoice);
                }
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
    if (channelNumber >= 0 && channelNumber <= kNumChannels / 2)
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

bool SyncAudio::IsSoundChannelBound(int channelNumber)
{
    EAutoMutex am(mSyncAudioMutex);
    return m_voices[channelNumber * 2].bind;
}

EVoice* SyncAudio::GetSoundChannelVoice(int channelNumber)
{
    EAutoMutex am(mSyncAudioMutex);
    return m_voices[channelNumber * 2].pVoice;
}

void SyncAudio::SetSoundChannelVolume(int channelNumber, float leftVolume, float rightVolume)
{
    EAutoMutex am(mSyncAudioMutex);
    if (channelNumber >= 0 && channelNumber < kNumChannels / 2)
    {
        SyncSoundChannel* rec = &m_voices[channelNumber * 2];
        SyncSoundChannel* rec2 = &m_voices[channelNumber * 2 + 1];
        rec->leftVolume = leftVolume;
        rec->rightVolume = rightVolume;
        rec2->leftVolume = leftVolume;
        rec2->rightVolume = rightVolume;
    }
}

bool SyncAudio::PreloadSyncSample(unsigned int resNumber)
{
    EAutoMutex am(mSyncAudioMutex);

    bool rc = false;
    if (resNumber == 0)
    {
        return false;
    }

    int i = 0;
    do
    {
        SyncSoundSample* rec = &m_samples[i];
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
        if (rec->sampleID != resNumber)
        {
            continue;
        }

        foundRec = rec;
        requestCount++;
        if (rec->pResource)
        {
            pResourceFound = rec->pResource;
            loadCount++;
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

void SyncAudio::SetQueueActive(bool active)
{
    mQueueActive = active;
    mCachedCommandQueueLength = 0;
}

void SyncAudio::QueueSyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume)
{
    EAutoMutex am(mSyncAudioMutex);
    if (mCachedCommandQueueLength >= kCommandQueueSize)
    {
        return;
    }

    QueuedPlayCommand* pCommand = &mCachedCommandQueue[mCachedCommandQueueLength];
    pCommand->resNumber = resNumber;
    pCommand->channelNumber = channelNumber;
    pCommand->leftVolume = leftVolume;
    pCommand->rightVolume = rightVolume;
    mCachedCommandQueueLength++;
}

int SyncAudio::ReleaseAbandonedChannels()
{
    EAutoMutex am(mSyncAudioMutex);
    int numReleased = 0;
    for (int i = 0; i < kNumChannels; i++)
    {
        ChannelMap& map = mChannelMap[i];
        if (map.objectID == 0 || GetObjectModule()->GetObject(map.objectID))
        {
            continue;
        }

        for (int j = 0; j < kCommandQueueSize; j++)
        {
            if (mCachedCommandQueue[j].channelNumber == map.channel)
            {
                mCachedCommandQueue[j].resNumber = 0;
            }
        }

        ReleaseSoundChannel(map.channel);
        map.objectID = 0;
        map.channel = -1;
        numReleased++;
    }

    return numReleased;
}

void SyncAudio::UpdateCommandQueue()
{
    EAutoMutex am(mSyncAudioMutex);
    if (!mQueueActive)
    {
        return;
    }

    mTimeSinceLastPlay = mQueueTimer.GetSec();
    if (mTimeSinceLastPlay < mNextPlayCommandTime)
    {
        return;
    }

    mQueueTimer.Start();
    for (int i = 0; i < mPlayCommandQueueLength; i++)
    {
        QueuedPlayCommand& command = mPlayCommandQueue[i];
        ActuallyPlaySyncSample(command.resNumber, command.channelNumber * 2 + mPlayVoiceToggle, command.leftVolume,
                               command.rightVolume);
        mLastCommandQueue[i] = command;
    }

    mLastCommandQueueLength = mPlayCommandQueueLength;
    mPlayCommandQueueLength = 0;
    mPlayVoiceToggle = 1 - mPlayVoiceToggle;
    mSignalEdithSemaphore = true;
    mSyncMeasure++;
}

void SyncAudio::SwapCommandQueues()
{
    EAutoMutex am(mSyncAudioMutex);
    if (!mSignalEdithSemaphore)
    {
        return;
    }

    for (int i = 0; i < mCachedCommandQueueLength; i++)
    {
        const QueuedPlayCommand& command = mCachedCommandQueue[i];
        if (!IsLoadedSyncSample(command.resNumber))
        {
            return;
        }

        mPlayCommandQueue[i] = command;
    }

    mPlayCommandQueueLength = mCachedCommandQueueLength;
    mCachedCommandQueueLength = 0;
    mSyncMeasure++;
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalUnknown40, mSyncMeasure);
    mSignalEdithSemaphore = false;
}

void SyncAudio::PlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume)
{
    EAutoMutex am(mSyncAudioMutex);
    ActuallyPlaySyncSample(resNumber, channelNumber * 2, leftVolume, rightVolume);
}

void SyncAudio::ActuallyPlaySyncSample(unsigned int resNumber, int channelNumber, float leftVolume, float rightVolume)
{
    SyncSoundSample* p;
    SyncSoundSample* sampleRec;

    if (!_globals.Cheats.m_audioEnableSound)
    {
        return;
    }

    SyncSoundChannel* channelRec = &m_voices[channelNumber];
    if (!channelRec->pVoice)
    {
        return;
    }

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

    if (!found)
    {
        return;
    }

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

    channelRec->leftVolume *= _globals.m_pOptionsRecon->m_nSFXVolume / (float)OptionsRecon::kMaxVolume;
    channelRec->rightVolume *= _globals.m_pOptionsRecon->m_nSFXVolume / (float)OptionsRecon::kMaxVolume;

    EVoiceDesc desc;
    desc.SetPlaying(true);
    desc.SetLeftVolume(channelRec->leftVolume);
    desc.SetRightVolume(channelRec->rightVolume);
    desc.SetPitch(1.0f);

    _pActualAudio->SetVoiceState(channelRec->pVoice, desc);
}

void SyncAudio::CleanUpAllChannelsAndSamples()
{
    EAutoMutex am(mSyncAudioMutex);

    for (int i = 0; i < kNumChannels; i++)
    {
        SyncSoundChannel* rec = &m_voices[i];
        if (!rec->pVoice)
        {
            continue;
        }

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
        case kSyncCommandReserveChannel:
            SYNC_ERROR_IF(objectID == 0, kTreeErrorUnknown51);

            for (i = 0; i < kNumChannels; i++)
            {
                if (mChannelMap[i].objectID == 0)
                {
                    break;
                }
            }

            if (i == kNumChannels)
            {
                SYNC_ERROR(kTreeErrorNoSyncChannel);
            }

            channel = ReserveSoundChannel();
            if (channel == -1)
            {
                SYNC_ERROR(kTreeErrorNoSyncChannel);
            }

            mChannelMap[i].channel = channel;
            mChannelMap[i].objectID = objectID;
            break;

        case kSyncCommandPreloadSample:
            SYNC_ERROR_IF(sampleID == 0, kTreeErrorNoSyncSample);

            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID != sampleID)
                {
                    continue;
                }

                if (mSampleStatus[i].refCount > 0)
                {
                    mSampleStatus[i].refCount++;
                    return kTrueComplete;
                }

                mSampleStatus[i].sampleID = 0;
                break;
            }

            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID == 0)
                {
                    break;
                }
            }

            if (i == kNumChannels)
            {
                SYNC_ERROR(kTreeErrorTooManySyncSamples);
            }

            if (PreloadSyncSample(sampleID))
            {
                mSampleStatus[i].sampleID = sampleID;
                mSampleStatus[i].refCount += 1;
                return kTrueComplete;
            }

            return kFalseComplete;

        case kSyncCommandIsSampleLoaded:
            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID != sampleID)
                {
                    continue;
                }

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

            SYNC_ERROR(kTreeErrorSyncSampleNotLoaded);

        case kSyncCommandPlaySample:
        {
            if (channel < 0)
            {
                SYNC_ERROR_IF(channel < 0, kTreeErrorBadSyncChannel);
                return kFalseComplete;
            }

            if (sampleID == 0)
            {
                SYNC_ERROR_IF(sampleID == 0, kTreeErrorNoSyncSample);
            }

            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID != sampleID)
                {
                    continue;
                }

                if (!mSampleStatus[i].loaded)
                {
                    if (!IsLoadedSyncSample(sampleID))
                    {
                        SYNC_ERROR(kTreeErrorSyncSampleNotLoaded);
                    }

                    mSampleStatus[i].loaded = true;
                }

                break;
            }

            if (i == kNumChannels)
            {
                SYNC_ERROR(kTreeErrorSyncSampleNotLoaded);
            }

            float leftVolume = 1.0f;
            float rightVolume = 1.0f;
            PlaySyncSample(sampleID, channel, leftVolume, rightVolume);
            return kTrueComplete;
        }

        case kSyncCommandUnloadSample:
            if (sampleID == 0)
            {
                SYNC_ERROR_IF(sampleID == 0, kTreeErrorNoSyncSample);
                return kTrueComplete;
            }

            for (i = 0; i < kNumChannels; i++)
            {
                if (mSampleStatus[i].sampleID != sampleID)
                {
                    continue;
                }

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

            return kTrueComplete;

        case kSyncCommandReleaseChannel:
            if (channel < 0)
            {
                SYNC_ERROR_IF(channel < 0, kTreeErrorBadSyncChannel);
                return kTrueComplete;
            }

            for (i = 0; i < kNumChannels; i++)
            {
                if (mChannelMap[i].channel == channel)
                {
                    if (mChannelMap[i].channel != -1)
                    {
                        ReleaseSoundChannel(channel);
                        mChannelMap[i].channel = -1;
                        mChannelMap[i].objectID = 0;
                    }

                    break;
                }

                // RETAIL BUG: the loop ends after the first entry, channels of the other entries are never released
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

    mErrorCode = kTreeErrorNone;
}

int SyncAudio::GetErrorCode()
{
    int errorCode = mErrorCode;
    mErrorCode = kTreeErrorNone;
    return errorCode;
}
