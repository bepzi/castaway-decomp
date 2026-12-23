#include "common/engine/utility/e_misc.h"
#include <string.h>

#if defined(EA_PLATFORM_PS2)
extern "C" void* memcpy(void* pDest, const void* pSrc, size_t size)
{
    if (size == 0)
    {
        return pDest;
    }

    bool isWordAligned = (((size_t)pDest | (size_t)pSrc | size) & (sizeof(int) - 1)) == 0;
    if (isWordAligned)
    {
        int* pDestWords = (int*)pDest;
        const int* pSrcWords = (const int*)pSrc;
        size /= sizeof(int);
        do
        {
            *pDestWords++ = *pSrcWords++;
        } while (--size != 0);
    }
    else
    {
        char* pDestBytes = (char*)pDest;
        const char* pSrcBytes = (const char*)pSrc;
        do
        {
            *pDestBytes++ = *pSrcBytes++;
        } while (--size != 0);
    }

    return pDest;
}
#endif

static inline bool IsRightOfLine(EVec2 point, EVec2 start, EVec2 end)
{
    if ((point.y - start.y) * (end.x - start.x) - (point.x - start.x) * (end.y - start.y) < 0.0f)
    {
        return true;
    }
    return false;
}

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
    float cosTarget = cosf(angleRadians);
    float sinTarget = sinf(angleRadians);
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
            if (!correctSideOfMax && IsRightOfLine(testPoints[i], eye, pointA))
            {
                correctSideOfMax = true;
            }
            if (!correctSideOfMin && IsRightOfLine(testPoints[i], pointB, eye))
            {
                correctSideOfMin = true;
            }
        }
    }

    return correctSideOfMin && correctSideOfMax;
}
