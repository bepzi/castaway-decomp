#ifndef COMMON_BASE_E_STANDARD_HEAP_H
#define COMMON_BASE_E_STANDARD_HEAP_H

#include <stddef.h>
#include <EASTL/allocator.h>
#include "common/base/core/allocpoolmanager.h"
#include "common/base/ppmalloc/eageneralallocator.h"

class EAHeap;
class ProtectedAllocPool;

class EAHeap : public EA::Allocator::GeneralAllocator
{
public:
    static const unsigned int s_poolBlocks[];

public:
    bool IsInitialized() { return mbInitialized; }
    static void InitializeHeapStatics();
    EAHeap(const char* name, void* core, size_t coreSize, EAHeap* parent, EAHeap* sibling);
    bool Init(void* core, size_t coreSize);
    void* MallocWrapper(size_t nSize, int nAllocationFlags);
    void* Malloc(size_t nSize, int nAllocationFlags);
    void* MallocAlignedWrapper(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags);
    void* MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags);
    void* CallocWrapper(size_t nElementCount, size_t nElementSize, int nAllocationFlags);
    void* Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags);
    void Free(void* p);
    void WarnHeapFull(size_t nSize);
    void Compact();
    void Clear();
    EAHeap* FindHeapForAddress(const void* p) const;
    size_t Trim();
    static void AllocatorAssertionFailureFunction(const char*, void*);
    static void ResetPools();

private:
    friend class FPHeap;

    const char* m_heapName;
    EAHeap* m_parent;
    EAHeap* m_sibling;
    unsigned int m_numAllocated;

    static int EAGENERALALLOCATOR_RESERVED_ALLOCATION_FLAGS;
    static AllocPoolManager<ProtectedAllocPool>* s_protectedPoolManager;
    static unsigned int s_WarnHeapFullCount;
    static unsigned int s_WarnHeapFullFirstSize;
    static double s_WarnHeapFullFirstTime;
    static unsigned int s_WarnHeapFullFirstThread;
    static unsigned int s_WarnHeapFullLastSize;
    static double s_WarnHeapFullLastTime;
    static unsigned int s_WarnHeapFullLastThread;
    static unsigned char s_nNextHeapID;
};
EAHeap* MainHeap();
EAHeap* ResourceHeap();
EAHeap* AudioHeap();
EAHeap* ShaderHeap();
EAHeap* AnimationHeap();
EAHeap* FlashesHeap();
EAHeap* TextureHeap();
EAHeap* ModelHeap();
EAHeap* DMAHeap();

class FPHeap
{
public:
    void* MallocWrapper(size_t size, int flags) { return Malloc(size, flags); }
    static void InitializeHeapStatics();
    FPHeap(const char* name, void* core, size_t coreSize, EAHeap* parent, EAHeap* sibling);
    void* Malloc(size_t nSize, int nAllocationFlags);
    void Free(void* pAddress);
    static void AllocatorAssertionFailureFunction(const char*, void*);
    bool Init(void* core, size_t coreSize) { return m_baseHeap.Init(core, coreSize); }
    void SetMallocFailureFunction(bool (*pFunction)(EA::Allocator::GeneralAllocator*, size_t, size_t, void*),
                                  void* pContext)
    { m_baseHeap.SetMallocFailureFunction(pFunction, pContext); }
    void SetAssertionFailureFunction(void (*pFunction)(const char*, void*), void* pContext)
    { m_baseHeap.SetAssertionFailureFunction(pFunction, pContext); }

private:
    EAHeap m_baseHeap;
};
FPHeap* AptHeap();

bool ResourceHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t, size_t, void*);
bool AudioHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool ShaderHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool TextureHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool AnimationHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool ModelHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool FlashesHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool AptHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);

#endif
