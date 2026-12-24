#ifndef PS2_STDLIB_H
#define PS2_STDLIB_H

#include <stddef.h>

#define RAND_MAX 0x7fffffff

#ifdef __cplusplus
extern "C" {
#endif

int abs(int);
int atoi(const char*);
double atof(const char*);
double strtod(const char*, char**);
long strtol(const char*, char**, int);
unsigned long strtoul(const char*, char**, int);
int rand(void);
void srand(unsigned int);
void qsort(void*, size_t, size_t, int (*)(const void*, const void*));
void* bsearch(const void*, const void*, size_t, size_t, int (*)(const void*, const void*));
void* malloc(size_t);
void free(void*);

#ifdef __cplusplus
}
#endif

#endif
