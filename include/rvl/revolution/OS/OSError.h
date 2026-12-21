#ifndef RVL_SDK_OS_ERROR_H
#define RVL_SDK_OS_ERROR_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct OSContext;

DECL_WEAK void OSPanic(const char* file, int line, const char* msg, ...);

#ifdef __cplusplus
}
#endif
#endif
