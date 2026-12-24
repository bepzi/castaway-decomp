#include "target/game/simulator/core/boxx.h"
#include "common/base/core/e_debug.h"
#include <EASTL/internal/red_black_tree.h>
#include <EASTL/map.h>
#include "target/game/simulator/core/patch.h"
#include "target/game/gamedata.h"
#include "common/engine/resource/e_rsoundevent.h"
#include <EASTL/iterator.h>
#include <EASTL/utility.h>
#include <EASTL/list.h>
#include "target/game/camera.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/base/core/e_mutex.h"
#include "common/engine/manager/e_quickdataman.h"
#include "target/game/eorhouse.h"
#include "common/base/core/e_automutex.h"
#include "common/engine/core/e_app.h"
#include "target/game/esim.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/appmain.h"
#include <stdlib.h>
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/caudioworldcoord.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/person.h"
#include "target/game/global.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_math.h"
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/statemachine/livemode.h"
#include "target/game/statemachine/inlevel.h"
#include "target/game/simulator/core/simulator.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/quickdatas.h"
#include "common/base/e_standard_macros.h"

static EThreadMutex g_eventMutex;
float g_social_duck = 0.45f;
float g_cam_height = 2.0f;
float g_cam_dist = 3.0f;
bool g_bBoxXIsInitted = false;
cBoxX* g_pBoxX;

static const int kMaxPlayingTracks = 24;
static const int kNumLoadMusicTracks = 10;
static const float kRangeStepsPerWorldUnit = 4.0f;
static const float kMinSoundRadius = 2.0f;
static const float kMinFalloffDistance = 2.0f;
static const float kMinAudibleVolume = 0.001f;
static const float kCASMusicVolumeScale = 0.65f;

enum FadeInDoneFlag
{
    kFadeInDoneSFX = 1 << 0,
    kFadeInDoneVOX = 1 << 1,
    kFadeInDoneAmbient = 1 << 2,
    kFadeInDoneAll = kFadeInDoneSFX | kFadeInDoneVOX | kFadeInDoneAmbient
};

bool BoxxGlobalGetSourceParamValue(int lSourceId, int lField, int* plValue)
{
    if (lField >= cAudioInfo::kAI_DataCount)
    {
        return false;
    }

    int lParmVal = cAudioInfo::GetObjectData(lSourceId, (cAudioInfo::DataIdx)lField);
    *plValue = lParmVal;
    return true;
}

cBoxX::cBoxX() : m_bSoundEnabled(true), m_pSystemTimer(0)
{
    m_pAmbientScorePlayer = NULL;
    m_pObjectData = NULL;
    m_sfxPauseCount = 0;
    m_musicPauseCount = 0;
    m_ambientPauseCount = 0;
    g_pBoxX = this;
}

cBoxX::~cBoxX()
{
    g_bBoxXIsInitted = false;
    if (m_pObjectData)
    {
        m_pObjectData->DelRef();
        m_pObjectData = NULL;
    }
}

bool cBoxX::Init()
{
    m_pObjectData = _quickdataman.AddRef(kQuickData_simsobjects, NULL, 0);
    g_pHitMan = new cHitMan;
    g_pHitMan->Init();
    LoadQdataTables();
    g_pHitMan->RegisterSourceDataRequestHandler(BoxxGlobalGetSourceParamValue);

    m_pAmbientScorePlayer = new AmbientScorePlayer;
    m_pSystemTimer = new cHitTimer;
    m_pSystemTimer->Init();
    m_pSystemTimer->Start();

    m_bSoundEnabled = true;
    g_bBoxXIsInitted = true;
    return true;
}

void cBoxX::LoadQdataTables() {}

bool cBoxX::Shutdown()
{
    if (m_pAmbientScorePlayer)
    {
        m_pAmbientScorePlayer->Shutdown();
        SAFE_DELETE(m_pAmbientScorePlayer);
    }
    if (g_pHitMan)
    {
        g_pHitMan->Shutdown();
        SAFE_DELETE(g_pHitMan);
    }
    if (m_pSystemTimer)
    {
        m_pSystemTimer->Stop();
        m_pSystemTimer->Shutdown();
        SAFE_DELETE(m_pSystemTimer);
    }

    g_bBoxXIsInitted = false;
    return true;
}

void cBoxX::Update(unsigned int)
{
    if (!g_bBoxXIsInitted)
    {
        return;
    }

    m_pSystemTimer->Update();
    g_pHitMan->TimerCallback();

    if ((GetSoundPlayer()->GetGameMode() == snd::kLive || GetSoundPlayer()->GetGameMode() == snd::kCAS) &&
        m_pAmbientScorePlayer && _gd.m_pLiveMode && !_gd.m_pLiveMode->m_bSettingUp)
    {
        EVec3 listenPos;
        EVec3 listenDir;
        int count = 0;
        ESimsCam* cam = _gd.GetPlayerCamera();
        if (cam)
        {
            GetListenerPosAndDir(cam, listenPos, listenDir);
            m_pAmbientScorePlayer->UpdateListener(0, listenPos, listenDir);
            count = 1;
        }
        m_pAmbientScorePlayer->SetListenerCount(count);

        float time = GetSimulator()->GetGlobal(cSimulator::kSimGlobalHour);
        m_pAmbientScorePlayer->SetTime(time + 0.016667f * GetSimulator()->GetGlobal(cSimulator::kSimGlobalMinute));
        m_pAmbientScorePlayer->Update();
    }

    UpdateAllSndobVolPan();
}

void cBoxX::UpdateGameMode()
{
    if (g_bBoxXIsInitted)
    {
        m_soundModeManager.Update();
    }
}

