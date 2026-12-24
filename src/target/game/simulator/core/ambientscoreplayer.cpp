#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include "target/game/simulator/core/globs.h"

#include "common/base/core/e_vec3.h"
#include <EASTL/allocator.h>
#include "target/game/simulator/core/ambientsoundplayer.h"
#include "common/engine/resource/e_rambientscore.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "target/game/simulator/core/ambientscoreplayer.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/level/e_igameinstance.h"
#include "common/engine/resource/reffects_attachment.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/cas/ezodiac.h"
#include "target/game/simulator/core/motivecurvemap.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"

static const int kUpdateIntervalMS = 1000;
static const int kMaxProbability = 100;

bool AmbientScorePlayer::s_duckAmbient = false;

AmbientScorePlayer::AmbientScorePlayer()
    : m_state(SCORE_STOPPED)
    , m_isPaused(false)
    , m_curAmbientScore(NULL)
    , m_ambientSoundPlayers(NULL)
    , m_numPlayingSounds(0)
    , m_volume(kFullVolume)
    , m_minSounds(0)
    , m_maxSounds(2)
{
    m_curGameTime = 0.0f;
    m_lastUpdateTime = timeGetTime();
}

AmbientScorePlayer::~AmbientScorePlayer() { Shutdown(); }

void AmbientScorePlayer::Update()
{
    if (!m_curAmbientScore || !m_ambientSoundPlayers)
    {
        return;
    }

    for (int i = 0; i < m_maxSounds; i++)
    {
        if (m_ambientSoundPlayers[i].IsValid())
        {
            m_ambientSoundPlayers[i].Update();
        }
    }

    int timediff = timeGetTime() - m_lastUpdateTime;
    if (timediff > 0 && timediff < kUpdateIntervalMS)
    {
        return;
    }

    m_lastUpdateTime = timeGetTime();
    RemoveFinishedSounds();

    switch (m_state)
    {
        case SCORE_RUNNING:
        {
            unsigned int totalProbability = 0;
            eastl::vector<const ERAmbientSound*, eastl::allocator> activeSounds;
            for (const ERAmbientSound* itSounds = m_curAmbientScore->m_sounds.begin();
                 itSounds != m_curAmbientScore->m_sounds.end(); itSounds++)
            {
                if (itSounds->m_samples.size() && SoundRangeCoversCurTime(itSounds) && !SoundAlreadyPlaying(itSounds) &&
                    SoundInHearingDistance(itSounds) && SoundAllowedByWeatherState(itSounds))
                {
                    totalProbability += itSounds->m_probability;
                    activeSounds.push_back(itSounds);
                }
            }

            if (!totalProbability || !activeSounds.size())
            {
                return;
            }

            int soundsNeeded = m_minSounds - m_numPlayingSounds;
            if (soundsNeeded < 0)
            {
                soundsNeeded = 0;
            }

            if (m_numPlayingSounds < m_maxSounds)
            {
                AmbientSoundPlayer* pSoundPlayer =
                    AddSoundBasedOnProbability(activeSounds, totalProbability, soundsNeeded > 0);
                if (pSoundPlayer)
                {
                    pSoundPlayer->Start();
                }
            }
            break;
        }

        case SCORE_STOPPED:
        case SCORE_PAUSED:
            break;
    }
}

void AmbientScorePlayer::SetListenerCount(int count) { m_listenerInfoVect.resize(count); }

void AmbientScorePlayer::UpdateListener(unsigned int listenerIndex, const EVec3& pos, const EVec3& dir)
{
    if (listenerIndex >= m_listenerInfoVect.size())
    {
        SetListenerCount(listenerIndex + 1);
    }

    ListenerInfo* listenerInfo = &m_listenerInfoVect[listenerIndex];
    listenerInfo->m_pos = pos;
    listenerInfo->m_dir = dir;

    if (GetFixedWorld())
    {
        if (listenerInfo->m_pos.x < 0.0f || listenerInfo->m_pos.x >= GetFixedWorld()->GetYSize() ||
            listenerInfo->m_pos.y < 0.0f || listenerInfo->m_pos.y >= GetFixedWorld()->GetXSize())
        {
            listenerInfo->m_room = 0;
        }
        else
        {
            CTilePt tilept(listenerInfo->m_pos.y, listenerInfo->m_pos.x, 1);
            listenerInfo->m_room = GetFixedWorld()->GetRoomIdFromPoint(tilept);
        }
    }
    else
    {
        listenerInfo->m_room = -1;
    }
}

