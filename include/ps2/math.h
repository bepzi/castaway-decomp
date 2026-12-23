#ifndef PS2_MATH_H
#define PS2_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

double sin(double);
float sinf(float);
double cos(double);
float cosf(float);
double tan(double);
float tanf(float);
double asin(double);
float asinf(float);
double acos(double);
float acosf(float);
double atan(double);
float atanf(float);
double ceil(double);
float ceilf(float);
double floor(double);
float floorf(float);
double fabs(double);
float fabsf(float);
double exp(double);
float expf(float);
double log(double);
float logf(float);
double log10(double);
float log10f(float);
double atan2(double, double);
float atan2f(float, float);
double fmod(double, double);
float fmodf(float, float);
double pow(double, double);
float powf(float, float);
double modf(double, double*);
float modff(float, float*);
double nan(const char*);
double sqrt(double);
float sqrtf(float);

#ifdef __cplusplus
}
#endif

#endif