bool cBoxX::GetSurroundVol(const AmbientScorePlayer* asp,
                           EVec3& sndPos,
                           float minRad,
                           float maxRad,
                           int& lVol,
                           int& rVol,
                           int& fVol,
                           int& bVol)
{
    lVol = 0;
    rVol = 0;
    fVol = 0;
    bVol = 0;
    bool playSound = false;

    if (minRad < 1.0f)
    {
        minRad = 1.0f;
    }
    if (maxRad < 1.0f + minRad)
    {
        maxRad = 1.0f + minRad;
    }

    const eastl::vector<AmbientScorePlayer::ListenerInfo, eastl::allocator>* listenerInfo = asp->GetListenerInfos();
    EVec3 listenPos((*listenerInfo)[0].m_pos);
    EVec3 listenDir((*listenerInfo)[0].m_dir);
    listenDir.Normalize();

    int L;
    int R;
    int F;
    int B;
    if (CalculateSurroundVol(listenPos, listenDir, sndPos, minRad, maxRad, L, R, F, B))
    {
        int myTargetID = 0;
        if (_globals._pSelectedSim)
        {
            myTargetID = _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataSocialTargetID);
        }

        if (myTargetID)
        {
            lVol += (int)(L * g_social_duck);
            rVol += (int)(R * g_social_duck);
            fVol += (int)(F * g_social_duck);
            bVol += (int)(B * g_social_duck);
        }
        else
        {
            lVol += L;
            rVol += R;
            fVol += F;
            bVol += B;
        }
        playSound = true;
    }

    if (rVol > kFullVolume)
    {
        rVol = kFullVolume;
    }
    if (lVol > kFullVolume)
    {
        lVol = kFullVolume;
    }

    return playSound;
}

bool cBoxX::GetSurroundVol(EVec3& sndPos,
                           float minRad,
                           float maxRad,
                           int& lVol,
                           int& rVol,
                           int& fVol,
                           int& bVol,
                           int objID)
{
    lVol = 0;
    rVol = 0;
    fVol = 0;
    bVol = 0;
    bool playSound = false;

    if (_gd.m_pLiveMode && _gd.m_pLiveMode->m_bSettingUp)
    {
        return false;
    }

    if (minRad < kMinSoundRadius)
    {
        minRad = kMinSoundRadius;
    }
    if (maxRad < kMinFalloffDistance + minRad)
    {
        maxRad = kMinFalloffDistance + minRad;
    }

    ESimsCam* cam = _gd.GetPlayerCamera();
    if (cam)
    {
        EVec3 listenPos;
        EVec3 listenDir;
        GetListenerPosAndDir(cam, listenPos, listenDir);

        int L;
        int R;
        int F;
        int B;
        if (CalculateSurroundVol(listenPos, listenDir, sndPos, minRad, maxRad, L, R, F, B))
        {
            playSound = true;
            int myTargetID = 0;
            if (_globals._pSelectedSim)
            {
                myTargetID = _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataSocialTargetID);
            }

            if (myTargetID && myTargetID != objID && _globals._pSelectedSim->GetID() != objID)
            {
                lVol += (int)(L * g_social_duck);
                rVol += (int)(R * g_social_duck);
                fVol += (int)(F * g_social_duck);
                bVol += (int)(B * g_social_duck);
            }
            else
            {
                lVol += L;
                rVol += R;
                fVol += F;
                bVol += B;
            }
        }
    }

    if (rVol > kFullVolume)
    {
        rVol = kFullVolume;
    }
    if (lVol > kFullVolume)
    {
        lVol = kFullVolume;
    }

    return playSound;
}

bool cBoxX::CalculateSurroundVol(const EVec3& listenPos,
                                 const EVec3& eyeDir,
                                 const EVec3& sndPos,
                                 float minRad,
                                 float maxRad,
                                 int& lVol,
                                 int& rVol,
                                 int& fVol,
                                 int& bVol)
{
    rVol = lVol = fVol = bVol = 0;
    if (minRad < 1.0f)
    {
        minRad = 1.0f;
    }
    if (maxRad < 1.0f + minRad)
    {
        maxRad = 1.0f + minRad;
    }

    EVec3 dirVec = sndPos - listenPos;
    float distance = dirVec.Mag();

    float killRad = 2.0f * maxRad;
    if (12.0f + maxRad > killRad)
    {
        killRad = 12.0f + maxRad;
    }
    if (distance >= killRad)
    {
        return false;
    }
    if (distance != distance)
    {
        return false;
    }

    if (distance >= maxRad)
    {
        lVol = rVol = fVol = bVol = 0;
    }
    else if (distance <= 1.0f)
    {
        lVol = rVol = fVol = bVol = kFullVolume;
    }
    else
    {
        float sndVol = 1.0f - (distance - minRad) / (maxRad - minRad);
        if (sndVol > 1.0f)
        {
            sndVol = 1.0f;
        }

        if (sndVol >= kMinAudibleVolume)
        {
            EVec2 trans(eyeDir.x, eyeDir.y);
            trans.Normalize();
            EVec2 camSndDir(dirVec.x * trans.y - dirVec.y * trans.x, dirVec.x * trans.x + dirVec.y * trans.y);
            camSndDir.Normalize();

            float a = 1.0f + camSndDir.x;
            if (a < 0.0f)
            {
                a = 0.0f;
            }
            float b = 1.0f - camSndDir.x;
            if (b < 0.0f)
            {
                b = 0.0f;
            }
            float c = 1.0f + camSndDir.y;
            if (c < 0.0f)
            {
                c = 0.0f;
            }
            float d = 1.0f - camSndDir.y;
            if (d < 0.0f)
            {
                d = 0.0f;
            }

            rVol += (int)(kFullVolume * sndVol * fastsqrtf(0.5f * a));
            lVol += (int)(kFullVolume * sndVol * fastsqrtf(0.5f * b));
            fVol += (int)(kFullVolume * sndVol * fastsqrtf(0.5f * c));
            bVol += (int)(kFullVolume * sndVol * fastsqrtf(0.5f * d));
        }
    }

    return true;
}

bool cBoxX::GetInstanceSurroundVol(int lInstId,
                                   unsigned char minRange,
                                   unsigned char maxRange,
                                   int& ilVol,
                                   int& irVol,
                                   int& ifVol,
                                   int& ibVol)
{
    ilVol = 0;
    irVol = 0;
    ifVol = 0;
    ibVol = 0;

    if (lInstId <= 0)
    {
        ilVol = kFullVolume;
        irVol = kFullVolume;
        ifVol = kFullVolume;
        return true;
    }

    cAudioWorldCoord acWorld;
    bool bOk = cAudioInfo::GetObjectPosition(lInstId, acWorld);
    if (!bOk)
    {
        return false;
    }

    EVec3 objPos(acWorld.mX, acWorld.mY, acWorld.mZ);
    float minRad = minRange / kRangeStepsPerWorldUnit;
    float maxRad = maxRange / kRangeStepsPerWorldUnit;
    if (maxRad <= minRad)
    {
        maxRad = kMinFalloffDistance + minRad;
    }

    cXObject* object = GetObjectModule()->GetObjectFromID(lInstId);
    int social_id = 0;
    if (object->IsPerson())
    {
        cXPerson* person = object->GetPerson();
        if (person && person->GetPersonData(cXPerson::kPersonDataSocialTargetID))
        {
            social_id = lInstId;
        }
    }

    bool rval = GetSurroundVol(objPos, minRad, maxRad, ilVol, irVol, ifVol, ibVol, social_id);
    return rval;
}