void AmbientScorePlayer::SetTime(float curGameTime) { m_curGameTime = curGameTime; }

float AmbientScorePlayer::GetTime() const { return m_curGameTime; }

bool AmbientScorePlayer::Load(const char* scoreName)
{
    if (!KillAllAmbientSounds())
    {
        return false;
    }

    if (m_curAmbientScore)
    {
        g_ambientscoreman.DelRef(m_curAmbientScore->GetResId(), EResourceManager::ENABLE_CACHING);
        m_curAmbientScore = NULL;
    }

    m_curAmbientScore = g_ambientscoreman.AddRef(scoreName, NULL, 0);
    if (m_ambientSoundPlayers)
    {
        SAFE_DELETE_ARR(m_ambientSoundPlayers);
    }

    if (m_curAmbientScore)
    {
        m_minSounds = m_curAmbientScore->m_minSounds;
        m_maxSounds = m_curAmbientScore->m_maxSounds;
        m_ambientSoundPlayers = new AmbientSoundPlayer[m_maxSounds];
        for (int i = 0; i < m_maxSounds; i++)
        {
            m_ambientSoundPlayers[i].SetScorePlayer(this);
        }
    }

    return true;
}

bool AmbientScorePlayer::Start()
{
    m_lastUpdateTime = timeGetTime();
    m_state = SCORE_RUNNING;
    return true;
}

bool AmbientScorePlayer::Stop()
{
    m_state = SCORE_STOPPED;
    if (!KillAllAmbientSounds())
    {
        return false;
    }

    return true;
}

bool AmbientScorePlayer::Shutdown()
{
    if (!Stop())
    {
        return false;
    }

    KillAllAmbientSounds();
    if (m_curAmbientScore)
    {
        g_ambientscoreman.DelRef(m_curAmbientScore->GetResId(), EResourceManager::ENABLE_CACHING);
        m_curAmbientScore = NULL;
    }

    if (m_ambientSoundPlayers)
    {
        SAFE_DELETE_ARR(m_ambientSoundPlayers);
    }

    m_numPlayingSounds = 0;
    return true;
}

bool AmbientScorePlayer::SetPause(bool bPause)
{
    m_state = bPause ? SCORE_PAUSED : SCORE_RUNNING;
    if (!m_ambientSoundPlayers)
    {
        return true;
    }

    if (bPause)
    {
        for (int i = 0; i < m_maxSounds; i++)
        {
            // POTENTIAL RETAIL BUG: only pauses the first sound
            if (m_ambientSoundPlayers[i].IsValid() && m_ambientSoundPlayers[i].Pause())
            {
                return true;
            }
        }
    }
    else
    {
        for (int i = 0; i < m_maxSounds; i++)
        {
            // POTENTIAL RETAIL BUG: only resumes the first sound
            if (m_ambientSoundPlayers[i].IsValid() && m_ambientSoundPlayers[i].UnPause())
            {
                return true;
            }
        }
    }

    return true;
}

bool AmbientScorePlayer::SetVolume(int volume)
{
    m_volume = volume;
    return true;
}

int AmbientScorePlayer::GetVolume() const { return m_volume; }

const ERAmbientScore* AmbientScorePlayer::GetAmbientScore() const { return m_curAmbientScore; }

const eastl::vector<AmbientScorePlayer::ListenerInfo, eastl::allocator>* AmbientScorePlayer::GetListenerInfos() const
{ return &m_listenerInfoVect; }

bool AmbientScorePlayer::SoundRangeCoversCurTime(const ERAmbientSound* ambientSound) const
{
    if (ambientSound->m_startTime < ambientSound->m_endTime && ambientSound->m_startTime <= m_curGameTime &&
        m_curGameTime < ambientSound->m_endTime)
    {
        return true;
    }

    if (ambientSound->m_startTime >= ambientSound->m_endTime &&
        (m_curGameTime >= ambientSound->m_startTime || m_curGameTime < ambientSound->m_endTime))
    {
        return true;
    }

    return false;
}

