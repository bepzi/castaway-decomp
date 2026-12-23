#include "target/game/simulator/core/gzsndsys.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/resource/e_resloader.h"
#include "target/game/global.h"
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/simulator.h"
#include <EASTL/vector.h>

#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2audio.h"
#endif

static cGZSndSys* _gzSndSys;
cIGZSndSys* g_pSndSys;
cGZSnd* cGZSndSys::g_soundThatIsLoading;

static const float kMillisecondsPerTick = 33.0f;
static const int kMinFadeMilliseconds = 50;
static const float kMusicFadeOutMilliseconds = 25.0f;
static const float kMusicFadeInMilliseconds = 50.0f;
static const float kMusicFadeOutStep = kMillisecondsPerTick / kMusicFadeOutMilliseconds;
static const float kMusicFadeInStep = kMillisecondsPerTick / kMusicFadeInMilliseconds;

static const int kMinFootStepVolume = 10;
static const int kLoudSoundVolume = 300;
static const int kLongSoundMilliseconds = 1500;
static const int kShortSoundMilliseconds = 600;

cIGZSndSys* cIGZSndSys::CreateInstance() { return _gzSndSys = new cGZSndSys; }

cIGZSndSys::~cIGZSndSys() {}

cGZSndSys::cGZSndSys()
{
    m_pSndList = NULL;
    m_pMusicList = NULL;
    m_pCurrentMusic = NULL;
    m_iFadeTicks = 1;
    m_bStopLoadLoopRequested = false;
    m_bMusicPaused = false;
    g_soundThatIsLoading = NULL;
}

cGZSndSys::~cGZSndSys()
{
    killDeadSounds();
    _gzSndSys = NULL;
    m_pSndList = NULL;
    m_pMusicList = NULL;
    unloadMusic();
    _pResLoader->FlushCommandQueue();
    Update();
}

bool cGZSndSys::Initialize()
{
    preloadMusic();
    return true;
}

cIGZSnd* cGZSndSys::CreateSoundEffect(unsigned int sampleID, float timeToPlayAt, bool isFootStep)
{
    cGZSnd* pSnd = new cGZSnd;
    pSnd->m_uResID = sampleID;
    pSnd->m_timeToPlayAt = timeToPlayAt;
    pSnd->m_IsFootStep = isFootStep;
    return pSnd;
}

cIGZSnd* cGZSndSys::CreateAudioStream(unsigned int audioStreamID, bool loop, float timeToPlayAt)
{
    cGZMusic* pMusic = new cGZMusic;
    pMusic->m_uResID = audioStreamID;
    pMusic->m_loop = loop;
    pMusic->m_timeToPlayAt = timeToPlayAt;
    pMusic->m_IsFootStep = false;
    return pMusic;
}

void cGZSndSys::addToList(cGZSnd* pSnd)
{
    pSnd->m_pNext = m_pSndList;
    m_pSndList = pSnd;
}

void cGZSndSys::removeFromList(const cGZSnd* pSnd)
{
    cGZSnd* pNode = m_pSndList;
    cGZSnd* pPrev = NULL;
    while (pNode != pSnd)
    {
        pPrev = pNode;
        pNode = pNode->m_pNext;
    }

    if (pPrev)
    {
        pPrev->m_pNext = pSnd->m_pNext;
    }
    else
    {
        m_pSndList = pSnd->m_pNext;
    }
}

void cGZSndSys::addToList(cGZMusic* pMusic)
{
    pMusic->m_pNext = m_pMusicList;
    m_pMusicList = pMusic;
}

void cGZSndSys::removeFromList(const cGZMusic* pMusic)
{
    cGZMusic* pNode = m_pMusicList;
    cGZMusic* pPrev = NULL;
    while (pNode != pMusic)
    {
        pPrev = pNode;
        pNode = pNode->m_pNext;
    }

    if (pPrev)
    {
        pPrev->m_pNext = pMusic->m_pNext;
    }
    else
    {
        m_pMusicList = pMusic->m_pNext;
    }

    if (m_pCurrentMusic == pMusic)
    {
        m_pCurrentMusic = NULL;
    }
}

void cGZSndSys::FreeUnusedSounds()
{
    if (_gzSndSys)
    {
        _gzSndSys->killDeadSounds();
    }
}

