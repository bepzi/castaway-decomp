#ifndef COMMON_BASE_CORE_E_MATH_H
#define COMMON_BASE_CORE_E_MATH_H

#include <math.h>

#define EABS(x) ((x) >= 0 ? (x) : -(x))
#define EFABS(x) ((x) < 0.0f ? -(x) : (x))
#define ECLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define EWRAP(x, lo, hi) ((x) < (lo) ? (hi) : ((x) > (hi) ? (lo) : (x)))
#define EMIN(a, b) ((a) < (b) ? (a) : (b))
#define EMAX(a, b) ((a) < (b) ? (b) : (a))

#pragma volatileasm on
inline void SinCos(float angle, float& sinVal, float& cosVal)
{
    sinVal = sinf(angle);
    cosVal = cosf(angle);
}
inline float Sqr(float x) { return x * x; }
inline float BlendFloat(float t, float a, float b) { return a + t * (b - a); }
inline float HermiteBlend(float t, float m0, float m1)
{ return (-2.0f + m1 + m0) * t * t * t + (3.0f - m1 - 2.0f * m0) * t * t + m0 * t; }
#if defined(EA_PLATFORM_PS2)
inline float fastsqrtf(float x)
{
    __asm__ __volatile__("sqrt.s %0, %0" : "=f"(x) : "0"(x));
    return x;
}
#elif defined(EA_PLATFORM_REVOLUTION)
inline float fastsqrtf(register float x)
{
    asm {
        frsqrte x, x
        fres x, x
    }
    return x;
}
#else
inline float fastsqrtf(float x) { return sqrtf(x); }
#endif
#if defined(EA_PLATFORM_PS2)
inline float fastinvsqrtf(float x)
{
    __asm__ __volatile__("rsqrt.s %0, %1, %0" : "=f"(x) : "f"(1.0f), "0"(x));
    return x;
}
#else
inline float fastinvsqrtf(float x) { return 1.0f / fastsqrtf(x); }
#endif
bool MatrixInvert(float* const* a, int n);
float SignedRndf();
extern unsigned int _urandseed;

#endif
