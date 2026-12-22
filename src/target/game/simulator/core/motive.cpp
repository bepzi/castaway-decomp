#include "target/game/simulator/core/motive.h"
#include "target/game/simulator/core/floatconstants.h"
#include "common/base/core/iconsoleunknown.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/newarray2d.h"
#include "person.h"
#include "neighbor.h"
#include "neighborhood.h"
#include "globs.h"
#include "rooms.h"
#include "object.h"
#include "igoalunlock.h"
#include "constantsclient.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/simulator/core/globalconstantsclient.h"
#include "target/game/simulator/objectdata/resourceids.h"

class MotiveConstantsClient : public GlobalConstantsClient
{
public:
    virtual void UpdateConstants();
    MotiveConstantsClient();
};

float kAspirationPointToMeterRatio = 1.0f;
float firstIslandDecayRate = 0.5f;

enum DecayRateIndex
{
    kDecayRateHunger = 0,
    kDecayRateComfort = 1,
    kDecayRateBladder = 2,
    kDecayRateEnergy = 3,
    kDecayRateHygiene = 4,
    kDecayRateSocial = 5,
    kDecayRateFun = 6
};

static const int kMotiveTicksPerHour = 30;
static const float kDaysPerMotiveTick = 1.0f / (24 * kMotiveTicksPerHour);

static const float kMinMotive = -100.0f;
static const float kMaxMotive = 100.0f;

static bool sConstantsUpdated;
static float totalEnergyShift;
static int wakeHours;
static float sleepHours;
static float wakeEnergyDelta;
static float sleepEnergyDelta;
static int wakeTime;
static int bedTime;
static float clockDrift;
static float sleepinessMultiplier;
static float hungerToBladderRatio;
static float comfortDecBase;
static float comfortDecMultiplier;
static float hungerDecRatio;
static float socialDecBase;
static float socialDecMultiplier;
static float entWakeDec;
static float entSleepMultiplier;
static float hygWakeDec;
static float hygSleepDec;
static float bladderWakeDec;
static float bladderSleepDec;
static float scratchWakeDec;
static float scratchSleepDec;
static float chewWakeDec;
static float chewSleepDec;
static float aspirationDec;
static float aspirationMoodBonusRatio;
static MotiveConstantsClient MotiveConstants_sTheClient;

ConstantsClient* GetMotiveConstantsClient() { return &MotiveConstants_sTheClient; }

void MotiveConstantsClient::UpdateConstants()
{
    unsigned int fileID = GetFileID();
    signed short id = GetID();
    ConsoleAutoRefCount<FloatConstants> mc(FloatConstants::CreateInstance());
    mc->Load(fileID, id);
    totalEnergyShift = mc->Get("energy span", 180.0f, true);
    wakeHours = mc->Get("wake hours", 16.0f, true);
    wakeTime = mc->Get("wake hour", 7.0f, true);
    clockDrift = mc->Get("energy drift", 0.01f, true);
    hungerToBladderRatio = mc->Get("hunger to bladder multiplier", 0.25f, true);
    float comfortDecActive = mc->Get("comfort decrement active", 0.4f, true);
    float comfortDecLazy = mc->Get("comfort decrement lazy", 0.6f, true);
    hungerDecRatio = mc->Get("hunger decrement ratio", 0.0014285714f, true);
    socialDecBase = mc->Get("social decrement base", 0.1f, true);
    socialDecMultiplier = mc->Get("social decrement multiplier", 0.0004f, true);
    entWakeDec = mc->Get("ent decrement, awake", 0.25f, true);
    entSleepMultiplier = mc->Get("ent multiplier, asleep", 0.5f, true);
    hygWakeDec = mc->Get("hyg decrement, awake", 0.15f, true);
    hygSleepDec = mc->Get("hyg decrement, asleep", 0.1f, true);
    bladderWakeDec = mc->Get("bladder decrement, awake", 0.3f, true);
    bladderSleepDec = mc->Get("bladder decrement, asleep", 0.2f, true);
    scratchWakeDec = mc->Get("scratch decrement, awake", 0.3f, true);
    scratchSleepDec = mc->Get("scratch decrement, asleep", 0.2f, true);
    chewWakeDec = mc->Get("chew decrement, awake", 0.3f, true);
    chewSleepDec = mc->Get("chew decrement, asleep", 0.2f, true);
    sleepinessMultiplier = mc->Get("sleepiness multiplier", 0.001f, true);
    aspirationDec = mc->Get("aspiration decrement", 0.1f, true);
    aspirationMoodBonusRatio = mc->Get("aspiration mood bonus ratio", 0.1f, true);
    kAspirationPointToMeterRatio = mc->Get("aspiration points per meter point", 1.0f, true);
    firstIslandDecayRate = mc->Get("first island decay rate", 0.5f, true);

    bedTime = wakeTime + wakeHours;
    sleepHours = 24 - wakeHours;
    wakeEnergyDelta = -(totalEnergyShift / wakeHours) / kMotiveTicksPerHour;
    sleepEnergyDelta = totalEnergyShift / sleepHours / kMotiveTicksPerHour;
    comfortDecBase = comfortDecLazy;
    sConstantsUpdated = true;
    comfortDecMultiplier = (comfortDecActive - comfortDecLazy) / 1000.0f;
}

