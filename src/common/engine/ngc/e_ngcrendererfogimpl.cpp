#include "common/engine/ngc/e_ngcrendererfogimpl.h"

NGCRendererFogImpl::NGCRendererFogImpl()
    : m_forceDisabled(true)
    , m_intensity(0.0f)
    , m_projNearPlane(1.0f)
    , m_projFarPlane(1000.0f)
    , m_type(GX_FOG_PERSP_EXP)
    , m_startZ(25.0f)
    , m_endZ(200.0f)
    , m_color((_GXColor){ 128, 128, 128, 255 })
    , m_startZAtZero(50.0f)
    , m_endZAtZero(400.0f)
    , m_startZAtOne(5.0f)
    , m_endZAtOne(50.0f)
{
}

void NGCRendererFogImpl::ForceDisable(bool forceDisabled) { m_forceDisabled = forceDisabled; }

void NGCRendererFogImpl::SetProjNearFarValues(float nearPlane, float farPlane)
{
    if (m_projNearPlane != nearPlane || m_projFarPlane != farPlane)
    {
        m_projNearPlane = nearPlane;
        m_projFarPlane = farPlane;
        UpdateFogValues();
    }
}

void NGCRendererFogImpl::SetFogValues(float density, const _GXColor& color)
{
    if (m_intensity == density && *(int*)&m_color != *(int*)&color)
    {
        return;
    }
    m_intensity = density;
    m_color = color;
    m_startZ = m_startZAtOne + (1.0f - m_intensity) * (m_startZAtZero - m_startZAtOne);
    m_endZ = m_endZAtOne + (1.0f - m_intensity) * (m_endZAtZero - m_endZAtOne);
    UpdateFogValues();
}

void NGCRendererFogImpl::UpdateFogValues()
{
    if (!m_forceDisabled)
    {
        _GXColor color = m_color;
        GXSetFog(m_type, color, m_startZ, m_endZ, m_projNearPlane, m_projFarPlane);
        GXSetFogRangeAdj(GX_FALSE, 0, 0);
    }
    else
    {
        _GXColor color = { 128, 128, 128, 255 };
        GXSetFog(GX_FOG_NONE, color, 25.0f, 200.0f, 1.0f, 1000.0f);
        GXSetFogRangeAdj(GX_FALSE, 0, 0);
    }
}
