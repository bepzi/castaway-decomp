#ifndef COMMON_BASE_CORE_E_DEBUG_H
#define COMMON_BASE_CORE_E_DEBUG_H

#if defined(EA_PLATFORM_PS2)
#define EA_DEBUG_BREAK() __asm__ __volatile__("break 1")
#elif defined(EA_PLATFORM_REVOLUTION)
#define EA_DEBUG_BREAK() asm { trap }
#else
#include <stdlib.h>
#define EA_DEBUG_BREAK() abort()
#endif

#if defined(EA_DEBUG) || defined(_DEBUG)
#define E_ASSERT(e)           \
    do                        \
    {                         \
        if (!(e))             \
        {                     \
            EA_DEBUG_BREAK(); \
        }                     \
    } while (0)
#define E_VERIFY(e) E_ASSERT(e)
#else
#define E_ASSERT(e) \
    if ((e) == false) {}
#define E_VERIFY(e) ((void)(e))
#endif

#endif
