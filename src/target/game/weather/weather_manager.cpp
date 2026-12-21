#include "target/game/weather/weather_manager.h"
#include "common/engine/resource/e_ranim.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/resource/e_rmodel.h"
#include "target/game/animation/sanimator2.h"
#include "target/game/weather/rain_effect.h"
#include "common/engine/manager/e_animman.h"
#include <EASTL/vector.h>
#include "target/game/simulator/core/timeofday.h"
#include "common/base/core/bitflags.h"
#include <EASTL/algorithm.h>
#include "common/engine/resource/e_rquickdata.h"
#include "common/base/core/e_vector.h"
#include "target/game/level/e_rlevel.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/resource/qd_image.h"
#include "common/engine/effects/effectsfunctions.h"
#include "target/game/global.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include <string.h>
#include <stdlib.h>
#include "common/engine/core/e_engine.h"
#include "common/engine/ngc/e_ngcengine.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/level/e_midlotinstance.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_rc.h"
#include <math.h>
#include "common/engine/effects/effectsmath.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/world.h"
#include "common/base/stdio/ea_printf.h"

#include "target/game/animation/simulation/tree_manager.h"
#include "target/game/animation/simulation/tree_branch_manager.h"
#include "common/base/core/e_mat4.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "target/game/assets/quickdatas.h"

char* WeatherManager::ms_szWeatherStateNames[NUM_WEATHER_STATES] = { "clear", "hurricane", "rainy", "stormy" };
char* WeatherManager::ms_szWindLevelNames[Weather::NUM_WIND_LEVELS] = { "Calm", "Light", "Moderate", "Heavy",
                                                                        "VeryHeavy" };
char* WeatherManager::ms_szRainLevelNames[Weather::NUM_RAIN_LEVELS] = { "None", "Light", "Moderate", "Heavy",
                                                                        "VeryHeavy" };
char* WeatherManager::ms_szCloudLevelNames[Weather::NUM_CLOUD_LEVELS] = { "Normal", "Overcast", "Stormy" };
char* WeatherManager::ms_szFogLevelNames[Weather::NUM_FOG_LEVELS] = { "None", "Light", "Moderate", "Heavy" };
char* WeatherManager::ms_szMoonPhaseNames[NUM_MOON_PHASES] = { "New",         "Crescent-Waxing",
                                                               "Half-Waxing", "Gibbous-Waxing",
                                                               "Full",        "Gibbous-Waning",
                                                               "Half-Waning", "Crescent-Waning" };
int WeatherManager::SECONDS_BETWEEN_MOON_PHASE_UPDATE = GameTime::SecondsInADay;
const float WeatherManager::MAX_WIND_SPEED = 1.0e+02f;
const float WeatherManager::LIGHTNING_DECREASE_PER_FRAME = 0.15f;
const float WeatherManager::LIGHTNING_CHANCE_TO_INCREASE = 0.25f;
const float WeatherManager::SUN_MOON_DISTANCE = 100.0f;
const float WeatherManager::SUN_MOON_MAX_HEIGHT = 50.0f;

WeatherManager::WeatherManager()
    : m_pWeatherQData(NULL)
    , m_pWeatherStateTable(NULL)
    , m_pWindLevelRefTable(NULL)
    , m_pRainLevelRefTable(NULL)
    , m_pFogLevelRefTable(NULL)
    , m_pWeatherSoundsTable(NULL)
    , m_pWorldData(NULL)
    , m_nWeatherFlags(0)
    , m_nCurrentMonth(0)
    , m_nCurrentDay(0)
    , m_nCurrentHour(0)
    , m_nCurrentMinute(0)
    , m_pMonthData(NULL)
    , m_pDayData(NULL)
    , m_pCurrentWeatherState(NULL)
    , m_pCurrentWeatherSequence(NULL)
    , m_pPreviousWeatherSequence(NULL)
    , m_nCurrentSequenceNumber(0)
    , m_pWindLevelData(NULL)
    , m_windLevel(Weather::WIND_LEVEL_CALM)
    , m_fWindSpeed(0.0f)
    , m_pRainLevelData(NULL)
    , m_rainLevel(Weather::RAIN_LEVEL_NONE)
    , m_fRainBlend(0.0f)
    , m_pRain(NULL)
    , m_fCurrentLightningLevel(0.0f)
    , m_fLightningSpeedMultiplier(1.0f)
    , m_fLightningRateMultiplier(1.0f)
    , m_fTargetGloomLevel(0.0f)
    , m_fCurrentGloomLevel(0.0f)
    , m_cloudLevel(Weather::CLOUD_LEVEL_NORMAL)
    , m_pFogLevelData(NULL)
    , m_fogLevel(Weather::FOG_LEVEL_NONE)
    , m_fCurrentFogIntensity(0.0f)
    , m_fTargetFogIntensity(0.0f)
    , m_fogColor(1.0f)
    , m_pCurrentLevelData(NULL)
    , m_nWeatherEventListHead(0)
    , m_nNumWeatherEvents(0)
    , m_fSunriseAdd(0.0f)
    , m_fSunsetAdd(0.0f)
    , m_fSunDeclination(0.0f)
    , m_fSunPhi(0.0f)
    , m_fSunTheta(0.0f)
    , m_sunPos(0.0f)
    , m_sunlightDir(0.0f)
    , m_moonPhase(MOON_PHASE_NEW)
    , m_pMoonPhaseDayData(NULL)
    , m_fMoonPhi(0.0f)
    , m_fMoonTheta(0.0f)
    , m_moonPos(0.0f)
    , m_moonlightDir(0.0f)
    , m_fMoonDeclination(0.0f)
    , m_sunMoonAdditionalOffset(0.0f)
    , m_nWindyPlantBlendAnimID(0)
    , m_pWindyPlantBlendAnim(NULL)
    , m_fMaxOutsideGloomIntensity(0.5f)
    , m_fMaxSkylightGloomIntensity(0.3f)
    , m_pRainModel(NULL)
    , m_pRainCharacter(NULL)
{
    for (int i = 0; i < GameTime::MonthsInAYear; i++)
    {
        m_nTotalWeights[i] = 0;
    }
    ResetDamageAccumulation();
    memset(m_weatherEvents, 0, sizeof(m_weatherEvents));
    memset(m_pRainAnimations, 0, sizeof(m_pRainAnimations));
}

WeatherManager::~WeatherManager()
{
    SAFE_DELETE(m_pRain);
    SAnimator2::SetIsRaining(false);
    SAFE_DEL_REF(m_pWeatherQData);
    m_pWeatherStateTable = NULL;
    m_pWindLevelRefTable = NULL;
    m_pRainLevelRefTable = NULL;
    m_pFogLevelRefTable = NULL;
    m_pWeatherSoundsTable = NULL;
    m_pCurrentWeatherState = NULL;
    m_pWorldData = NULL;
    m_pMonthData = NULL;
    m_pDayData = NULL;
    m_pCurrentLevelData = NULL;
    m_pRainLevelData = NULL;
    m_pWindLevelData = NULL;
    m_pFogLevelData = NULL;
    m_pCurrentWeatherSequence = NULL;
    m_pPreviousWeatherSequence = NULL;
    DeallocateSunMoon();
    DeallocateWindyPlantAssets();
    SAFE_DEL_REF(m_pRainModel);
    SAFE_DEL_REF(m_pRainCharacter);
    for (int i = 0; i < Weather::NUM_RAIN_LEVELS; i++)
    {
        SAFE_DEL_REF(m_pRainAnimations[i]);
    }
}

