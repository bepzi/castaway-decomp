#ifndef TARGET_GAME_WEATHER_WEATHER_MANAGER_H
#define TARGET_GAME_WEATHER_WEATHER_MANAGER_H

#include <stddef.h>
#include <string.h>
#include "common/base/e_standard_heap.h"

#include "target/game/simulator/core/timeofday.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/bitflags.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/qdata/levellightingdata.h"

class EMidLotInstance;
class ERAnim;
class ERC;
class ERCharacter;
class ERModel;
class ERQuickdata;
class EVec2;
class EVec3;
class EVec4;
class GameTime;
namespace Level
{
    struct DayData;
}
namespace Level
{
    struct LevelData;
}
namespace Level
{
    struct MonthData;
}
namespace Level
{
    struct WorldData;
}
class RainEffect;
class ReconBuffer;
namespace Weather
{
    struct DamageEvent;
}
namespace Weather
{
    struct FogLevelRef;
}
namespace Weather
{
    struct RainLevelRef;
}
namespace Weather
{
    struct WeatherSequence;
}
namespace Weather
{
    struct WeatherState;
}
namespace Weather
{
    struct WindLevelRef;
}
namespace Weather
{
    struct WeatherSounds;
}
template <class T>
struct ERQTable;

namespace Weather
{
    struct WeatherState
    {
        VECTOR<WeatherSequence> sequences;
        VECTOR<int> weights;
        int ID;
    };
    struct RainLevelRef
    {
        VECTOR<float> damagePerHour;
        unsigned int rainAnimation;
    };
    struct WeatherSounds
    { VECTOR<unsigned int> soundevents; };
    struct WindLevelRef
    {
        int changeInterval;
        float minSpeed;
        float maxSpeed;
        float maxDeltaSpeed;
        float maxDeltaDirectionSide;
        VECTOR<float> damagePerHour;
        unsigned int plantAnimation;
    };
    struct FogLevelRef
    {
        float intensity;
        VECTOR<float> color;
    };
} // namespace Weather

namespace Weather
{
    enum CloudLevel
    {
        CLOUD_LEVEL_NORMAL = 0,
        CLOUD_LEVEL_OVERCAST = 1,
        CLOUD_LEVEL_STORMY = 2,

        NUM_CLOUD_LEVELS
    };
} // namespace Weather

namespace Weather
{
    enum FogLevel
    {
        FOG_LEVEL_NONE = 0,
        FOG_LEVEL_LIGHT = 1,
        FOG_LEVEL_MODERATE = 2,
        FOG_LEVEL_HEAVY = 3,

        NUM_FOG_LEVELS
    };
} // namespace Weather

namespace Weather
{
    enum RainLevel
    {
        RAIN_LEVEL_NONE = 0,
        RAIN_LEVEL_LIGHT = 1,
        RAIN_LEVEL_MODERATE = 2,
        RAIN_LEVEL_HEAVY = 3,
        RAIN_LEVEL_VERY_HEAVY = 4,

        NUM_RAIN_LEVELS
    };
} // namespace Weather

enum WeatherStateType
{
    WEATHER_STATE_CLEAR = 0,
    WEATHER_STATE_HURRICANE = 1,
    WEATHER_STATE_RAINY = 2,
    WEATHER_STATE_STORMY = 3,

    NUM_WEATHER_STATES
};

namespace Weather
{
    enum WindLevel
    {
        WIND_LEVEL_CALM = 0,
        WIND_LEVEL_LIGHT = 1,
        WIND_LEVEL_MODERATE = 2,
        WIND_LEVEL_HEAVY = 3,
        WIND_LEVEL_VERY_HEAVY = 4,

        NUM_WIND_LEVELS
    };
} // namespace Weather

namespace Weather
{
    struct WeatherSequence
    {
        int length;
        int transitionLength;
        WindLevel windLevel;
        RainLevel rainLevel;
        int lightningCheckInterval;
        float lightningChance;
        float gloomLevel;
        CloudLevel cloudLevel;
        FogLevel fogLevel;
    };
} // namespace Weather

