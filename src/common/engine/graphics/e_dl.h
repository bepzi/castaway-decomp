#ifndef COMMON_ENGINE_GRAPHICS_E_DL_H
#define COMMON_ENGINE_GRAPHICS_E_DL_H

#include <stddef.h>
#include "common/base/core/e_nodelist.h"
#include "common/base/core/e_allocgroup.h"
#include "common/base/core/fastallocpool.h"

struct EDLEntry;
class ETexture;
class ProtectedAllocPool;

class EDL
{
private:
    friend class ERC;
    friend class ENgcScheduler;
    friend class ENgcRC;
    friend class ENgcRenderer;

public:
    virtual ~EDL();
    EDL(int segmentSize);
    void Validate();
    void* operator new(size_t size);
    void operator delete(void* p);

    EAllocGroup m_allocGroup;
    EAllocGroup m_flushableAllocGroup;

protected:
    TNodeList<ETexture*> m_textureRefs;
    TNodeList<EDL*> m_dlRefs;
    EDLEntry* m_pStart;
    bool m_terminated;
    int m_type;
    int m_nVerts;
    int m_stripSum;
    int m_nStrips;

public:
    int m_matricesUsed;
};

static const int kNumPoolDLs = 650;

extern unsigned char g_dlPoolBuffer[kNumPoolDLs * sizeof(EDL) + kPoolBufferAlign];
extern ProtectedAllocPool g_poolDL;

#endif