bool AmbientScorePlayer::SoundAlreadyPlaying(const ERAmbientSound* ambientSound)
{
    for (int i = 0; i < m_maxSounds; i++)
    {
        if (m_ambientSoundPlayers[i].IsValid() && m_ambientSoundPlayers[i].GetAmbientSound() == ambientSound)
        {
            return true;
        }
    }
    return false;
}

bool AmbientScorePlayer::SoundInHearingDistance(const ERAmbientSound* ambientSound)
{
    for (ListenerInfo* it = m_listenerInfoVect.begin(); it != m_listenerInfoVect.end(); it++)
    {
        switch (ambientSound->m_positionType)
        {
            case ERAmbientSound::kPositionPoint:
            {
                EVec3 delta(it->m_pos.x - ambientSound->m_point1.x, it->m_pos.y - ambientSound->m_point1.y,
                            it->m_pos.z - ambientSound->m_point1.z);
                if (delta.MagSq() < ambientSound->m_radius * ambientSound->m_radius)
                {
                    return true;
                }
                break;
            }

            case ERAmbientSound::kPositionNearListener:
            case ERAmbientSound::kPositionNearListenerOutside:
            case ERAmbientSound::kPositionNearestAmbientObject:
                return true;

            case ERAmbientSound::kPositionInBox:
            case ERAmbientSound::kPositionInBoxOutside:
            case ERAmbientSound::kPositionInBoxLightWind:
            case ERAmbientSound::kPositionInBoxModerateWind:
            case ERAmbientSound::kPositionInBoxHeavyWind:
            case ERAmbientSound::kPositionInBoxVeryHeavyWind:
            case ERAmbientSound::kPositionInBoxLightRain:
            case ERAmbientSound::kPositionInBoxModerateRain:
            case ERAmbientSound::kPositionInBoxHeavyRain:
            case ERAmbientSound::kPositionInBoxVeryHeavyRain:
                if (ambientSound->m_looping & ERAmbientSound::kFlagOutsideBox)
                {
                    if (it->m_pos.x < ambientSound->m_point1.x + ambientSound->m_radius ||
                        it->m_pos.x > ambientSound->m_point2.x - ambientSound->m_radius ||
                        it->m_pos.y < ambientSound->m_point2.y + ambientSound->m_radius ||
                        it->m_pos.y > ambientSound->m_point1.y - ambientSound->m_radius ||
                        it->m_pos.z < ambientSound->m_point2.z + ambientSound->m_radius ||
                        it->m_pos.z > ambientSound->m_point1.z - ambientSound->m_radius)
                    {
                        return true;
                    }
                }
                else if (it->m_pos.x > ambientSound->m_point1.x - ambientSound->m_radius &&
                         it->m_pos.x < ambientSound->m_point2.x + ambientSound->m_radius &&
                         it->m_pos.y > ambientSound->m_point2.y - ambientSound->m_radius &&
                         it->m_pos.y < ambientSound->m_point1.y + ambientSound->m_radius &&
                         it->m_pos.z > ambientSound->m_point2.z - ambientSound->m_radius &&
                         it->m_pos.z < ambientSound->m_point1.z + ambientSound->m_radius)
                {
                    return true;
                }
                break;
        }
    }

    return false;
}

bool AmbientScorePlayer::SoundAllowedByWeatherState(const ERAmbientSound* ambientSound)
{
    WeatherManager* pWeatherManager = GetWeatherManager();
    Weather::WindLevel windLevel = pWeatherManager->GetWindLevelForAmbientSound();
    Weather::RainLevel rainLevel = pWeatherManager->GetRainLevelForAmbientSound();

    switch (ambientSound->m_positionType)
    {
        case ERAmbientSound::kPositionInBoxLightWind:
            if (windLevel != Weather::WIND_LEVEL_LIGHT)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxModerateWind:
            if (windLevel != Weather::WIND_LEVEL_MODERATE)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxHeavyWind:
            if (windLevel != Weather::WIND_LEVEL_HEAVY)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxVeryHeavyWind:
            if (windLevel != Weather::WIND_LEVEL_VERY_HEAVY)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxLightRain:
            if (rainLevel != Weather::RAIN_LEVEL_LIGHT)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxModerateRain:
            if (rainLevel != Weather::RAIN_LEVEL_MODERATE)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxHeavyRain:
            if (rainLevel != Weather::RAIN_LEVEL_HEAVY)
            {
                return false;
            }
            break;
        case ERAmbientSound::kPositionInBoxVeryHeavyRain:
            if (rainLevel != Weather::RAIN_LEVEL_VERY_HEAVY)
            {
                return false;
            }
            break;

        default:
            if ((ambientSound->m_looping & ERAmbientSound::kFlagNotInRain) && rainLevel >= Weather::RAIN_LEVEL_LIGHT)
            {
                return false;
            }

            if ((ambientSound->m_looping & ERAmbientSound::kFlagNotInHeavyWind) &&
                windLevel >= Weather::WIND_LEVEL_HEAVY)
            {
                return false;
            }
            break;
    }

    return true;
}

