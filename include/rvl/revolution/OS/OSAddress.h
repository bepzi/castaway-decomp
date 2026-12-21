#ifndef RVL_SDK_OS_ADDRESS_H
#define RVL_SDK_OS_ADDRESS_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

static const u32 OS_CACHED_BASE = 0x80000000;

static inline void* OSPhysicalToCached(u32 ofs) {
    return (void*)(ofs + OS_CACHED_BASE);
}

#ifdef __cplusplus
}
#endif
#endif
