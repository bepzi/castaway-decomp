#include "target/game/level/e_rleveltuning.h"
#include "common/base/e_standard_macros.h"

LevelLightingTuning::LevelLightingTuning()
    : m_dirtyCornerScaler(0.5f)
    , m_sunPitchYawOffset(0.0f)
    , m_sunColor(1.0f)
    , m_moonPitchYawOffset(0.0f)
    , m_moonColor(1.0f)
    , m_skySunColor(1.0f)
    , m_skyAmbientColor(1.0f)
    , m_fMaxSkylightGloomIntensity(0.3f)
    , m_outsideAmbientColor(1.0f)
    , m_fMaxOutsideGloomIntensity(0.5f)
    , m_shadowIntensity(0.5f)
    , m_roomAmbientColor(1.0f)
    , m_roomDiffuseRange(0.2f)
    , m_roomDimmer(0.0f)
    , m_isOverrideEnabled(false)
    , m_bOverrideSunMoonPositions(false)
    , m_bApplyCurrentWeatherEffects(true)
    , m_alwaysUpdateFloorLighting(false)
{
}

SimLightingTuning::SimLightingTuning()
{
    m_simBrightness = 1.0f;
    m_simContrast = 1.0f;
    m_simEdgeLightIntensity = 0.8f;
    m_simAmbientMinimum = 0.2f;
}

LevelLightingTuning g_levelLightingTuning;
SimLightingTuning g_simLightingTuning;
static EMat4 g_DefaultFacingMat;

float* GetLevelUnitVec()
{
    static float UnitVec[4];
    UnitVec[0] = 0.75f;
    UnitVec[1] = PI;
    return UnitVec;
}
