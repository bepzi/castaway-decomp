#include "target/game/eorhouse.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/base/core/e_math.h"
#include "target/game/influencemap.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/object.h"
#include "common/engine/core/e_engine.h"
#include "target/game/simulator/core/igzsndsys.h"
#include "common/engine/resource/e_rambientscore.h"

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"

#include "target/game/simulator/core/ambientscoreplayer.h"
#include "target/game/simulator/core/ambientsoundplayer.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/boxx.h"
#include "target/game/simulator/core/gzsndsys.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/patch.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/ctilept.h"
#include "target/game/simulator/core/gamesound.h"

AmbientSoundPlayer::AmbientSoundPlayer()
    : m_ambientScorePlayer(NULL)
    , m_ambientSound(NULL)
    , m_gzSnd(NULL)
    , m_curVol(0)
    , m_curPan(0)
    , m_curPos(0.0f, 0.0f, 0.0f)
    , m_moveDir(0, 0)
{
    m_curPlayingSoundId = 0;
    m_startRoom = -1;
}

AmbientSoundPlayer::~AmbientSoundPlayer()
{
    SAFE_RELEASE(m_gzSnd);
    m_ambientSound = NULL;
    m_ambientScorePlayer = NULL;
}

void AmbientSoundPlayer::SetScorePlayer(AmbientScorePlayer* ambientScorePlayer)
{ m_ambientScorePlayer = ambientScorePlayer; }

void AmbientSoundPlayer::SetAmbientSound(const ERAmbientSound* ambientSound) { m_ambientSound = ambientSound; }

void AmbientSoundPlayer::Update()
{
    UpdateSoundPosition();
    UpdatePanAndVolume();
}

bool AmbientSoundPlayer::Start()
{
    if (!m_ambientSound->m_samples.size())
    {
        return false;
    }

    int selectedSound = SRand(m_ambientSound->m_samples.size());
    m_curPlayingSoundId = m_ambientSound->m_samples[selectedSound];
    if (g_pSndSys)
    {
        m_gzSnd = g_pSndSys->CreateSoundEffect(m_curPlayingSoundId, _sysclock.GetSec(), false);
    }
    else
    {
        m_gzSnd = NULL;
    }

    if (m_ambientSound->m_velocity)
    {
        float angle = (m_ambientSound->m_angle * 360 / 255 - m_ambientSound->m_angleVariation) +
                      SRand((int)(20.0f * m_ambientSound->m_angleVariation) + 1) / 10.0f;
        SinCos(ANGLE_DTOR(angle), m_moveDir.y, m_moveDir.x);
        m_moveDir.x *= m_ambientSound->m_velocity / 10.0f;
        m_moveDir.y *= m_ambientSound->m_velocity / 10.0f;
    }
    else
    {
        m_moveDir.x = 0.0f;
        m_moveDir.y = 0.0f;
    }

    SetInitialSoundPosition();
    if (m_ambientSound->m_looping & ERAmbientSound::kFlagMuffledOutsideRoom)
    {
        m_startRoom = 0;
        switch (m_ambientSound->m_positionType)
        {
            case ERAmbientSound::kPositionPoint:
            case ERAmbientSound::kPositionNearListener:
            case ERAmbientSound::kPositionInBox:
            case ERAmbientSound::kPositionNearestAmbientObject:
                if (GetFixedWorld() && m_curPos.x >= 0.0f && m_curPos.x < GetFixedWorld()->GetYSize() &&
                    m_curPos.y >= 0.0f && m_curPos.y < GetFixedWorld()->GetXSize())
                {
                    CTilePt tilePt(m_curPos.y, m_curPos.x, 1);
                    m_startRoom = GetFixedWorld()->GetRoomIdFromPoint(tilePt);
                }
                break;
        }
    }
    else
    {
        m_startRoom = -1;
    }

    if (m_gzSnd)
    {
        UpdatePanAndVolume();
        m_gzSnd->SetPan(m_curPan);
        UpdateSoundVolume();
        m_gzSnd->SetTimeToPlayAt(_sysclock.GetSec());
        m_gzSnd->Play();
    }

    return true;
}

bool AmbientSoundPlayer::Stop()
{
    if (m_gzSnd)
    {
        m_gzSnd->Stop();
        m_gzSnd->Release();
        m_gzSnd = NULL;
    }
    m_startRoom = -1;
    return true;
}

bool AmbientSoundPlayer::Pause()
{
    if (m_gzSnd)
    {
        m_gzSnd->Pause();
    }
    return true;
}

bool AmbientSoundPlayer::UnPause()
{
    if (m_gzSnd)
    {
        m_gzSnd->Unpause();
    }
    return true;
}