void cGZSndSys::killDeadSounds()
{
    cGZSnd* pNode = m_pSndList;
    eastl::vector<cGZSnd*> deadList;
    while (pNode)
    {
        if (pNode->m_uRefCount == 0)
        {
            deadList.push_back(pNode);
        }
        pNode = pNode->m_pNext;
    }

    if (deadList.size())
    {
        cGZSnd** last = deadList.end();
        for (cGZSnd** i = deadList.begin(); i != last; ++i)
        {
            cGZSnd* pItem = *i;
            delete pItem;
        }
    }
}

#define GZ_MAX(a, b) ((b) > (a) ? (b) : (a))

void cGZSndSys::StartLoadingNextSound()
{
    cGZSnd* pCandidate = NULL;
    int curPriority = 0;
    cGZSnd* pCullCandidate = NULL;
    int curCullPirority = 9999999;
    int queuedUnachedCount = 0;
    float curTime = _sysclock.GetSec();

    for (cGZSnd *pNode = m_pSndList, *pNext; pNode; pNode = pNext)
    {
        pNext = pNode->m_pNext;
        if (!pNode->m_bWaitingToStart)
        {
            continue;
        }

        ERSampledata* pSample = (ERSampledata*)_pAudiosampleman->GetRef(pNode->m_uResID);
        if (pSample)
        {
            continue;
        }

        int lengthInMS = _pAudiosampleman->EstimateSampleLength(pNode->m_uResID);
        if (!pNode->m_IsFootStep)
        {
            queuedUnachedCount++;
        }

        if (pNode->m_IsFootStep && pNode != g_soundThatIsLoading &&
            (pNode->m_timeToPlayAt < curTime - 0.2 || pNode->m_volume < kMinFootStepVolume))
        {
            pNode->m_bWaitingToStart = false;
            pNode->m_bPlayRequested = false;
        }
        else if (pNode != g_soundThatIsLoading && pNode->m_volume <= 1 &&
                 (unsigned int)lengthInMS < kShortSoundMilliseconds)
        {
            pNode->m_bWaitingToStart = false;
            pNode->m_bPlayRequested = false;
        }
        else
        {
            int priority =
                GZ_MAX((lengthInMS > kLongSoundMilliseconds ? 1 : 0), (pNode->m_volume > kLoudSoundVolume ? 1 : 0));
            if (pNode->m_IsFootStep)
            {
                priority = 0;
            }

            if (curCullPirority > priority)
            {
                pCullCandidate = pNode;
                curCullPirority = priority;
            }
            if (!pCandidate || curPriority < priority)
            {
                pCandidate = pNode;
                curPriority = priority;
            }
        }
    }

    if (pCullCandidate)
    {
        float tooLateDif;
        if (queuedUnachedCount == 1)
        {
            tooLateDif = 30.0f;
        }
        else if (queuedUnachedCount < 9)
        {
            tooLateDif = 4.0f - 0.4f * queuedUnachedCount;
        }
        else
        {
            tooLateDif = 0.2f;
        }

        float tooLate = curTime - tooLateDif;
        if (pCullCandidate->m_timeToPlayAt < tooLate && pCullCandidate != g_soundThatIsLoading)
        {
            pCullCandidate->m_bWaitingToStart = false;
            pCullCandidate->m_bPlayRequested = false;
        }
    }

    if (pCandidate)
    {
        g_soundThatIsLoading = pCandidate;
        _pAudiosampleman->AddRefAsync(pCandidate->m_uResID);
        pCandidate->m_bAddedRef = true;
    }
    else
    {
        g_soundThatIsLoading = NULL;
    }
}

