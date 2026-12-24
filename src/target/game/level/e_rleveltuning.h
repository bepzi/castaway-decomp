#ifndef TARGET_GAME_LEVEL_E_RLEVELTUNING_H
#define TARGET_GAME_LEVEL_E_RLEVELTUNING_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"

namespace Level
{
    struct LightingEntry;
}

class LevelLightingTuning
{
public:
    virtual ~LevelLightingTuning() {}
    template <class T>
    void ProcessOverride(T& a, T& b)
    {
        if (m_isOverrideEnabled)
        {
            a = b;
        }
        else
        {
            b = a;
        }
    }
    void ProcessSunYawOffsetOverride(float& f) { ProcessOverride<float>(f, m_sunPitchYawOffset.z); }
    void ProcessMoonYawOffsetOverride(float& f) { ProcessOverride<float>(f, m_moonPitchYawOffset.z); }
    void ProcessOutsideMaxGloomIntensity(float& f) { ProcessOverride<float>(f, m_fMaxOutsideGloomIntensity); }
    void ProcessSkylightMaxGloomIntensity(float& f) { ProcessOverride<float>(f, m_fMaxSkylightGloomIntensity); }
    void CopyLighting(const Level::LightingEntry& lighting);
    void OverrideLighting(Level::LightingEntry& lighting);
    LevelLightingTuning();

    friend class EHouse;
    friend class ELightGrid;

    float m_dirtyCornerScaler;

private:
    EVec3 m_sunPitchYawOffset;
    EVec4 m_sunColor;
    EVec3 m_moonPitchYawOffset;
    EVec4 m_moonColor;
    EVec4 m_skySunColor;
    EVec4 m_skyAmbientColor;
    float m_fMaxSkylightGloomIntensity;
    EVec4 m_outsideAmbientColor;
    float m_fMaxOutsideGloomIntensity;
    float m_shadowIntensity;
    EVec4 m_roomAmbientColor;
    float m_roomDiffuseRange;
    float m_roomDimmer;
    bool m_isOverrideEnabled;
    bool m_bOverrideSunMoonPositions;
    bool m_bApplyCurrentWeatherEffects;
    bool m_alwaysUpdateFloorLighting;
};

class SimLightingTuning
{
public:
    SimLightingTuning();

    friend class ESim;
    friend class CasScene;

private:
    float m_simBrightness;
    float m_simContrast;
    float m_simEdgeLightIntensity;
    float m_simAmbientMinimum;
};

#endif