void Motives::Init()
{
    if (!sConstantsUpdated)
    {
        ConstantsClient* cc = GetMotiveConstantsClient();
        cc->UpdateConstants();
    }
    for (int count = 0; count < kMotiveCount; count++)
    {
        Motive[count] = 0.0f;
    }
    for (int count = 0; count < kMotiveCount; count++)
    {
        oldMotive[count] = 0.0f;
    }
    m_Person = NULL;
}

void Motives::SetPerson(cXPerson* person) { m_Person = person; }

void Motives::Sim()
{
    int sleepOffset = 0;
    IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();

    if (Motive[kMotiveSleepState] < 0.0f)
    {
        sleepOffset = kSleepOffset;
    }
    // RETAIL BUG (possibly): page 3 of 0..2 is rejected, so this is never true
    else if (unlocks->IsCompleted(2, 3, 2))
    {
        float decayRate = 0.0f;
    }

    Motive[kMotiveEnergy] += kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateEnergy];
    if (m_Person->GetNeighbor()->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum) == kPlayerFamilyNumber)
    {
        if (Motive[kMotiveHunger] <= -90.0f)
        {
            Motive[kMotiveHunger] =
                Motive[kMotiveHunger] + 0.1f * (kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateHunger]);
        }
        else
        {
            Motive[kMotiveHunger] =
                Motive[kMotiveHunger] + kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateHunger];
        }
    }
    else
    {
        float weatherEffect = Motive[kMotiveHunger] + kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateHunger];
        Motive[kMotiveHunger] = weatherEffect;
        if (weatherEffect <= -75.0f)
        {
            Motive[kMotiveHunger] = -75.0f;
        }
    }

    float rainMod = 0.0f;
    float windMod = 0.0f;
    Motive[kMotiveHygiene] += kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateHygiene];
    Motive[kMotiveBladder] += kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateBladder];
    Motive[kMotiveSocial] += kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateSocial];
    Motive[kMotiveFun] += kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateFun];
    float comfortDecay = kDaysPerMotiveTick * m_DecayRates[sleepOffset + kDecayRateComfort];

    if (GetWeatherManager()->IsRaining())
    {
        rainMod = GetWeatherManager()->GetRainLevel();
    }
    if (!GetWeatherManager()->IsWindDisabled())
    {
        windMod = GetWeatherManager()->GetWindLevel();
    }

    if (windMod > 0.0f || rainMod > 0.0f)
    {
        unsigned short roomID = m_Person->GetRoom();
        if (roomID != Room::kOutsideRoomID)
        {
            Room* room = GetRoomManager()->GetRoom(roomID);
            if (room)
            {
                if (room->m_LowestWallStyle > kStyleNone && room->m_LowestRoofStyle > kStyleNone)
                {
                    windMod = 0.0f;
                    rainMod = 0.0f;
                }
                else if (room->m_LowestWallStyle > kStyleNone)
                {
                    windMod *= 0.5f;
                }
            }
        }
    }

    if (rainMod > 0.0f)
    {
        CTilePt pt = m_Person->GetCTilePt();
        if (!GetFixedWorld()->OutOfBounds(pt) && GetFixedWorld()->HasRoof(pt))
        {
            rainMod = 0.0f;
        }
    }

    if (rainMod > 0.0f)
    {
        int rainProtect = m_Person->GetRainCarry();
        if (rainProtect == cXPerson::kRainItemBananaLeaf)
        {
            rainMod *= 0.75f;
        }
        else if (rainProtect == cXPerson::kRainItemUmbrella)
        {
            rainMod *= 0.5f;
        }
    }

    Motive[kMotiveRain] = rainMod;
    float clothingComfort = 0.0f;
    Motive[kMotiveComfort] += clothingComfort + (comfortDecay + comfortDecay * (rainMod + windMod));

    unsigned short currentRoom = m_Person->GetCurrentRoom();
    if (currentRoom != Room::kInvalidRoomID)
    {
        Motive[kMotiveRoom] = RoomManager::GetRoomManager()->GetRoomEnvironmentScore(currentRoom);
    }

    if (Motive[kMotiveAspiration] > -80.0f)
    {
        Motive[kMotiveAspiration] = Motive[kMotiveAspiration] - (aspirationDec / kMotiveTicksPerHour) / 5.0f;
    }

    Cleanup();
}