void WeatherManager::DeallocateSunMoon()
{
    m_nWeatherFlags.setFlag(3, false);
    m_nWeatherFlags.setFlag(4, false);
}

void WeatherManager::DeallocateWindyPlantAssets()
{
    m_windyPlants.clear();
    m_nWeatherFlags.setFlag(5, false);
    m_nWeatherFlags.setFlag(6, false);
    if (m_nWindyPlantBlendAnimID)
    {
        _animman.DelRefAsync(m_nWindyPlantBlendAnimID, EResourceManager::ENABLE_CACHING);
        m_nWindyPlantBlendAnimID = 0;
    }
    SAFE_DEL_REF(m_pWindyPlantBlendAnim);
}

void WeatherManager::Init()
{
    m_pWeatherQData = _quickdataman.AddRef(kQuickData_world, NULL, 0);
    if (m_pWeatherQData)
    {
        m_pWeatherQData->GetTable("WeatherState", &m_pWeatherStateTable);
        if (m_pWeatherStateTable)
        {
            for (unsigned int i = 0; i < m_pWeatherStateTable->uNumRows; i++)
            {
                for (signed short j = 0; j < GameTime::MonthsInAYear; j++)
                {
                    m_nTotalWeights[j] += m_pWeatherStateTable->pData[i].weights[j];
                }
            }
        }
        m_pWorldData = _globals.GetWorldData();
        m_pWeatherQData->GetTable("RainLevelRef", &m_pRainLevelRefTable);
        m_pWeatherQData->GetTable("WindLevelRef", &m_pWindLevelRefTable);
        m_pWeatherQData->GetTable("FogLevelRef", &m_pFogLevelRefTable);
        m_pWeatherQData->GetTable("WeatherSounds", &m_pWeatherSoundsTable);
        if (m_pWorldData)
        {
            if (m_pWorldData->rainModel)
            {
                m_pRainModel = _modelman.AddRef(m_pWorldData->rainModel, NULL, 0);
            }
            if (m_pWorldData->rainCharacter)
            {
                m_pRainCharacter = _characterman.AddRef(m_pWorldData->rainCharacter, NULL, 0);
            }
            for (int i = 0; i < Weather::NUM_RAIN_LEVELS; i++)
            {
                m_pWeatherQData->GetRow(m_pRainLevelRefTable, ms_szRainLevelNames[i], &m_pRainLevelData);
                if (m_pRainLevelData->rainAnimation)
                {
                    m_pRainAnimations[i] = _animman.AddRef(m_pRainLevelData->rainAnimation, NULL, 0);
                }
            }
        }
        m_v3WindDirection.Set(Effects::Rand2f(), Effects::Rand2f(), 0.0f);
    }
}

void WeatherManager::Reset()
{
    SetCurrentTime(GameTime::GetGameStartTime());
    ClearWeatherEvents();
    ResetDamageAccumulation();
    SetToDefaultWeather();
}

void WeatherManager::DoStream(ReconBuffer* r, int version)
{
    if (r->IsReading())
    {
        ClearWeatherEvents();
        for (int i = 0; i < MAX_WEATHER_EVENTS; i++)
        {
            WeatherEvent weatherEvent;
            r->Recon32((int*)&weatherEvent.startTime, 1);
            r->Recon16((short*)&weatherEvent.eventType, 1);
            r->Recon8((signed char*)&weatherEvent.windLevel, 1);
            r->Recon8((signed char*)&weatherEvent.rainLevel, 1);
            AddWeatherEvent(weatherEvent);
        }
    }
    else
    {
        int i;
        for (i = 0; i < m_nNumWeatherEvents; i++)
        {
            WeatherEvent* pWeatherEvent = GetWeatherEvent(i);
            r->Recon32((int*)&pWeatherEvent->startTime, 1);
            r->Recon16((short*)&pWeatherEvent->eventType, 1);
            r->Recon8((signed char*)&pWeatherEvent->windLevel, 1);
            r->Recon8((signed char*)&pWeatherEvent->rainLevel, 1);
        }
        int nTemp32 = 0;
        signed short nTemp16 = 0;
        signed char nTemp8 = 0;
        for (; i < MAX_WEATHER_EVENTS; i++)
        {
            r->Recon32(&nTemp32, 1);
            r->Recon16(&nTemp16, 1);
            r->Recon8(&nTemp8, 1);
            r->Recon8(&nTemp8, 1);
        }
    }
    if (version >= 130)
    {
        int nWeatherStateID = 0;
        if (!r->IsReading() && m_pCurrentWeatherState)
        {
            nWeatherStateID = m_pCurrentWeatherState->ID;
        }
        r->Recon32(&nWeatherStateID, 1);
        r->Recon32(&m_nCurrentSequenceNumber, 1);
        for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
        {
            r->ReconFloat(&m_fAccumulatedDamage[i], 1);
        }
        if (r->IsReading())
        {
            const char* szStateName = GetWeatherStateName(nWeatherStateID);
            const Weather::WeatherState* tempData = NULL;
            m_pWeatherQData->GetRow(m_pWeatherStateTable, szStateName, &tempData);
            if (tempData && tempData->sequences.size() > 0)
            {
                m_pCurrentWeatherState = tempData;
            }
        }
    }
}

int WeatherManager::GetNumWeatherSequences(const char* szName)
{
    const Weather::WeatherState* tempData = NULL;
    m_pWeatherQData->GetRow(m_pWeatherStateTable, szName, &tempData);
    if (tempData && tempData->sequences.size() > 0)
    {
        return tempData->sequences.size();
    }
    return 0;
}

void WeatherManager::SetWeatherState(const char* szName, int nSequenceNumber, bool bSkipTransition)
{
    if (m_pWeatherQData && m_pWeatherStateTable)
    {
        const Weather::WeatherState* tempData = NULL;
        m_pWeatherQData->GetRow(m_pWeatherStateTable, szName, &tempData);
        if (tempData && tempData->sequences.size() > 0)
        {
            m_pPreviousWeatherSequence = m_pCurrentWeatherSequence;
            m_pCurrentWeatherState = tempData;
            if (nSequenceNumber < 0)
            {
                nSequenceNumber = 0;
            }
            else if (nSequenceNumber > m_pCurrentWeatherState->sequences.size() - 1)
            {
                nSequenceNumber = m_pCurrentWeatherState->sequences.size() - 1;
            }
            m_nCurrentSequenceNumber = nSequenceNumber;
            m_pCurrentWeatherSequence = &m_pCurrentWeatherState->sequences[nSequenceNumber];
            m_currentSequenceStartTime = m_nCurrentTime;
            SetRainLevel(m_pCurrentWeatherSequence->rainLevel);
            SetWindLevel(m_pCurrentWeatherSequence->windLevel);
            m_nextLightningCheckTime = m_currentSequenceStartTime + m_pCurrentWeatherSequence->lightningCheckInterval;
            SetTargetGloomLevel(m_pCurrentWeatherSequence->gloomLevel);
            SetCloudLevel(m_pCurrentWeatherSequence->cloudLevel);
            SetFogLevel(m_pCurrentWeatherSequence->fogLevel);
            m_nWeatherFlags.setFlag(0, bSkipTransition);
            if (bSkipTransition)
            {
                SetTransitionVariables(1.0f);
            }
            AddPossibleWeatherEvent(m_currentSequenceStartTime);
        }
        if (m_nextDamageTime == 0)
        {
            m_nextDamageTime = m_nCurrentTime + SECONDS_BETWEEN_DAMAGE_ACCUMULATION;
        }
        if (!m_pCurrentLevelData || m_nextEarthquakeCheckTime == 0)
        {
            m_pCurrentLevelData = _globals.GetCurrentLevelData();
            if (m_pCurrentLevelData)
            {
                m_nextEarthquakeCheckTime = m_nCurrentTime + m_pCurrentLevelData->earthquakeCheckInterval;
            }
        }
    }
}

