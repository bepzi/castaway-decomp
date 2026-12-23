#ifndef COMMON_BASE_CORE_E_CACHE_H
#define COMMON_BASE_CORE_E_CACHE_H

#include <stddef.h>

#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/OS/OSCache.h>
inline void EStoreDataCache(void* p, size_t size) { DCStoreRange(p, size); }
#else
inline void EStoreDataCache(void*, size_t) {}
#endif

#endif
