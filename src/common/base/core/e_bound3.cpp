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

void EBound3::Add(EVec3* pPoints, int n)
{
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (pPoints[i][j] < vMin[j])
            {
                vMin[j] = pPoints[i][j];
            }
            else if (pPoints[i][j] > vMax[j])
            {
                vMax[j] = pPoints[i][j];
            }
        }
    }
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

static inline void AddTransformed(EBound3& b, const EVec3* pPoints, int n, const EMat4& m)
{
    for (int i = 0; i < n; i++)
    {
        b += pPoints[i] * m;
    }
}

void EBound3::Compute(const EBound3& b, const EMat4& m)
{
    EA_ALIGNED(EVec3, vPoints[kNumCorners], 4);
    b.GetCorners(vPoints);

    *this = vPoints[0] * m;

    AddTransformed(*this, &vPoints[1], kNumCorners - 1, m);
}

void EBound3::CalcBoundSphere(EBoundSphere& bsOut)
{
    bsOut.vCenter = Center();
    bsOut.radius = (bsOut.vCenter - vMax).Mag();
}

void EBound3::Compute(const EVec3& v, float r)
{
    vMin.Set(v[0] - r, v[1] - r, v[2] - r);
    vMax.Set(r + v[0], r + v[1], r + v[2]);
}

void EBound3::Compute(const EBoundSphere& s)
{
    vMin.Set(s.vCenter[0] - s.radius, s.vCenter[1] - s.radius, s.vCenter[2] - s.radius);
    vMax.Set(s.radius + s.vCenter[0], s.radius + s.vCenter[1], s.radius + s.vCenter[2]);
}
