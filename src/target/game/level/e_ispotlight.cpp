#include "target/game/level/e_ispotlight.h"
#include "common/base/core/e_typeinfo.h"
#include "common/base/e_standard_macros.h"
#include <float.h>

E_IMPLEMENT_TYPE(EISpotLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EISpotLight)

EISpotLight::EISpotLight()
{
    m_vDir.Set(0.0f, 0.0f, -1.0f);
    m_vPos = EVec3(0.0f);
    m_falloffStartDistance = 10.0f;
    m_falloffEndDistance = 20.0f;
    m_falloffStartAngle = ANGLE_DTOR(30.0f);
    m_falloffEndAngle = ANGLE_DTOR(45.0f);
    m_distanceFalloffEnabled = true;
    Setup();
}

void EISpotLight::Write(EStream& s)
{
    EILight::Write(s);
    s << m_vDir << m_vPos << m_falloffStartDistance << m_falloffEndDistance << m_falloffStartAngle << m_falloffEndAngle
      << m_distanceFalloffEnabled;
}

void EISpotLight::Read(EStream& s)
{
    EILight::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_vDir >> m_vPos >> m_falloffStartDistance >> m_falloffEndDistance >> m_falloffStartAngle >>
                m_falloffEndAngle >> m_distanceFalloffEnabled;
            break;
    }
}

void EISpotLight::Setup()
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

    float ninety = ANGLE_DTOR(90.0f);
    for (int d = 0; d < 3; d++)
    {
        EVec3 vAxis(0.0f);
        vAxis[d] = 1.0f;
        float dot = vAxis * m_vDir;
        float angle = acosf(dot);
        if (angle >= 0.5f * m_falloffEndAngle + ninety)
        {
            b.vMax[d] = m_vPos[d];
            continue;
        }

        vAxis[d] = -1.0f;
        float ndot = vAxis * m_vDir;
        float nangle = acosf(ndot);
        if (nangle >= 0.5f * m_falloffEndAngle + ninety)
        {
            b.vMin[d] = m_vPos[d];
        }
    }

    SetBounds(b);
    m_cosFalloffStartAngle = cosf(0.5f * m_falloffStartAngle);
    m_cosFalloffEndAngle = cosf(0.5f * m_falloffEndAngle);
}