AmbientSoundPlayer* AmbientScorePlayer::AddSoundBasedOnProbability(
    eastl::vector<const ERAmbientSound*, eastl::allocator>& soundVect,
    int totalPlayProb,
    bool bForce)
{
    int randValue = (totalPlayProb >= kMaxProbability || bForce) ? SRand(totalPlayProb) : SRand(kMaxProbability);
    if (randValue > totalPlayProb)
    {
        return NULL;
    }

    for (const ERAmbientSound** it = soundVect.begin(); it != soundVect.end(); ++it)
    {
        if (randValue <= (*it)->m_probability)
        {
            return AddNewAmbientSoundPlayer(*it);
        }

        randValue -= (*it)->m_probability;
    }

    return NULL;
}

bool AmbientScorePlayer::KillAllAmbientSounds()
{
    if (!m_ambientSoundPlayers)
    {
        return true;
    }

    bool bSuccess = true;
    for (int i = 0; i < m_maxSounds; i++)
    {
        if (!m_ambientSoundPlayers[i].IsValid())
        {
            continue;
        }

        if (!m_ambientSoundPlayers[i].Stop())
        {
            bSuccess = false;
        }
        else
        {
            m_ambientSoundPlayers[i].SetAmbientSound(NULL);
            m_numPlayingSounds--;
        }
    }

    return bSuccess;
}

AmbientSoundPlayer* AmbientScorePlayer::AddNewAmbientSoundPlayer(const ERAmbientSound* pAmbientSound)
{
    for (int i = 0; i < m_maxSounds; i++)
    {
        if (!m_ambientSoundPlayers[i].IsValid())
        {
            m_ambientSoundPlayers[i].SetAmbientSound(pAmbientSound);
            m_numPlayingSounds++;
            return &m_ambientSoundPlayers[i];
        }
    }
    return NULL;
}

bool AmbientScorePlayer::RemoveAmbientSoundPlayer(const ERAmbientSound* pAmbientSound)
{
    for (int i = 0; i < m_maxSounds; i++)
    {
        if (m_ambientSoundPlayers[i].IsValid() && m_ambientSoundPlayers[i].GetAmbientSound() == pAmbientSound)
        {
            if (!m_ambientSoundPlayers[i].Stop())
            {
                return false;
            }

            m_ambientSoundPlayers[i].SetAmbientSound(NULL);
            m_numPlayingSounds--;
            return true;
        }
    }
    return false;
}

void AmbientScorePlayer::RemoveFinishedSounds()
{
    for (int i = 0; i < m_maxSounds; i++)
    {
        if (!m_ambientSoundPlayers[i].IsValid())
        {
            continue;
        }

        if (m_ambientSoundPlayers[i].GetAmbientSound()->m_looping & ERAmbientSound::kFlagLooping)
        {
            if (!SoundRangeCoversCurTime(m_ambientSoundPlayers[i].GetAmbientSound()))
            {
                m_ambientSoundPlayers[i].Stop();
                m_ambientSoundPlayers[i].SetAmbientSound(NULL);
                m_numPlayingSounds--;
            }
        }
        else if (m_ambientSoundPlayers[i].IsFinished())
        {
            m_ambientSoundPlayers[i].Stop();
            m_ambientSoundPlayers[i].SetAmbientSound(NULL);
            m_numPlayingSounds--;
        }
    }
}
