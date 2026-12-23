#ifndef COMMON_ENGINE_PS2_E_PS2DL_H
#define COMMON_ENGINE_PS2_E_PS2DL_H

#include <EABase/eabase.h>
#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/e_dl.h"

struct EPs2DLBuffer
{ EPs2DLBuffer* pNext; };

struct EPs2DLSegment
{
    EPs2DLSegment* pNext;
    unsigned int numMatrices;
    unsigned char matrixIndices[4];
    unsigned int size;
};

class EPs2DL : public EDL
{
public:
    static const int kSegmentSize = 4096;

    EPs2DL();
    virtual ~EPs2DL();
    void* operator new(size_t size) { return DMAHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { DMAHeap()->Free(p); }
    void Release();
    int GetMicroProgram() const { return m_microProgram; }

    static void DeletePending();
    static uint64_t GetLastPendingFrame();

    int m_numDmaTags;
    EPs2DLSegment* m_pBuffer;
    EPs2DLBuffer* m_pExtraBuffers;
    uint64_t m_frame;
    EPs2DL* m_pNextPending;

protected:
    static EPs2DL* s_pPending;
};

#endif
