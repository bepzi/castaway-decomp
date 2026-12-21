#ifndef COMMON_BASE_CORE_E_DEBUG_H
#define COMMON_BASE_CORE_E_DEBUG_H

#define EA_DEBUG_BREAK() asm { trap }

#if defined(EA_DEBUG) || defined(_DEBUG)
#define E_ASSERT(e)           \
    do                        \
    {                         \
        if (!(e))             \
        {                     \
            EA_DEBUG_BREAK(); \
        }                     \
    } while (0)
#else
#define E_ASSERT(e) ((void)(e))
#endif

#endif
