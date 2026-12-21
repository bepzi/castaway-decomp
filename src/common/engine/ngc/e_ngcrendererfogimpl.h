#ifndef COMMON_ENGINE_NGC_E_NGCRENDERERFOGIMPL_H
#define COMMON_ENGINE_NGC_E_NGCRENDERERFOGIMPL_H

#include <revolution/GX/GXTypes.h>

class NGCRendererFogImpl
{
public:
    NGCRendererFogImpl();
    void ForceDisable(bool forceDisabled);
    void SetProjNearFarValues(float nearPlane, float farPlane);
    void SetFogValues(float density, const _GXColor& color);
    void UpdateFogValues();

private:
    bool m_forceDisabled;
    float m_intensity;
    float m_projNearPlane;
    float m_projFarPlane;
    _GXFogType m_type;
    float m_startZ;
    float m_endZ;
    _GXColor m_color;
    float m_startZAtZero;
    float m_endZAtZero;
    float m_startZAtOne;
    float m_endZAtOne;
};

#endif
