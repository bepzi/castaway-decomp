#include "target/game/intersection.h"

int SolveQuadratic(float p_fA, float p_fB, float p_fC, float* p_pafQuadRoots)
{
    int a_nRoots = 0;
    float a_fBSqr_Minus_4AC = p_fB * p_fB - 4.0f * p_fA * p_fC;
    if (a_fBSqr_Minus_4AC < 0.0f)
    {
        return 0;
    }

    a_fBSqr_Minus_4AC = fastsqrtf(a_fBSqr_Minus_4AC);
    if (p_fB < 0.0f)
    {
        a_fBSqr_Minus_4AC = -a_fBSqr_Minus_4AC;
    }
    float a_fQ = -0.5f * (p_fB + a_fBSqr_Minus_4AC);

    if (p_fA)
    {
        p_pafQuadRoots[0] = a_fQ / p_fA;
        a_nRoots = 1;
    }

    if (a_fQ)
    {
        float r = p_fC / a_fQ;
        p_pafQuadRoots[1] = r;
        // POTENTIAL RETAIL BUG: unset if p_fA is 0
        if (p_pafQuadRoots[0] > r)
        {
            float temp = p_pafQuadRoots[0];
            p_pafQuadRoots[1] = temp;
            p_pafQuadRoots[0] = r;
        }
        a_nRoots++;
    }

    return a_nRoots;
}

bool GetCircleCircleIX(const EVec2& p_pvC0,
                       float p_fRad0,
                       const EVec2& p_pvV0,
                       const EVec2& p_pvC1,
                       float p_fRad1,
                       const EVec2& p_pvV1,
                       Intersection& p_roIX)
{
    EVec2 a_vCenterAB;
    EVec2 a_vVelAB;
    a_vCenterAB = p_pvC1 - p_pvC0;
    a_vVelAB = p_pvV1 - p_pvV0;

    float a_fA = a_vVelAB.MagSq();
    float a_fB = 2.0f * (a_vCenterAB * a_vVelAB);
    float a_fC = a_vCenterAB.MagSq() - Sqr(p_fRad1 + p_fRad0);
    float a_afQuadRoots[2];
    int a_nRoots = SolveQuadratic(a_fA, a_fB, a_fC, a_afQuadRoots);
    if (a_nRoots == 0)
    {
        return false;
    }

    if (a_afQuadRoots[0] < -kIntersectTolerance || a_afQuadRoots[0] > 1.0f + kIntersectTolerance)
    {
        return false;
    }

    a_afQuadRoots[0] = a_afQuadRoots[0] < 0.0f ? 0.0f : (a_afQuadRoots[0] > 1.0f ? 1.0f : a_afQuadRoots[0]);
    p_roIX.m_fT = a_afQuadRoots[0];

    a_vCenterAB = p_pvC0 + p_pvV0 * a_afQuadRoots[0];
    a_vVelAB = p_pvC1 + p_pvV1 * a_afQuadRoots[0];
    a_vCenterAB -= a_vVelAB;
    p_roIX.m_vNormal = a_vCenterAB;
    p_roIX.m_vNormal.Normalize();
    p_roIX.m_vPosition = p_pvC0 + p_roIX.m_vNormal * p_fRad0;

    return true;
}