void cGZSndSys::Update()
{
    if (g_soundThatIsLoading)
    {
        ERSampledata* pSample = (ERSampledata*)_pAudiosampleman->GetRef(g_soundThatIsLoading->m_uResID);
        if (pSample)
        {
            StartLoadingNextSound();
        }
    }
    else
    {
        StartLoadingNextSound();
    }

    float curTime = _sysclock.GetSec();
    {
        cGZSnd* pNode = m_pSndList;
        eastl::vector<cGZSnd*> deadList;
        signed char old_speed = m_simSpeed;
        m_simSpeed = GetSimulator()->GetSpeed();
        // RETAIL BUG: only a change of the speed setting re-applies the pitch, not a change of the multiplier alone
        bool update_all = m_simSpeed != old_speed;

        for (; pNode; pNode = pNode->m_pNext)
        {
            if (pNode->m_bWaitingToStart && pNode->m_bPlayRequested && pNode->m_timeToPlayAt <= curTime)
            {
                ERSampledata* pSample = (ERSampledata*)_pAudiosampleman->GetRef(pNode->m_uResID);
                if (pSample)
                {
                    pNode->Play();
                }
            }

            if (!pNode->m_voice)
            {
                continue;
            }

            if (!pNode->m_iFadeTicks && !pNode->m_uRefCount)
            {
                deadList.push_back(pNode);
            }
            else if (pNode->m_iFadeTicks)
            {
                pNode->m_iFadeTicks--;
                if (pNode->m_iFadeTicks <= 0)
                {
                    pNode->m_iFadeTicks = 0;
                    pNode->setVolume(pNode->m_volume);
                    if (!pNode->m_uRefCount)
                    {
                        deadList.push_back(pNode);
                    }
                }
                else
                {
                    int incVol = pNode->m_volume - pNode->m_iVolumeLastSet;
                    if (incVol == 0)
                    {
                        pNode->m_iFadeTicks = 0;
                        pNode->setVolume(pNode->m_volume);
                    }
                    else
                    {
                        if (incVol < 0)
                        {
                            incVol -= pNode->m_iFadeTicks - 1;
                        }
                        else
                        {
                            incVol += pNode->m_iFadeTicks - 1;
                        }
                        incVol /= pNode->m_iFadeTicks;
                        pNode->m_iVolumeLastSet += incVol;

                        EVoiceDesc desc;
                        float lVol;
                        float rVol;
                        pNode->getLRVolume(pNode->m_iVolumeLastSet, lVol, rVol);
                        desc.SetLeftVolume(lVol);
                        desc.SetRightVolume(rVol);
                        pNode->SyncPitchWithSimulate(desc);
                        _pActualAudio->SetVoiceState(pNode->m_voice, desc);
                    }
                }
            }

            if (update_all)
            {
                EVoiceDesc desc;
                float lVol;
                float rVol;
                pNode->getLRVolume(pNode->m_iVolumeLastSet, lVol, rVol);
                desc.SetLeftVolume(lVol);
                desc.SetRightVolume(rVol);
                pNode->SyncPitchWithSimulate(desc);
                _pActualAudio->SetVoiceState(pNode->m_voice, desc);
            }
        }

        if (deadList.size())
        {
            cGZSnd** last = deadList.end();
            for (cGZSnd** i = deadList.begin(); i != last; ++i)
            {
                cGZSnd* pItem = *i;
                delete pItem;
            }
        }
    }

    if (m_iFadeTicks && (m_bStopLoadLoopRequested || m_pMusicList))
    {
        if (--m_iFadeTicks <= 0)
        {
            _pActualAudio->SetMusicVolume(0.0f);
            _pActualAudio->SetMusicPan(0.0f);
            _pActualAudio->StopMusic();
            m_iFadeTicks = 0;
            if (m_pCurrentMusic)
            {
                m_pCurrentMusic->FadeVolume(0, m_pCurrentMusic->m_volume, kMinFadeMilliseconds);
                m_pCurrentMusic->Play();
            }
        }
        else
        {
            float volume = _pActualAudio->GetMusicVolume() - kMusicFadeOutStep;
            if (volume < 0.0f)
            {
                volume = 0.0f;
            }
            _pActualAudio->SetMusicVolume(volume);
        }

        return;
    }

#if defined(EA_PLATFORM_PS2)
    if (_ps2Audio.m_unknown758)
    {
        return;
    }
#endif

    for (cGZMusic* pNode = m_pMusicList; pNode; pNode = pNode->m_pNext)
    {
        if (!pNode->m_iFadeTicks)
        {
            continue;
        }

        if (--pNode->m_iFadeTicks <= 0)
        {
            pNode->m_iFadeTicks = 0;
            pNode->setVolume(pNode->m_volume);
        }
        else if (pNode == m_pCurrentMusic)
        {
            float volume = _pActualAudio->GetMusicVolume();
            float nodeVolume = (1.0f / kFullVolume) * pNode->m_volume;
            if (volume > nodeVolume)
            {
                volume -= kMusicFadeOutStep;
                if (volume < nodeVolume)
                {
                    volume = nodeVolume;
                }
            }
            else
            {
                volume += kMusicFadeInStep;
                if (volume > nodeVolume)
                {
                    volume = nodeVolume;
                }
            }

            _pActualAudio->SetMusicVolume(volume);
        }
    }

    if (m_pCurrentMusic && !m_bMusicPaused && !_pActualAudio->IsPlayingMusic())
    {
        m_pCurrentMusic->m_bPlaying = false;
        m_pCurrentMusic = NULL;
    }

    if (!m_pCurrentMusic)
    {
        for (cGZMusic* pNode = m_pMusicList; pNode; pNode = pNode->m_pNext)
        {
            if (pNode->m_bPlaying)
            {
                pNode->m_iFadeTicks = 1;
                pNode->Play();
                break;
            }
        }
    }
}

