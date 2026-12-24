#include <stddef.h>
#include <string.h>
#include "common/base/core/allocpoolmanager.h"
#include "common/base/ppmalloc/eageneralallocator.h"
#include "common/base/e_standard_heap.h"
#include "common/base/core/fastallocpool.h"
#include "common/base/core/e_automutex.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_thread.h"
#include "common/engine/utility/e_clock.h"
#include "common/engine/core/e_engine.h"

EAHeap* g_ResourceHeap;

EAHeap* ResourceHeap()
{
    static EAHeap s_ResourceHeap("ResourceHeap", NULL, 0, NULL, NULL);
    g_ResourceHeap = &s_ResourceHeap;
    return g_ResourceHeap;
}

EAHeap* g_MainHeap;

EAHeap* MainHeap()
{
    static EAHeap s_MainHeap("MainHeap", NULL, 0, ResourceHeap(), AudioHeap());
    g_MainHeap = &s_MainHeap;
    return g_MainHeap;
}

EAHeap* g_AudioHeap;

EAHeap* AudioHeap()
{
    static EAHeap s_AudioHeap("AudioHeap", NULL, 0, ResourceHeap(), ShaderHeap());
    g_AudioHeap = &s_AudioHeap;
    return g_AudioHeap;
}

EAHeap* g_ShaderHeap;

EAHeap* ShaderHeap()
{
    static EAHeap s_ShaderHeap("ShaderHeap", NULL, 0, ResourceHeap(), AnimationHeap());
    g_ShaderHeap = &s_ShaderHeap;
    return g_ShaderHeap;
}

EAHeap* g_AnimationHeap;

EAHeap* AnimationHeap()
{
    static EAHeap s_AnimationHeap("AnimationHeap", NULL, 0, ResourceHeap(), FlashesHeap());
    g_AnimationHeap = &s_AnimationHeap;
    return g_AnimationHeap;
}

EAHeap* g_FlashesHeap;

EAHeap* FlashesHeap()
{
    static EAHeap s_FlashesHeap("FlashesHeap", NULL, 0, ResourceHeap(), TextureHeap());
    g_FlashesHeap = &s_FlashesHeap;
    return g_FlashesHeap;
}

EAHeap* g_TextureHeap;

EAHeap* TextureHeap()
{
    static EAHeap s_TextureHeap("TextureHeap", NULL, 0, ResourceHeap(), ModelHeap());
    g_TextureHeap = &s_TextureHeap;
    return g_TextureHeap;
}

EAHeap* g_ModelHeap;

EAHeap* ModelHeap()
{
#if defined(EA_PLATFORM_PS2)
    static EAHeap s_ModelHeap("ModelHeap", NULL, 0, ResourceHeap(), DMAHeap());
#else
    static EAHeap s_ModelHeap("ModelHeap", NULL, 0, ResourceHeap(), NULL);
#endif
    g_ModelHeap = &s_ModelHeap;
    return g_ModelHeap;
}

#if defined(EA_PLATFORM_PS2)
EAHeap* g_DMAHeap;

EAHeap* DMAHeap()
{
    static EAHeap s_DMAHeap("DMAHeap", NULL, 0, ResourceHeap(), NULL);
    g_DMAHeap = &s_DMAHeap;
    return g_DMAHeap;
}
#endif

FPHeap* g_AptHeap;

FPHeap* AptHeap()
{
    static FPHeap s_AptHeap("AptHeap", NULL, 0, FlashesHeap(), NULL);
    g_AptHeap = &s_AptHeap;
    return g_AptHeap;
}

const unsigned int EAHeap::s_poolBlocks[AllocPoolManager<ProtectedAllocPool>::kNumPools] = {
#if defined(EA_PLATFORM_PS2)
    6000, 12000, 12000, 12000, 2400, 6400, 2800, 4200, 2000, 1000, 200, 600, 35, 1200, 150, 1200
#else
    6500, 11000, 20000, 13000, 1300, 6000, 4000, 3700, 1200, 700, 200, 2000, 35, 2000, 500, 2500
#endif
};
unsigned int EAHeap::s_WarnHeapFullCount = 0;
unsigned int EAHeap::s_WarnHeapFullFirstSize = 0;
double EAHeap::s_WarnHeapFullFirstTime = 0.0;
unsigned int EAHeap::s_WarnHeapFullFirstThread = 0;
unsigned int EAHeap::s_WarnHeapFullLastSize = 0;
double EAHeap::s_WarnHeapFullLastTime = 0.0;
unsigned int EAHeap::s_WarnHeapFullLastThread = 0;
unsigned char EAHeap::s_nNextHeapID = 1;
AllocPoolManager<ProtectedAllocPool>* EAHeap::s_protectedPoolManager;