bool GetCircleSegmentIX(const EVec2& p_pvC0,
                        float p_fRad0,
                        const EVec2& p_pvV0,
                        const EVec2& p_pvA,
                        const EVec2& p_pvB,
                        Intersection& p_roIX,
                        bool twoSided)
{
    EVec2 a_vClosestPt;
    EVec2 a_vAB;
    EVec2 a_vSegNormal;
    a_vAB = p_pvB - p_pvA;
    a_vSegNormal.Set(a_vAB.y, -a_vAB.x);
    float a_fOONormalMag = 1.0f / a_vSegNormal.Mag();
    a_vSegNormal *= a_fOONormalMag;

    float a_fVelWRTLine = p_pvV0 * a_vSegNormal;
    if (twoSided && a_fVelWRTLine > 0.0f)
    {
        a_vSegNormal = -a_vSegNormal;
        a_fVelWRTLine = -a_fVelWRTLine;
    }
    if (a_fVelWRTLine >= 0.0f)
    {
        return false;
    }

    a_vClosestPt = p_pvC0 + a_vSegNormal * -p_fRad0;
    EVec2 a_vClosestPtWRTA;
    a_vClosestPtWRTA = a_vClosestPt - p_pvA;
    float a_fT = (a_vClosestPtWRTA * a_vSegNormal) / -a_fVelWRTLine;
    if (a_fT < -kIntersectTolerance || a_fT > 1.0f + kIntersectTolerance)
    {
        return false;
    }

    a_fT = a_fT < 0.0f ? 0.0f : (a_fT > 1.0f ? 1.0f : a_fT);
    a_vClosestPt = a_vClosestPt + p_pvV0 * a_fT;
    a_vClosestPtWRTA = a_vClosestPt - p_pvA;
    float a_fSegmentT = a_fOONormalMag * (a_fOONormalMag * (a_vAB * a_vClosestPtWRTA));
    if (a_fSegmentT < -kIntersectTolerance || a_fSegmentT > 1.0f + kIntersectTolerance)
    {
        return false;
    }

    p_roIX.m_fT = a_fT;
    p_roIX.m_vNormal = a_vSegNormal;
    p_roIX.m_vPosition = a_vClosestPt;
    return true;
}

bool GetCirclePointIX(const EVec2& p_pvC0, float p_fRad0, const EVec2& p_pvV0, const EVec2& p_pvA, Intersection& p_roIX)
{
    EVec2 a_vVA(0.0f);
    return GetCircleCircleIX(p_pvC0, p_fRad0, p_pvV0, p_pvA, 0.0f, a_vVA, p_roIX);
}

bool GetCircleSegmentClosedIX(const EVec2& p_pvC0,
                              float p_fRad0,
                              const EVec2& p_pvV0,
                              const EVec2& p_pvA,
                              const EVec2& p_pvB,
                              Intersection& p_roIX,
                              bool twoSided)
{
    bool a_bIntersect = GetCircleSegmentIX(p_pvC0, p_fRad0, p_pvV0, p_pvA, p_pvB, p_roIX, twoSided);
    if (!a_bIntersect)
    {
        Intersection a_oIXA;
        Intersection a_oIXB;
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, p_pvA, a_oIXA))
        {
            a_bIntersect |= p_roIX.AssignIfCloser(a_oIXA);
        }
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, p_pvB, a_oIXB))
        {
            a_bIntersect |= p_roIX.AssignIfCloser(a_oIXB);
        }
    }

    return a_bIntersect;
}

bool GetCircleRectangleIX(const EVec2& p_pvC0,
                          float p_fRad0,
                          const EVec2& p_pvV0,
                          const EVec2& p_pvA,
                          const EVec2& p_pvB,
                          Intersection& p_roIX)
{
    EVec2 a_vUL(p_pvA[0], p_pvB[1]);
    EVec2 a_vLR(p_pvB[0], p_pvA[1]);

    bool a_bIntersect = false;
    Intersection a_oNextIntersect;
    if (GetCircleSegmentIX(p_pvC0, p_fRad0, p_pvV0, p_pvA, a_vLR, a_oNextIntersect, false))
    {
        a_bIntersect = true;
        if (!p_roIX.AssignIfCloser(a_oNextIntersect))
            a_bIntersect = false;
    }
    if (GetCircleSegmentIX(p_pvC0, p_fRad0, p_pvV0, a_vLR, p_pvB, a_oNextIntersect, false))
    {
        a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
    }
    if (GetCircleSegmentIX(p_pvC0, p_fRad0, p_pvV0, p_pvB, a_vUL, a_oNextIntersect, false))
    {
        a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
    }
    if (GetCircleSegmentIX(p_pvC0, p_fRad0, p_pvV0, a_vUL, p_pvA, a_oNextIntersect, false))
    {
        a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
    }

    if (!a_bIntersect)
    {
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, p_pvA, a_oNextIntersect))
        {
            a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
        }
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, a_vLR, a_oNextIntersect))
        {
            a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
        }
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, p_pvB, a_oNextIntersect))
        {
            a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
        }
        if (GetCirclePointIX(p_pvC0, p_fRad0, p_pvV0, a_vUL, a_oNextIntersect))
        {
            a_bIntersect = p_roIX.AssignIfCloser(a_oNextIntersect) || a_bIntersect;
        }
    }

    return a_bIntersect;
}