void cGZSndSys::preloadMusic() {}

void cGZSndSys::unloadMusic() {}

cGZSnd::cGZSnd()
{
    m_uRefCount = 1;
    m_timeToPlayAt = 0.0f;
    m_volume = kFullVolume;
    m_pan = kCenterPan;
    m_iVolumeLastSet = kFullVolume;
    _gzSndSys->addToList(this);
    m_lvol = 1.0f;
    m_rvol = 1.0f;
    m_bAddedRef = false;
}

cGZSnd::~cGZSnd()
{
    reset();
    _gzSndSys->removeFromList(this);
    if (this == cGZSndSys::g_soundThatIsLoading)
    {
        cGZSndSys::g_soundThatIsLoading = NULL;
    }
}

bool cGZSnd::Init() { return true; }

unsigned int cGZSnd::Release()
{
    if (m_uRefCount == 1)
    {
        if (m_voice)
        {
            EVoiceDesc desc;
            _pActualAudio->GetVoiceState(m_voice, desc);
            if (desc.bPlaying)
            {
                m_iFadeTicks = 1;
                m_volume = 0;
                return --m_uRefCount;
            }
        }

        delete this;
        return 0;
    }

    return --m_uRefCount;
}

unsigned int cGZSnd::AddRef() { return ++m_uRefCount; }

bool cGZSnd::Play()
{
    m_bPlayRequested = true;
    m_bWaitingToStart = false;

    ERSampledata* pSample = (ERSampledata*)_pAudiosampleman->GetRef(m_uResID);
    if (!pSample)
    {
        m_bWaitingToStart = true;
        return true;
    }

    if (m_timeToPlayAt > _sysclock.GetSec())
    {
        m_bWaitingToStart = true;
        return true;
    }

    if (!m_voice)
    {
        m_voice = _pActualAudio->AudioAllocVoice();
        if (m_voice)
        {
            _pActualAudio->AudioBindVoice(m_voice, m_uResID);
        }
    }

    if (m_voice)
    {
        EVoiceDesc desc;
        float lVol;
        float rVol;

        getLRVolume(m_iVolumeLastSet, lVol, rVol);
        desc.SetPlaying(true);
        desc.SetLeftVolume(lVol);
        desc.SetRightVolume(rVol);
        SyncPitchWithSimulate(desc);
        if (m_bPauseRequested)
        {
            desc.SetPitch(0.0f);
        }
        _pActualAudio->SetVoiceState(m_voice, desc);
    }

    return true;
}

bool cGZSnd::IsPlaying()
{
    if (m_voice)
    {
        EVoiceDesc desc;
        _pActualAudio->GetVoiceState(m_voice, desc);
        return desc.bPlaying;
    }
    return m_bWaitingToStart || m_bPlayRequested || this == cGZSndSys::g_soundThatIsLoading;
}

bool cGZSnd::Stop()
{
    if (m_voice)
    {
        EVoiceDesc desc;
        desc.SetPlaying(false);
        _pActualAudio->SetVoiceState(m_voice, desc);
        _pActualAudio->UnbindVoice(m_voice);
        _pActualAudio->FreeVoice(m_voice);
        m_voice = NULL;
    }
    m_bPlayRequested = false;
    return true;
}

void cGZSnd::SyncPitchWithSimulate(EVoiceDesc& desc) { desc.SetPitch(GetSimulator()->GetSpeedMultiplier()); }

bool cGZSnd::Pause()
{
    if (m_voice)
    {
        EVoiceDesc desc;
        desc.SetPitch(0.0f);
        _pActualAudio->SetVoiceState(m_voice, desc);
    }
    m_bPauseRequested = true;
    return true;
}

bool cGZSnd::Unpause()
{
    if (m_voice)
    {
        EVoiceDesc desc;
        SyncPitchWithSimulate(desc);
        _pActualAudio->SetVoiceState(m_voice, desc);
    }
    m_bPauseRequested = false;
    return true;
}

bool cGZSnd::Load() { return true; }

bool cGZSnd::Unload() { return true; }

int cGZSnd::GetVolume() { return m_volume; }

