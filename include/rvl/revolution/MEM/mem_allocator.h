#ifndef RVL_SDK_MEM_ALLOCATOR_H
#define RVL_SDK_MEM_ALLOCATOR_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct MEMAllocator;
typedef struct MEMiHeapHead;

typedef void* (*MEMAllocatorAllocFunc)(struct MEMAllocator* allocator,
                                       u32 size);
typedef void (*MEMAllocatorFreeFunc)(struct MEMAllocator* allocator,
                                     void* block);

typedef struct MEMAllocatorFunc {
    MEMAllocatorAllocFunc pfAlloc;
    MEMAllocatorFreeFunc pfFree;
} MEMAllocatorFunc;

typedef struct MEMAllocator {
    const MEMAllocatorFunc* pFunc;
    struct MEMiHeapHead* pHeap;
    u32 heapParam1;
    u32 heapParam2;
} MEMAllocator;

#ifdef __cplusplus
}
#endif
#endif
