#ifndef MSL_STDLIB_H
#define MSL_STDLIB_H
#include "arith.h"
#include <revolution/types.h>
#include "internal/rand.h"
#include "internal/strtold.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void* malloc(size_t);
void free(void*);
int atoi(const char* str);
long strtol(const char* str, char** end, int base);
unsigned long strtoul(const char* str, char** end, int base);
void qsort(void* base, size_t num, size_t size, int (*compare)(const void*, const void*));
void* bsearch(const void* key, const void* base, size_t num, size_t size, int (*compare)(const void*, const void*));
double strtod(const char*, char**);
void srand(unsigned int);
#ifdef __cplusplus
}
#endif
#endif