#define GZ_AMAX(a, b) ((a) > (b) ? (a) : (b))
#define GZ_AMIN(a, b) ((a) < (b) ? (a) : (b))

static const int kNoListenerPosRange = 40;

void AmbientSoundPlayer::SetInitialSoundPosition()
{
    typedef AmbientScorePlayer::ListenerInfo ListenerInfo;
    switch (m_ambientSound->m_positionType)
    {
        case ERAmbientSound::kPositionPoint:
            m_curPos.x = m_ambientSound->m_point1.x;
            m_curPos.y = m_ambientSound->m_point1.y;
            m_curPos.z = m_ambientSound->m_point1.z;
            break;

        case ERAmbientSound::kPositionNearListener:
        case ERAmbientSound::kPositionNearListenerOutside:
        {
            if (!m_ambientScorePlayer->GetListenerInfos()->size())
            {
                m_curPos.x = SRand(kNoListenerPosRange);
                m_curPos.y = SRand(kNoListenerPosRange);
                m_curPos.z = SRand(kNoListenerPosRange);
                break;
            }

            EVec3 newPos;
            EVec3 diffVect;
            float minDistSq = -1.0f;
            for (const ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
                 it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
            {
                newPos.x = it->m_pos.x + SRand(m_ambientSound->m_radius * 2 + 1) - m_ambientSound->m_radius;
                newPos.y = it->m_pos.y + SRand(m_ambientSound->m_radius * 2 + 1) - m_ambientSound->m_radius;
                newPos.z = it->m_pos.z + SRand(m_ambientSound->m_radius * 2 + 1) - m_ambientSound->m_radius;
                diffVect = newPos - it->m_pos;
                if (minDistSq == -1.0f || minDistSq > diffVect.MagSq())
                {
                    m_curPos = newPos;
                    minDistSq = diffVect.MagSq();
                }
            }
            break;
        }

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
        {
            if (!m_ambientScorePlayer->GetListenerInfos()->size())
            {
                m_curPos.x = m_ambientSound->m_point1.x +
                             SRand((int)(1.0f + (m_ambientSound->m_point2.x - m_ambientSound->m_point1.x)));
                m_curPos.y = m_ambientSound->m_point2.y +
                             SRand((int)(1.0f + (m_ambientSound->m_point1.y - m_ambientSound->m_point2.y)));
                m_curPos.z = m_ambientSound->m_point2.z +
                             SRand((int)(1.0f + (m_ambientSound->m_point1.z - m_ambientSound->m_point2.z)));
                break;
            }

            if (m_ambientSound->m_looping & ERAmbientSound::kFlagLooping)
            {
                UpdateLoopingSoundPosition();
                break;
            }

            EVec3 upleftBound;
            EVec3 botrightBound;
            EVec3 newPos;
            EVec3 diffVect;
            float minDistSq = -1.0f;
            for (const ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
                 it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
            {
                upleftBound.x = GZ_AMAX(m_ambientSound->m_point1.x, it->m_pos.x - m_ambientSound->m_radius);
                upleftBound.y = GZ_AMIN(m_ambientSound->m_point1.y, it->m_pos.y + m_ambientSound->m_radius);
                upleftBound.z = GZ_AMIN(m_ambientSound->m_point1.z, it->m_pos.z + m_ambientSound->m_radius);
                botrightBound.x = GZ_AMIN(m_ambientSound->m_point2.x, it->m_pos.x + m_ambientSound->m_radius);
                botrightBound.y = GZ_AMAX(m_ambientSound->m_point2.y, it->m_pos.y - m_ambientSound->m_radius);
                botrightBound.z = GZ_AMAX(m_ambientSound->m_point2.z, it->m_pos.z - m_ambientSound->m_radius);
                if (botrightBound.x < upleftBound.x || upleftBound.y < botrightBound.y ||
                    upleftBound.z < botrightBound.z)
                {
                    continue;
                }

                newPos.x = upleftBound.x + SRand((int)(botrightBound.x - upleftBound.x) + 1);
                newPos.y = botrightBound.y + SRand((int)(upleftBound.y - botrightBound.y) + 1);
                newPos.z = botrightBound.z + SRand((int)(upleftBound.z - botrightBound.z) + 1);
                diffVect = newPos - it->m_pos;
                if (minDistSq == -1.0f || minDistSq > diffVect.MagSq())
                {
                    m_curPos = newPos;
                    minDistSq = diffVect.MagSq();
                }
            }
            break;
        }

        case ERAmbientSound::kPositionNearestAmbientObject:
        {
            float last_distance = 884736.0f;
            for (cXObject* obj = GetObjectModule()->GetFirst(); obj; obj = obj->GetNext())
            {
                bool isambientObject = false;
                if (obj->GetDef()->hasAmbientSound)
                {
                    isambientObject = true;
                }
                if (!isambientObject)
                {
                    continue;
                }

                FTilePt temp(obj->GetLocation());
                EVec3 world_loc = temp.ToWorldSpace3();
                for (const ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
                     it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
                {
                    float dx = it->m_pos.x - world_loc.x;
                    float dy = it->m_pos.y - world_loc.y;
                    float dz = it->m_pos.z - world_loc.z;
                    float dist = dx * dx + dy * dy + dz * dz;
                    if (dist < last_distance)
                    {
                        m_curPos.x = world_loc.x;
                        last_distance = dist;
                        m_curPos.y = world_loc.y;
                        m_curPos.z = world_loc.z;
                    }
                }
            }
            break;
        }
    }
}

void AmbientSoundPlayer::UpdateSoundPosition()
{
    m_curPos.x += m_moveDir.x * _dt;
    m_curPos.y += m_moveDir.y * _dt;
    if (m_ambientSound->m_looping & ERAmbientSound::kFlagLooping)
    {
        UpdateLoopingSoundPosition();
    }
}

void AmbientSoundPlayer::UpdateLoopingSoundPosition()
{
    typedef AmbientScorePlayer::ListenerInfo ListenerInfo;
    if (m_ambientSound->m_looping & ERAmbientSound::kFlagOutsideBox)
    {
        float axisDist;
        float minAxisDist = -1.0f;
        for (const ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
             it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
        {
            if (it->m_pos.x < m_ambientSound->m_point1.x || it->m_pos.x > m_ambientSound->m_point2.x ||
                it->m_pos.y < m_ambientSound->m_point2.y || it->m_pos.y > m_ambientSound->m_point1.y ||
                it->m_pos.z < m_ambientSound->m_point2.z || it->m_pos.z > m_ambientSound->m_point1.z)
            {
                m_curPos = it->m_pos;
                return;
            }

            // POTENTIAL RETAIL BUG: subtracts y and z
            EVec3 midPt((m_ambientSound->m_point2.x + m_ambientSound->m_point1.x) / 2.0f,
                        (m_ambientSound->m_point1.y - m_ambientSound->m_point2.y) / 2.0f,
                        (m_ambientSound->m_point1.z - m_ambientSound->m_point2.z) / 2.0f);

            if (it->m_pos.x < midPt.x)
            {
                axisDist = it->m_pos.x - m_ambientSound->m_point1.x;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    minAxisDist = axisDist;
                    m_curPos.x = m_ambientSound->m_point1.x;
                }
            }
            else
            {
                axisDist = m_ambientSound->m_point2.x - it->m_pos.x;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    minAxisDist = axisDist;
                    m_curPos.x = m_ambientSound->m_point2.x;
                }
            }

            if (it->m_pos.y < midPt.y)
            {
                axisDist = it->m_pos.y - m_ambientSound->m_point2.y;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    m_curPos.y = m_ambientSound->m_point2.y;
                    minAxisDist = axisDist;
                }
            }
            else
            {
                axisDist = m_ambientSound->m_point1.y - it->m_pos.y;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    m_curPos.y = m_ambientSound->m_point1.y;
                    minAxisDist = axisDist;
                }
            }

            if (it->m_pos.z < midPt.z && m_ambientSound->m_point2.z > 0.0f)
            {
                axisDist = it->m_pos.z - m_ambientSound->m_point2.z;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    m_curPos.z = m_ambientSound->m_point2.z;
                    minAxisDist = axisDist;
                }
            }
            else
            {
                axisDist = m_ambientSound->m_point1.z - it->m_pos.z;
                if (minAxisDist < 0.0f || axisDist < minAxisDist)
                {
                    m_curPos = it->m_pos;
                    m_curPos.z = m_ambientSound->m_point1.z;
                    minAxisDist = axisDist;
                }
            }
        }

        return;
    }

    switch (m_ambientSound->m_positionType)
    {
        case ERAmbientSound::kPositionPoint:
        case ERAmbientSound::kPositionNearestAmbientObject:
            break;

        case ERAmbientSound::kPositionNearListener:
        case ERAmbientSound::kPositionNearListenerOutside:
            if (m_ambientScorePlayer->GetListenerInfos()->size())
            {
                m_curPos.x = m_ambientScorePlayer->GetListenerInfos()->begin()->m_pos.x;
                // RETAIL BUG: x is assigned the listener's y; y is never set.
                m_curPos.x = m_ambientScorePlayer->GetListenerInfos()->begin()->m_pos.y;
                m_curPos.z = m_ambientScorePlayer->GetListenerInfos()->begin()->m_pos.z;
            }
            break;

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
        {
            EVec3 tempPt;
            EVec3 deltaVec;
            float distSq;
            float minDistSq = -1.0f;
            for (const ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
                 it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
            {
                if (it->m_pos.x >= m_ambientSound->m_point1.x)
                {
                    tempPt.x = GZ_AMIN(it->m_pos.x, m_ambientSound->m_point2.x);
                }
                else
                {
                    tempPt.x = m_ambientSound->m_point1.x;
                }
                if (it->m_pos.y >= m_ambientSound->m_point2.y)
                {
                    tempPt.y = GZ_AMIN(it->m_pos.y, m_ambientSound->m_point1.y);
                }
                else
                {
                    tempPt.y = m_ambientSound->m_point2.y;
                }
                if (it->m_pos.z >= m_ambientSound->m_point2.z)
                {
                    tempPt.z = GZ_AMIN(it->m_pos.z, m_ambientSound->m_point1.z);
                }
                else
                {
                    tempPt.z = m_ambientSound->m_point2.z;
                }

                deltaVec = it->m_pos - tempPt;
                distSq = deltaVec.MagSq();
                if (minDistSq < 0.0f || distSq < minDistSq)
                {
                    m_curPos = tempPt;
                    minDistSq = distSq;
                }
            }
            break;
        }
    }
}