const char* WeatherManager::GetWeatherStateName(int id)
{
    if (m_pWeatherQData && m_pWeatherStateTable)
    {
        for (int i = 0; m_pWeatherStateTable->uNumRows; i++)
        {
            if (m_pWeatherStateTable->pData[i].ID == id)
            {
                return m_pWeatherStateTable->ppRowNames[i];
            }
        }
    }
    return NULL;
}

WeatherStateType WeatherManager::GetWeatherState() const
{
    if (m_pCurrentWeatherState)
    {
        return (WeatherStateType)m_pCurrentWeatherState->ID;
    }
    return WEATHER_STATE_CLEAR;
}

void WeatherManager::SetToDefaultWeather() { SetWeatherState("clear", 0, false); }

void WeatherManager::Suspend()
{
    m_nWeatherFlags.setFlag(2, true);
    if (m_pRain)
    {
        m_fRainBlend = 0.0f;
        SAFE_DELETE(m_pRain);
        SAnimator2::SetIsRaining(false);
        if (_pEngine->GetCurrentLevel())
        {
            _pEngine->GetCurrentLevel()->SetRainBlend(0.0f);
        }
    }
    DeallocateSunMoon();
    DeallocateWindyPlantAssets();
}

void WeatherManager::Resume(GameTime nNewTime)
{
    m_sunMoonAdditionalOffset.Set(0.0f);
    m_nWeatherFlags.setFlag(2, false);
    if (m_pWeatherQData && m_pCurrentWeatherState)
    {
        SetWeatherState(m_pWeatherQData->GetRowName(m_pCurrentWeatherState), m_nCurrentSequenceNumber, false);
    }
    m_pCurrentLevelData = _globals.GetCurrentLevelData();
    if (m_pCurrentLevelData)
    {
        m_nCurrentLevelFlags = m_pCurrentLevelData->flags;
    }
    else
    {
        m_nCurrentLevelFlags = 0;
    }
    SetCurrentTime(nNewTime);
    TreeBranchManager* pTreeBranchManager = TreeBranchManager::GetManager();
    if (pTreeBranchManager)
    {
        pTreeBranchManager->Reset();
    }
    TreeManager* pTreeManager = TreeManager::GetManager();
    if (pTreeManager)
    {
        pTreeManager->Reset();
    }
}

void WeatherManager::SetCurrentTime(const GameTime& nCurrentTime)
{
    if (nCurrentTime < m_nCurrentTime)
    {
        int nDeltaTime = m_nCurrentTime - nCurrentTime;
        m_currentSequenceStartTime =
            (m_currentSequenceStartTime - nDeltaTime < 0) ? 0 : m_currentSequenceStartTime - nDeltaTime;
    }
    m_nCurrentTime = nCurrentTime;
    SetWaitTimes();
}

void WeatherManager::SetWaitTimes()
{
    m_nextWindChangeTime = m_nCurrentTime;
    m_nextLightningCheckTime = m_nCurrentTime;
    m_nextDamageTime = m_nCurrentTime + SECONDS_BETWEEN_DAMAGE_ACCUMULATION;
    m_nextEarthquakeCheckTime = m_nCurrentTime;
    m_nextSunMoonUpdateTime = m_nCurrentTime;
    m_nextMoonPhaseUpdateTime = m_nCurrentTime;
}

void WeatherManager::SetLevelData(int lotNum)
{
    m_pCurrentLevelData = _globals.GetLevelData(lotNum);
    if (m_pCurrentLevelData)
    {
        m_nCurrentLevelFlags = m_pCurrentLevelData->flags;
    }
    else
    {
        m_nCurrentLevelFlags = 0;
    }
}

void WeatherManager::ResetDamageAccumulation()
{
    m_fAccumulatedDamage[0] = 0.0f;
    m_fAccumulatedDamage[1] = 0.0f;
    m_fAccumulatedDamage[2] = 0.0f;
    m_fAccumulatedDamage[3] = 0.0f;
}

Weather::WindLevel WeatherManager::GetWindLevelForAmbientSound() const
{
    if (!m_nWeatherFlags[2] && !m_nCurrentLevelFlags[Level::kLevelFlagWindDisabled])
    {
        return GetWindLevel();
    }
    return Weather::WIND_LEVEL_CALM;
}

void WeatherManager::SetWindLevel(Weather::WindLevel level)
{
    Weather::WindLevel prevWindLevel = m_windLevel;
    m_windLevel = level;
    m_pWeatherQData->GetRow(m_pWindLevelRefTable, ms_szWindLevelNames[level], &m_pWindLevelData);
    m_nextWindChangeTime = m_nCurrentTime + m_pWindLevelData->changeInterval;
    ChangeWind();
    if (!m_nWeatherFlags[5] || prevWindLevel != m_windLevel)
    {
        LoadWindyPlants();
    }
}

bool WeatherManager::IsRaining() const
{
    if (!m_nWeatherFlags[2] && !m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled] && GetRainLevel())
    {
        return true;
    }
    return false;
}

Weather::RainLevel WeatherManager::GetRainLevelForAmbientSound() const
{
    if (!m_nWeatherFlags[2] && !m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled])
    {
        return GetRainLevel();
    }
    return Weather::RAIN_LEVEL_NONE;
}

void WeatherManager::SetRainLevel(Weather::RainLevel level)
{
    if (m_pWorldData)
    {
        m_rainLevel = level;
        m_pWeatherQData->GetRow(m_pRainLevelRefTable, ms_szRainLevelNames[level], &m_pRainLevelData);
        if (m_rainLevel)
        {
            if (m_pRain)
            {
                m_pRain->SetRainRate(m_pRainLevelData->rainAnimation, 2.0f);
            }
            else
            {
                m_pRain = new RainEffect(m_pWorldData->rainModel, m_pWorldData->rainCharacter,
                                         m_pRainLevelData->rainAnimation);
            }
            if (!m_nWeatherFlags[2] && !m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled])
            {
                SAnimator2::SetIsRaining(true);
            }
            else
            {
                SAnimator2::SetIsRaining(false);
            }
        }
    }
}

void WeatherManager::SetGloomLevel(float targetGloomLevel)
{
    m_fTargetGloomLevel = targetGloomLevel;
    m_fCurrentGloomLevel = targetGloomLevel;
}

void WeatherManager::SetTargetGloomLevel(float targetGloomLevel) { m_fTargetGloomLevel = targetGloomLevel; }

void WeatherManager::SetCloudLevel(Weather::CloudLevel cloudLevel) { m_cloudLevel = cloudLevel; }

