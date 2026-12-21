#ifndef TARGET_GAME_SIMULATOR_CORE_MOTIVE_H
#define TARGET_GAME_SIMULATOR_CORE_MOTIVE_H

#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/motive_enums.h"

class ConstantsClient;
class cXPerson;

enum tDecaySimType
{
    kDecayAdult = 0,
    kDecayCat = 1,
    kDecayDog = 2,

    kDecaySimTypeNum
};

class Motives
{
public:
    static const int kSleepOffset = 8;
    static const float sMotiveDecayBase[kDecaySimTypeNum][kMotiveCount];
    static const float sMotiveDecayActiveMod[kDecaySimTypeNum][kMotiveCount];
    static const float sMotiveDecayPlayfulMod[kDecaySimTypeNum][kMotiveCount];
    static const float sMotiveDecayOutgoingMod[kDecaySimTypeNum][kMotiveCount];
    static const float sMotiveDecayNeatMod[kDecaySimTypeNum][kMotiveCount];

public:
    Motives() { Init(); }
    void Init();
    void SetPerson(cXPerson* person);
    void Sim();
    void Cleanup();
    void InitDecayRates();

private:
    float m_DecayRates[kMotiveCount];
    cXPerson* m_Person;

public:
    float Motive[kMotiveCount];
    float oldMotive[kMotiveCount];
};

ConstantsClient* GetMotiveConstantsClient();
extern float kAspirationPointToMeterRatio;
extern float firstIslandDecayRate;

#endif
