#ifndef COMMON_ENGINE_UTILITY_E_MISC_H
#define COMMON_ENGINE_UTILITY_E_MISC_H

#include "common/base/core/e_vec2.h"

int log2down(int value);
EVec2 RotateVector(EVec2 vector, float angleRadians);
bool IsPowerOfTwo(int value);
float ClampValue(float value, float minimum, float maximum);
bool IsPointInRect(EVec2 point, EVec2 rectMin, EVec2 rectMax);
bool DoRectsOverlap(EVec2 minA, EVec2 maxA, EVec2 minB, EVec2 maxB);
float WrapValue(float value, float minimum, float maximum);
float ApplyDeadZone(float value, float deadZone);
float EaseIn(float t, float start, float end);
float TriangleWave(float t);
int GetHighestBit(unsigned int value);
float GetSign(float value);
EVec2 RotateAboutPoint(EVec2 point, EVec2 center, float angleRadians);
void SwapValues(int& a, int& b);
bool IsPointInTriangle(EVec2 point, EVec2 a, EVec2 b, EVec2 c);
bool IsRectTouchingArc(EVec2 eye, EVec2 target, float angleRadians, EVec2 rectMin, EVec2 rectMax);

#endif