void WeatherManager::SetFogLevel(Weather::FogLevel level)
{
    m_fogLevel = level;
    m_pWeatherQData->GetRow(m_pFogLevelRefTable, ms_szFogLevelNames[level], &m_pFogLevelData);
    m_fTargetFogIntensity = m_pFogLevelData->intensity;
    const float& b = m_pFogLevelData->color[2];
    const float& g = m_pFogLevelData->color[1];
    const float& r = m_pFogLevelData->color[0];
    m_fogColor.Set(r, g, b, 1.0f);
    if (m_pCurrentLevelData)
    {
        m_fogColor.x += m_pCurrentLevelData->levelFogColor[0];
        m_fogColor.y += m_pCurrentLevelData->levelFogColor[1];
        m_fogColor.z += m_pCurrentLevelData->levelFogColor[2];
    }
    m_fogColor.Clamp(0.0f, 1.0f);
}

WeatherManager::WeatherEvent* WeatherManager::GetLastWeatherEvent()
{
    if (m_nNumWeatherEvents <= 0)
    {
        return NULL;
    }
    return &m_weatherEvents[(m_nNumWeatherEvents + m_nWeatherEventListHead - 1) % MAX_WEATHER_EVENTS];
}

WeatherManager::WeatherEvent* WeatherManager::GetWeatherEvent(int index)
{ return &m_weatherEvents[(m_nWeatherEventListHead + index) % MAX_WEATHER_EVENTS]; }

void WeatherManager::ClearWeatherEvents()
{
    memset(m_weatherEvents, 0, sizeof(m_weatherEvents));
    m_nWeatherEventListHead = 0;
    m_nNumWeatherEvents = 0;
}

void WeatherManager::AddWeatherEvent(const WeatherManager::WeatherEvent& event)
{
    if (m_nNumWeatherEvents < MAX_WEATHER_EVENTS)
    {
        memcpy(&m_weatherEvents[m_nWeatherEventListHead + m_nNumWeatherEvents], &event, sizeof(*m_weatherEvents));
        m_nNumWeatherEvents++;
    }
    else
    {
        memcpy(&m_weatherEvents[(m_nWeatherEventListHead + m_nNumWeatherEvents) % MAX_WEATHER_EVENTS], &event,
               sizeof(*m_weatherEvents));
        m_nWeatherEventListHead = (m_nWeatherEventListHead + 1) % MAX_WEATHER_EVENTS;
    }
}

bool WeatherManager::AddPossibleWeatherEvent(GameTime)
{
    bool bNewWeatherEvent = true;
    WeatherEvent* pLastWeatherEvent = NULL;
    if (GetNumWeatherEvents() > 0)
    {
        pLastWeatherEvent = GetLastWeatherEvent();
        if (pLastWeatherEvent->windLevel == (unsigned char)m_windLevel &&
            pLastWeatherEvent->rainLevel == (unsigned char)m_rainLevel)
        {
            bNewWeatherEvent = false;
        }
    }
    if (bNewWeatherEvent)
    {
        WeatherEvent weatherEvent;
        weatherEvent.startTime = m_currentSequenceStartTime;
        if (pLastWeatherEvent)
        {
            if (pLastWeatherEvent->windLevel != (unsigned char)m_windLevel)
            {
                weatherEvent.eventType = 0;
            }
            else
            {
                weatherEvent.eventType = 1;
            }
        }
        else
        {
            weatherEvent.eventType = 0;
        }
        weatherEvent.windLevel = m_windLevel;
        weatherEvent.rainLevel = m_rainLevel;
        AddWeatherEvent(weatherEvent);
    }
    return bNewWeatherEvent;
}

void WeatherManager::GetDamageEvents(WeatherManager::WeatherEvent* pWeatherEvent,
                                     GameTime startTime,
                                     GameTime endTime,
                                     int lotNumber,
                                     eastl::vector<Weather::DamageEvent, eastl::allocator>& damageEvents)
{
    if (!pWeatherEvent || endTime >= startTime || pWeatherEvent->windLevel >= Weather::NUM_WIND_LEVELS ||
        pWeatherEvent->rainLevel >= Weather::NUM_RAIN_LEVELS || !m_pWeatherQData)
    {
        return;
    }
    const Level::LevelData* pLevelData = _globals.GetLevelData(lotNumber);
    if (pLevelData)
    {
        int nNumHours = 0;
        float fDamagePerHour[Weather::kNUM_DAMAGE_TYPES];
        memset(fDamagePerHour, 0, sizeof(fDamagePerHour));
        switch (pWeatherEvent->eventType)
        {
            case 0:
            case 1:
                if (!pLevelData->flags[Level::kLevelFlagWeatherDamageDisabled])
                {
                    const Weather::WindLevelRef* pWindLevelData = NULL;
                    const Weather::RainLevelRef* pRainLevelData = NULL;
                    nNumHours = startTime.GetDeltaSeconds(endTime) / GameTime::SecondsInAnHour;
                    m_pWeatherQData->GetRow(m_pWindLevelRefTable, ms_szWindLevelNames[pWeatherEvent->windLevel],
                                            &pWindLevelData);
                    m_pWeatherQData->GetRow(m_pRainLevelRefTable, ms_szRainLevelNames[pWeatherEvent->rainLevel],
                                            &pRainLevelData);
                    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
                    {
                        float fMult = 1.0f;
                        if (pLevelData)
                        {
                            fMult = pLevelData->weatherDamageMultiplier[i];
                        }
                        fDamagePerHour[i] += fMult * pWindLevelData->damagePerHour[i];
                        fDamagePerHour[i] += fMult * pRainLevelData->damagePerHour[i];
                    }
                }
                break;
            case 2:
                if (!pLevelData->flags[Level::kLevelFlagEarthquakeDisabled])
                {
                    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES_NORMAL; i++)
                    {
                        if (m_pWorldData && m_pWorldData->earthquakeDamage.size() > i)
                        {
                            nNumHours = 1;
                            float fRandomNumber = Effects::Rand2f() * m_pWorldData->earthquakeDamage[i];
                            fDamagePerHour[i] += fRandomNumber;
                        }
                    }
                }
                break;
        }
        float fAccumulatedDamage[Weather::kNUM_DAMAGE_TYPES];
        memset(fAccumulatedDamage, 0, sizeof(fAccumulatedDamage));
        for (int h = 0; h < nNumHours; h++)
        {
            Weather::DamageEvent damage;
            bool bApplyDamage = false;
            for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
            {
                fAccumulatedDamage[i] += fDamagePerHour[i];
                if (fAccumulatedDamage[i] > 1.0f)
                {
                    bApplyDamage = true;
                    float fIntPortion = floorf(fAccumulatedDamage[i]);
                    damage.nAmount[i] = fIntPortion;
                    fAccumulatedDamage[i] -= fIntPortion;
                }
            }
            if (bApplyDamage)
            {
                damageEvents.push_back(damage);
            }
        }
    }
}

