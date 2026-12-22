#include "common/engine/graphics/e_cullplane.h"
#include "common/base/core/e_bound3.h"

void ECullPlane::SetPlane(const EVec4& plane)
{
    m_plane = plane;
    EBound3 box;
    float* boxAddr = (float*)&box;

    for (int i = 0; i < 3; i++)
    {
        if (m_plane.d[i] > 0.0f)
        {
            m_boxPosVertex[i] = &box.vMax.d[i] - boxAddr;
            m_boxNegVertex[i] = &box.vMin.d[i] - boxAddr;
        }
        else
        {
            m_boxPosVertex[i] = &box.vMin.d[i] - boxAddr;
            m_boxNegVertex[i] = &box.vMax.d[i] - boxAddr;
        }
    }
}
