#ifndef MSL_MATH_DOUBLE_H
#define MSL_MATH_DOUBLE_H
#include "s_cos.h"
#include "s_sin.h"
#include "w_sqrt.h"
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
// The C++ float overloads are in math_ppc.h, as in CodeWarrior.
float tanf(float);
inline double fabs(double x) { return __fabs(x); }
#else
static inline double fabs(double x) { return __fabs(x); }
static inline float sqrtf(float x) { return sqrt(x); }
static inline float sinf(float x) { return sin(x); }
static inline float cosf(float x) { return cos(x); }
static inline float tanf(float x) { return tan(x); }
#endif

#ifndef __cplusplus
float fabsf(float);
#endif

#ifdef __cplusplus
}
#endif
#endif
