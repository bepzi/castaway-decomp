#ifndef COMMON_BASE_E_STANDARD_MACROS_H
#define COMMON_BASE_E_STANDARD_MACROS_H

#define E_STRINGIFY_(x) #x
#define E_STRINGIFY(x) E_STRINGIFY_(x)

// The line a statement has in the original file, where the line itself is compiled in (an assertion, an
// allocation). The matching build needs the original's number; any other build reports its own.
#if defined(FORCE_WII_MATCH) || defined(FORCE_PS2_MATCH)
#define SOURCE_LINE(line) (line)
#else
#define SOURCE_LINE(line) __LINE__
#endif

#define PI 3.1415927f
#define TWO_PI (2.0f * PI)
#define HALF_PI (PI / 2.0f)

#define SAFE_DELETE(p) \
    {                  \
        delete (p);    \
        (p) = NULL;    \
    }

#define SAFE_DELETE_ARR(p) \
    {                      \
        delete[] (p);      \
        (p) = NULL;        \
    }

#define SAFE_DEL_REF(p)    \
    do                     \
    {                      \
        if (p)             \
        {                  \
            (p)->DelRef(); \
            (p) = NULL;    \
        }                  \
    } while (0)

#define SAFE_RELEASE(p)     \
    do                      \
    {                       \
        if (p)              \
        {                   \
            (p)->Release(); \
            (p) = NULL;     \
        }                   \
    } while (0)

#define FREE_VECTOR(type, vec)    \
    do                            \
    {                             \
        eastl::vector<type> temp; \
        temp.swap(vec);           \
    } while (0)

inline float ANGLE_DTOR(float deg) { return (PI / 180.0f) * deg; }
inline float ANGLE_RTOD(float rad) { return (180.0f / PI) * rad; }
inline unsigned short SWAP_U16(unsigned short v) { return (v >> 8) | (v << 8); }

#endif