bool cBoxX::GetInstanceSurroundVol(int lInstId, cTrack* track, int& ilVol, int& irVol, int& ifVol, int& ibVol)
{ return GetInstanceSurroundVol(lInstId, track->GetMinRange(), track->GetMaxRange(), ilVol, irVol, ifVol, ibVol); }

bool cBoxX::GetInstanceVolNoPan(int lInstId, cTrack* track, int& lrVol)
{
    lrVol = 0;
    if (lInstId <= 0)
    {
        lrVol = kFullVolume;
        return false;
    }

    if (_gd.m_pLiveMode && _gd.m_pLiveMode->m_bSettingUp)
    {
        return false;
    }

    cAudioWorldCoord acWorld;
    bool bOk = cAudioInfo::GetObjectPosition(lInstId, acWorld);
    if (!bOk)
    {
        return false;
    }

    EVec3 objPos(acWorld.mX, acWorld.mY, 0.0f);
    float minRad = track->GetMinRange() / kRangeStepsPerWorldUnit;
    float maxRad = track->GetMaxRange() / kRangeStepsPerWorldUnit;
    if (maxRad <= minRad)
    {
        maxRad = 1.0f + minRad;
    }
    if (minRad < kMinSoundRadius)
    {
        minRad = kMinSoundRadius;
    }
    if (maxRad < kMinFalloffDistance + minRad)
    {
        maxRad = kMinFalloffDistance + minRad;
    }

    ESimsCam* cam = _gd.GetPlayerCamera();
    if (cam)
    {
        EVec3 listenPos;
        EVec3 listenDir;
        GetListenerPosAndDir(cam, listenPos, listenDir);

        EVec3 dirVec = objPos - listenPos;
        float distance = dirVec.Mag();
        if (distance < 2.0f * maxRad)
        {
            float sndVol = 1.0f;
            if (distance > minRad)
            {
                if (maxRad <= minRad)
                {
                    maxRad = 1.0f + minRad;
                }
                sndVol -= (distance - minRad) / (maxRad - minRad);
            }

            if (_globals._pSelectedSim)
            {
                int myTargetID = _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataSocialTargetID);
                if (myTargetID)
                {
                    sndVol = sndVol * g_social_duck * g_social_duck;
                }
            }

            if (sndVol >= kMinAudibleVolume)
            {
                lrVol += (int)(kFullVolume * sndVol);
            }
        }
    }

    if (lrVol > kFullVolume)
    {
        lrVol = kFullVolume;
    }

    return true;
}

void cBoxX::ConvertSurroundToVolPan(int lVol, int rVol, int fVol, int bVol, int& vol, int& pan)
{
    if (lVol + rVol == 0)
    {
        vol = 0;
        pan = kCenterPan;
        return;
    }

    if (lVol >= rVol)
    {
        vol = lVol;
        pan = -(int)(kPanRange * (1.0f - (float)rVol / (float)lVol) / 2.0f);
        if (bVol > fVol)
        {
            pan = -kPanRange - pan;
        }
    }
    else
    {
        vol = rVol;
        pan = (int)(kPanRange * (1.0f - (float)lVol / (float)rVol) / 2.0f);
        if (bVol > fVol)
        {
            pan = kPanRange - pan;
        }
    }

    pan += kCenterPan;
    if (vol > kFullVolume)
    {
        vol = kFullVolume;
    }
    if (vol < 0)
    {
        vol = 0;
    }
}

bool cBoxX::MappedEvent(ERSoundEvent* pEvent, int lSourceId, float time_delay, bool isFootStep)
{ return Event(pEvent->GetEventType(), 0, lSourceId, pEvent, time_delay, isFootStep); }

