#include "target/game/level/e_idirlight.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/core/e_storage.h"
#include "common/base/core/e_bound3.h"
#include <float.h>

E_IMPLEMENT_TYPE(EIDirLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EIDirLight)

EIDirLight::EIDirLight() { m_vDir.Set(0.0f, 0.0f, -1.0f); }

void EIDirLight::Write(EStream& s)
{
    EILight::Write(s);
    s << m_vDir;
}

void EIDirLight::Read(EStream& s)
{
    EILight::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_vDir;
            break;
        default:
            break;
    }
}

void EIDirLight::LightingParameters(EVec3& vLightDirOut, float& radiusOut, EVec3& vLightPosOut, EVec3& vLightColorOut)
{
    vLightDirOut = m_vDir;
    vLightColorOut = GetColor() * GetIntensity();
    radiusOut = 0.0f;
    vLightPosOut = EVec3(0.0f);
}

void EIDirLight::Setup()
{
    EBound3 b;
    b.vMin = EVec3(-FLT_MAX);
    b.vMax = EVec3(FLT_MAX);
    SetBounds(b);
}