int WeatherManager::AdvanceTime(GameTime newTime)
{
    int nSequenceDeltaSeconds = (m_currentSequenceStartTime.GetDeltaSeconds(newTime) > 0) ?
                                    m_currentSequenceStartTime.GetDeltaSeconds(newTime) :
                                    0;
    if (nSequenceDeltaSeconds >= m_pCurrentWeatherSequence->length)
    {
        if (m_nCurrentSequenceNumber + 1 >= m_pCurrentWeatherState->sequences.size())
        {
            ChooseNewWeatherState();
        }
        else
        {
            SetWeatherState(m_pWeatherQData->GetRowName(m_pCurrentWeatherState), m_nCurrentSequenceNumber + 1, false);
        }
        nSequenceDeltaSeconds = 0;
        m_nWeatherFlags.setFlag(0, false);
    }
    return nSequenceDeltaSeconds;
}

void WeatherManager::Update(const GameTime& nCurrentGameTime)
{
    if (m_nWeatherFlags[2])
    {
        return;
    }
    if (nCurrentGameTime < m_nCurrentTime)
    {
        int nDeltaTime = m_nCurrentTime - nCurrentGameTime;
        m_nCurrentTime = nCurrentGameTime;
        SetWaitTimes();
        m_currentSequenceStartTime =
            (m_currentSequenceStartTime - nDeltaTime < 0) ? 0 : m_currentSequenceStartTime - nDeltaTime;
    }
    else
    {
        m_nCurrentTime = nCurrentGameTime;
    }
    if (!m_pCurrentWeatherSequence)
    {
        SetToDefaultWeather();
        if (!m_pCurrentWeatherSequence)
        {
            return;
        }
    }
    int nSequenceDeltaSeconds = AdvanceTime(m_nCurrentTime);
    if (nSequenceDeltaSeconds > 0 && nSequenceDeltaSeconds < m_pCurrentWeatherSequence->transitionLength)
    {
        SetTransitionVariables((float)nSequenceDeltaSeconds / (float)m_pCurrentWeatherSequence->transitionLength);
    }
    else if (!m_nWeatherFlags[0])
    {
        SetTransitionVariables(1.0f);
        m_nWeatherFlags.setFlag(0, true);
    }
    if (m_pCurrentWeatherSequence->lightningCheckInterval > 0 && m_pCurrentWeatherSequence->lightningChance > 0.0f &&
        m_nCurrentTime >= m_nextLightningCheckTime)
    {
        {
            float fRandomNumber = Effects::Rand2f();
            m_nextLightningCheckTime = m_nCurrentTime + (int)(m_pCurrentWeatherSequence->lightningCheckInterval *
                                                              (fRandomNumber / m_fLightningRateMultiplier));
        }
        {
            float fRandomNumber = Effects::Rand2f();
            if (m_fRainBlend > 0.75f && fRandomNumber < m_pCurrentWeatherSequence->lightningChance)
            {
                TriggerLightningEffect();
            }
        }
    }
    if (m_pWindLevelData->changeInterval > 0 && m_nCurrentTime >= m_nextWindChangeTime)
    {
        m_nextWindChangeTime = m_nCurrentTime + m_pWindLevelData->changeInterval;
        ChangeWind();
    }
    if (m_nWindyPlantBlendAnimID)
    {
        UpdateWindyPlantAssetLoad();
    }
    if (m_nWeatherFlags[6])
    {
        StartWindyPlantAnimation();
    }
    if (nSequenceDeltaSeconds > 0 && m_pCurrentLevelData && m_nCurrentTime >= m_nextEarthquakeCheckTime)
    {
        m_pCurrentLevelData = _globals.GetCurrentLevelData();
        if (m_pCurrentLevelData)
        {
            m_nextEarthquakeCheckTime = m_nCurrentTime + m_pCurrentLevelData->earthquakeCheckInterval;
            if (Effects::Rand2f() < m_pCurrentLevelData->earthquakeChance)
            {
                TriggerEarthquakeEffect();
            }
        }
    }
    if (m_nCurrentTime >= m_nextDamageTime)
    {
        int nNumHoursPassed = (((int)m_nCurrentTime - m_nextDamageTime) / GameTime::SecondsInAnHour < 1) ?
                                  1 :
                                  (m_nCurrentTime - m_nextDamageTime) / GameTime::SecondsInAnHour;
        m_nextDamageTime = m_nCurrentTime + SECONDS_BETWEEN_DAMAGE_ACCUMULATION;
        if (!m_nCurrentLevelFlags[Level::kLevelFlagWeatherDamageDisabled] && GetSimulator() && _globals._pCurHouse)
        {
            for (; nNumHoursPassed > 0; nNumHoursPassed--)
            {
                ApplyGlobalDamage();
            }
        }
    }
    if (m_pRain)
    {
        m_pRain->Update();
        if (!m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled])
        {
            m_pRain->DoAnimation();
        }
    }
    if (m_nCurrentTime >= m_nextSunMoonUpdateTime)
    {
        m_nextSunMoonUpdateTime = m_nCurrentTime + SECONDS_BETWEEN_SUN_MOON_UPDATE;
        UpdateSunMoon();
    }
}

void WeatherManager::Draw(ERC* prc)
{
    float fSpeedMultiplier;
    if (!m_nWeatherFlags[2])
    {
        if (m_pRain && !m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled])
        {
            m_pRain->Draw(prc);
        }
        if (!m_nCurrentLevelFlags[Level::kLevelFlagFogDisabled])
        {
            prc->SetFogValues(GetFogIntensity(), GetFogColor());
        }
        if (m_fCurrentLightningLevel > 0.0f)
        {
            float fChange =
                -LIGHTNING_DECREASE_PER_FRAME / 2.0f + 0.5f * (-LIGHTNING_DECREASE_PER_FRAME * Effects::Rand2f());
            float fNoise = Effects::Rand2f();
            if (GetSimulator() && !IsForceRain())
            {
                fSpeedMultiplier = GetSimulator()->GetSpeedMultiplier();
            }
            else
            {
                fSpeedMultiplier = m_fLightningSpeedMultiplier;
            }
            if (fNoise < LIGHTNING_CHANCE_TO_INCREASE && fSpeedMultiplier <= 1.0f)
            {
                fChange = -fChange / 2.0f;
            }
            m_fCurrentLightningLevel = (m_fCurrentLightningLevel + fChange * fSpeedMultiplier < 0.0f) ?
                                           0.0f :
                                       (m_fCurrentLightningLevel + fChange * fSpeedMultiplier > 1.0f) ?
                                           1.0f :
                                           m_fCurrentLightningLevel + fChange * fSpeedMultiplier;
        }
    }
}

void WeatherManager::ChooseNewWeatherState()
{
    signed short nCurrentYear;
    signed short nCurrentMonth;
    signed short nCurrentDay;
    signed short nCurrentHour;
    signed short nCurrentMinute;
    signed short nCurrentSecond;
    signed short nMonthIndex;
    int nRandomNumber;
    if (!m_pWeatherQData || !m_pWeatherStateTable)
    {
        return;
    }
    m_nCurrentTime.GetTimeParts(nCurrentYear, nCurrentMonth, nCurrentDay, nCurrentHour, nCurrentMinute, nCurrentSecond);
    nMonthIndex = (nCurrentMonth - GameTime::EpochMonth < 0) ? 0 : nCurrentMonth - GameTime::EpochMonth;
    nRandomNumber = rand() % m_nTotalWeights[nMonthIndex];
    int nCurrentWeight = 0;
    for (int i = 0; m_pWeatherStateTable->uNumRows; i++)
    {
        nCurrentWeight += m_pWeatherStateTable->pData[i].weights[nMonthIndex];
        if (nRandomNumber < nCurrentWeight)
        {
            SetWeatherState(m_pWeatherStateTable->ppRowNames[i], 0, false);
            return;
        }
    }
}