class WeatherManager
{
public:
    static const float MAX_WIND_SPEED;
    static const float LIGHTNING_DECREASE_PER_FRAME;
    static const float LIGHTNING_CHANCE_TO_INCREASE;
    static const int MAX_THUNDER_DELAY = 2000;
    static const int MAX_NEAR_THUNDER_DELAY = 1000;
    static const int SECONDS_BETWEEN_DAMAGE_ACCUMULATION = 3600;
    static const int MAX_WEATHER_EVENTS = 100;
    static const int SECONDS_BETWEEN_SUN_MOON_UPDATE = 15;
    static const float SUN_MOON_DISTANCE;
    static const float SUN_MOON_MAX_HEIGHT;
    static const int MAX_WINDY_PLANT_BUCKETS = 10;

    enum Flag
    {
        kFlagTransitionDone = 0,
        kFlagWeatherLocked = 1,
        kFlagSuspended = 2,
        kFlagSunActive = 3,
        kFlagMoonActive = 4,
        kFlagWindyPlantsCollected = 5,
        kFlagWindyPlantAnimLoaded = 6,
        kFlagForceRain = 7
    };

public:
    struct WeatherEvent;
    struct WindyPlantInfo;
    struct WeatherEvent
    {
        enum EventType
        {
            kEventWindChange = 0,
            kEventRainChange = 1,
            kEventEarthquake = 2
        };

        WeatherEvent()
        {
            eventType = kEventWindChange;
            windLevel = Weather::WIND_LEVEL_CALM;
            rainLevel = Weather::RAIN_LEVEL_NONE;
        }

        GameTime startTime;
        unsigned short eventType;
        unsigned char windLevel;
        unsigned char rainLevel;
    };
    struct WindyPlantInfo
    {
        WindyPlantInfo()
        {
            pMidLotInstance = NULL;
            nBucketNumber = 0;
        }