bool cBoxX::Event(int lEventNum, int iArg1, int lSourceId, ERSoundEvent* sndEvent, float timeToPlay, bool isFootStep)
{
    static int lSimSpeed = -1;
    EAutoMutex eventMutex(g_eventMutex);
    if (timeToPlay < 1.0f)
    {
        timeToPlay = _sysclock.GetSec();
    }

    if (lEventNum == kNoEvent)
    {
        return true;
    }
    if (!m_bSoundEnabled && lEventNum != kEnableSound)
    {
        return true;
    }
    if (_pApp->m_appState != E_APPSTATE_NORMAL)
    {
        return true;
    }
    if (!g_bBoxXIsInitted)
    {
        return false;
    }

    g_pHitMan->GetSoundCache()->CleanupIdleTracks();
    g_pHitMan->GetSoundCache()->UpdateDuckingPriorities();

    if (lEventNum == kKillInstance)
    {
        if (!lSourceId)
        {
            return false;
        }

        KillSource(lSourceId);
        return true;
    }

    if (m_soundModeManager.Mode() != snd::kLoad)
    {
        int lNewSimSpeed = cAudioInfo::CurrentSimSpeed();
        if (lNewSimSpeed != lSimSpeed)
        {
            lSimSpeed = lNewSimSpeed;
        }
    }

    switch (lEventNum)
    {
        case kTurnOnTv:
            if (!sndEvent)
            {
                return true;
            }

            KillSource(lSourceId);

        case kSndobPlay:
        {
            if (!sndEvent)
            {
                return true;
            }

            cTrack* track = g_pHitMan->GetSoundCache()->GetTrackObject(sndEvent, true);
            if (!track)
            {
                break;
            }

            if (track->GetControlGroup() == kGroupMusic)
            {
                if (m_musicPauseCount)
                {
                    break;
                }
            }
            else
            {
                bool in_social_mode = false;
                if (_globals._pSelectedSim &&
                    _globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataSocialTargetID))
                {
                    in_social_mode = true;
                }

                if (GetSimulator()->GetSpeed() && in_social_mode)
                {
                    return true;
                }

                if (track->GetControlGroup() == kGroupSfx)
                {
                    if (m_sfxPauseCount)
                    {
                        break;
                    }
                }
                else if (track->GetControlGroup() == kGroupVox)
                {
                    if (m_sfxPauseCount)
                    {
                        break;
                    }
                }
                else if (m_sfxPauseCount)
                {
                    break;
                }
            }

            if (!track->IsPlaying())
            {
                m_InstanceIdFromSndobId.erase(sndEvent);
            }

            if (track->GetArgsType() == kArgsNormal || !lSourceId)
            {
                track->PlayPause(lSourceId, kFullVolume, kCenterPan, timeToPlay);
                track->Unpause();
            }
            else
            {
                AddToInstanceMap(sndEvent, lSourceId);
                int vol;
                int pan;
                int lVol;
                int rVol;
                int fVol;
                int bVol;
                GetSndobSurroundVols(sndEvent, lVol, rVol, fVol, bVol);
                ConvertSurroundToVolPan(lVol, rVol, fVol, bVol, vol, pan);

                track->m_isFootStep = isFootStep;
                track->PlayPause(lSourceId, vol, pan, timeToPlay);
                track->SetVolume(vol);
                track->SetPan(pan);
                track->Unpause();
            }
            break;
        }

        case kSndobCancelNote:
            _pActualAudio->StopMusic();
            break;

        case kKillAll:
            g_pHitMan->GetSoundCache()->KillAll();
            GetSoundPlayer()->KillAllEvent();
            m_InstanceIdFromSndobId.erase(m_InstanceIdFromSndobId.begin(), m_InstanceIdFromSndobId.end());
            if (m_pAmbientScorePlayer)
            {
                m_pAmbientScorePlayer->Stop();
            }
            UpdateAllSndobVolPan();
            break;

        case kPause:
            Pause();
            break;
        case kUnpause:
            Unpause();
            break;
        case kPauseMusic:
            PauseMusic();
            break;
        case kUnpauseMusic:
            UnpauseMusic();
            break;
        case kPauseSFX:
            PauseSFX();
            break;
        case kUnpauseSFX:
            UnpauseSFX();
            break;
        case kPauseAmbient:
            PauseAmbient();
            break;
        case kUnpauseAmbient:
            UnpauseAmbient();
            break;

        case kEnableSound:
            m_bSoundEnabled = iArg1 != 0;
            if (!m_bSoundEnabled)
            {
                g_pHitMan->GetSoundCache()->KillAll();
            }
            break;

        case kSetMusicMode:
        {
            int prevMode = m_soundModeManager.Mode();
            m_soundModeManager.SetMode(iArg1);
            SetAmbientScore(prevMode);
            break;
        }

        case kSetOldFXVolume:
        {
            int lVolume = iArg1 * kFullVolume / OptionsRecon::kMaxVolume;
            g_pHitMan->ControlGroup(kGroupSfx)->SetVolume(lVolume);
            if (m_pAmbientScorePlayer)
            {
                m_pAmbientScorePlayer->SetVolume(lVolume);
            }
            break;
        }

        case kSetMusicVolume:
            g_pHitMan->ControlGroup(kGroupMusic)->SetVolume(iArg1 * kFullVolume / OptionsRecon::kMaxVolume);
            _pActualAudio->SetMusicVolume(iArg1 / (float)OptionsRecon::kMaxVolume);
            break;
        case kSetVOXVolume:
            g_pHitMan->ControlGroup(kGroupVox)->SetVolume(iArg1 * kFullVolume / OptionsRecon::kMaxVolume);
            break;
        case kGetSFXVolume:
        {
            int* plReturnVal = (int*)iArg1;
            *plReturnVal = g_pHitMan->ControlGroup(kGroupSfx)->Volume() * OptionsRecon::kMaxVolume / kFullVolume;
            break;
        }
        case kGetMusicVolume:
        {
            int* plReturnVal = (int*)iArg1;
            *plReturnVal = g_pHitMan->ControlGroup(kGroupMusic)->Volume() * OptionsRecon::kMaxVolume / kFullVolume;
            break;
        }
        case kGetVOXVolume:
        {
            int* plReturnVal = (int*)iArg1;
            *plReturnVal = g_pHitMan->ControlGroup(kGroupVox)->Volume() * OptionsRecon::kMaxVolume / kFullVolume;
            break;
        }
        case kSetSFXVolume:
        {
            int lVolume = iArg1 * kFullVolume / OptionsRecon::kMaxVolume;
            g_pHitMan->ControlGroup(kGroupSfx)->SetVolume(lVolume);
            break;
        }

        case kSetAmbientVolume:
        {
            int lVolume = iArg1 * kFullVolume / OptionsRecon::kMaxVolume;
            if (m_pAmbientScorePlayer)
            {
                m_pAmbientScorePlayer->SetVolume(lVolume);
            }
            break;
        }

        case kGetAmbientVolume:
            if (m_pAmbientScorePlayer)
            {
                int* plReturnVal = (int*)iArg1;
                *plReturnVal = m_pAmbientScorePlayer->GetVolume() * OptionsRecon::kMaxVolume / kFullVolume;
            }
            break;
    }

    UpdateAllSndobVolPan();
    return true;
}

void cBoxX::SetAmbientScore(int prevMode)
{
    if (prevMode == m_soundModeManager.Mode())
    {
        return;
    }

    switch (m_soundModeManager.Mode())
    {
        case snd::kLive:
            if (prevMode == snd::kDiskOpen)
            {
                UnpauseAmbient();
            }
            else if (_globals._pCurHouse && m_pAmbientScorePlayer)
            {
                char buffer[32];
                Sprintf(buffer, "score%d", _globals._pCurHouse->GetLotNum());
                m_pAmbientScorePlayer->Load(buffer);
                m_pAmbientScorePlayer->Start();
                m_pAmbientScorePlayer->SetPause(m_ambientPauseCount != 0);
            }
            break;

        case snd::kDiskOpen:
            if (prevMode == snd::kLive || prevMode == snd::kCAS)
            {
                PauseAmbient();
            }
            break;
        case snd::kCAS:
            if (prevMode == snd::kDiskOpen)
            {
                UnpauseAmbient();
            }
            break;
        default:
            if (m_pAmbientScorePlayer)
            {
                m_pAmbientScorePlayer->Shutdown();
            }
            break;
    }
}

