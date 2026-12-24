#include "target/game/level/e_iamblight.h"
#include "target/game/level/e_ilight.h"
#include "common/base/core/e_bound3.h"
#include <float.h>

E_IMPLEMENT_TYPE(EIAmbLight, 0);

E_IMPLEMENT_TYPE_STREAMING(EIAmbLight)

void EIAmbLight::CalcLightOnPoint(const EVec3&, EVec3& vColorOut)
{
    vColorOut = EVec3(0.0f);
    if (IsEnabled())
    {
        vColorOut = GetColor() * GetIntensity();
    }
}

void EIAmbLight::LightingParameters(EVec3& vDirectionOut, float& radiusOut, EVec3& vLightPosOut, EVec3& vLightColorOut)
{
    vDirectionOut = EVec3(0.0f);
    radiusOut = 0.0f;
    vLightPosOut = EVec3(0.0f);
    vLightColorOut = GetColor() * GetIntensity();
}

void EIAmbLight::Setup()
{
    EBound3 b;
    b.vMin = EVec3(-FLT_MAX);
    b.vMax = EVec3(FLT_MAX);
    SetBounds(b);
}