        EMidLotInstance* pMidLotInstance;
        int nBucketNumber;
    };

    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    int GetWeatherStateSequenceNumber() { return m_nCurrentSequenceNumber; }
    Weather::WindLevel GetWindLevel() const { return m_windLevel; }
    const EVec3& GetWindDirection() const { return m_v3WindDirection; }
    void SetWindDirection(const EVec3& v) { m_v3WindDirection = v; }
    float GetWindSpeed() const { return m_fWindSpeed; }
    void SetWindSpeed(float f) { m_fWindSpeed = f; }
    Weather::RainLevel GetRainLevel() const { return m_rainLevel; }
    float GetRainBlend() const { return m_fRainBlend; }
    bool IsForceRain() const { return m_nWeatherFlags[kFlagForceRain]; }
    void SetForceRain(bool b) { m_nWeatherFlags.setFlag(kFlagForceRain, b); }
    float GetLightningLevel() const { return m_fCurrentLightningLevel; }
    const EVec2& GetLightningPitchYaw() const { return m_v2LightningPitchYaw; }
    void SetLightningSpeedMultiplier(float f) { m_fLightningSpeedMultiplier = f; }
    void SetLightningRateMultiplier(float f) { m_fLightningRateMultiplier = f; }
    float GetGloomLevel() const { return m_fCurrentGloomLevel; }
    Weather::CloudLevel GetCloudLevel() const { return m_cloudLevel; }
    float GetFogIntensity() const { return m_fCurrentFogIntensity; }
    void SetFogIntensity(float f) { m_fCurrentFogIntensity = f; }
    EVec4& GetFogColor() { return m_fogColor; }
    MoonPhase GetMoonPhase() const { return m_moonPhase; }
    signed short GetCurrentHour() const { return m_nCurrentHour; }
    signed short GetCurrentMinute() const { return m_nCurrentMinute; }
    float GetShaderDT() const { return m_fShaderDT; }
    void SetShaderDT(float dt) { m_fShaderDT = dt; }
    void SetSunMoonAdditionalOffset(const EVec3& v) { m_sunMoonAdditionalOffset = v; }
    EVec3 GetSunDirection() { return m_sunlightDir; }
    EVec3 GetMoonDirection() { return m_moonlightDir; }
    bool GetWeatherCanChange() const { return !m_nWeatherFlags[kFlagWeatherLocked]; }
    void SetWeatherCanChange(bool b) { m_nWeatherFlags.setFlag(kFlagWeatherLocked, !b); }
    bool IsTreeTrunkAnimationDisabled() const
    { return IsSuspended() || m_nCurrentLevelFlags[Level::kLevelFlagTreeTrunkAnimationDisabled]; }
    bool IsTreeBranchAnimationDisabled() const
    { return IsSuspended() || m_nCurrentLevelFlags[Level::kLevelFlagTreeBranchAnimationDisabled]; }
    bool IsWindDisabled() const { return IsSuspended() || m_nCurrentLevelFlags[Level::kLevelFlagWindDisabled]; }
    float GetMaxOutsideGloomIntensity() const { return m_fMaxOutsideGloomIntensity; }
    float GetMaxSkylightGloomIntensity() const { return m_fMaxSkylightGloomIntensity; }
    bool IsSuspended() const { return m_nWeatherFlags[kFlagSuspended]; }
    int GetNumWeatherEvents() const { return m_nNumWeatherEvents; }
    unsigned char GetWeather() const { return m_cloudLevel; }
    WeatherManager();
    ~WeatherManager();
    void DeallocateSunMoon();
    void DeallocateWindyPlantAssets();
    void Init();
    void Reset();
    void DoStream(ReconBuffer* r, int version);
    int GetNumWeatherSequences(const char* szName);
    void SetWeatherState(const char* szName, int nSequenceNumber, bool bSkipTransition);
    const char* GetWeatherStateName(int id);
    WeatherStateType GetWeatherState() const;
    void SetToDefaultWeather();
    void Suspend();
    void Resume(GameTime nNewTime);
    void SetCurrentTime(const GameTime& nCurrentTime);
    void SetWaitTimes();
    void SetLevelData(int lotNum);
    void ResetDamageAccumulation();
    Weather::WindLevel GetWindLevelForAmbientSound() const;
    void SetWindLevel(Weather::WindLevel level);
    bool IsRaining() const;
    Weather::RainLevel GetRainLevelForAmbientSound() const;
    void SetRainLevel(Weather::RainLevel level);
    void SetGloomLevel(float targetGloomLevel);
    void SetTargetGloomLevel(float targetGloomLevel);
    void SetCloudLevel(Weather::CloudLevel cloudLevel);
    void SetFogLevel(Weather::FogLevel level);
    WeatherManager::WeatherEvent* GetLastWeatherEvent();
    WeatherManager::WeatherEvent* GetWeatherEvent(int index);
    void ClearWeatherEvents();
    void AddWeatherEvent(const WeatherManager::WeatherEvent& event);
    bool AddPossibleWeatherEvent(GameTime);
    void GetDamageEvents(WeatherManager::WeatherEvent* pWeatherEvent,
                         GameTime startTime,
                         GameTime endTime,
                         int lotNumber,
                         eastl::vector<Weather::DamageEvent, eastl::allocator>& damageEvents);
    int AdvanceTime(GameTime newTime);
    void Update(const GameTime& nCurrentGameTime);
    void Draw(ERC* prc);
    void ChooseNewWeatherState();
    void TriggerLightningEffect();
    void TriggerEarthquakeEffect();
    void SetTransitionVariables(float fInterpolationFactor);
    void ChangeWind();
    void LoadWindyPlants();
    void UpdateWindyPlantAssetLoad();
    void StartWindyPlantAnimation();
    void ApplyGlobalDamage();
    void UpdateSunMoon();
    void CalculateSunData(short nCurrentYear, short nCurrentMonth, short nCurrentDay);
    void CalculateMoonData(short nCurrentYear, short nCurrentMonth, short nCurrentDay);

