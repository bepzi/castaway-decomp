#include "common/base/core/e_boundsphere.h"

EBoundSphere& EBoundSphere::Combine(const EBoundSphere& bs1, const EBoundSphere& bs2)
{
    EVec3 vDir = bs2.vCenter - bs1.vCenter;
    float magDir = vDir.Mag();
    if (magDir)
    {
        EVec3 vUnitDir = vDir / magDir;
        EVec3 vExtent1 = bs1.vCenter - bs1.radius * vUnitDir;
        EVec3 vExtent2 = bs2.vCenter + bs2.radius * vUnitDir;

        vCenter = 0.5f * (vExtent1 + vExtent2);
        radius = (vExtent1 - vCenter).Mag();
        if (radius < bs1.radius)
        {
            vCenter = bs1.vCenter;
            radius = bs1.radius;
        }
        else if (radius < bs2.radius)
        {
            vCenter = bs2.vCenter;
            radius = bs2.radius;
        }
    }
    else
    {
        vCenter = bs1.vCenter;
        radius = bs1.radius > bs2.radius ? bs1.radius : bs2.radius;
    }

    return *this;
}