bool cGZSnd::SetVolume(int lNewVolume)
{
    if (lNewVolume != m_volume && m_voice)
    {
        m_iFadeTicks = 1;
    }
    return setVolume(lNewVolume);
}

bool cGZSnd::setVolume(int lNewVolume)
{
    if (lNewVolume < 0)
    {
        m_volume = 0;
    }
    else if (lNewVolume > kFullVolume)
    {
        m_volume = kFullVolume;
    }
    else
    {
        m_volume = lNewVolume;
    }

    if (m_iVolumeLastSet != lNewVolume && !m_iFadeTicks)
    {
        if (m_voice)
        {
            EVoiceDesc desc;
            float lVol;
            float rVol;
            getLRVolume(m_volume, lVol, rVol);
            desc.SetLeftVolume(lVol);
            desc.SetRightVolume(rVol);
            SyncPitchWithSimulate(desc);
            _pActualAudio->SetVoiceState(m_voice, desc);
        }
        m_iVolumeLastSet = m_volume;
    }

    return true;
}

bool cGZSnd::FadeVolume(int lStartingVolume, int lEndingVolume, unsigned int lMilliseconds)
{
    lMilliseconds = lMilliseconds > kMinFadeMilliseconds ? lMilliseconds : kMinFadeMilliseconds;
    m_iFadeTicks = lMilliseconds / kMillisecondsPerTick;
    setVolume(lEndingVolume);
    return true;
}

int cGZSnd::GetPan() { return m_pan; }

bool cGZSnd::SetPan(int lNewPan)
{
    if (lNewPan != m_pan)
    {
        m_pan = lNewPan;
        if (m_voice && !m_iFadeTicks)
        {
            EVoiceDesc desc;
            float lVol;
            float rVol;
            getLRVolume(m_volume, lVol, rVol);
            desc.SetLeftVolume(lVol);
            desc.SetRightVolume(rVol);
            SyncPitchWithSimulate(desc);
            _pActualAudio->SetVoiceState(m_voice, desc);
        }
    }

    return true;
}

int cGZSnd::GetFrequency() { return 22050; }

bool cGZSnd::SetFrequency(int) { return true; }

bool cGZSnd::SetPosition(unsigned int) { return true; }

void cGZSnd::reset()
{
    if (m_voice)
    {
        _pActualAudio->FreeVoice(m_voice);
        m_voice = NULL;
    }
    if (m_bAddedRef)
    {
        _pAudiosampleman->DelRefAsync(m_uResID, EResourceManager::ENABLE_CACHING);
        m_bAddedRef = false;
    }
}

void cGZSnd::getLRVolume(int volume, float& lVol, float& rVol)
{
    bool surround = false;
    rVol = 1.0f;
    lVol = 1.0f;

    float pan = (m_pan - kCenterPan) / (float)kCenterPan;
    if (pan < -1.0f)
    {
        pan = -2.0f - pan;
        surround = true;
    }
    else if (pan > 1.0f)
    {
        pan = 2.0f - pan;
        surround = true;
    }

    if (pan >= 0.0f)
    {
        lVol -= pan;
    }
    else
    {
        rVol += pan;
    }

    float signLeft = m_lvol < 0.0f ? -1.0f : 1.0f;
    float signRight = m_rvol < 0.0f ? -1.0f : 1.0f;
    if (surround != (signLeft * signRight < 0.0f))
    {
        if (lVol <= rVol)
        {
            signLeft *= -1.0f;
        }
        else
        {
            signRight *= -1.0f;
        }
    }

    lVol *= signLeft;
    rVol *= signRight;

    float scale = volume / (float)kFullVolume;
    m_lvol = lVol;
    m_rvol = rVol;
    lVol *= scale;
    rVol *= scale;
}

cGZMusic::cGZMusic()
{
    m_uRefCount = 1;
    m_volume = kFullVolume;
    m_timeToPlayAt = 0.0f;
    m_pan = kCenterPan;
    m_bPlaying = false;
    m_iFadeTicks = 1;
    _gzSndSys->addToList(this);
}

cGZMusic::~cGZMusic()
{
    reset();
    _gzSndSys->removeFromList(this);
}

bool cGZMusic::Init() { return true; }

unsigned int cGZMusic::AddRef() { return ++m_uRefCount; }

unsigned int cGZMusic::Release()
{
    if (m_uRefCount == 1)
    {
        Stop();
        delete this;
        return 0;
    }
    return --m_uRefCount;
}

