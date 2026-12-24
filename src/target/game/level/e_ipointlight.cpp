#include "target/game/level/e_ipointlight.h"
#include "common/base/core/e_typeinfo.h"
#include <float.h>

E_IMPLEMENT_TYPE(EIPointLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EIPointLight)

EIPointLight::EIPointLight()
{
    m_vPos = EVec3(0.0f);
    m_xLoc = m_yLoc = 0;
    m_roomId = -1;
    m_falloffStartDistance = 10.0f;
    m_falloffEndDistance = 20.0f;
    m_distanceFalloffEnabled = true;
    Setup();
}

void EIPointLight::Write(EStream& s)
{
    EILight::Write(s);
    s << m_vPos << m_falloffStartDistance << m_falloffEndDistance << m_distanceFalloffEnabled;
}

void EIPointLight::Read(EStream& s)
{
    EILight::Read(s);
    switch (GetReadVersion())
    {
        case 0:
            s >> m_vPos >> m_falloffStartDistance >> m_falloffEndDistance >> m_distanceFalloffEnabled;
            break;
    }
}

void EIPointLight::CalcFullIntensityLightOnPoint(const EVec3& vPoint, float& intensity)
{
    EVec3 vDelta = vPoint - m_vPos;
    vDelta.z = 0.0f;
    float distance = vDelta.Mag();

    intensity = GetIntensity();
    if (intensity == 0.0f)
    {
        intensity = 0.5f;
    }

    if (distance == 0.0f)
    {
        return;
    }

    float distanceFactor = 1.0f;
    if (m_distanceFalloffEnabled)
    {
        distanceFactor = m_falloffEndDistance / (4.0f * distance);
        distanceFactor *= distanceFactor;
    }

    intensity = distanceFactor * intensity;
    if (intensity > 1.0f)
    {
        intensity = 1.0f;
    }
}

void EIPointLight::LightingParameters(EVec3& vDirectionOut,
                                      float& radiusOut,
                                      EVec3& vLightPosOut,
                                      EVec3& vLightColorOut)
{
    radiusOut = m_falloffEndDistance / 4.0f;
    GetPosition(vLightPosOut);
    vLightColorOut = GetIntensity() * GetColor();

    EVec3 is = GetIntensityScale();
    if (!(is.x == 0.0f && is.y == 0.0f && is.z == 0.0f) && !(is.x == 1.0f && is.y == 1.0f && is.z == 1.0f))
    {
        vLightColorOut = vLightColorOut.Mult(is);
    }

    vDirectionOut = EVec3(0.0f);
}

void EIPointLight::SetPosition(const EVec3& vPos)
{
    m_vPos = vPos;
    signed short loc;
    signed short lightLoc;
    GetLocationId(loc, lightLoc);

    int x = vPos.x;
    int y = vPos.y;
    if (x != m_xLoc || y != m_yLoc || m_roomId != lightLoc)
    {
        m_xLoc = x;
        m_yLoc = y;
        m_roomId = lightLoc;
        m_haveLightsChanged = true;
    }
}

void EIPointLight::Setup()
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
