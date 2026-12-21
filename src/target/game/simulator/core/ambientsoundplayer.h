#ifndef TARGET_GAME_SIMULATOR_CORE_AMBIENTSOUNDPLAYER_H
#define TARGET_GAME_SIMULATOR_CORE_AMBIENTSOUNDPLAYER_H

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/igzsndsys.h"

class AmbientScorePlayer;
class ERAmbientSound;

class AmbientSoundPlayer
{
public:
    AmbientSoundPlayer();
    ~AmbientSoundPlayer();
    void SetScorePlayer(AmbientScorePlayer* ambientScorePlayer);
    void SetAmbientSound(const ERAmbientSound* ambientSound);
    void Update();
    bool Start();
    bool Stop();
    bool Pause();
    bool UnPause();
    void SetInitialSoundPosition();
    void UpdateSoundPosition();
    void UpdateLoopingSoundPosition();
    void UpdatePanAndVolume();
    void UpdateSoundVolume();
    const ERAmbientSound* GetAmbientSound() const;
    bool IsFinished();
    bool IsValid() const;

private:
    AmbientScorePlayer* m_ambientScorePlayer;
    const ERAmbientSound* m_ambientSound;
    cIGZSnd* m_gzSnd;
    int m_curVol;
    int m_curPan;
    EVec3 m_curPos;
    EVec2 m_moveDir;
    unsigned int m_curPlayingSoundId;
    int m_startRoom;
};

#endif
