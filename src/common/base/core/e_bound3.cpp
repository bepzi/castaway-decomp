#include "common/base/core/e_mat4.h"
#include <EABase/eabase.h>
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_boundsphere.h"

void EBound3::GetCorners(EVec3* pCorners) const
{
    for (int i = 0; i < kNumCorners; i++)
    {
        pCorners[i].Set((i & 1) ? vMax.x : vMin.x, (i & 2) ? vMax.y : vMin.y, (i & 4) ? vMax.z : vMin.z);
    }
}

void EBound3::Inflate(float f)
{
    for (int i = 0; i < 3; i++)
    {
        vMin[i] -= f;
        vMax[i] += f;
    }
}

void EBound3::Add(EVec3* pPoints, int n)
{
    for (int i = 0; i < n; i++)
    {
        *this += pPoints[i];
    }
}

void EBound3::Add(EVec3* pPoints, int n, const EMat4& m)
{
    for (int i = 0; i < n; i++)
    {
        *this += pPoints[i] * m;
    }
}

bool EBound3::Intersect(const EVec3& vStart, const EVec3& vEnd) const
{
    float tMin = 0.0f;
    float tMax = 1.0f;
    EVec3 vDir = vEnd - vStart;
    for (int i = 0; i < 3; i++)
    {
        if (vDir[i] == 0.0f)
        {
            if (vStart[i] < vMin[i] || vStart[i] > vMax[i])
            {
                return false;
            }
        }
        else
        {
            float invDir = 1.0f / vDir[i];
            float tNear = (vMin[i] - vStart[i]) * invDir;
            float tFar = (vMax[i] - vStart[i]) * invDir;
            if (tNear > tFar)
            {
                float tSwap = tNear;
                tNear = tFar;
                tFar = tSwap;
            }
            tMin = tNear > tMin ? tNear : tMin;
            tMax = tFar < tMax ? tFar : tMax;
            if (tMin > tMax)
            {
                return false;
            }
        }
    }
    return true;
}

bool EBound3::Intersect(const EVec3& vStart, const EVec3& vEnd, EVec3& vHit) const
{
    float tMin = 0.0f;
    float tMax = 1.0f;
    EVec3 vDir = vEnd - vStart;
    for (int i = 0; i < 3; i++)
    {
        if (vDir[i] == 0.0f)
        {
            if (vStart[i] < vMin[i] || vStart[i] > vMax[i])
            {
                return false;
            }
        }
        else
        {
            float invDir = 1.0f / vDir[i];
            float tNear = (vMin[i] - vStart[i]) * invDir;
            float tFar = (vMax[i] - vStart[i]) * invDir;
            if (tNear > tFar)
            {
                float tSwap = tNear;
                tNear = tFar;
                tFar = tSwap;
            }
            tMin = tNear > tMin ? tNear : tMin;
            tMax = tFar < tMax ? tFar : tMax;
            if (tMin > tMax)
            {
                return false;
            }
        }
    }
    vHit = vStart + tMin * vDir;
    return true;
}

EVec3 EBound3::Average(const EVec3* pPoints, int n) const
{
    EVec3 vSum(pPoints[0]);
    for (int i = 1; i < n; i++)
    {
        vSum += pPoints[i];
    }
    return vSum * (1.0f / (float)n);
}

void EBound3::Compute(const EBound3& b, const EMat4& m)
{
    EA_ALIGNED(EVec3, vPoints[kNumCorners], 4);
    b.GetCorners(vPoints);

    *this = vPoints[0] * m;

    Add(&vPoints[1], kNumCorners - 1, m);
}

void EBound3::CalcBoundSphere(EBoundSphere& bsOut)
{
    bsOut.vCenter = Center();
    bsOut.radius = (bsOut.vCenter - vMax).Mag();
}

void EBound3::Compute(const EVec3& v, float r)
{
    vMin.Set(v[0] - r, v[1] - r, v[2] - r);
    vMax.Set(v[0] + r, v[1] + r, v[2] + r);
}

void EBound3::Compute(const EBoundSphere& s)
{
    vMin.Set(s.vCenter[0] - s.radius, s.vCenter[1] - s.radius, s.vCenter[2] - s.radius);
    vMax.Set(s.vCenter[0] + s.radius, s.vCenter[1] + s.radius, s.vCenter[2] + s.radius);
}

void EBound3::CalcBoundSphere(EBoundSphere& bsOut, const EMat4& m) const
{
    EBound3 b;
    b.Compute(*this, m);
    b.CalcBoundSphere(bsOut);
}
