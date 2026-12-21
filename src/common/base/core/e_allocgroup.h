#ifndef COMMON_BASE_CORE_E_ALLOCGROUP_H
#define COMMON_BASE_CORE_E_ALLOCGROUP_H

#include "common/base/core/e_nodelist.h"

class EAHeap;

class EAllocGroup
{
public:
    EAllocGroup(int segmentSize = 0x1000);
    void SetAllocHeap(EAHeap* allocHeap);
    void* Alloc(size_t size, int alignment);
    void Validate();
    void DeallocateAll();
    void MoveContents(EAllocGroup& source);
    void RemoveAllocExternal(void* pData);
    ~EAllocGroup() { DeallocateAll(); }

    friend class ERC;
    friend class ENgcRenderer;

protected:
    TNodeList<void*> m_allocList;
    EAHeap* m_allocHeap;
    int m_segmentSize;
    int m_pos;
};

#endif