void WeatherManager::TriggerLightningEffect()
{
    char szRowName[64];
    if (!m_nCurrentLevelFlags[Level::kLevelFlagLightningDisabled])
    {
        float fIntensity = 0.5f + 0.5f * Effects::Rand2f();
        m_fCurrentLightningLevel = fIntensity;
        m_v2LightningPitchYaw.x = rand() % 31 - 64;
        m_v2LightningPitchYaw.y = rand() % 95;
        int nThunderDelay = rand() % MAX_THUNDER_DELAY - 400;
        if (nThunderDelay < MAX_NEAR_THUNDER_DELAY)
        {
            Sprintf(szRowName, "thunder-near");
        }
        else
        {
            Sprintf(szRowName, "thunder-far");
        }
        const Weather::WeatherSounds* pThunderSounds = NULL;
        m_pWeatherQData->GetRow(m_pWeatherSoundsTable, szRowName, &pThunderSounds);
        int nSoundEventIndex = rand() % pThunderSounds->soundevents.size();
        unsigned int nSoundEventID = pThunderSounds->soundevents[nSoundEventIndex];
        GetSoundPlayer()->PlayBySource(nSoundEventID, 0, nThunderDelay, false);
    }
}

void WeatherManager::TriggerEarthquakeEffect()
{
    float fRandomNumber;
    if (m_nCurrentLevelFlags[Level::kLevelFlagEarthquakeDisabled] || !GetSimulator())
    {
        return;
    }
    BitFlags<unsigned short> nWeatherFlags(GetSimulator()->GetGlobal(cSimulator::kSimGlobalWeatherFlags));
    nWeatherFlags.setFlag(cSimulator::kWeatherFlagEarthquake, true);
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalWeatherFlags, nWeatherFlags);
    WeatherEvent weatherEvent;
    weatherEvent.eventType = 2;
    weatherEvent.startTime = m_nCurrentTime;
    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES_NORMAL; i++)
    {
        if (m_pWorldData && m_pWorldData->earthquakeDamage.size() > i)
        {
            m_fAccumulatedDamage[i] += Effects::Rand2f() * m_pWorldData->earthquakeDamage[i];
        }
    }
    m_nextDamageTime = m_nCurrentTime + m_pWorldData->earthquakeDamageTimeDelay;
    AddWeatherEvent(weatherEvent);
    weatherEvent.startTime = m_nCurrentTime;
    weatherEvent.eventType = 0;
    weatherEvent.windLevel = m_windLevel;
    weatherEvent.rainLevel = m_rainLevel;
    AddWeatherEvent(weatherEvent);
}

void WeatherManager::SetTransitionVariables(float fInterpolationFactor)
{
    float fPreviousGloom = 0.0f;
    float fPreviousFogIntensity = 0.0f;
    Weather::RainLevel previousRainLevel = m_pCurrentWeatherSequence->rainLevel;
    if (m_pPreviousWeatherSequence)
    {
        fPreviousGloom = m_pPreviousWeatherSequence->gloomLevel;
        previousRainLevel = m_pPreviousWeatherSequence->rainLevel;
        Weather::FogLevel previousFogLevel = m_pPreviousWeatherSequence->fogLevel;
        const Weather::FogLevelRef* pPreviousFogLevelData = NULL;
        m_pWeatherQData->GetRow(m_pFogLevelRefTable, ms_szFogLevelNames[previousFogLevel], &pPreviousFogLevelData);
        fPreviousFogIntensity = pPreviousFogLevelData->intensity;
    }
    float fGloomDelta = m_fTargetGloomLevel - fPreviousGloom;
    if (m_nCurrentLevelFlags[Level::kLevelFlagGloomDisabled])
    {
        m_fCurrentGloomLevel = 0.0f;
    }
    else if (m_fCurrentGloomLevel != m_fTargetGloomLevel)
    {
        m_fCurrentGloomLevel = fPreviousGloom + fGloomDelta * fInterpolationFactor;
    }
    float fFogIntensityDelta = m_fTargetFogIntensity - fPreviousFogIntensity;
    m_fCurrentFogIntensity = fPreviousFogIntensity + fFogIntensityDelta * fInterpolationFactor;
    if (m_pCurrentLevelData)
    {
        m_fCurrentFogIntensity = (m_fCurrentFogIntensity + m_pCurrentLevelData->levelFogIntensity < 0.0f) ?
                                     0.0f :
                                 (m_fCurrentFogIntensity + m_pCurrentLevelData->levelFogIntensity > 1.0f) ?
                                     1.0f :
                                     m_fCurrentFogIntensity + m_pCurrentLevelData->levelFogIntensity;
    }
    if (m_pRain)
    {
        if (m_nCurrentLevelFlags[Level::kLevelFlagRainDisabled])
        {
            m_fRainBlend = 0.0f;
            SAnimator2::SetIsRaining(false);
        }
        else if (m_rainLevel == Weather::RAIN_LEVEL_NONE)
        {
            m_fRainBlend = 1.0f - fInterpolationFactor;
            if (fInterpolationFactor >= 1.0f)
            {
                SAFE_DELETE(m_pRain);
                SAnimator2::SetIsRaining(false);
                m_fRainBlend = 0.0f;
            }
        }
        else if (previousRainLevel)
        {
            m_fRainBlend = 1.0f;
        }
        else
        {
            m_fRainBlend = fInterpolationFactor;
        }
    }
    else
    {
        m_fRainBlend = 0.0f;
    }
    _pEngine->GetCurrentLevel()->SetRainBlend(m_fRainBlend);
}

void WeatherManager::ChangeWind()
{
    if (m_nCurrentLevelFlags[Level::kLevelFlagWindDisabled])
    {
        m_fWindSpeed = 0.0f;
        m_v3WindDirection = EVec3(0.0f, 1.0f, 0.0f);
    }
    else
    {
        float fDeltaSpeedRange = m_pWindLevelData->maxDeltaSpeed;
        float fDeltaSpeed = -fDeltaSpeedRange + fDeltaSpeedRange * (2.0f * Effects::Rand2f());
        m_fWindSpeed += fDeltaSpeed;
        m_fWindSpeed = (m_fWindSpeed < m_pWindLevelData->minSpeed) ? m_pWindLevelData->minSpeed :
                       (m_fWindSpeed > m_pWindLevelData->maxSpeed) ? m_pWindLevelData->maxSpeed :
                                                                     m_fWindSpeed;
        float fDeltaDirectionRange = m_pWindLevelData->maxDeltaDirectionSide;
        float fDeltaDirection = -fDeltaDirectionRange + fDeltaDirectionRange * (2.0f * Effects::Rand2f());
        EMat4 mat;
        mat.RotateZ(fDeltaDirection);
        m_v3WindDirection = mat.VectorRotate(m_v3WindDirection);
        m_v3WindDirection.Normalize();
    }
    if (m_pRain)
    {
        m_pRain->SetWindAcceleration();
    }
}

