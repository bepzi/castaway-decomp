#include "target/game/level/e_rleveltuning.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/qdata/levellightingdata.h"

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

void LevelLightingTuning::CopyLighting(const Level::LightingEntry& lighting)
{
    m_sunPitchYawOffset.x = lighting.sunPitch;
    m_sunPitchYawOffset.y = lighting.sunYaw;
    m_sunColor = *lighting.sunColor;
    m_sunColor.w = lighting.sunIntensity;
    m_moonPitchYawOffset.x = lighting.moonPitch;
    m_moonPitchYawOffset.y = lighting.moonYaw;
    m_moonColor = *lighting.moonColor;
    m_moonColor.w = lighting.moonIntensity;
    m_skySunColor = *lighting.skyLight.sunColor;
    m_skySunColor.w = lighting.skyLight.sunIntensity;
    m_skyAmbientColor = *lighting.skyLight.ambientColor;
    m_skyAmbientColor.w = lighting.skyLight.ambientIntensity;
    m_outsideAmbientColor = *lighting.outsideAmbientColor;
    m_outsideAmbientColor.w = lighting.outsideAmbientIntensity;
    m_shadowIntensity = lighting.outsideShadowAlpha;
    m_roomAmbientColor = *lighting.insideAmbientColor;
    m_roomAmbientColor.w = lighting.insideAmbientIntensity;
    m_roomDimmer = lighting.pointLightDimmer;
}

void LevelLightingTuning::OverrideLighting(Level::LightingEntry& lighting)
{
    if (m_isOverrideEnabled)
    {
        lighting.sunPitch = m_sunPitchYawOffset.x;
        lighting.sunYaw = m_sunPitchYawOffset.y;
        lighting.sunColor->Set(m_sunColor.x, m_sunColor.y, m_sunColor.z);
        lighting.sunIntensity = m_sunColor.w;
        lighting.moonPitch = m_moonPitchYawOffset.x;
        lighting.moonYaw = m_moonPitchYawOffset.y;
        lighting.moonColor->Set(m_moonColor.x, m_moonColor.y, m_moonColor.z);
        lighting.moonIntensity = m_moonColor.w;
        lighting.skyLight.sunColor->Set(m_skySunColor.x, m_skySunColor.y, m_skySunColor.z);
        lighting.skyLight.sunIntensity = m_skySunColor.w;
        lighting.skyLight.ambientColor->Set(m_skyAmbientColor.x, m_skyAmbientColor.y, m_skyAmbientColor.z);
        lighting.skyLight.ambientIntensity = m_skyAmbientColor.w;
        lighting.outsideAmbientColor->Set(m_outsideAmbientColor.x, m_outsideAmbientColor.y, m_outsideAmbientColor.z);
        lighting.outsideAmbientIntensity = m_outsideAmbientColor.w;
        lighting.outsideShadowAlpha = m_shadowIntensity;
        lighting.insideAmbientColor->Set(m_roomAmbientColor.x, m_roomAmbientColor.y, m_roomAmbientColor.z);
        lighting.insideAmbientIntensity = m_roomAmbientColor.w;
        lighting.pointLightDimmer = m_roomDimmer;
    }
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