void EAHeap::InitializeHeapStatics()
{
    ResourceHeap()->SetOption(kOptionEnableFastBinAllocs, 0);
    ModelHeap()->SetOption(kOptionEnableFastBinAllocs, 0);

    MainHeap()->SetMallocFailureFunction(ResourceHeapFreeMemory, NULL);
    MainHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, MainHeap());
    ResourceHeap()->SetMallocFailureFunction(ResourceHeapFreeMemory, NULL);
    ResourceHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, ResourceHeap());
    AudioHeap()->SetMallocFailureFunction(AudioHeapFreeMemory, NULL);
    AudioHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, AudioHeap());
    TextureHeap()->SetMallocFailureFunction(TextureHeapFreeMemory, NULL);
    TextureHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, TextureHeap());
    ModelHeap()->SetMallocFailureFunction(ModelHeapFreeMemory, NULL);
    ModelHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, ModelHeap());
    ShaderHeap()->SetMallocFailureFunction(ShaderHeapFreeMemory, NULL);
    ShaderHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, ShaderHeap());
    AnimationHeap()->SetMallocFailureFunction(AnimationHeapFreeMemory, NULL);
    AnimationHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, AnimationHeap());
    FlashesHeap()->SetMallocFailureFunction(FlashesHeapFreeMemory, NULL);
    FlashesHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, FlashesHeap());
#if defined(EA_PLATFORM_PS2)
    DMAHeap()->SetMallocFailureFunction(ModelHeapFreeMemory, NULL);
    DMAHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, DMAHeap());
#endif

    static AllocPoolManager<ProtectedAllocPool> protectedPoolManager;
    s_protectedPoolManager = &protectedPoolManager;
    s_protectedPoolManager->InitAllocPools(s_poolBlocks);
}

void FPHeap::InitializeHeapStatics()
{
    AptHeap()->SetMallocFailureFunction(AptHeapFreeMemory, NULL);
    AptHeap()->SetAssertionFailureFunction(AllocatorAssertionFailureFunction, AptHeap());
}

EAHeap::EAHeap(const char* name, void* core, size_t coreSize, EAHeap* parent, EAHeap* sibling)
    : EA::Allocator::GeneralAllocator(NULL, 0, true, false, NULL, NULL)
{
    m_heapName = name;
    m_parent = parent;
    m_sibling = sibling;
    Clear();
    SetHeapID(s_nNextHeapID++);
    Init(core, coreSize);
    SetAllocatorName(m_heapName);
}

bool EAHeap::Init(void* core, size_t coreSize)
{
    bool init;
    if (core && coreSize)
    {
        init = GeneralAllocator::Init(core, coreSize, false, false, NULL, NULL);
    }
    else
    {
        init = true;
    }
    return init;
}

void* EAHeap::MallocWrapper(size_t nSize, int nAllocationFlags)
{
    if (!nSize)
    {
        return NULL;
    }

    if (!(nAllocationFlags & kAllocationFlagNoPool))
    {
        void* ptr = s_protectedPoolManager->AttemptPoolAlloc(nSize, kDataAlignment);
        if (ptr)
        {
            return ptr;
        }
    }

    return Malloc(nSize, nAllocationFlags);
}

void* EAHeap::Malloc(size_t nSize, int nAllocationFlags)
{
    void* ptr = GeneralAllocator::Malloc(nSize, nAllocationFlags);
    if (ptr)
    {
        return ptr;
    }

    if (m_parent)
    {
        ptr = m_parent->Malloc(nSize, nAllocationFlags);
    }
    if (!ptr && m_sibling)
    {
        ptr = m_sibling->Malloc(nSize, nAllocationFlags);
    }
    if (ptr)
    {
        return ptr;
    }

    WarnHeapFull(nSize);
    return ptr;
}

void* EAHeap::MallocAlignedWrapper(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags)
{
    nSize = (nSize + nAlignment - 1) & ~(nAlignment - 1);
    if (!nSize)
    {
        return NULL;
    }

    if (nAlignment <= kDataAlignment)
    {
        return MallocWrapper(nSize, nAllocationFlags);
    }

    if (!(nAllocationFlags & kAllocationFlagNoPool))
    {
        void* ptr = s_protectedPoolManager->AttemptPoolAlloc(nSize, nAlignment);
        if (ptr)
        {
            return ptr;
        }
    }

    return MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
}

void* EAHeap::MallocAligned(size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags)
{
    void* ptr = GeneralAllocator::MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    if (ptr)
    {
        return ptr;
    }

    if (m_parent)
    {
        ptr = m_parent->MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    }
    if (!ptr && m_sibling)
    {
        ptr = m_sibling->MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
    }
    if (ptr)
    {
        return ptr;
    }

    WarnHeapFull(nSize);
    return ptr;
}

void* EAHeap::CallocWrapper(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    size_t nSize = nElementCount * nElementSize;
    if (!nSize)
    {
        return NULL;
    }

    if (!(nAllocationFlags & kAllocationFlagNoPool))
    {
        void* ptr = s_protectedPoolManager->AttemptPoolAlloc(nSize, kDataAlignment);
        if (ptr)
        {
            memset(ptr, 0, nSize);
            return ptr;
        }
    }

    return Calloc(nElementCount, nElementSize, nAllocationFlags);
}

