#include "common/engine/utility/e_misc.h"

static inline float EdgeSide(EVec2 p, EVec2 b, EVec2 a)
{ return (p.y - b.y) * (a.x - b.x) - (p.x - b.x) * (a.y - b.y); }

int log2down(int value)
{
    int result = -1;
    do
    {
        value >>= 1;
        result++;
    } while (value != 0);
    return result;
}

bool IsRectTouchingArc(EVec2 eye, EVec2 target, float angleRadians, EVec2 rectMin, EVec2 rectMax)
{
    static const int kNumCorners = 4;
    if (rectMin.x <= eye.x && rectMin.y <= eye.y && eye.x <= rectMax.x && eye.y <= rectMax.y)
    {
        return true;
    }
    bool correctSideOfMin = false;
    bool correctSideOfMax = false;
    EVec2 testPoints[kNumCorners];
    testPoints[0] = rectMin;
    testPoints[1] = rectMax;
    testPoints[2].x = rectMin.x;
    testPoints[2].y = rectMax.y;
    testPoints[3].x = rectMax.x;
    testPoints[3].y = rectMin.y;
    EVec2 pointA = eye;
    float cosTarget = cos(angleRadians);
    float sinTarget = sin(angleRadians);
    pointA.x += cosTarget * target.x - sinTarget * target.y;
    pointA.y += cosTarget * target.y + sinTarget * target.x;
    EVec2 pointB = eye;
    sinTarget = -sinTarget;
    pointB.x += cosTarget * target.x - sinTarget * target.y;
    pointB.y += cosTarget * target.y + sinTarget * target.x;
    for (int i = 0; i < kNumCorners; i++)
    {
        if (target * (testPoints[i] - eye) > 0.0f)
        {
            if (!correctSideOfMax)
            {
                if (EdgeSide(testPoints[i], eye, pointA) < 0.0f)
                {
                    correctSideOfMax = true;
                }
            }
            if (!correctSideOfMin)
            {
                if (EdgeSide(testPoints[i], pointB, eye) < 0.0f)
                {
                    correctSideOfMin = true;
                }
            }
        }
    }
    return correctSideOfMin && correctSideOfMax;
}
