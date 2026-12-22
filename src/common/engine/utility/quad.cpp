#include "common/engine/utility/quad.h"

bool Quad::IsInQuad(const EVec3* pos) const
{
    const EVec3* p0 = m_corner;
    const EVec3* p1 = m_corner;
    for (int i = 0; i < kNumCorners; i++)
    {
        if (((i + 1) & (kNumCorners - 1)) != 0)
        {
            p1++;
        }
        else
        {
            p1 = m_corner;
        }

        EVec3 line = *p1 - *p0;
        EVec3 perp(line.y, -line.x, 0.0f);
        perp.Normalize();
        EVec3 delta = *pos - *p0;
        float dot = perp * delta;
        if (dot >= 0.0f)
        {
            return false;
        }
        p0++;
    }
    return true;
}

bool Quad::PinToQuad(EVec3* pos) const
{
    bool pinned = false;
    const EVec3* p0 = m_corner;
    const EVec3* p1 = m_corner;
    for (int i = 0; i < kNumCorners; i++)
    {
        if (((i + 1) & (kNumCorners - 1)) != 0)
        {
            p1++;
        }
        else
        {
            p1 = m_corner;
        }

        EVec3 line = *p1 - *p0;
        EVec3 perp(line.y, -line.x, 0.0f);
        perp.Normalize();
        EVec3 delta = *pos - *p0;
        float dot = perp * delta;
        if (dot >= 0.0f)
        {
            pinned = true;
            EVec3 d = perp * -dot;
            *pos += d;
        }
        p0++;
    }
    return pinned;
}
