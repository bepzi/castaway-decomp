#ifndef MSL_PRINTF_H
#define MSL_PRINTF_H
#include <stdarg.h>
#include <stddef.h>
#include <internal/file_io.h>
#ifdef __cplusplus
extern "C" {
#endif

int fprintf(FILE* file, const char* format, ...);
int sprintf(char*, const char*, ...);
int vsnprintf(char*, size_t, const char*, va_list);

#ifdef __cplusplus
}
#endif
#endif
