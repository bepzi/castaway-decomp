#ifndef MSL_LIMITS_H
#define MSL_LIMITS_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define SCHAR_MAX 127
#define UCHAR_MAX 255

#define CHAR_MAX SCHAR_MAX

#define USHRT_MAX 65535

#define INT_MAX 2147483647
#define INT_MIN (-INT_MAX - 1)

#ifdef __cplusplus
}
#endif
#endif
