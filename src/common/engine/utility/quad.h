#ifndef COMMON_ENGINE_UTILITY_QUAD_H
#define COMMON_ENGINE_UTILITY_QUAD_H

#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"

class EVec3;

enum EQuadCorner
{
    E_QUAD_UPPER_RIGHT = 0,
    E_QUAD_UPPER_LEFT = 1,
    E_QUAD_LOWER_LEFT = 2,
    E_QUAD_LOWER_RIGHT = 3
};

class Quad
{
public:
    static const int kNumCorners = 4;

    Quad() {}
    ~Quad() {}
    EVec3& GetCorner(int i) { return m_corner[i]; }
    void SetCorner(int index, EVec3& v) { m_corner[index] = v; }
    void GetClockwiseCorners(EVec2* pCorners) const;
    bool IsInQuad(const EVec3* pos) const;
    bool PinToQuad(EVec3* pos) const;

private:
    EVec3 m_corner[kNumCorners];
};

#endif