void* EAHeap::Calloc(size_t nElementCount, size_t nElementSize, int nAllocationFlags)
{
    void* ptr = GeneralAllocator::Calloc(nElementCount, nElementSize, nAllocationFlags);
    size_t nSize = nElementCount * nElementSize;
    if (ptr)
    {
        return ptr;
    }

    if (m_parent)
    {
        ptr = m_parent->Calloc(nElementCount, nElementSize, nAllocationFlags);
    }
    if (!ptr && m_sibling)
    {
        ptr = m_sibling->Calloc(nElementCount, nElementSize, nAllocationFlags);
    }
    if (ptr)
    {
        return ptr;
    }

    WarnHeapFull(nSize);
    return ptr;
}

void EAHeap::Free(void* p)
{
    if (!p)
    {
        return;
    }

    ProtectedAllocPool* pool = s_protectedPoolManager->FindPoolForBlock(p);
    if (pool)
    {
        pool->Free(p);
        return;
    }

    EAHeap* heap = FindHeapForAddress(p);
    if (heap)
    {
        heap->GeneralAllocator::Free(p);
    }
}

void EAHeap::WarnHeapFull(size_t nSize)
{
    static EMutex warnHeapFullMutex;
    warnHeapFullMutex.Acquire(ESyncObject::kWaitForever);

    s_WarnHeapFullCount++;
    if (s_WarnHeapFullCount == 1)
    {
        s_WarnHeapFullFirstSize = nSize;
        s_WarnHeapFullFirstTime = _sysclock.GetSec();
        s_WarnHeapFullFirstThread = EThread::GetCurrentThreadId();
    }

    s_WarnHeapFullLastSize = nSize;
    s_WarnHeapFullLastTime = _sysclock.GetSec();
    s_WarnHeapFullLastThread = EThread::GetCurrentThreadId();

    warnHeapFullMutex.Release();
}

void EAHeap::Compact()
{
    PPMAutoMutex autoMutex(mpMutex);

    if (mnMaxFastBinChunkSize & kHaveFastChunks)
    {
        ClearFastBins();
    }
}

void EAHeap::Clear()
{
    m_numAllocated = 0;
    SetOption(kOptionEnableSystemAlloc, 0);
    SetOption(kOptionMMapMaxAllowed, 0);
}

EAHeap* EAHeap::FindHeapForAddress(const void* p) const
{
    if (FindCoreBlockForAddress(p))
    {
        return (EAHeap*)this;
    }

    if (m_parent)
    {
        EAHeap* pHeap = m_parent->FindHeapForAddress(p);
        if (pHeap)
        {
            return pHeap;
        }
    }

    if (m_sibling)
    {
        EAHeap* pHeap = m_sibling->FindHeapForAddress(p);
        if (pHeap)
        {
            return pHeap;
        }
    }

    return NULL;
}

size_t EAHeap::Trim() { return TrimCore(0); }

void EAHeap::AllocatorAssertionFailureFunction(const char*, void*) {}

void EAHeap::ResetPools()
{
    if (s_protectedPoolManager)
    {
        s_protectedPoolManager->ResetPools(s_poolBlocks);
    }
}

FPHeap::FPHeap(const char* name, void* core, size_t coreSize, EAHeap* parent, EAHeap* sibling)
    : m_baseHeap(name, core, coreSize, parent, sibling)
{
}

void* FPHeap::Malloc(size_t nSize, int nAllocationFlags)
{
    if (!nSize)
    {
        return NULL;
    }

    void* ptr = EAHeap::s_protectedPoolManager->AttemptPoolAlloc(nSize, EAHeap::kDataAlignment);
    if (ptr)
    {
        return ptr;
    }
    return m_baseHeap.Malloc(nSize, nAllocationFlags);
}

void FPHeap::Free(void* pAddress)
{
    if (pAddress)
    {
        m_baseHeap.Free(pAddress);
    }
}

void FPHeap::AllocatorAssertionFailureFunction(const char*, void*) {}

void* operator new(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void* operator new[](size_t size) { return MainHeap()->MallocWrapper(size, 0); }

void operator delete(void* address) { MainHeap()->Free(address); }

void operator delete[](void* address) { MainHeap()->Free(address); }

#if defined(EA_PLATFORM_PS2) || defined(EA_PLATFORM_REVOLUTION)
extern "C" void* malloc(size_t size) { return MainHeap()->MallocWrapper(size, 0); }

extern "C" void free(void* pAddress) { MainHeap()->Free(pAddress); }
#endif

void* operator new(size_t size, const char*) { return MainHeap()->MallocWrapper(size, 0); }

void* operator new[](size_t size, const char*) { return MainHeap()->MallocWrapper(size, 0); }

void* operator new(size_t size, const char*, int) { return MainHeap()->MallocWrapper(size, 0); }

void* operator new[](size_t size, const char*, int) { return MainHeap()->MallocWrapper(size, 0); }

void* operator new[](size_t size, const char*, int flags, unsigned int, const char*, int)
{ return MainHeap()->MallocWrapper(size, flags); }

void* operator new[](size_t size,
                     size_t alignment,
                     size_t alignmentOffset,
                     const char*,
                     int flags,
                     unsigned int,
                     const char*,
                     int)
{ return MainHeap()->MallocAlignedWrapper(size, alignment, alignmentOffset, flags); }

#pragma inline_depth(1)
