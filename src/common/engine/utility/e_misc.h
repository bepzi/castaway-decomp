#ifndef COMMON_ENGINE_UTILITY_E_MISC_H
#define COMMON_ENGINE_UTILITY_E_MISC_H

#include "common/base/core/e_vec2.h"

int log2down(int value);
bool IsRectTouchingArc(EVec2 eye, EVec2 target, float angleRadians, EVec2 rectMin, EVec2 rectMax);

#endif