void cBoxX::SetAmbientScoreVolume(int vol)
{
    if (m_pAmbientScorePlayer)
    {
        m_pAmbientScorePlayer->SetVolume(vol);
    }
}

int cBoxX::GetAmbientScoreVolume()
{
    if (m_pAmbientScorePlayer)
    {
        return m_pAmbientScorePlayer->GetVolume();
    }
    return 0;
}

cBoxX::InstanceMap::iterator cBoxX::FindSndobInstancePair(ERSoundEvent* sndEvent, int lInstanceId)
{
    InstanceMap::iterator itStart = m_InstanceIdFromSndobId.lower_bound(sndEvent);
    InstanceMap::iterator itEnd = m_InstanceIdFromSndobId.upper_bound(sndEvent);
    for (InstanceMap::iterator it = itStart; it != itEnd; it++)
    {
        int lInst = (*it).second;
        if (lInst == lInstanceId)
        {
            return it;
        }
    }

    return m_InstanceIdFromSndobId.end();
}

void cBoxX::AddToInstanceMap(ERSoundEvent* sndEvent, int lInstanceId)
{
    if (FindSndobInstancePair(sndEvent, lInstanceId) == m_InstanceIdFromSndobId.end())
    {
        eastl::pair<ERSoundEvent*, int> p(sndEvent, lInstanceId);
        m_InstanceIdFromSndobId.insert(p);
    }
}

void cBoxX::UpdateAllSndobVolPan()
{
    if (GetSoundPlayer()->GetGameMode() == snd::kLive)
    {
        InstanceMap::iterator itBegin = m_InstanceIdFromSndobId.begin();
        InstanceMap::iterator itEnd = m_InstanceIdFromSndobId.end();
        if (itBegin == itEnd)
        {
            return;
        }

        InstanceMap::iterator itBeginThisSndob = itBegin;
        InstanceMap::iterator itEndThisSndob = itBeginThisSndob;
        itEndThisSndob++;
        while (itBeginThisSndob != itEnd)
        {
            // POTENTIAL RETAIL BUG: dereferences the end iterator
            while ((*itEndThisSndob).first == (*itBeginThisSndob).first && itEndThisSndob != itEnd)
            {
                itEndThisSndob++;
            }
            UpdateSndobVolPan(itBeginThisSndob, itEndThisSndob);
            itBeginThisSndob = itEndThisSndob;
        }
    }

    CheckForTooManySounds();
}

void cBoxX::CheckForTooManySounds()
{
    int lNumTracksPlaying = g_pHitMan->NumActiveTracks();
    if (lNumTracksPlaying < kMaxPlayingTracks)
    {
        return;
    }

    eastl::list<cTrack*, eastl::allocator>& trackList = g_pHitMan->ActiveTrackList();
    eastl::list<cTrack*, eastl::allocator>::iterator it;
    eastl::list<cTrack*, eastl::allocator>::iterator itEnd = trackList.end();

    cTrack* pMinVolTrack = NULL;
    int lMinVol = kFullVolume;
    for (it = trackList.begin(); it != itEnd; ++it)
    {
        cTrack* track = *it;
        if (!g_pHitMan->GetSoundCache()->IsInMemory(track) || track->GetControlGroup() == kGroupMusic)
        {
            continue;
        }

        int lVol = track->CalculateCurrentVolume();
        if (lVol < lMinVol)
        {
            lMinVol = lVol;
            pMinVolTrack = track;
        }
    }

    if (pMinVolTrack)
    {
        pMinVolTrack->Stop();
    }
}

void cBoxX::KillSource(int lSourceId)
{
    InstanceMap::iterator itBegin = m_InstanceIdFromSndobId.begin();
    InstanceMap::iterator itEnd = m_InstanceIdFromSndobId.end();
    InstanceMap::iterator it = itBegin;
    while (it != itEnd)
    {
        if ((*it).second == lSourceId)
        {
            ERSoundEvent* sndEvent = (*it).first;
            InstanceMap::iterator itTemp = it;
            it++;
            m_InstanceIdFromSndobId.erase(itTemp);
            UpdateSndobVolPan(sndEvent);
        }
        else
        {
            it++;
        }
    }

    GetSoundPlayer()->KillSourceEvent(lSourceId);
}

void cBoxX::UpdateSndobVolPan(ERSoundEvent* sndEvent)
{
    InstanceMap::iterator itBegin = m_InstanceIdFromSndobId.lower_bound(sndEvent);
    InstanceMap::iterator itEnd = m_InstanceIdFromSndobId.upper_bound(sndEvent);
    if (itBegin == itEnd)
    {
        cTrack* track = g_pHitMan->GetSoundCache()->GetTrackObject(sndEvent, false);
        if (track)
        {
            track->Stop();
        }
    }
    else
    {
        UpdateSndobVolPan(itBegin, itEnd);
    }
}

void cBoxX::UpdateSndobVolPan(const InstanceMap::iterator& itBegin, const InstanceMap::iterator& itEnd)
{
    if (GetSoundPlayer()->GetGameMode() != snd::kLive)
    {
        return;
    }

    ERSoundEvent* sndEvent = (*itBegin).first;
    cTrack* track = g_pHitMan->GetSoundCache()->GetTrackObject(sndEvent, false);
    if (!track)
    {
        return;
    }

    int vol;
    int pan;
    int lVol;
    int rVol;
    int fVol;
    int bVol;
    GetSndobSurroundVols(sndEvent, lVol, rVol, fVol, bVol);
    ConvertSurroundToVolPan(lVol, rVol, fVol, bVol, vol, pan);

    if (!m_soundModeManager.IsFadingMusic() || track->GetControlGroup() != kGroupMusic)
    {
        track->SetVolume(vol);
        track->SetPan(pan);
    }
}

