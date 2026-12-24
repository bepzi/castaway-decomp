#ifndef PS2_STDIO_H
#define PS2_STDIO_H

#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _FILE FILE;

#define FILENAME_MAX 1024

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

FILE* fopen(const char*, const char*);
int fclose(FILE*);
size_t fwrite(const void*, size_t, size_t, FILE*);
int printf(const char*, ...);
int fprintf(FILE*, const char*, ...);
int sprintf(char*, const char*, ...);
int vsnprintf(char*, size_t, const char*, va_list);

#ifdef __cplusplus
}
#endif

#endif