void Motives::Cleanup()
{
    for (int z = 0; z < kMotiveCount; z++)
    {
        if (Motive[z] > kMaxMotive)
        {
            Motive[z] = kMaxMotive;
        }
        if (Motive[z] < kMinMotive)
        {
            Motive[z] = kMinMotive;
        }
        oldMotive[z] = Motive[z];
    }
}

const float Motives::sMotiveDecayBase[kDecaySimTypeNum][kMotiveCount] = {
    { -184.0f, -75.0f, -75.0f, -64.0f, -50.0f, -75.0f, -75.0f, 0.0f, -30.0f, -75.0f, -150.0f, 540.0f, -50.0f, 0.0f,
      0.0f, 0.0f },
    { -250.0f, -400.0f, 0.0f, -310.0f, -160.0f, -80.0f, -100.0f, -80.0f, -40.0f, 0.0f, 0.0f, 0.0f, -20.0f, 0.0f, 0.0f,
      -20.0f },
    { -250.0f, -325.0f, -300.0f, -310.0f, -50.0f, -80.0f, -100.0f, -80.0f, -40.0f, 0.0f, -150.0f, 0.0f, 0.0f, 0.0f,
      0.0f, -20.0f },
};
const float Motives::sMotiveDecayActiveMod[kDecaySimTypeNum][kMotiveCount] = {
    { -50.0f, 0.0f, 0.0f, 50.0f, 0.0f, 0.0f, 0.0f, 0.0f, -20.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { -150.0f, 150.0f, 0.0f, 100.0f, 0.0f, 0.0f, -50.0f, 0.0f, -20.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { -150.0f, 200.0f, 0.0f, 100.0f, -15.0f, 0.0f, -50.0f, 0.0f, -20.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
};
const float Motives::sMotiveDecayPlayfulMod[kDecaySimTypeNum][kMotiveCount] = {
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -80.0f, -100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -80.0f, -100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
};
const float Motives::sMotiveDecayOutgoingMod[kDecaySimTypeNum][kMotiveCount] = {
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -80.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -20.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, -10.0f, 0.0f, 0.0f, -80.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -20.0f },
};
const float Motives::sMotiveDecayNeatMod[kDecaySimTypeNum][kMotiveCount] = {
    { 0.0f, 0.0f, 0.0f, 0.0f, -75.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, -25.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f },
};

void Motives::InitDecayRates()
{
    if (!m_Person)
    {
        return;
    }
    if (!m_Person->GetNeighbor())
    {
        return;
    }

    int simType = kDecayAdult;
    switch (m_Person->GetSimType())
    {
        case PersistentData::kAdult:
        case PersistentData::kChimp:
            simType = kDecayAdult;
            break;
        case PersistentData::kBoar:
            simType = kDecayAdult;
            break;
        case PersistentData::kCat:
            simType = kDecayCat;
            break;
        case PersistentData::kLargeDog:
        case PersistentData::kSmallDog:
            simType = kDecayDog;
            break;
    }

    Neighbor* n = m_Person->GetNeighbor();
    for (int motiveType = 0; motiveType < kMotiveCount; motiveType++)
    {
        m_DecayRates[motiveType] = sMotiveDecayBase[simType][motiveType];
        m_DecayRates[motiveType] += sMotiveDecayActiveMod[simType][motiveType] *
                                    n->GetNeighborPersonData(Neighbor::kNeighborDataActive) / 1000.0f;
        m_DecayRates[motiveType] += sMotiveDecayPlayfulMod[simType][motiveType] *
                                    n->GetNeighborPersonData(Neighbor::kNeighborDataPlayful) / 1000.0f;
        m_DecayRates[motiveType] += sMotiveDecayOutgoingMod[simType][motiveType] *
                                    n->GetNeighborPersonData(Neighbor::kNeighborDataOutgoing) / 1000.0f;
        m_DecayRates[motiveType] +=
            sMotiveDecayNeatMod[simType][motiveType] * n->GetNeighborPersonData(Neighbor::kNeighborDataNeat) / 1000.0f;
    }
}

MotiveConstantsClient::MotiveConstantsClient() : GlobalConstantsClient(kMotiveConstantsID) {}
