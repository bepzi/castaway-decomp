#ifndef TARGET_GAME_INTERSECTION_H
#define TARGET_GAME_INTERSECTION_H

#include "common/base/core/e_vec2.h"

class EVec2;
class Intersection;

static const float kIntersectTolerance = 0.001f;

class Intersection
{
public:
    Intersection() { Reset(); }
    void Reset() { m_fT = 1.0f; }

    bool AssignIfCloser(const Intersection& o)
    {
        if (m_fT > o.m_fT)
        {
            *this = o;
            return true;
        }
        return false;
    }

    EVec2 m_vPosition;
    EVec2 m_vNormal;
    float m_fT;
};

int SolveQuadratic(float p_fA, float p_fB, float p_fC, float* p_pafQuadRoots);
bool GetCircleCircleIX(const EVec2& p_pvC0,
                       float p_fRad0,
                       const EVec2& p_pvV0,
                       const EVec2& p_pvC1,
                       float p_fRad1,
                       const EVec2& p_pvV1,
                       Intersection& p_roIX);
bool GetCircleSegmentIX(const EVec2& p_pvC0,
                        float p_fRad0,
                        const EVec2& p_pvV0,
                        const EVec2& p_pvA,
                        const EVec2& p_pvB,
                        Intersection& p_roIX,
                        bool twoSided);
bool GetCirclePointIX(const EVec2& p_pvC0,
                      float p_fRad0,
                      const EVec2& p_pvV0,
                      const EVec2& p_pvA,
                      Intersection& p_roIX);
bool GetCircleSegmentClosedIX(const EVec2& p_pvC0,
                              float p_fRad0,
                              const EVec2& p_pvV0,
                              const EVec2& p_pvA,
                              const EVec2& p_pvB,
                              Intersection& p_roIX,
                              bool twoSided);
bool GetCircleRectangleIX(const EVec2& p_pvC0,
                          float p_fRad0,
                          const EVec2& p_pvV0,
                          const EVec2& p_pvA,
                          const EVec2& p_pvB,
                          Intersection& p_roIX);

#endif
