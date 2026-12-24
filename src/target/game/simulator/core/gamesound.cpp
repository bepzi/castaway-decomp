#include "target/game/simulator/core/gamesound.h"
#include "target/game/optionsrecon.h"
#include "target/game/global.h"
#include "target/game/simulator/core/boxx.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gzsndsys.h"
#include "common/engine/manager/e_soundeventman.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcaudio.h"
#endif
#include "common/engine/core/e_app.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/base/e_standard_macros.h"

#if defined(EA_PLATFORM_REVOLUTION)
void DiscErrorCallback(bool bError)
{
    static snd::eMode iSavedGameSoundMode = snd::kLive;
    if (!g_pBoxX)
    {
        return;
    }

    if (bError)
    {
        iSavedGameSoundMode = GetSoundPlayer()->GetGameMode();
        GetSoundPlayer()->SetGameMode(snd::kDiskOpen);
    }
    else
    {
        GetSoundPlayer()->SetGameMode(iSavedGameSoundMode);
    }
}
#endif

cSoundPlayer::cSoundPlayer()
{
    fInitialized = false;
    fTheSystem = NULL;
    m_SoundOn = false;
    m_SoundPaused = false;
    m_kill_index = eastl::list<SoundEventInfo, eastl::allocator>::iterator(NULL);
}

cSoundPlayer::~cSoundPlayer()
{
    if (m_SoundOn)
    {
        delete fTheSystem;
        g_pSndSys = NULL;
        fTheSystem = NULL;
    }
}

void cSoundPlayer::Initialize()
{
    if (fInitialized)
    {
        return;
    }

    if (!GetEORCheats()->m_audioEnableSound)
    {
        _pActualAudio->StopMusic();
    }
    else
    {
        fTheSystem = g_pSndSys = cIGZSndSys::CreateInstance();
        fTheSystem->Initialize();
        if (!fInitialized && fTheSystem)
        {
            m_SoundOn = true;
            g_pBoxX = new cBoxX;
            g_pBoxX->Init();
            fInitialized = true;
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    _ngcAudio.SetDiscErrorCallback(DiscErrorCallback);
#endif
}

void cSoundPlayer::Shutdown()
{
    if (m_SoundOn && fInitialized)
    {
        fInitialized = false;
        if (g_pBoxX)
        {
            g_pBoxX->Shutdown();
            SAFE_DELETE(g_pBoxX);
        }
    }
}

void cSoundPlayer::KillSourceEvent(int sourceID)
{
    eastl::list<SoundEventInfo, eastl::allocator>::iterator it;
    eastl::list<SoundEventInfo, eastl::allocator>::iterator next = m_event_list.begin();
    it = next;
    while (it != m_kill_index && it != m_event_list.end())
    {
        ++next;
        if ((*it).m_objectID == sourceID)
        {
            g_soundeventman.DelRefAsync((*it).m_EventID, EResourceManager::ENABLE_CACHING);
            m_event_list.erase(it);
        }
        it = next;
    }

    m_kill_index = m_event_list.end();
}

void cSoundPlayer::KillAllEvent()
{
    m_kill = true;
    eastl::list<SoundEventInfo, eastl::allocator>::iterator it;
    eastl::list<SoundEventInfo, eastl::allocator>::iterator next = m_event_list.begin();
    it = next;
    while (it != m_kill_index && it != m_event_list.end())
    {
        ++next;
        g_soundeventman.DelRefAsync((*it).m_EventID, EResourceManager::ENABLE_CACHING);
        m_event_list.erase(it);
        it = next;
    }

    m_kill_index = m_event_list.end();
}

void cSoundPlayer::Update()
{
    eastl::list<SoundEventInfo, eastl::allocator>::iterator it;
    eastl::list<SoundEventInfo, eastl::allocator>::iterator next = m_event_list.begin();
    it = next;
    while (it != m_event_list.end())
    {
        ++next;
        int eventID = (*it).m_EventID;
        ERSoundEvent* pEvent = (ERSoundEvent*)g_soundeventman.GetRef(eventID);
        if (pEvent)
        {
            m_kill_index = next;
            float time_call = (*it).m_time_call;
            int sourceID = (*it).m_objectID;
            bool isFootstep = (*it).m_isFootstep;
            float delay = 0.001f * ((*it).m_delay_mod + kPreLoadTimeMS);
            m_event_list.erase(it);
            g_pBoxX->MappedEvent(pEvent, sourceID, time_call + delay, isFootstep);
            pEvent->DelRef();
        }
        it = next;
    }

    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->UpdateGameMode();
        if (!m_SoundPaused)
        {
            g_pBoxX->Update(0);
            fTheSystem->Update();
        }
    }
}

void cSoundPlayer::SetGameMode(snd::eMode mode)
{
    if (m_SoundOn && fInitialized && g_pBoxX)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (_pApp->m_appState != E_APPSTATE_NORMAL)
        {
            return;
        }

        if (mode == snd::kDiskOpen)
        {
            g_pBoxX->m_soundModeManager.SetMode(snd::kDiskOpen);
            return;
        }
#endif

        g_pBoxX->Event(cBoxX::kSetMusicMode, mode, 0, NULL, 0.0f, false);
    }
}

