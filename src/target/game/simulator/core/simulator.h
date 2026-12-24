#ifndef TARGET_GAME_SIMULATOR_CORE_SIMULATOR_H
#define TARGET_GAME_SIMULATOR_CORE_SIMULATOR_H

#include "target/game/interactor/interactorinputmanager_enums.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/simulator_enums.h"
#include "target/game/simulator/core/commander.h"
#include "target/game/simulator/core/timeofday.h"

class EController;
class GameTime;
class PassiveInfluenceSystem;
class ReconBuffer;
class SimLoopProbe;
namespace Weather
{
    struct DamageEvent;
}

class cSimulator : public Commander
{
public:
    enum SimGlobal
    {
        kSimGlobalHour = 0,
        kSimGlobalDay = 1,
        kSimGlobalIsRaining = 2,
        kSimGlobalSelectedSimID = 3,
        kSimGlobalTimeOfDay = 4,
        kSimGlobalMinute = 5,
        kSimGlobalSecond = 6,
        kSimGlobalMonth = 7,
        kSimGlobalYear = 8,
        kSimGlobalFamilyNum = 9,
        kSimGlobalHouseNum = 10,
        kSimGlobalHomeTikiLot = 11,
        kSimGlobalGamePlatform = 12,
        kSimGlobalFundsLow = 13,
        kSimGlobalFundsHigh = 14,
        kSimGlobalLanguage = 15,
        kSimGlobalSpeed = 16,
        kSimGlobalPaused = 17,
        kSimGlobalSavedSpeed = 18,
        kSimGlobalMode = 19,
        kSimGlobalGameEdition = 20,
        kSimGlobalMoveInDisabled = 21,
        kSimGlobalHasHouse = 22,
        kSimGlobalUnknown23 = 23,
        kSimGlobalUnknown24 = 24,
        kSimGlobalDebugFlags = 25,
        kSimGlobalIsTutorial = 26,
        kSimGlobalHouseArea = 27,
        kSimGlobalDayCount = 28,
        kSimGlobalDaysInMonth = 29,
        kSimGlobalFreeWill = 30,
        kSimGlobalRadioStation = 31,
        kSimGlobalCheatsHigh = 32,
        kSimGlobalObjectsValueLow = 33,
        kSimGlobalObjectsValueHigh = 34,
        kSimGlobalArchValueLow = 35,
        kSimGlobalArchValueHigh = 36,
        kSimGlobalMinutesSinceLotLastLoaded = 37,
        kSimGlobalHoursSinceLotLastLoaded = 38,
        kSimGlobalFreeWillOverride = 39,
        kSimGlobalUnknown40 = 40,
        kSimGlobalDepreciationOff = 41,
        kSimGlobalGBAStatus = 43,
        kSimGlobalWeatherFlags = 44,
        kSimGlobalUnknown45 = 45,
        kSimGlobalCheatsLow = 46,
        kSimGlobalFreeWillClassic = 47,

        kSimGlobalCount
    };

    static const int kGamePlatformPS2 = 2;
    static const int kGamePlatformWii = 4;
#if defined(EA_PLATFORM_PS2)
    static const int kCurrentGamePlatform = kGamePlatformPS2;
#elif defined(EA_PLATFORM_REVOLUTION)
    static const int kCurrentGamePlatform = kGamePlatformWii;
#endif
    static const int kCurrentGameEdition = 3;

    enum PauseFlag
    {
        kPauseFlagPaused = 1 << 0,
        kPauseFlagUnknown1 = 1 << 1
    };

    enum WeatherFlag
    {
        kWeatherFlagRaiseIsland = 0,
        kWeatherFlagEarthquake = 1
    };

    enum SimSpeed
    {
        kSpeedMed = 0,
        kSpeedSlow = -1,
        kSpeedFast = -2,
        kSpeedVeryFast = -3
    };
    enum Mode
    {
        kNotRunning = 0,
        kSimMode = 1,
        kBuildMode = 2,
        kBuyMode = 3,
        kAuthorMode = 4
    };

    static const int MAX_FUNDS = 999999;
    static const signed short GAME_TIME_SECONDS_PER_TICK = 2;
    static const int PASSIVE_INFLUENCE_TICKS_TO_ADVANCE = 1;
    static const int TRANSITION_PLATE_TRIGGER_DISTANCE = 0x1000;
    static const float REAL_TIME_MILLISECONDS_PER_TICK;
    static const float SPEED_MULTIPLIER_REGULAR;
    static const float SPEED_MULTIPLIER_MOSTLY_SLOW;
    static const float SPEED_MULTIPLIER_MOSTLY_FAST;
    static const float SPEED_MULTIPLIER_VERY_FAST;
    static const float MAX_TICKS_PER_UPDATE;
    static const float MAX_ELAPSED_TIME;

public:
    struct ListenPacket;
    struct ListenPacket
    {
        unsigned short listenerID;
        unsigned short simID;
        ECTRL_CMD command;
        unsigned short callbackParam;
        bool bActive;
        bool bMarkedForDelete;
    };

