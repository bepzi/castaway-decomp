#include "target/game/level/e_ipointamblight.h"
#include "common/base/core/e_typeinfo.h"
#include <float.h>

E_IMPLEMENT_TYPE(EIPointAmbLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EIPointAmbLight)

EIPointAmbLight::EIPointAmbLight()
{
    m_vPos = EVec3(0.0f);
    m_falloffStartDistance = 10.0f;
    m_falloffEndDistance = 20.0f;
    m_distanceFalloffEnabled = true;
    Setup();
}

void EIPointAmbLight::Write(EStream& s)
{
    EILight::Write(s);
    s << m_vPos << m_falloffStartDistance << m_falloffEndDistance << m_distanceFalloffEnabled;
}

void EIPointAmbLight::Read(EStream& s)
{
    EILight::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_vPos >> m_falloffStartDistance >> m_falloffEndDistance >> m_distanceFalloffEnabled;
            break;
    }
}

void EIPointAmbLight::Setup()
{
    EBound3 b;
    if (m_distanceFalloffEnabled)
    {
        b.Compute(m_vPos, m_falloffEndDistance);
    }
    else
    {
        b.vMin = EVec3(-FLT_MAX);
        b.vMax = EVec3(FLT_MAX);
    }
    SetBounds(b);
}
