#ifndef MSL_MATH_PPC_H
#define MSL_MATH_PPC_H
#include <revolution/types.h>
#include "math_double.h"
#include "s_atan.h"
#include "s_ceil.h"
#include "s_floor.h"
#include "w_acos.h"
#include "w_asin.h"
#include "w_atan2.h"
#ifdef __cplusplus
extern "C" {
#endif

double nan(const char*);
double fmod(double, double);
double pow(double, double);

#ifdef __cplusplus
inline float acosf(float x) { return acos(x); }
inline float asinf(float x) { return asin(x); }
inline float atanf(float x) { return atan(x); }
#endif
inline float atan2f(float y, float x) { return (float)atan2(y, x); }
inline float ceilf(float x) { return (float)ceil((double)x); }
#ifdef __cplusplus
inline float cosf(float x) { return cos(x); }
#endif
inline float floorf(float x) { return (float)floor((double)x); }
inline float powf(float x, float y) { return pow(x, y); }
#ifdef __cplusplus
inline float sinf(float x) { return sin(x); }
inline float fabsf(float x) { return fabs(x); }
#endif
inline float fmodf(float x, float y) { return fmod(x, y); }
#ifdef __cplusplus
inline float sqrtf(float x) { return sqrt(x); }
#endif

#ifdef __cplusplus
}
#endif
#endif
