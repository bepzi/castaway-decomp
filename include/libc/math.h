#ifndef MSL_MATH_H
#define MSL_MATH_H
#include <revolution/types.h>

#include "internal/math_double.h"
#include "internal/math_ppc.h"
#include "internal/s_atan.h"
#include "internal/s_ceil.h"
#include "internal/s_cos.h"
#include "internal/s_floor.h"
#include "internal/s_modf.h"
#include "internal/s_sin.h"
#include "internal/w_acos.h"
#include "internal/w_asin.h"
#include "internal/w_atan2.h"
#include "internal/w_fmod.h"
#include "internal/w_pow.h"
#include "internal/w_sqrt.h"
#ifdef __cplusplus
extern "C" {
#endif

extern int errno;
#pragma errno_name errno

double log10(double);
#ifdef __cplusplus
float expf(float);
float logf(float);
}

inline float ceil(float x) { return ceilf(x); }
#endif
#endif