bool cBoxX::GetSndobSurroundVols(ERSoundEvent* sndEvent, int& lVol, int& rVol, int& fVol, int& bVol)
{
    lVol = 0;
    rVol = 0;
    fVol = 0;
    bVol = 0;

    InstanceMap::iterator itBegin = m_InstanceIdFromSndobId.lower_bound(sndEvent);
    InstanceMap::iterator itEnd = m_InstanceIdFromSndobId.upper_bound(sndEvent);
    cTrack* track = g_pHitMan->GetSoundCache()->GetTrackObject(sndEvent, false);
    if (!track)
    {
        return false;
    }

    for (InstanceMap::iterator it = itBegin; it != itEnd; it++)
    {
        int lInstId = (*it).second;
        int ilVol = 0;
        int irVol = 0;
        int ifVol = 0;
        int ibVol = 0;

        if (track->GetControlGroup() == kGroupMusic)
        {
            GetInstanceVolNoPan(lInstId, track, ilVol);
            if (ilVol < 1)
            {
                ilVol = 1;
            }
            irVol = ilVol;
            fVol = kFullVolume;
            bVol = 0;
        }
        else
        {
            GetInstanceSurroundVol(lInstId, track, ilVol, irVol, ifVol, ibVol);
        }

        lVol += ilVol;
        rVol += irVol;
        fVol += ifVol;
        bVol += ibVol;
    }

    if (lVol + rVol + fVol + bVol == 0)
    {
        lVol = rVol = fVol = 1;
    }

    return true;
}

void cBoxX::Pause()
{
    PauseAmbient();
    PauseSFX();
    PauseMusic();
}

void cBoxX::Unpause()
{
    UnpauseAmbient();
    UnpauseSFX();
    UnpauseMusic();
}

void cBoxX::PauseSFX()
{
    m_sfxPauseCount++;
    g_pHitMan->GetSoundCache()->PauseGroup(kGroupNone);
    g_pHitMan->GetSoundCache()->PauseGroup(kGroupSfx);
    g_pHitMan->GetSoundCache()->PauseGroup(kGroupVox);
    g_pHitMan->DuckMapRemoveAll();
}

void cBoxX::UnpauseSFX()
{
    if (m_sfxPauseCount)
    {
        m_sfxPauseCount--;
    }
    if (!m_sfxPauseCount)
    {
        g_pHitMan->GetSoundCache()->UnpauseGroup(kGroupNone);
        g_pHitMan->GetSoundCache()->UnpauseGroup(kGroupSfx);
        g_pHitMan->GetSoundCache()->UnpauseGroup(kGroupVox);
    }
}

void cBoxX::PauseAmbient()
{
    m_ambientPauseCount++;
    if (m_pAmbientScorePlayer)
    {
        m_pAmbientScorePlayer->SetPause(true);
    }
}

void cBoxX::UnpauseAmbient()
{
    if (m_ambientPauseCount)
    {
        m_ambientPauseCount--;
    }
    if (!m_ambientPauseCount && m_pAmbientScorePlayer)
    {
        m_pAmbientScorePlayer->SetPause(false);
    }
}

void cBoxX::PauseMusic()
{
    m_musicPauseCount++;
    g_pHitMan->GetSoundCache()->PauseGroup(kGroupMusic);
    m_soundModeManager.Pause();
}

void cBoxX::UnpauseMusic()
{
    if (m_musicPauseCount)
    {
        m_musicPauseCount--;
    }
    if (!m_musicPauseCount)
    {
        g_pHitMan->GetSoundCache()->UnpauseGroup(kGroupMusic);
        m_soundModeManager.Unpause();
    }
}

void cBoxX::GetListenerPosAndDir(const ESimsCam* cam, EVec3& listenPos, EVec3& listenDir)
{
    if (cam)
    {
        EVec3 camDir = cam->GetTarget() - cam->GetEye();
        camDir.Normalize();
        listenPos = cam->GetEye();
        listenDir = camDir;
        listenPos = cam->GetEye() + camDir * g_cam_dist;
        listenPos.z -= g_cam_height;
        if (listenPos.z < 0.0f)
        {
            listenPos.z = 0.0f;
        }
    }
    else
    {
        listenPos = EVec3(0.0f, 0.0f, 0.0f);
        listenDir = EVec3(0.0f, 1.0f, 0.0f);
    }
}

cSoundModeManager::cSoundModeManager()
{
    m_lMode = snd::kFrontEnd;
    m_fadeOutMusic = false;
    m_fadeInMusic = false;
    m_fadeMusicDelta = 0;
    m_fadeOutSFX = false;
    m_fadeInSFX = false;
    m_musicFadeVol = 0.0f;
    m_fadeSFXDelta = 0;
    m_loadSfxVoice = NULL;
    m_loadSfxRes = NULL;
    m_loadSfxResId = 0;
    m_curFrontEndTrack = 0;
    m_curDemoTrack = 1;
    m_curCASTrack = 0;
}

void cSoundModeManager::Pause()
{
    if (m_lMode != snd::kLoad)
    {
        _pActualAudio->PauseMusic();
        _pActualAudio->Flush(true);
    }
}

void cSoundModeManager::Unpause()
{
    _pActualAudio->ResumeMusic();
    _pActualAudio->Flush(true);
}

void cSoundModeManager::FadeOutMusic(unsigned int fadeMusicDelta)
{
    m_fadeOutMusic = true;
    m_fadeMusicDelta = fadeMusicDelta;
}

void cSoundModeManager::FadeOutSFX(unsigned int fadeSFXDelta)
{
    m_fadeOutSFX = true;
    m_fadeSFXDelta = fadeSFXDelta;
}

void cSoundModeManager::SetMode(int lMode)
{
    static int sfx_vol = 0;
    if (lMode == m_lMode)
    {
        return;
    }

    if (lMode == snd::kLoad)
    {
        sfx_vol = GetSoundPlayer()->GetSFXVolume();
        int music_vol = GetSoundPlayer()->GetMusicVolume();
        GetSoundPlayer()->SetSFXVolume(music_vol);
    }
    else if (m_lMode == snd::kLoad)
    {
        GetSoundPlayer()->SetSFXVolume(sfx_vol);
    }

    int oldMode = m_lMode;
    m_lMode = lMode;
    if (m_lMode == snd::kLoad || m_lMode == snd::kLive || m_lMode == snd::kDiskOpen)
    {
        if (m_fadeOutMusic)
        {
            _pActualAudio->StopMusic();
            _pActualAudio->Flush(true);
            m_fadeOutMusic = false;
        }
        else if (oldMode == snd::kBuildBuy && m_lMode == snd::kLive)
        {
            FadeOutMusic(kModeChangeFadeDelta);
        }
    }
    else
    {
        FadeOutMusic(kModeChangeFadeDelta);
    }
}

