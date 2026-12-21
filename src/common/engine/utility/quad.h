#ifndef COMMON_ENGINE_UTILITY_QUAD_H
#define COMMON_ENGINE_UTILITY_QUAD_H

#include "common/base/core/e_vec3.h"

class EVec3;

class Quad
{
public:
    Quad() {}
    ~Quad() {}
    EVec3& GetCorner(int i) { return m_corner[i]; }
    void SetCorner(int index, EVec3& v) { m_corner[index] = v; }
    bool IsInQuad(const EVec3* pos) const;
    bool PinToQuad(EVec3* pos) const;

private:
    EVec3 m_corner[4];
};

#endif