void WeatherManager::LoadWindyPlants()
{
    if (m_nWindyPlantBlendAnimID)
    {
        _animman.DelRefAsync(m_nWindyPlantBlendAnimID, EResourceManager::ENABLE_CACHING);
        m_nWindyPlantBlendAnimID = 0;
    }
    SAFE_DEL_REF(m_pWindyPlantBlendAnim);
    if (!m_nCurrentLevelFlags[Level::kLevelFlagPlantAnimationDisabled])
    {
        m_nWindyPlantBlendAnimID = m_pWindLevelData->plantAnimation;
        if (m_nWindyPlantBlendAnimID)
        {
            _animman.AddRefAsync(m_nWindyPlantBlendAnimID);
        }
    }
}

void WeatherManager::UpdateWindyPlantAssetLoad()
{
    if (!m_nWeatherFlags[5])
    {
        ERLevel* pLevel = _pEngine->GetCurrentLevel();
        if (!pLevel)
        {
            return;
        }
        if (!pLevel->MidLotInitDone())
        {
            return;
        }
        m_windyPlants.clear();
        eastl::vector<EMidLotInstance*> l;
        pLevel->GetAllMidLotInstances(EMidLotInstance::kWindyPlant, l);
        for (EMidLotInstance** iter = l.begin(); iter != l.end(); iter++)
        {
            WindyPlantInfo info;
            info.pMidLotInstance = *iter;
            info.nBucketNumber = rand() % MAX_WINDY_PLANT_BUCKETS;
            m_windyPlants.push_back(info);
        }
        m_nWeatherFlags.setFlag(5, true);
    }
    if (m_nWindyPlantBlendAnimID)
    {
        m_pWindyPlantBlendAnim = (ERAnim*)_animman.GetRef(m_nWindyPlantBlendAnimID);
        if (m_pWindyPlantBlendAnim)
        {
            m_nWindyPlantBlendAnimID = 0;
            m_nWeatherFlags.setFlag(6, true);
        }
    }
}

void WeatherManager::StartWindyPlantAnimation()
{
    WindyPlantInfo* iter;
    if (m_nWeatherFlags[6] && m_pWindyPlantBlendAnim)
    {
        if (m_nCurrentLevelFlags[Level::kLevelFlagPlantAnimationDisabled])
        {
            SAFE_DEL_REF(m_pWindyPlantBlendAnim);
            m_nWeatherFlags.setFlag(6, false);
        }
        else
        {
            for (iter = m_windyPlants.begin(); iter != m_windyPlants.end(); iter++)
            {
                EMidLotInstance* pMidLotInstance = iter->pMidLotInstance;
                EACTrack* pTrack = pMidLotInstance->GetAnimController().SetTrackAnim(
                    E_AC_IDLE_TRACK, m_pWindyPlantBlendAnim->GetResId(), 0, 0.0f, NULL);
                if (pTrack)
                {
                    float fPos = iter->nBucketNumber / (float)MAX_WINDY_PLANT_BUCKETS;
                    pMidLotInstance->GetAnimController().SetTrackPos(pTrack, fPos, true);
                }
            }
            SAFE_DEL_REF(m_pWindyPlantBlendAnim);
            m_nWeatherFlags.setFlag(6, false);
        }
    }
}

void WeatherManager::ApplyGlobalDamage()
{
    if (m_nCurrentLevelFlags[Level::kLevelFlagWeatherDamageDisabled] || !GetSimulator() || !_globals._pCurHouse)
    {
        return;
    }
    Weather::DamageEvent damage;
    bool bApplyDamage = false;
    for (int i = 0; i < Weather::kNUM_DAMAGE_TYPES; i++)
    {
        if (i == 3)
        {
            if (m_nCurrentTime >= m_sunsetTime || m_nCurrentTime < m_sunriseTime)
            {
                continue;
            }
        }
        float fMult = 1.0f;
        if (m_pCurrentLevelData)
        {
            fMult = m_pCurrentLevelData->weatherDamageMultiplier[i];
        }
        m_fAccumulatedDamage[i] += fMult * m_pRainLevelData->damagePerHour[i];
        m_fAccumulatedDamage[i] += fMult * m_pWindLevelData->damagePerHour[i];
        if (m_fAccumulatedDamage[i] >= 1.0f)
        {
            bApplyDamage = true;
            float fIntPortion = floorf(m_fAccumulatedDamage[i]);
            damage.nAmount[i] = fIntPortion;
            m_fAccumulatedDamage[i] -= fIntPortion;
        }
    }
    if (bApplyDamage)
    {
        GetSimulator()->ApplyGlobalDamage(damage);
    }
}