void cSoundModeManager::UpdateMusicVolume()
{
    if (!_pActualAudio->IsPlayingMusic())
    {
        return;
    }

    if (m_fadeOutMusic)
    {
        float curVol = _pActualAudio->GetMusicVolume();
        if (0.0f != m_musicFadeVol)
        {
            curVol = m_musicFadeVol;
        }

        float delta = m_fadeMusicDelta / (float)kFullVolume;
        curVol -= delta;
        if (curVol <= 0.0f)
        {
            m_fadeOutMusic = false;
            m_musicFadeVol = 0.0f;
            _pActualAudio->StopMusic();
            _pActualAudio->Flush(true);
        }
        else
        {
            _pActualAudio->SetMusicVolume(curVol);
            m_musicFadeVol = curVol;
        }
    }
    else if (m_fadeInMusic)
    {
        float curVol = _pActualAudio->GetMusicVolume();
        if (0.0f != m_musicFadeVol)
        {
            curVol = m_musicFadeVol;
        }

        float delta = m_fadeMusicDelta / (float)kFullVolume;
        curVol += delta;
        if (curVol >= _globals.m_pOptionsRecon->m_nMusicVolume / (float)OptionsRecon::kMaxVolume)
        {
            // POTENTIAL RETAIL BUG: missing / 1024
            float vol = (_globals.m_pOptionsRecon->m_nMusicVolume * kFullVolume) / (float)OptionsRecon::kMaxVolume;
            m_musicFadeVol = 0.0f;
            m_fadeInMusic = false;
            _pActualAudio->SetMusicVolume(vol);
        }
        else
        {
            m_musicFadeVol = curVol;
            _pActualAudio->SetMusicVolume(curVol);
        }
    }
    else
    {
        int curVol = (_globals.m_pOptionsRecon->m_nMusicVolume * kFullVolume) / OptionsRecon::kMaxVolume;
        int lastVol = g_pHitMan->ControlGroup(kGroupMusic)->Volume();
        if (lastVol == curVol)
        {
            return;
        }

        g_pHitMan->ControlGroup(kGroupMusic)->SetVolume(curVol);
        switch (m_lMode)
        {
            case snd::kFrontEnd:
                _pActualAudio->SetMusicVolume(kFrontendMusicVolumeScale * (curVol / (float)kFullVolume));
                break;
            case snd::kCAS:
                _pActualAudio->SetMusicVolume(kCASMusicVolumeScale * (curVol / (float)kFullVolume));
                break;
            default:
                _pActualAudio->SetMusicVolume(curVol / (float)kFullVolume);
                break;
        }
    }
}

