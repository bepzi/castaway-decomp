#ifndef COMMON_BASE_CORE_E_MATH_H
#define COMMON_BASE_CORE_E_MATH_H

#include <math.h>

#define EABS(x) ((x) >= 0 ? (x) : -(x))
#define EFABS(x) ((x) < 0.0f ? -(x) : (x))
#define ECLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

#pragma volatileasm on
inline void SinCos(float angle, float& sinVal, float& cosVal)
{
    sinVal = sinf(angle);
    cosVal = cosf(angle);
}
inline float Sqr(float x) { return x * x; }
inline float BlendFloat(float t, float a, float b) { return a + t * (b - a); }
inline float HermiteBlend(float t, float m0, float m1)
{ return m0 * t + (t * (t * (t * ((-2.0f + m1) + m0))) + t * (t * ((3.0f - m1) - 2.0f * m0))); }
#if defined(EA_PLATFORM_PS2)
inline float fastsqrtf(float x)
{
    __asm__ __volatile__("nop\n\tnop\n\tsqrt.s %0, %0" : "=f"(x) : "0"(x));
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
bool MatrixInvert(float* const* a, int n);
float SignedRndf();
extern unsigned int _urandseed;

#endif