    static char* ms_szWeatherStateNames[];
    static char* ms_szWindLevelNames[];
    static char* ms_szRainLevelNames[];
    static char* ms_szCloudLevelNames[];
    static char* ms_szFogLevelNames[];
    static char* ms_szMoonPhaseNames[];
    static int SECONDS_BETWEEN_MOON_PHASE_UPDATE;

private:
    ERQuickdata* m_pWeatherQData;
    const ERQTable<Weather::WeatherState>* m_pWeatherStateTable;
    const ERQTable<Weather::WindLevelRef>* m_pWindLevelRefTable;
    const ERQTable<Weather::RainLevelRef>* m_pRainLevelRefTable;
    const ERQTable<Weather::FogLevelRef>* m_pFogLevelRefTable;
    const ERQTable<Weather::WeatherSounds>* m_pWeatherSoundsTable;
    const Level::WorldData* m_pWorldData;
    int m_nTotalWeights[12];
    BitFlags<unsigned int> m_nWeatherFlags;
    GameTime m_nCurrentTime;
    signed short m_nCurrentMonth;
    signed short m_nCurrentDay;
    signed short m_nCurrentHour;
    signed short m_nCurrentMinute;
    float m_fShaderDT;
    const Level::MonthData* m_pMonthData;
    const Level::DayData* m_pDayData;
    const Weather::WeatherState* m_pCurrentWeatherState;
    const Weather::WeatherSequence* m_pCurrentWeatherSequence;
    const Weather::WeatherSequence* m_pPreviousWeatherSequence;
    int m_nCurrentSequenceNumber;
    GameTime m_currentSequenceStartTime;
    const Weather::WindLevelRef* m_pWindLevelData;
    Weather::WindLevel m_windLevel;
    GameTime m_nextWindChangeTime;
    EVec3 m_v3WindDirection;
    float m_fWindSpeed;
    const Weather::RainLevelRef* m_pRainLevelData;
    Weather::RainLevel m_rainLevel;
    float m_fRainBlend;
    RainEffect* m_pRain;
    GameTime m_nextLightningCheckTime;
    float m_fCurrentLightningLevel;
    EVec2 m_v2LightningPitchYaw;
    float m_fLightningSpeedMultiplier;
    float m_fLightningRateMultiplier;
    float m_fTargetGloomLevel;
    float m_fCurrentGloomLevel;
    Weather::CloudLevel m_cloudLevel;
    const Weather::FogLevelRef* m_pFogLevelData;
    Weather::FogLevel m_fogLevel;
    float m_fCurrentFogIntensity;
    float m_fTargetFogIntensity;
    EVec4 m_fogColor;
    GameTime m_nextDamageTime;
    float m_fAccumulatedDamage[Weather::kNUM_DAMAGE_TYPES];
    const Level::LevelData* m_pCurrentLevelData;
    BitFlags<unsigned int> m_nCurrentLevelFlags;
    GameTime m_nextEarthquakeCheckTime;
    WeatherEvent m_weatherEvents[MAX_WEATHER_EVENTS];
    int m_nWeatherEventListHead;
    int m_nNumWeatherEvents;
    GameTime m_nextSunMoonUpdateTime;
    float m_fSunriseAdd;
    float m_fSunsetAdd;
    float m_fSunDeclination;
    GameTime m_sunriseTime;
    GameTime m_sunsetTime;
    float m_fSunPhi;
    float m_fSunTheta;
    EVec3 m_sunPos;
    EVec3 m_sunlightDir;
    MoonPhase m_moonPhase;
    const Level::DayData* m_pMoonPhaseDayData;
    GameTime m_moonriseTime;
    GameTime m_moonsetTime;
    float m_fMoonPhi;
    float m_fMoonTheta;
    EVec3 m_moonPos;
    EVec3 m_moonlightDir;
    float m_fMoonDeclination;
    EVec3 m_sunMoonAdditionalOffset;
    GameTime m_nextMoonPhaseUpdateTime;
    eastl::vector<WeatherManager::WindyPlantInfo, eastl::allocator> m_windyPlants;
    unsigned int m_nWindyPlantBlendAnimID;
    ERAnim* m_pWindyPlantBlendAnim;
    float m_fMaxOutsideGloomIntensity;
    float m_fMaxSkylightGloomIntensity;
    ERModel* m_pRainModel;
    ERCharacter* m_pRainCharacter;
    ERAnim* m_pRainAnimations[Weather::NUM_RAIN_LEVELS];
};

#endif