void cSoundModeManager::UpdateSFXVolume()
{
    int curVol = g_pHitMan->ControlGroup(kGroupSfx)->Volume();
    int curVOXVol = g_pHitMan->ControlGroup(kGroupVox)->Volume();
    int curAmbVol = g_pBoxX->GetAmbientScoreVolume();
    bool setVol = false;

    if (m_fadeOutSFX)
    {
        curVol -= m_fadeSFXDelta;
        if (curVol <= 0)
        {
            curVol = 0;
        }

        curVOXVol -= m_fadeSFXDelta;
        if (curVOXVol <= 0)
        {
            curVOXVol = 0;
        }

        curAmbVol -= m_fadeSFXDelta;
        if (curAmbVol <= 0)
        {
            curAmbVol = 0;
        }

        // POTENTIAL RETAIL BUG: curVol left out
        if (curVOXVol + curVOXVol + curAmbVol <= 0)
        {
            m_fadeOutSFX = false;
            // RETAIL BUG: this kill (and the ambient score's stop) can land after a fast load has started the new region's sounds
            g_pBoxX->Event(cBoxX::kKillAll, 0, 0, NULL, 0.0f, false);
        }
        setVol = true;
    }
    else if (m_fadeInSFX)
    {
        int done = 0;
        curVol += m_fadeSFXDelta;
        if (curVol >= (_globals.m_pOptionsRecon->m_nSFXVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curVol = (_globals.m_pOptionsRecon->m_nSFXVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            done |= kFadeInDoneSFX;
        }

        curVOXVol += m_fadeSFXDelta;
        if (curVOXVol >= (_globals.m_pOptionsRecon->m_nVOXVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curVOXVol = (_globals.m_pOptionsRecon->m_nVOXVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            done |= kFadeInDoneVOX;
        }

        curAmbVol += m_fadeSFXDelta;
        if (curAmbVol >= (_globals.m_pOptionsRecon->m_nAmbientVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curAmbVol = (_globals.m_pOptionsRecon->m_nAmbientVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            done |= kFadeInDoneAmbient;
        }

        if (done == kFadeInDoneAll)
        {
            m_fadeInSFX = false;
        }
        setVol = true;
    }
    else
    {
        if (curVol != (_globals.m_pOptionsRecon->m_nSFXVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curVol = (_globals.m_pOptionsRecon->m_nSFXVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            setVol = true;
        }
        if (curVOXVol != (_globals.m_pOptionsRecon->m_nVOXVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curVOXVol = (_globals.m_pOptionsRecon->m_nVOXVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            setVol = true;
        }
        if (curAmbVol != (_globals.m_pOptionsRecon->m_nAmbientVolume * kFullVolume) / OptionsRecon::kMaxVolume)
        {
            curAmbVol = (_globals.m_pOptionsRecon->m_nAmbientVolume * kFullVolume) / OptionsRecon::kMaxVolume;
            setVol = true;
        }
    }

    if (setVol)
    {
        g_pHitMan->ControlGroup(kGroupSfx)->SetVolume(curVol);
        g_pHitMan->ControlGroup(kGroupVox)->SetVolume(curVOXVol);
        g_pBoxX->SetAmbientScoreVolume(curAmbVol);
    }
}

void cSoundModeManager::UpdateLoadMusic()
{
    if (m_lMode == snd::kLoad && !_app.IsMovieStarting() && !_app.IsMoviePlaying())
    {
        if (!m_loadSfxVoice)
        {
            if (_pActualAudio->IsPlayingMusic())
            {
                FadeOutMusic(kLoadFadeDelta);
                FadeOutSFX(kLoadFadeDelta);
            }

            m_loadSfxVoice = _pActualAudio->AudioAllocVoice();
            if (m_loadSfxVoice && !m_loadSfxResId)
            {
                if (_globals._pCurHouse)
                {
                    E_ASSERT(_globals._pCurHouse->GetLotNum());
                }

                char* sfxFileBase = "music_load_lottrans_loop";
                int trackNum = (rand() / 4) % kNumLoadMusicTracks + 1;
                char sfxFile[64];
                Sprintf(sfxFile, "%s%d", sfxFileBase, trackNum);
                m_loadSfxResId = EResourceManager::CalcId(sfxFile, true);
#if defined(EA_PLATFORM_PS2)
                _pAudiosampleman->AddRefAsync(m_loadSfxResId);
#else
                _pAudiosampleman->AddRef(m_loadSfxResId, NULL, 0);
#endif
            }
        }
        else if (!m_loadSfxRes)
        {
            m_loadSfxRes = _pAudiosampleman->GetRef(m_loadSfxResId);
            if (m_loadSfxRes)
            {
                _pActualAudio->AudioBindVoice(m_loadSfxVoice, m_loadSfxResId);
                m_loadSfxResId = 0;

                EVoiceDesc desc;
                desc.SetLeftVolume(g_pHitMan->ControlGroup(kGroupSfx)->Volume() / (float)kFullVolume);
                desc.SetRightVolume(g_pHitMan->ControlGroup(kGroupSfx)->Volume() / (float)kFullVolume);
                desc.SetPlaying(true);
                _pActualAudio->SetVoiceState(m_loadSfxVoice, desc);
            }
        }
    }
    else
    {
        if (m_loadSfxVoice)
        {
            _pActualAudio->UnbindVoice(m_loadSfxVoice);
            _pActualAudio->FreeVoice(m_loadSfxVoice);
            m_loadSfxVoice = NULL;
        }
        if (m_loadSfxRes)
        {
            m_loadSfxRes->DelRef();
            m_loadSfxRes = NULL;
        }
        else if (m_loadSfxResId)
        {
            _pAudiosampleman->DelRefAsync(m_loadSfxResId, EResourceManager::ENABLE_CACHING);
            m_loadSfxResId = 0;
        }
    }
}

static const int kNumFrontEndTracks = 9;
static const int kFirstDemoTrack = 1;
static const int kFirstBuildBuyTrack = 1;
static const int kLastBuildBuyTrack = 4;
static const int kFirstCASTrack = 5;
static const int kLastCASTrack = kNumFrontEndTracks - 1;

#if defined(EA_PLATFORM_PS2)
static const float kFrontEndMusicVolume = 0.5f;
#else
static const float kFrontEndMusicVolume = 1.0f;
#endif

static char* s_frontEndTracks[kNumFrontEndTracks] = { "music_menu_theme_loop", "music_menu_BB_loop1",
                                                      "music_menu_BB_loop2",   "music_menu_BB_loop3",
                                                      "music_menu_BB_loop4",   "music_menu_CAF_loop1",
                                                      "music_menu_CAF_loop2",  "music_menu_CAF_loop3",
                                                      "music_menu_CAF_loop4" };

char* cSoundModeManager::GetFrontEndMusicTrack(bool bCurrent)
{
    if (bCurrent)
    {
        return s_frontEndTracks[m_curFrontEndTrack];
    }
    return s_frontEndTracks[0];
}

void cSoundModeManager::StartFrontEndMusic(bool bCurrent)
{ StartMusicTrack(GetFrontEndMusicTrack(bCurrent), kFrontEndMusicVolume); }

char* cSoundModeManager::GetDemoMusicTrack(bool bCurrent)
{
    if (bCurrent)
    {
        return s_frontEndTracks[m_curDemoTrack];
    }
    return s_frontEndTracks[kFirstDemoTrack];
}

void cSoundModeManager::NextDemoTrack()
{
    m_curDemoTrack++;
    if (m_curDemoTrack >= kNumFrontEndTracks)
    {
        m_curDemoTrack = kFirstDemoTrack;
    }
}

void cSoundModeManager::StartMusicTrack(const char* trackName, float volumeScalar)
{
    m_fadeOutMusic = false;
    _pActualAudio->PlayMusic(EPMDesc(trackName, false));
    if (!m_fadeInMusic)
    {
        _pActualAudio->SetMusicVolume(volumeScalar * _globals.m_pOptionsRecon->m_nMusicVolume /
                                      (float)OptionsRecon::kMaxVolume);
    }
}

void cSoundModeManager::StartBuildBuyMusic()
{
    if (m_curCASTrack < kFirstBuildBuyTrack || m_curCASTrack > kLastBuildBuyTrack)
    {
        m_curCASTrack = (_framecount & 1) + kFirstBuildBuyTrack;
    }
    else
    {
        m_curCASTrack++;
        if (m_curCASTrack > kLastBuildBuyTrack)
        {
            m_curCASTrack = kFirstBuildBuyTrack;
        }
    }

    StartMusicTrack(s_frontEndTracks[m_curCASTrack], 1.0f);
}

void cSoundModeManager::StartCASMusic()
{
    if (m_curCASTrack < kFirstCASTrack || m_curCASTrack > kLastCASTrack)
    {
        m_curCASTrack = (_framecount & 1) + kFirstCASTrack;
    }
    else
    {
        m_curCASTrack++;
        if (m_curCASTrack > kLastCASTrack)
        {
            m_curCASTrack = kFirstCASTrack;
        }
    }

    StartMusicTrack(s_frontEndTracks[m_curCASTrack], 1.0f);
}

void cSoundModeManager::Update()
{
    if (!_gd.m_bPreDrawStatus)
    {
        return;
    }
    if (GetSoundPlayer() && GetSoundPlayer()->IsPaused() && m_lMode != snd::kBuildBuy)
    {
        return;
    }

    UpdateMusicVolume();
    UpdateSFXVolume();
    UpdateLoadMusic();

    if (m_lMode == snd::kDiskOpen)
    {
        if (_pActualAudio->IsPlayingMusic())
        {
            _pActualAudio->StopMusic();
        }
    }
    else if (_globals.m_pOptionsRecon->m_nMusicVolume && !_pActualAudio->IsPlayingMusic())
    {
        m_fadeInMusic = false;
        m_fadeOutMusic = false;
        m_musicFadeVol = 0.0f;

        switch (m_lMode)
        {
            case snd::kFrontEnd:
                StartFrontEndMusic(false);
                break;
            case snd::kCAS:
                StartCASMusic();
                break;
            case snd::kBuildBuy:
                StartBuildBuyMusic();
                break;
            case snd::kLive:
                break;
        }
    }
}
