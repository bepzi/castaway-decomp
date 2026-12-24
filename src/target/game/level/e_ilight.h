#ifndef TARGET_GAME_LEVEL_E_ILIGHT_H
#define TARGET_GAME_LEVEL_E_ILIGHT_H

#include "target/game/level/e_iportalpointlight_enums.h"
#include "target/game/level/e_instance.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_typeinfo.h"
#include <new>

class EInstance;
class EFile;
class EStream;
class ETypeInfo;
class EVec3;

class EILight : public EInstance
{
public:
    E_DECLARE_INSTANCE_TYPE(EILight, EInstance)
    virtual void Read(EStream& s);
    virtual void Write(EStream& s);
    virtual void Init();
    virtual void LightingParameters(EVec3&, float&, EVec3&, EVec3&) {}
    virtual void CalcFullIntensityLightOnPoint(const EVec3&, float&) {}
    virtual void Setup() {}
    virtual LightType GetLightType() { return eNoLight; }
    void SetIntensityScale(const EVec3& s) { m_intensityColorScale = s; }
    void UseScaleIntensity(bool b) { m_useIntensityScale = b; }
    virtual void GetPosition(EVec3& vPos) { vPos = EVec3(0.0f); }
    EVec3 GetIntensityScale() { return m_intensityColorScale; }
    void SetIntensity(float intensity) { m_intensity = intensity; }
    float GetIntensity() const { return m_intensity; }
    void SetColor(const EVec3& c) { m_vColor = c; }
    const EVec3& GetColor() const { return m_vColor; }
    void Enable(bool on) { m_on = on; }
    virtual bool IsEnabled() { return m_on; }
    virtual float GetFalloffEnd() { return 0; }
    static void SetHaveLightsChanged(bool b) { m_haveLightsChanged = b; }
    static bool HaveLightsChanged() { return m_haveLightsChanged; }
    EILight();
    EVec3 CalcScaledColor();

    bool m_shadows;
    bool m_sourceCastsShadows;
    EInstance* m_pSource;

protected:
    static bool m_haveLightsChanged;

private:
    bool m_on;
    float m_intensity;
    EVec3 m_vColor;
    EVec3 m_intensityColorScale;
    bool m_useIntensityScale;
};

inline float CalcColorIntensity(const EVec3& c) { return 0.3f * c.x + 0.59f * c.y + 0.11f * c.z; }

EStream& operator<<(EStream& s, EILight* pD);
EStream& operator>>(EStream& s, EILight*& pD);
EFile& operator>>(EFile& s, EILight*& pD);

#endif