    virtual ~cSimulator();
    virtual bool DoCommand(short cmd, int param);
    bool GetGlobalRef(short index, short** ref)
    {
        if (index < 0 || index >= kSimGlobalCount || index == kSimGlobalSelectedSimID || index == kSimGlobalCheatsLow ||
            index == kSimGlobalCheatsHigh || index == kSimGlobalHomeTikiLot)
        {
            return false;
        }
        *ref = &m_nSimGlobals[index];
        return true;
    }
    signed short GetGlobal(short index)
    {
        if (index == kSimGlobalCheatsLow)
        {
            return 0;
        }
        return m_nSimGlobals[index];
    }
    void SetGlobal(short index, short value) { m_nSimGlobals[index] = value; }
    cSimulator::SimSpeed GetSpeed() { return (cSimulator::SimSpeed)m_nSimGlobals[kSimGlobalSpeed]; }
    void SetSpeed(cSimulator::SimSpeed speed)
    {
        m_nSimGlobals[kSimGlobalSpeed] = speed;
        UpdateSpeed();
        m_fElapsedTime = 0.0f;
    }
    bool IsValidSpeed(int speed) { return speed <= kSpeedMed && speed >= kSpeedVeryFast; }
    void SetSpeedForCASandCAP() { m_speedMultiplier = SPEED_MULTIPLIER_REGULAR; }
    float GetSpeedMultiplier() { return m_speedMultiplier; }
    bool IsStopped()
    {
        if (fInsideSimulate)
        {
            return false;
        }
        return fCurObjectID != 0;
    }
    bool IsPaused() { return IsPausedAtAll(); }
    bool IsStalled() { return fStalled; }
    bool IsPausedAtAll()
    {
        if (bIsLoading)
        {
            return true;
        }
        if (bIsPausedOnNullMainTree)
        {
            return true;
        }
        return m_nSimGlobals[kSimGlobalPaused] != 0;
    }
    int GetTicks() { return m_fTicks; }
    const GameTime& GetCurrentGameTime() const { return m_currentGameTime; }
    TimeOfDay ComputeTimeOfDay() { return GameTime::ComputeTimeOfDay(m_nSimGlobals[kSimGlobalHour]); }
    TimeOfDay GetTimeOfDay() { return (TimeOfDay)GetGlobal(kSimGlobalTimeOfDay); }
    PassiveInfluenceSystem* GetPassiveInfluenceSystem() { return m_passiveInfluenceSystem; }
    int GetMode() { return m_nSimGlobals[kSimGlobalMode]; }
    void SetMode(cSimulator::Mode mode) { m_nSimGlobals[kSimGlobalMode] = mode; }
    cSimulator();
    void Init();
    void DoStream(ReconBuffer* r, int version);
    bool SimulateOneTick();
    void Simulate();
    bool TickAllObjects();
    void Resume();
    void RestoreTrueDt();
    void UpdateGameTime(short seconds, bool& hourChanged, bool& dayChanged);
    void CheckForGameTimeChangeThresholds(bool hourChanged, bool bRecomputeLotData);
    void ApplyInitalObjectDepreciation();
    void PreLoadLotDataset(int lot);
    void PostDelRefLotDataset();
    int GetPlayerCheatsValue();
    void UpdateSpeed();
    float TranslateSpeedToFloat(cSimulator::SimSpeed speed);
    void SetGameTime(short year, short month, short day, short hour, short minute, short second);
    void SetGameTime(GameTime time);
    void SetTimeOfDay(short hour, short minute, short second);
    int GetFunds() const;
    void SetFunds(int funds);
    bool AddListener(unsigned short listenerID, unsigned short simID, ECTRL_CMD command, unsigned short callbackParam);
    void RemoveListener(unsigned short listenerID, unsigned short simID, ECTRL_CMD command, unsigned short);
    void RemoveAllForListener(unsigned short listenerID);
    void RemoveAllListeners();
    void ListenForInputs();
    bool TurnOnEvent(cSimulator::ListenPacket& packet);
    bool TurnOffEvent(cSimulator::ListenPacket& packet);
    void CheckForEvent(cSimulator::ListenPacket& packet);
    void StartListenerFilter();
    void StopListenerFilter();
    EController* GetPlayersController();
    void NotifySimOfCancel();
    void ApplyGlobalDamage(const Weather::DamageEvent& damage);
    void NotifyBuildModeObjects(int mode);
    int GetLotValue() { return m_nLotValue; }
    int GetArchValue() { return m_nArchValue; }
    void SetArchValue(int value) { m_nArchValue = value; }
    int GetObjectsValue() { return fObjectsValue; }
    void SetObjectsValue(int value) { fObjectsValue = value; }
    void AddFunds(int delta) { SetFunds(m_Funds + delta); }
    void SetTimeLotLastLoaded(short a, short b)
    {
        m_nSimGlobals[kSimGlobalMinutesSinceLotLastLoaded] = a;
        m_nSimGlobals[kSimGlobalHoursSinceLotLastLoaded] = b;
    }
    void Pause()
    {
        m_nSimGlobals[kSimGlobalPaused] |= kPauseFlagPaused;
        m_speedMultiplier = 0.0f;
    }

private:
    eastl::vector<cSimulator::ListenPacket, eastl::allocator> listenerEvents;
    bool bInListenerCallback;
    unsigned short listenerSelectedSimID;
    bool bListenerFilterActive;
    int listenerActiveEventCount;
    unsigned int listenerFilterID;
    bool bListenerFilterPaused;
    signed short m_nSimGlobals[kSimGlobalCount];
    float m_speedMultiplier;
    int m_fTicks;
    float m_fElapsedTime;
    float m_fOrigDt;
    PassiveInfluenceSystem* m_passiveInfluenceSystem;
    int m_nLotValue;
    int m_nArchValue;
    int fObjectsValue;
    int m_Funds;
    unsigned int fRandSeed;
    int m_DatasetLoaded;
    int fCurObjectID;
    SimLoopProbe* fProbe;
    GameTime m_currentGameTime;
    bool bIsLoading;
    bool fStalled;
    bool bIsPausedOnNullMainTree;
    bool fInsideSimulate;
    bool fInsideBuildMode;
};

#endif
