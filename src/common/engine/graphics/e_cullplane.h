#ifndef COMMON_ENGINE_GRAPHICS_E_CULLPLANE_H
#define COMMON_ENGINE_GRAPHICS_E_CULLPLANE_H

#include "common/base/core/e_vec4.h"

class EVec4;

class ECullPlane
{
public:
    void SetPlane(const EVec4& plane);
    void Clear() { SetPlane(EVec4(0.0f)); }
    const EVec4& GetPlane() const { return m_plane; }
    float NegVertexDist(const float* box) const
    {
        return m_plane.x * box[m_boxNegVertex[0]] + m_plane.y * box[m_boxNegVertex[1]] +
               m_plane.z * box[m_boxNegVertex[2]] + m_plane.w;
    }
    bool IsBoxOutside(const float* box) const { return NegVertexDist(box) > 0.0f; }

private:
    EVec4 m_plane;
    unsigned char m_boxNegVertex[3];
    unsigned char m_boxPosVertex[3];
};

#endif