snd::eMode cSoundPlayer::GetGameMode()
{
    if (g_pBoxX)
    {
        return (snd::eMode)g_pBoxX->m_soundModeManager.Mode();
    }
    return snd::kLoad;
}

void cSoundPlayer::EnableSound(bool bEnable)
{
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kEnableSound, bEnable, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::QuietAll()
{
    if (fInitialized && m_SoundOn)
    {
        m_kill_index = m_event_list.end();
        g_pBoxX->Event(cBoxX::kKillAll, 0, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::PlayBySource(unsigned int eventID, short sourceID, int preLoadMod, bool isFootStep)
{
    if (!fInitialized || !m_SoundOn || !eventID || sourceID == kSilentSourceID)
    {
        return;
    }

    g_soundeventman.AddRefAsync(eventID);
    SoundEventInfo new_event;
    new_event.m_EventID = eventID;
    new_event.m_objectID = sourceID;
    new_event.m_time_call = _sysclock.GetSec();
    new_event.m_delay_mod = preLoadMod;
    new_event.m_isFootstep = isFootStep;
    m_event_list.push_back(new_event);
}

void cSoundPlayer::PlayBySource(const char* eventName, short sourceID, int preLoadMod, bool isFootStep)
{
    if (!fInitialized || !m_SoundOn || !eventName || sourceID == kSilentSourceID)
    {
        return;
    }

    unsigned int id = EResourceManager::CalcId(eventName, true);
    PlayBySource(id, sourceID, preLoadMod, isFootStep);
}

void cSoundPlayer::PlayImmediate(const char* eventName, short sourceID)
{
    if (!fInitialized || !m_SoundOn || !eventName)
    {
        return;
    }

    ERSoundEvent* pEvent = (ERSoundEvent*)g_soundeventman.GetRef(EResourceManager::CalcId(eventName, true));
    if (pEvent)
    {
        g_pBoxX->MappedEvent(pEvent, sourceID, 0.0f, false);
        pEvent->DelRef();
    }
}

void cSoundPlayer::PerhapsPlayFootstep(const char* eventName, short sourceID)
{
    if (!fInitialized || !m_SoundOn || sourceID == kSilentSourceID)
    {
        return;
    }

    unsigned int id = EResourceManager::CalcId(eventName, true);
    PlayBySource(id, sourceID, -kPreLoadTimeMS, true);
}

void cSoundPlayer::QuietBySourceID(int sourceID)
{
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kKillInstance, 0, sourceID, NULL, 0.0f, false);
    }
}

void cSoundPlayer::PauseSFX()
{
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kPauseSFX, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
}

void cSoundPlayer::ResumeSFX()
{
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kUnpauseSFX, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
}

void cSoundPlayer::PauseMusic()
{
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kPauseMusic, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
}

void cSoundPlayer::ResumeMusic()
{
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kUnpauseMusic, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
}

void cSoundPlayer::PauseSounds()
{
    m_SoundPaused = true;
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kPauseAmbient, 0, 0, NULL, 0.0f, false);
            g_pBoxX->Event(cBoxX::kPause, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
}

void cSoundPlayer::ResumeSounds()
{
    if (fInitialized && m_SoundOn)
    {
        if (g_pBoxX)
        {
            g_pBoxX->Event(cBoxX::kUnpauseAmbient, 0, 0, NULL, 0.0f, false);
            g_pBoxX->Event(cBoxX::kUnpause, 0, 0, NULL, 0.0f, false);
        }
        NotifyViewChange();
    }
    m_SoundPaused = false;
}

void cSoundPlayer::NotifyViewChange()
{
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kViewChange, 0, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::TurnOnTv(int sourceID)
{
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kTurnOnTv, 0, sourceID, NULL, 0.0f, false);
    }
}

int cSoundPlayer::GetSFXVolume() { return _globals.m_pOptionsRecon->m_nSFXVolume; }

int cSoundPlayer::GetMusicVolume() { return _globals.m_pOptionsRecon->m_nMusicVolume; }

void cSoundPlayer::SetOldFXVolume(int lVolume)
{
    _globals.m_pOptionsRecon->m_nSFXVolume = lVolume;
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kSetOldFXVolume, lVolume, 0, NULL, 0.0f, false);
        g_pBoxX->Event(cBoxX::kSetVOXVolume, lVolume, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::SetMusicVolume(int vol)
{
    _globals.m_pOptionsRecon->m_nMusicVolume = vol;
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kSetMusicVolume, vol, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::SetSFXVolume(int vol)
{
    _globals.m_pOptionsRecon->m_nSFXVolume = vol;
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kSetSFXVolume, vol, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::SetVOXVolume(int vol)
{
    _globals.m_pOptionsRecon->m_nVOXVolume = vol;
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kSetVOXVolume, vol, 0, NULL, 0.0f, false);
    }
}

void cSoundPlayer::SetAmbientVolume(int vol)
{
    _globals.m_pOptionsRecon->m_nAmbientVolume = vol;
    if (fInitialized && m_SoundOn)
    {
        g_pBoxX->Event(cBoxX::kSetAmbientVolume, vol, 0, NULL, 0.0f, false);
    }
}
