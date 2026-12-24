#ifndef TARGET_GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H
#define TARGET_GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H

#include "common/base/core/e_vec3.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>

class AmbientSoundPlayer;
class ERAmbientScore;
class ERAmbientSound;
class EVec3;

enum AmbientScoreState
{
    SCORE_STOPPED = 0,
    SCORE_RUNNING = 1,
    SCORE_PAUSED = 2
};

class AmbientScorePlayer
{
public:
    struct ListenerInfo;
    struct ListenerInfo
    {
        EVec3 m_pos;
        EVec3 m_dir;
        int m_room;
    };

    AmbientScorePlayer();
    ~AmbientScorePlayer();
    void Update();
    void SetListenerCount(int count);
    void UpdateListener(unsigned int listenerIndex, const EVec3& pos, const EVec3& dir);
    void SetTime(float curGameTime);
    float GetTime() const;
    bool Load(const char* scoreName);
    bool Start();
    bool Stop();
    bool Shutdown();
    bool SetPause(bool bPause);
    bool SetVolume(int volume);
    int GetVolume() const;
    const ERAmbientScore* GetAmbientScore() const;
    const eastl::vector<AmbientScorePlayer::ListenerInfo, eastl::allocator>* GetListenerInfos() const;
    bool SoundRangeCoversCurTime(const ERAmbientSound* ambientSound) const;
    bool SoundAlreadyPlaying(const ERAmbientSound* ambientSound);
    bool SoundInHearingDistance(const ERAmbientSound* ambientSound);
    bool SoundAllowedByWeatherState(const ERAmbientSound* ambientSound);
    AmbientSoundPlayer* AddSoundBasedOnProbability(eastl::vector<const ERAmbientSound*, eastl::allocator>& soundVect,
                                                   int totalPlayProb,
                                                   bool bForce);
    bool KillAllAmbientSounds();
    AmbientSoundPlayer* AddNewAmbientSoundPlayer(const ERAmbientSound* pAmbientSound);
    bool RemoveAmbientSoundPlayer(const ERAmbientSound* pAmbientSound);
    void RemoveFinishedSounds();

    friend class AmbientSoundPlayer;
    friend class cSoundCache;

private:
    AmbientScoreState m_state;
    bool m_isPaused;
    const ERAmbientScore* m_curAmbientScore;
    AmbientSoundPlayer* m_ambientSoundPlayers;
    int m_numPlayingSounds;
    int m_volume;
    int m_minSounds;
    int m_maxSounds;
    eastl::vector<AmbientScorePlayer::ListenerInfo, eastl::allocator> m_listenerInfoVect;
    float m_curGameTime;
    int m_lastUpdateTime;

    static bool s_duckAmbient;
};

#endif