void WeatherManager::UpdateSunMoon()
{
    if (m_nCurrentLevelFlags[Level::kLevelFlagSunMoonDisabled])
    {
        return;
    }
    const Level::LightingSequence* pLightingSequence = _globals.GetCurrentHouseLightingSequence();
    if (!pLightingSequence)
    {
        return;
    }
    signed short nCurrentYear;
    signed short nCurrentMonth;
    signed short nCurrentDay;
    signed short nCurrentHour;
    signed short nCurrentMinute;
    signed short nCurrentSecond;
    m_nCurrentTime.GetTimeParts(nCurrentYear, nCurrentMonth, nCurrentDay, nCurrentHour, nCurrentMinute, nCurrentSecond);
    m_nCurrentMonth = nCurrentMonth - GameTime::EpochMonth;
    m_nCurrentDay = nCurrentDay - GameTime::EpochDay;
    m_nCurrentHour = nCurrentHour - GameTime::EpochHour;
    m_nCurrentMinute = nCurrentMinute - GameTime::EpochMinute;
    m_pMonthData = &m_pWorldData->monthData[m_nCurrentMonth];
    m_pDayData = &m_pWorldData->dayData[m_nCurrentDay];
    int nPrev = 0;
    int nCur = 0;
    float fTimeInHours = (float)(nCurrentHour * GameTime::SecondsInAnHour +
                                 nCurrentMinute * GameTime::SecondsInAMinute + nCurrentSecond) /
                         GameTime::SecondsInAnHour;
    pLightingSequence->GetIndices(fTimeInHours, m_fSunriseAdd, m_fSunsetAdd, nPrev, nCur);
    const Level::LightingEntry& lighting = pLightingSequence->entries[nCur];
    if (m_nCurrentTime >= m_nextMoonPhaseUpdateTime)
    {
        m_nextMoonPhaseUpdateTime = m_nCurrentTime + SECONDS_BETWEEN_MOON_PHASE_UPDATE;
        m_pMoonPhaseDayData = m_pDayData;
        m_moonPhase = m_pMoonPhaseDayData->moonPhase;
        CalculateMoonData(nCurrentYear, nCurrentMonth, nCurrentDay);
        CalculateSunData(nCurrentYear, nCurrentMonth, nCurrentDay);
    }
    if (lighting.flags[Level::kLightingEntryFlagDaytime])
    {
        if (!m_nWeatherFlags[3])
        {
            CalculateSunData(nCurrentYear, nCurrentMonth, nCurrentDay);
            m_nWeatherFlags.setFlag(3, true);
            m_nWeatherFlags.setFlag(4, false);
        }
    }
    else if (!m_nWeatherFlags[4])
    {
        CalculateMoonData(nCurrentYear, nCurrentMonth, nCurrentDay);
        m_nWeatherFlags.setFlag(3, false);
        m_nWeatherFlags.setFlag(4, true);
    }
    int nTotalSecondsOfDaylight = m_sunsetTime - m_sunriseTime;
    int nSecondsSinceSunrise = m_nCurrentTime - m_sunriseTime;
    if (nTotalSecondsOfDaylight > 0)
    {
        float fPercentOfTraversalComplete = ((float)nSecondsSinceSunrise / nTotalSecondsOfDaylight < 0.0f) ?
                                                0.0f :
                                            ((float)nSecondsSinceSunrise / nTotalSecondsOfDaylight > 1.0f) ?
                                                1.0f :
                                                (float)nSecondsSinceSunrise / nTotalSecondsOfDaylight;
        m_fSunPhi = HALF_PI - HALF_PI * sinf(PI * fPercentOfTraversalComplete);
        if (fPercentOfTraversalComplete < 0.5f)
        {
            m_fSunTheta = ANGLE_DTOR(m_fSunDeclination);
        }
        else
        {
            m_fSunTheta = PI + ANGLE_DTOR(m_fSunDeclination);
        }
    }
    int nTotalSecondsOfMoonlight = m_moonsetTime - m_moonriseTime;
    int nSecondsSinceMoonrise = m_nCurrentTime - m_moonriseTime;
    if (nTotalSecondsOfMoonlight > 0)
    {
        float fPercentOfTraversalComplete = ((float)nSecondsSinceMoonrise / nTotalSecondsOfMoonlight < 0.0f) ?
                                                0.0f :
                                            ((float)nSecondsSinceMoonrise / (float)nTotalSecondsOfMoonlight > 1.0f) ?
                                                1.0f :
                                                (float)nSecondsSinceMoonrise / (float)nTotalSecondsOfMoonlight;
        m_fMoonPhi = HALF_PI - HALF_PI * sinf(PI * fPercentOfTraversalComplete);
        if (fPercentOfTraversalComplete < 0.5f)
        {
            m_fMoonTheta = ANGLE_DTOR(m_fMoonDeclination);
        }
        else
        {
            m_fMoonTheta = PI + ANGLE_DTOR(m_fMoonDeclination);
        }
    }
    float xSize = 1.0f + Globs::pFixedWorld->GetYSize();
    float ySize = 1.0f + Globs::pFixedWorld->GetXSize();
    float fXOffset = xSize / 2.0f;
    float fYOffset = ySize / 2.0f;
    float sin_theta;
    float cos_theta;
    float sin_phi;
    float cos_phi;
    Effects::SinCosf(m_fSunTheta, sin_theta, cos_theta);
    Effects::SinCosf(m_fSunPhi, sin_phi, cos_phi);
    m_sunPos.x = fXOffset + cos_theta * (SUN_MOON_DISTANCE * sin_phi);
    m_sunPos.y = fYOffset + sin_theta * (SUN_MOON_DISTANCE * sin_phi);
    m_sunPos.z = SUN_MOON_MAX_HEIGHT * cos_phi;
    if (m_pCurrentLevelData)
    {
        m_sunPos.z += m_pCurrentLevelData->sunMoonZOffset;
    }
    m_sunPos += m_sunMoonAdditionalOffset;
    m_sunlightDir = -1.0f * m_sunPos;
    m_sunlightDir.Normalize();
    Effects::SinCosf(m_fMoonTheta, sin_theta, cos_theta);
    Effects::SinCosf(m_fMoonPhi, sin_phi, cos_phi);
    m_moonPos.x = fXOffset + cos_theta * (SUN_MOON_DISTANCE * sin_phi);
    m_moonPos.y = fYOffset + sin_theta * (SUN_MOON_DISTANCE * sin_phi);
    m_moonPos.z = SUN_MOON_MAX_HEIGHT * cos_phi;
    if (m_pCurrentLevelData)
    {
        m_moonPos.z += m_pCurrentLevelData->sunMoonZOffset;
    }
    m_moonPos += m_sunMoonAdditionalOffset;
    m_moonlightDir = -1.0f * m_moonPos;
    m_moonlightDir.Normalize();
    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (pLevel)
    {
        pLevel->m_lightGrid.SetOutdated(true);
    }
}

void WeatherManager::CalculateSunData(short nCurrentYear, short nCurrentMonth, short nCurrentDay)
{
    const Level::MonthData* pNextMonthData = &m_pWorldData->monthData[(
        short)((m_nCurrentMonth + 1 < 0) ? GameTime::MonthsInAYear - GameTime::EpochMonth :
               (m_nCurrentMonth + 1 > GameTime::MonthsInAYear - GameTime::EpochMonth) ? 0 :
                                                                                        m_nCurrentMonth + 1)];
    float dt = (float)(GameTime::DaysInAMonth - m_nCurrentDay) / (float)GameTime::DaysInAMonth;
    float invdt = 1.0f - dt;
    m_fSunriseAdd = m_pMonthData->sunRiseTimeAdd * dt + pNextMonthData->sunRiseTimeAdd * invdt;
    m_fSunsetAdd = m_pMonthData->sunSetTimeAdd * dt + pNextMonthData->sunSetTimeAdd * invdt;
    m_fSunDeclination = m_pMonthData->sunDeclinationMod * dt + pNextMonthData->sunDeclinationMod * invdt;
    const Level::LightingSequence* pLightingSequence = _globals.GetCurrentHouseLightingSequence();
    if (pLightingSequence)
    {
        float fSunriseTime = m_fSunriseAdd + pLightingSequence->entries[pLightingSequence->sunriseIndex].timeInHours;
        float fSunsetTime = m_fSunsetAdd + pLightingSequence->entries[pLightingSequence->sunsetIndex].timeInHours;
        int nSunriseSeconds = fSunriseTime * GameTime::SecondsInAnHour;
        m_sunriseTime.SetTime(nCurrentYear, nCurrentMonth, nCurrentDay, GameTime::EpochHour, GameTime::EpochMinute,
                              GameTime::EpochSecond);
        m_sunsetTime = m_sunriseTime;
        m_sunriseTime += nSunriseSeconds;
        int nSunsetSeconds = fSunsetTime * GameTime::SecondsInAnHour;
        m_sunsetTime += nSunsetSeconds;
        ERLevel* pLevel = _pEngine->GetCurrentLevel();
        if (pLevel)
        {
            pLevel->SetSunTimes(m_fSunriseAdd, m_fSunsetAdd);
        }
    }
}

void WeatherManager::CalculateMoonData(short nCurrentYear, short nCurrentMonth, short nCurrentDay)
{
    if (!m_pMoonPhaseDayData)
    {
        m_nextMoonPhaseUpdateTime = m_nCurrentTime + SECONDS_BETWEEN_MOON_PHASE_UPDATE;
        m_pMoonPhaseDayData = m_pDayData;
        m_moonPhase = m_pMoonPhaseDayData->moonPhase;
    }
    float fMoonriseTime = m_pMoonPhaseDayData->moonRiseTime + m_fSunsetAdd;
    int nMoonriseSeconds = fMoonriseTime * GameTime::SecondsInAnHour;
    m_moonriseTime.SetTime(nCurrentYear, nCurrentMonth, nCurrentDay, GameTime::EpochHour, GameTime::EpochMinute,
                           GameTime::EpochSecond);
    m_moonriseTime += nMoonriseSeconds;
    m_moonsetTime = m_moonriseTime;
    m_moonsetTime += GameTime::SecondsInAnHour * 12;
    m_fMoonDeclination = m_pMoonPhaseDayData->moonDeclinationMod;
}