bool cGZMusic::Play()
{
    m_bPlaying = true;
    if (_gzSndSys->m_bMusicPaused)
    {
        _gzSndSys->m_pCurrentMusic->Stop();
    }

    if (!_gzSndSys->m_pCurrentMusic && _globals.m_pOptionsRecon->m_nMusicVolume && !_gzSndSys->m_iFadeTicks)
    {
        _gzSndSys->m_pCurrentMusic = this;
        EPMDesc desc(m_uResID, false);
        _pActualAudio->StopMusic();
        desc.bLooping = m_loop;
        _pActualAudio->SetMusicVolume(0.0f);
        _pActualAudio->PlayMusic(desc);
        m_iFadeTicks = 1;
    }

    return true;
}

bool cGZMusic::IsPlaying() { return m_bPlaying; }

bool cGZMusic::Stop()
{
    if (_gzSndSys->m_pCurrentMusic == this)
    {
        if (m_bPlaying)
        {
            _gzSndSys->m_iFadeTicks = 1;
            _gzSndSys->m_bStopLoadLoopRequested = true;
            _gzSndSys->m_pCurrentMusic = NULL;
        }
        _gzSndSys->m_bMusicPaused = false;
    }
    m_bPlaying = false;
    return true;
}

bool cGZMusic::Pause()
{
    if (_gzSndSys->m_pCurrentMusic == this)
    {
        _pActualAudio->PauseMusic();
        _gzSndSys->m_bMusicPaused = true;
    }
    return true;
}

bool cGZMusic::Unpause()
{
    if (_gzSndSys->m_pCurrentMusic == this)
    {
        _pActualAudio->ResumeMusic();
        _gzSndSys->m_bMusicPaused = false;
    }
    return true;
}

bool cGZMusic::Load() { return true; }

bool cGZMusic::Unload() { return true; }

int cGZMusic::GetVolume() { return m_volume; }

bool cGZMusic::SetVolume(int lNewVolume)
{
    if (lNewVolume != m_volume)
    {
        m_iFadeTicks = 1;
    }
    return setVolume(lNewVolume);
}

bool cGZMusic::setVolume(int lNewVolume)
{
    // POTENTIAL RETAIL BUG: compares 0-1024 with 0-1
    if (lNewVolume != _pActualAudio->GetMusicVolume())
    {
        if (lNewVolume < 0)
        {
            m_volume = 0;
        }
        else if (lNewVolume > kFullVolume)
        {
            m_volume = kFullVolume;
        }
        else
        {
            m_volume = lNewVolume;
        }

        if (_gzSndSys->m_pCurrentMusic == this && !_gzSndSys->m_iFadeTicks && !m_iFadeTicks)
        {
            _pActualAudio->SetMusicVolume(getLRVolume());
            _pActualAudio->SetMusicPan(getPanSetting());
        }
    }

    return true;
}

bool cGZMusic::FadeVolume(int lStartingVolume, int lEndingVolume, unsigned int lMilliseconds)
{
    m_iFadeTicks = 0;
    setVolume(lStartingVolume);

    if (lEndingVolume < 0)
    {
        m_volume = 0;
    }
    else if (lEndingVolume > kFullVolume)
    {
        m_volume = kFullVolume;
    }
    else
    {
        m_volume = lEndingVolume;
    }

    m_iFadeTicks = lMilliseconds / kMillisecondsPerTick;
    return true;
}

int cGZMusic::GetPan() { return kCenterPan; }

bool cGZMusic::SetPan(int lNewPan)
{
    m_pan = lNewPan;
    if (_gzSndSys->m_pCurrentMusic == this && !_gzSndSys->m_iFadeTicks && !m_iFadeTicks)
    {
        _pActualAudio->SetMusicVolume(getLRVolume());
        _pActualAudio->SetMusicPan(getPanSetting());
    }
    return true;
}

int cGZMusic::GetFrequency() { return 22050; }

bool cGZMusic::SetFrequency(int) { return true; }

bool cGZMusic::SetPosition(unsigned int) { return true; }

void cGZMusic::reset()
{
    if (_gzSndSys->m_pCurrentMusic == this)
    {
        m_bPlaying = false;
        _gzSndSys->m_pCurrentMusic = NULL;
        _gzSndSys->m_bMusicPaused = false;
        _pActualAudio->StopMusic();
    }
}

float cGZMusic::getLRVolume() { return m_volume / (float)kFullVolume; }

float cGZMusic::getPanSetting() { return (m_pan - kCenterPan) / (float)kCenterPan; }
