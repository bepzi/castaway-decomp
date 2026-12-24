#include "target/game/level/e_iportalpointlight.h"
#include "target/game/simulator/core/rooms.h"
#include <float.h>

static float c_outerLarge[2] = { 12.0f, 24.0f };
static float c_outerRegular[2] = { 7.0f, 14.0f };
static float c_outerSmall[2] = { 6.0f, 8.0f };
static float c_intensityLarge[2] = { 0.28f, 0.4f };
static float c_intensityRegular[2] = { 0.24f, 0.4f };
static float c_intensitySmall[2] = { 0.22f, 0.4f };
float _portalOffset = 0.8f;
float _portalIntensity = 0.16f;
E_IMPLEMENT_TYPE(EIPortalPointLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EIPortalPointLight)

float EIPortalPointLight::GetLumina() const
{
    float innerRadius = 0.25f * m_falloffEndDistance;
    return GetIntensity() * innerRadius * innerRadius;
}

EIPortalPointLight::EIPortalPointLight()
{
    m_pPortalObject = NULL;
    m_instanceFlags |= E_INSTANCE_LIGHT;
    EVec3 vPos(0.0f);
    SetPosition(vPos);
    m_falloffStartDistance = 0.0f;
    m_falloffEndDistance = c_outerRegular[0];
    m_distanceFalloffEnabled = true;
    SetIntensity(c_intensityRegular[0]);
    m_isFlip = false;
    Enable(true);
    Setup();
}

void EIPortalPointLight::SetPortal(EInstance* p, bool flip)
{
    m_pPortalObject = p;
    m_isFlip = flip;
    Update();
}

void EIPortalPointLight::Write(EStream& s)
{
    EILight::Write(s);
    EVec3 vPos;
    GetPosition(vPos);
    s << vPos << m_falloffStartDistance << m_falloffEndDistance << m_distanceFalloffEnabled;
}

void EIPortalPointLight::Read(EStream& s)
{
    EILight::Read(s);
    EVec3 vPos;
    switch (GetReadVersion())
    {
        case 0:
            s >> vPos >> m_falloffStartDistance >> m_falloffEndDistance >> m_distanceFalloffEnabled;
            break;
    }

    SetPosition(vPos);
}

void EIPortalPointLight::LightingParameters(EVec3& vDirectionOut, float& r, EVec3& vPos, EVec3& vLightColorOut)
{
    short objLoc;
    short objLocOtherSide;
    short objLightLoc;
    short objLightLocOtherSide;

    r = m_falloffEndDistance / 4.0f;
    GetPosition(vPos);
    vDirectionOut = EVec3(0.0f);

    GetLocationId(objLoc, objLightLoc);
    GetOtherSide(objLocOtherSide, objLightLocOtherSide);
    if (objLightLoc != objLightLocOtherSide)
    {
        vLightColorOut = GetColor() * GetIntensity();
    }
    else
    {
        vLightColorOut = EVec3(0.0f);
    }
}

void EIPortalPointLight::Setup()
{
    EBound3 b;
    if (m_distanceFalloffEnabled)
    {
        EVec3 vPos;
        GetPosition(vPos);
        b.Compute(vPos, m_falloffEndDistance);
    }
    else
    {
        b.vMin = EVec3(-FLT_MAX);
        b.vMax = EVec3(FLT_MAX);
    }

    SetBounds(b);
}

void EIPortalPointLight::Update()
{
    short thisLocation;
    short thisLightLoc;

    if (m_isFlip)
    {
        RegisterThisSideFn(m_pPortalObject->GetOtherSideData(), m_pPortalObject->GetOtherSideFn());
        RegisterOtherSideFn(m_pPortalObject->GetThisSideData(), m_pPortalObject->GetThisSideFn());
    }
    else
    {
        RegisterThisSideFn(m_pPortalObject->GetThisSideData(), m_pPortalObject->GetThisSideFn());
        RegisterOtherSideFn(m_pPortalObject->GetOtherSideData(), m_pPortalObject->GetOtherSideFn());
    }

    EMat4 portalMatrix;
    m_pPortalObject->GetOrient(portalMatrix);
    EVec3 vLocalPos(0.0f, _portalOffset, 0.0f);
    if (m_isFlip)
    {
        vLocalPos.y = -vLocalPos.y;
    }
    EVec3 vNewPos = portalMatrix * vLocalPos;

    GetLocationId(thisLocation, thisLightLoc);
    int ix;
    if (thisLightLoc != Room::kOutsideRoomID)
    {
        ix = 1;
    }
    else
    {
        ix = 0;
    }

    switch (m_pPortalObject->GetPortalType())
    {
        case ePortalStandardWindow:
            vNewPos.z = 2.0f;
            m_falloffEndDistance = c_outerRegular[ix];
            SetIntensity(c_intensityRegular[ix]);
            break;
        case ePortalSmallHigh:
            vNewPos.z = 2.5f;
            m_falloffEndDistance = c_outerSmall[ix];
            SetIntensity(c_intensitySmall[ix]);
            break;
        case ePortalFullLength:
            vNewPos.z = 1.0f;
            m_falloffEndDistance = c_outerLarge[ix];
            SetIntensity(c_intensityLarge[ix]);
            break;
    }

    SetPosition(vNewPos);
}

bool EIPortalPointLight::IsEnabled()
{
    short objLoc;
    short objLightLoc;
    short objLocOtherSide;
    short objLightLocOtherSide;
    GetLocationId(objLoc, objLightLoc);
    GetOtherSide(objLocOtherSide, objLightLocOtherSide);

    bool r = false;
    if (objLightLocOtherSide != objLightLoc && EILight::IsEnabled())
    {
        r = true;
    }
    return r;
}
