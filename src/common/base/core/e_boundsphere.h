#ifndef COMMON_BASE_CORE_E_BOUNDSPHERE_H
#define COMMON_BASE_CORE_E_BOUNDSPHERE_H

#include "common/base/core/e_vec3.h"

class EMat4;
class EVec3;

class EBoundSphere
{
public:
    EBoundSphere() {}
    EBoundSphere(const EBoundSphere& bs)
    {
        vCenter = bs.vCenter;
        radius = bs.radius;
    }
    EBoundSphere(float radiusInit)
    {
        vCenter = EVec3(0.0f);
        radius = radiusInit;
    }

    EBoundSphere(const EVec3& vCenterInit, float radiusInit)
    {
        vCenter = vCenterInit;
        radius = radiusInit;
    }

    EBoundSphere& operator=(const EBoundSphere& bs)
    {
        vCenter = bs.vCenter;
        radius = bs.radius;
        return *this;
    }

    EBoundSphere& operator=(float radiusInit)
    {
        vCenter = EVec3(0.0f);
        radius = radiusInit;
        return *this;
    }

    EBoundSphere& operator=(const EVec3& v)
    {
        vCenter = v;
        radius = 0.0f;
        return *this;
    }

    EBoundSphere& Combine(const EBoundSphere& bs1, const EBoundSphere& bs2);
    void Set(float x, float y, float z);
    void Transform(const EMat4& m);
    void Compute(const EVec3* pPoints, int n);

    EVec3 vCenter;
    float radius;
};

#endif
