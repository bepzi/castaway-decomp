#include "target/game/level/e_ilight.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_typeinfo.h"
#include "target/game/level/e_iportalpointlight.h"

E_IMPLEMENT_TYPE(EILight, 0);
bool EILight::m_haveLightsChanged;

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
