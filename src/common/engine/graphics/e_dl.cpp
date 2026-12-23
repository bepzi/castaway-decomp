#include <stddef.h>
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_dl.h"
#include "common/base/core/e_allocgroup.h"
#include "common/base/core/fastallocpool.h"

unsigned char g_dlPoolBuffer[kNumPoolDLs * sizeof(EDL) + kPoolBufferAlign];
ProtectedAllocPool g_poolDL("EDL",
                            (void*)(((unsigned int)g_dlPoolBuffer + kPoolBufferAlign - 1) & ~(kPoolBufferAlign - 1)),
                            sizeof(EDL),
                            kNumPoolDLs);

EDL::EDL(int segmentSize) : m_allocGroup(segmentSize), m_flushableAllocGroup(segmentSize)
{
    m_pStart = NULL;
    m_type = 0;
    m_nVerts = 0;
    m_nStrips = 0;
    m_stripSum = 0;
#if defined(EA_PLATFORM_PS2)
    m_unknown68 = 0;
    m_microProgram = -1;
    m_vertexFlags = -1;
#endif
    m_allocGroup.SetAllocHeap(MainHeap());
    m_flushableAllocGroup.SetAllocHeap(MainHeap());
    m_terminated = false;
}

EDL::~EDL() {}

void EDL::Validate()
{
    m_allocGroup.Validate();
    m_flushableAllocGroup.Validate();

    for (NLIteratorPtrType* ti = m_textureRefs.Head(); ti; ti = m_textureRefs.Next(ti))
    {
        ETexture* pTex = m_textureRefs.GetData(ti);
        if (pTex)
        {
            pTex->Validate();
        }
    }

    for (NLIteratorPtrType* dli = m_dlRefs.Head(); dli; dli = m_dlRefs.Next(dli))
    {
        EDL* pDL = m_dlRefs.GetData(dli);
        pDL->Validate();
    }
}

void* EDL::operator new(size_t size)
{
    void* p = g_poolDL.Alloc();
    if (p)
    {
        return p;
    }
    return MainHeap()->MallocWrapper(size, 0);
}

void EDL::operator delete(void* p)
{
    if (g_poolDL.BlockIsInPool(p))
    {
        g_poolDL.Free(p);
    }
    else
    {
        MainHeap()->Free(p);
    }
}
