#ifndef COMMON_BASE_STDIO_EA_PRINTF_H
#define COMMON_BASE_STDIO_EA_PRINTF_H

#include <stddef.h>

int Printf(const char* pFormat, ...);
int Sprintf(char* pDestination, const char* pFormat, ...);
int Snprintf(char* pDestination, size_t n, const char* pFormat, ...);
int Sscanf(const char* pSrc, const char* pFormat, ...);
int AtoI(const char* s);
float AtoF(const char* s);

#endif
