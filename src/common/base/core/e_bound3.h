#ifndef COMMON_BASE_CORE_E_BOUND3_H
#define COMMON_BASE_CORE_E_BOUND3_H

#include "common/base/core/e_vec3.h"

class EBoundSphere;
class EMat4;
class EVec3;

class EBound3
{
public:
    static const int kNumCorners = 8;

public:
    EBound3() { vMin = vMax = EVec3(0.0f); }
    EBound3(const EVec3& vPoint) { vMin = vMax = vPoint; }

    EBound3(const EVec3& vMinBound, const EVec3& vMaxBound)
    {
        vMin = vMinBound;
        vMax = vMaxBound;
    }
    EBound3(const EBound3& bInit)
    {
        vMin = bInit.vMin;
        vMax = bInit.vMax;
    }
    EBound3(const EBoundSphere& sphere) { Compute(sphere); }

    EBound3& operator=(const EBound3& b)
    {
        vMin = b.vMin;
        vMax = b.vMax;
        return *this;
    }

    bool operator!=(const EBound3& b) const { return vMin != b.vMin || vMax != b.vMax; }
    EBound3& operator=(const EVec3& v)
    {
        vMin = vMax = v;
        return *this;
    }
    EBound3& operator+=(const EBound3& b)
    {
        for (int i = 0; i < 3; i++)
        {
            vMin[i] = (vMin[i] < b.vMin[i]) ? vMin[i] : b.vMin[i];
            vMax[i] = (vMax[i] > b.vMax[i]) ? vMax[i] : b.vMax[i];
        }
        return *this;
    }

    EBound3& operator+=(const EVec3& v)
    {
        for (int i = 0; i < 3; i++)
        {
            if (v[i] < vMin[i])
            {
                vMin[i] = v[i];
            }
            else if (v[i] > vMax[i])
            {
                vMax[i] = v[i];
            }
        }
        return *this;
    }
    EBound3& operator*=(float scaler)
    {
        vMin *= scaler;
        vMax *= scaler;
        return *this;
    }
    bool Overlap(const EBound3& b) const
    {
        return vMin[0] <= b.vMax[0] && vMax[0] >= b.vMin[0] && vMin[1] <= b.vMax[1] && vMax[1] >= b.vMin[1] &&
               vMin[2] <= b.vMax[2] && vMax[2] >= b.vMin[2];
    }

    void GetCorners(EVec3* pCorners) const;
    void Inflate(float f);
    void Add(EVec3* pPoints, int n);
    void Add(EVec3* pPoints, int n, const EMat4& m);
    bool Intersect(const EVec3& vStart, const EVec3& vEnd) const;
    bool Intersect(const EVec3& vStart, const EVec3& vEnd, EVec3& vHit) const;
    EVec3 Average(const EVec3* pPoints, int n) const;
    void Compute(const EBound3& b, const EMat4& m);
    void CalcBoundSphere(EBoundSphere& bsOut);
    void CalcBoundSphere(EBoundSphere& bsOut, const EMat4& m) const;
    void Compute(const EVec3& v, float r);
    void Compute(const EBoundSphere& s);
    bool Overlap2D(const EVec3& p) const
    {
        bool overlap = vMin[0] <= p[0] && vMax[0] >= p[0] && vMin[1] <= p[1] && vMax[1] >= p[1];
        return overlap;
    }

    bool IsWithin(const EBound3& b) const
    {
        return vMin[0] >= b.vMin[0] && vMax[0] <= b.vMax[0] && vMin[1] >= b.vMin[1] && vMax[1] <= b.vMax[1] &&
               vMin[2] >= b.vMin[2] && vMax[2] <= b.vMax[2];
    }

    EVec3 Center() const { return 0.5f * (vMin + vMax); }

    float Size(int axis) const { return (&vMax.x)[axis] - (&vMin.x)[axis]; }

    float Width() const { return vMax[0] - vMin[0]; }

    float Height() const { return vMax[1] - vMin[1]; }

    float Depth() const { return vMax[2] - vMin[2]; }

    EVec3 vMin;
    EVec3 vMax;
};

#endif
