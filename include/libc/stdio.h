#ifndef MSL_STDIO_H
#define MSL_STDIO_H
#include <revolution/types.h>
#include "internal/file_io.h"
#include "internal/printf.h"

#ifdef __cplusplus
extern "C" {
#endif

int fprintf(FILE*, const char*, ...);

#ifdef __cplusplus
}
#endif

#endif
