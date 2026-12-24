#include "common/engine/utility/quad.h"

void Quad::GetClockwiseCorners(EVec2* pCorners) const
{
    static const int kClockwise[kNumCorners] = { E_QUAD_LOWER_LEFT, E_QUAD_UPPER_LEFT, E_QUAD_UPPER_RIGHT,
                                                 E_QUAD_LOWER_RIGHT };

    for (int i = 0; i < kNumCorners; i++)
    {
        pCorners[i] = EVec2(m_corner[kClockwise[i]].x, m_corner[kClockwise[i]].y);
    }
}

bool Quad::IsInQuad(const EVec3* pos) const
{
    const EVec3* p0 = m_corner;
    const EVec3* p1 = m_corner;
    for (int i = 0; i < kNumCorners; i++)
    {
        if (!((i + 1) & (kNumCorners - 1)))
        {
            p1 = m_corner;
        }
        else
        {
            p1++;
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
        if (!((i + 1) & (kNumCorners - 1)))
        {
            p1 = m_corner;
        }
        else
        {
            p1++;
        }

        EVec3 line = *p1 - *p0;
        EVec3 perp(line.y, -line.x, 0.0f);
        perp.Normalize();

        EVec3 delta = *pos - *p0;
        float dot = perp * delta;
        if (dot >= 0.0f)
        {
            pinned = true;
            *pos += perp * -dot;
        }

        p0++;
    }

    return pinned;
}
