#ifndef COMMON_BASE_PS2_E_PS2STDARG_H
#define COMMON_BASE_PS2_E_PS2STDARG_H

#include <stdarg.h>

const int kArgumentSize = 8;
const int kNumFloatArguments = 8;

struct __va_list_struct
{
    char* m_pArguments;
    float m_floats[kNumFloatArguments];
    int m_nLastFloat;
};

inline double NextDouble(__va_list_struct* pList)
{
    if (pList->m_nLastFloat >= 0)
    {
        return *(pList->m_floats + pList->m_nLastFloat--);
    }

    pList->m_pArguments += kArgumentSize;
    return 0;
}

#undef va_start
#undef va_arg
#undef va_end

#define DECLARE_VA_LIST(NAME)       \
    __va_list_struct NAME##Storage; \
    __va_list_struct* NAME = &NAME##Storage

#define va_start(AP, LAST)                           \
    do                                               \
    {                                                \
        (AP)->m_pArguments = __va_first(LAST);       \
        asm volatile(                                \
            "swc1 $f19, 0+%0\n"                      \
            "swc1 $f18, 4+%0\n"                      \
            "swc1 $f17, 8+%0\n"                      \
            "swc1 $f16, 12+%0\n"                     \
            "swc1 $f15, 16+%0\n"                     \
            "swc1 $f14, 20+%0\n"                     \
            "swc1 $f13, 24+%0\n"                     \
            "swc1 $f12, 28+%0\n"                     \
            : "=m"((AP)->m_floats));                 \
        (AP)->m_nLastFloat = kNumFloatArguments - 1; \
    } while (0)

#define va_arg(AP, TYPE) (*(TYPE*)(((AP)->m_pArguments += kArgumentSize) - kArgumentSize))
#define va_arg_double(AP) NextDouble(AP)

#define va_end(AP) \
    do             \
    {              \
    } while (0)

#endif
