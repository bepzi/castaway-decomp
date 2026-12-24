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

EVec2 RotateVector(EVec2 vector, float angleRadians)
{
    float cosAngle = cosf(angleRadians);
    float sinAngle = sinf(angleRadians);
    return EVec2(cosAngle * vector.x - sinAngle * vector.y, sinAngle * vector.x + cosAngle * vector.y);
}

bool IsPowerOfTwo(int value) { return value > 0 && (value & (value - 1)) == 0; }

float ClampValue(float value, float minimum, float maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    if (value > maximum)
    {
        return maximum;
    }
    return value;
}

bool IsPointInRect(EVec2 point, EVec2 rectMin, EVec2 rectMax)
{
    if (point.x >= rectMin.x && point.y >= rectMin.y && point.x <= rectMax.x && point.y <= rectMax.y)
    {
        return true;
    }
    return false;
}

bool DoRectsOverlap(EVec2 minA, EVec2 maxA, EVec2 minB, EVec2 maxB)
{
    if (minA.x <= maxB.x && maxA.x >= minB.x && minA.y <= maxB.y && maxA.y >= minB.y)
    {
        return true;
    }
    return false;
}

float WrapValue(float value, float minimum, float maximum)
{
    if (value < minimum)
    {
        value += maximum - minimum;
    }
    else if (value > maximum)
    {
        value -= maximum - minimum;
    }
    return value;
}

float ApplyDeadZone(float value, float deadZone)
{
    if (value > deadZone)
    {
        value -= deadZone;
    }
    else if (value < -deadZone)
    {
        value += deadZone;
    }
    else
    {
        value = 0.0f;
    }
    return value;
}

float EaseIn(float t, float start, float end) { return start + (end - start) * t * t; }

float TriangleWave(float t)
{
    if (t > 0.5f)
    {
        t = 1.0f - t;
    }
    return t;
}

int GetHighestBit(unsigned int value)
{
    for (int i = 31; i > 0; i--)
    {
        if (value & (1 << i))
        {
            return i;
        }
    }
    return 0;
}

float GetSign(float value)
{
    if (value > 0.0f)
    {
        return 1.0f;
    }
    if (value < 0.0f)
    {
        return -1.0f;
    }
    return 0.0f;
}

EVec2 RotateAboutPoint(EVec2 point, EVec2 center, float angleRadians)
{
    EVec2 offset = point - center;
    float cosAngle = cosf(angleRadians);
    float sinAngle = sinf(angleRadians);
    return EVec2(center.x + cosAngle * offset.x - sinAngle * offset.y,
                 center.y + sinAngle * offset.x + cosAngle * offset.y);
}

void SwapValues(int& a, int& b)
{
    int temp = b;
    b = a;
    a = temp;
}

bool IsPointInTriangle(EVec2 point, EVec2 a, EVec2 b, EVec2 c)
{ return !IsRightOfLine(point, a, b) && !IsRightOfLine(point, b, c) && !IsRightOfLine(point, c, a); }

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
