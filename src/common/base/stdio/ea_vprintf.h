#ifndef COMMON_BASE_STDIO_EA_VPRINTF_H
#define COMMON_BASE_STDIO_EA_VPRINTF_H

#include <stdarg.h>
#include <stddef.h>
#if defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2stdarg.h"
#else
#define DECLARE_VA_LIST(NAME) va_list NAME
#define va_arg_double(AP) va_arg(AP, double)
#endif

#if defined(EA_PLATFORM_PS2) || defined(EA_PLATFORM_REVOLUTION)
typedef __va_list_struct* VaListArgument;
#else
// As a parameter, a va_list that is an array becomes a pointer. This is the type it has then.
template <class T>
struct VaListParameter
{
    typedef T Type;
};
template <class T, size_t N>
struct VaListParameter<T[N]>
{
    typedef T* Type;
};
typedef VaListParameter<va_list>::Type VaListArgument;
#endif

int Vsnprintf(char* pDestination, size_t n, const char* pFormat, VaListArgument arguments);
int Vsprintf(char* pDestination, const char* pFormat, VaListArgument arguments);

#endif
