#include "target/game/level/e_ilight.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(EILight, 0);

E_IMPLEMENT_TYPE_STREAMING(EILight)

bool EILight::m_haveLightsChanged = false;

EILight::EILight()
{
    m_on = true;
    m_shadows = true;
    m_sourceCastsShadows = false;
    m_intensity = 1.0f;
    m_vColor = EVec3(1.0f);
    m_pSource = NULL;
    m_intensityColorScale[0] = 1.0f;
    m_intensityColorScale[1] = 1.0f;
    m_intensityColorScale[2] = 1.0f;
    m_useIntensityScale = true;
    m_instanceFlags |= E_INSTANCE_LIGHT;
}

void EILight::Write(EStream& s)
{
    EInstance::Write(s);
    s << m_on << m_shadows << m_sourceCastsShadows << m_intensity << m_vColor << m_pSource;
}

void EILight::Read(EStream& s)
{
    EInstance::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_on >> m_shadows >> m_sourceCastsShadows >> m_intensity >> m_vColor >> m_pSource;
            break;
    }
}

void EILight::Init()
{
    EInstance::Init();
    Setup();
}

EVec3 EILight::CalcScaledColor()
{
    if (!IsEnabled())
    {
        return EVec3(0.0f);
    }

    EVec3 vColor = m_intensity * m_vColor;
    EVec3 vScale = m_useIntensityScale ? m_intensityColorScale : EVec3(1.0f);
    vColor = vColor.Mult(vScale);
    return vColor;
}
