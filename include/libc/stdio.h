#ifndef MSL_STDIO_H
#define MSL_STDIO_H
#include <revolution/types.h>
#include "internal/file_io.h"
#include "internal/printf.h"

#define FILENAME_MAX 256

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#ifdef __cplusplus
extern "C" {
#endif

FILE* fopen(const char*, const char*);
int fclose(FILE*);
size_t fwrite(const void*, size_t, size_t, FILE*);
int fprintf(FILE*, const char*, ...);

#ifdef __cplusplus
}
#endif

#endif