static const float kTimeFadeLength = 0.25f;
static const float kMuffledVolumeScale = 0.45f;

void AmbientSoundPlayer::UpdatePanAndVolume()
{
    int lVol = 0;
    int rVol = 0;
    int fVol = 0;
    int bVol = 0;
    int newVol;
    int newPan;
    float minRad = 0.0f;

    if (GetEORGlobals() &&
        cBoxX::GetSurroundVol(m_ambientScorePlayer, m_curPos, minRad, m_ambientSound->m_radius, lVol, rVol, fVol, bVol))
    {
        cBoxX::ConvertSurroundToVolPan(lVol, rVol, fVol, bVol, newVol, newPan);
    }
    else
    {
        newVol = 0;
        newPan = kCenterPan;
        m_curPan = newPan;
    }

    if (newPan != m_curPan && m_gzSnd)
    {
        m_curPan = newPan;
        m_gzSnd->SetPan(m_curPan);
    }

    if ((m_ambientSound->m_looping & ERAmbientSound::kFlagLooping) &&
        !(m_ambientSound->m_looping & ERAmbientSound::kFlagNoTimeFade) &&
        m_ambientSound->m_startTime != m_ambientSound->m_endTime)
    {
        float time = m_ambientScorePlayer->GetTime();
        float delta = time - m_ambientSound->m_startTime;
        if (delta < kTimeFadeLength && delta >= 0.0f)
        {
            newVol = (int)(1.0f / kTimeFadeLength * (newVol * delta));
        }
        else
        {
            delta = m_ambientSound->m_endTime - time;
            if (delta < kTimeFadeLength && delta >= 0.0f)
            {
                newVol = (int)(1.0f / kTimeFadeLength * (newVol * delta));
            }
        }
    }

    if (AmbientScorePlayer::s_duckAmbient)
    {
        if (cTrack::s_superDuckEnabled)
        {
            newVol = 0;
        }
        else
        {
            newVol /= 2;
        }
    }

    if (m_ambientSound->m_looping & ERAmbientSound::kFlagMuffledOutsideRoom)
    {
        bool listenerInRoom = false;
        for (const AmbientScorePlayer::ListenerInfo* it = m_ambientScorePlayer->GetListenerInfos()->begin();
             it != m_ambientScorePlayer->GetListenerInfos()->end(); it++)
        {
            if (it->m_room == m_startRoom)
            {
                listenerInRoom = true;
                break;
            }
        }

        if (!listenerInRoom)
        {
            newVol = (unsigned int)(kMuffledVolumeScale * newVol);
        }
    }

    if (newVol != m_curVol)
    {
        m_curVol = newVol;
        UpdateSoundVolume();
    }
}

void AmbientSoundPlayer::UpdateSoundVolume()
{
    if (m_gzSnd)
    {
        int scaledVolume = m_curVol * m_ambientSound->m_volume / 100;
        scaledVolume = scaledVolume * m_ambientScorePlayer->GetAmbientScore()->m_volume / 100;
        m_gzSnd->SetVolume(scaledVolume * m_ambientScorePlayer->GetVolume() / kFullVolume);
    }
}

const ERAmbientSound* AmbientSoundPlayer::GetAmbientSound() const { return m_ambientSound; }

bool AmbientSoundPlayer::IsFinished() { return !m_gzSnd || !m_gzSnd->IsPlaying(); }

bool AmbientSoundPlayer::IsValid() const { return m_ambientScorePlayer && m_ambientSound; }
