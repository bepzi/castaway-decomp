#ifndef TARGET_GAME_SIMULATOR_QDATA_LEVELLIGHTINGDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_LEVELLIGHTINGDATA_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vector.h"
#include "common/base/core/bitflags.h"

enum MoonPhase
{
    MOON_PHASE_NEW = 0,
    MOON_PHASE_CRESCENT_WAXING = 1,
    MOON_PHASE_HALF_WAXING = 2,
    MOON_PHASE_GIBBOUS_WAXING = 3,
    MOON_PHASE_FULL = 4,
    MOON_PHASE_GIBBOUS_WANING = 5,
    MOON_PHASE_HALF_WANING = 6,
    MOON_PHASE_CRESCENT_WANING = 7
};

static const int NUM_MOON_PHASES = 8;

namespace Level
{
    enum LightingEntryFlag
    {
        kLightingEntryFlagDaytime = 0,
        kLightingEntryFlagSunriseRelative = 1,
        kLightingEntryFlagSunsetRelative = 2
    };

    struct LightingSkyLight
    {
        EVec3* sunColor;
        float sunIntensity;
        EVec3* ambientColor;
        float ambientIntensity;
    };

    struct LightingEntry
    {
        float timeInHours;
        EVec3* outsideAmbientColor;
        float outsideAmbientIntensity;
        float outsideShadowAlpha;
        EVec3* insideAmbientColor;
        float insideAmbientIntensity;
        float pointLightDimmer;
        float sunPitch;
        float sunYaw;
        EVec3* sunColor;
        float sunIntensity;
        float moonPitch;
        float moonYaw;
        EVec3* moonColor;
        float moonIntensity;
        LightingSkyLight skyLight;
        BitFlags<unsigned int> flags;
    };
} // namespace Level

namespace Level
{
    struct CreatedLightingEntry
    {
        CreatedLightingEntry()
        {
            lightingEntry.outsideAmbientColor = &outsideAmbientColor;
            lightingEntry.sunColor = &sunColor;
            lightingEntry.moonColor = &moonColor;
            lightingEntry.insideAmbientColor = &insideAmbientColor;
            lightingEntry.skyLight.sunColor = &skyLightSunColor;
            lightingEntry.skyLight.ambientColor = &skyLightAmbientColor;
        }

        Level::LightingEntry lightingEntry;
        EVec3 outsideAmbientColor;
        EVec3 sunColor;
        EVec3 insideAmbientColor;
        EVec3 skyLightSunColor;
        EVec3 skyLightAmbientColor;
        EVec3 moonColor;
    };
} // namespace Level

namespace Level
{
    struct LightingSequence
    {
        void GetIndices(float fTimeInHours, float fSunriseAdd, float fSunsetAdd, int& nPrev, int& nCur) const
        {
            int nEntriesCount = entries.size();
            int i;
            for (i = 0; i < nEntriesCount; i++)
            {
                float fEntryStartTime = entries[i].timeInHours;
                if (entries[i].flags[kLightingEntryFlagSunriseRelative])
                {
                    fEntryStartTime += fSunriseAdd;
                }
                else if (entries[i].flags[kLightingEntryFlagSunsetRelative])
                {
                    fEntryStartTime += fSunsetAdd;
                }

                if (fEntryStartTime > fTimeInHours)
                {
                    break;
                }
            }

            nPrev = (i - 1 + nEntriesCount) % nEntriesCount;
            nCur = i % nEntriesCount;
        }

        VECTOR<Level::LightingEntry> entries;
        int sunriseIndex;
        int sunsetIndex;
    };
} // namespace Level

namespace Level
{
    struct MonthData
    {
        float sunRiseTimeAdd;
        float sunSetTimeAdd;
        float sunDeclinationMod;
    };
} // namespace Level

namespace Level
{
    struct DayData
    {
        float moonRiseTime;
        float moonDeclinationMod;
        float moonLightIntensityMultiplier;
        int moonShaderState;
        MoonPhase moonPhase;
    };
} // namespace Level

namespace Level
{
    enum LevelFlag
    {
        kLevelFlagWindDisabled = 0,
        kLevelFlagPlantAnimationDisabled = 1,
        kLevelFlagTreeTrunkAnimationDisabled = 2,
        kLevelFlagTreeBranchAnimationDisabled = 3,
        kLevelFlagRainDisabled = 4,
        kLevelFlagLightningDisabled = 5,
        kLevelFlagGloomDisabled = 6,
        kLevelFlagUnknown7 = 7,
        kLevelFlagFogDisabled = 8,
        kLevelFlagWeatherDamageDisabled = 9,
        kLevelFlagEarthquakeDisabled = 10,
        kLevelFlagSunMoonDisabled = 11
    };

    struct LevelData
    {
        Level::LightingSequence* lighting;
        BitFlags<unsigned int> flags;
        int earthquakeCheckInterval;
        float earthquakeChance;
        VECTOR<float> weatherDamageMultiplier;
        float sunMoonZOffset;
        float levelFogIntensity;
        VECTOR<float> levelFogColor;
    };
} // namespace Level

namespace Level
{
    struct WorldData
    {
        VECTOR<Level::LevelData> levelData;
        VECTOR<float> earthquakeDamage;
        int earthquakeDamageTimeDelay;
        VECTOR<short> roofArmor;
        VECTOR<short> wallArmor;
        unsigned int rainModel;
        unsigned int rainCharacter;
        unsigned int sunModel;
        unsigned int sunCharacter;
        unsigned int sunAnimation;
        unsigned int moonModel;
        unsigned int moonCharacter;
        unsigned int moonAnimation;
        VECTOR<Level::MonthData> monthData;
        VECTOR<Level::DayData> dayData;
    };
} // namespace Level

#endif
