#include "common/base/e_standard_heap.h"
#include "common/base/core/e_allocgroup.h"

#if defined(EA_PLATFORM_REVOLUTION)
static const int kSegmentAlignment = 32;
#else
static const int kSegmentAlignment = 16;
#endif

EAllocGroup::EAllocGroup(int segmentSize)
{
    m_segmentSize = segmentSize;
    m_pos = segmentSize * 2;
    m_allocHeap = MainHeap();
}

void EAllocGroup::SetAllocHeap(EAHeap* allocHeap) { m_allocHeap = allocHeap; }

void* EAllocGroup::Alloc(size_t size, int alignment)
{
    if (size >= m_segmentSize || alignment > kSegmentAlignment)
    {
        void* pData = m_allocHeap->MallocAlignedWrapper(size, alignment, 0, 0);
        if (pData)
        {
            m_allocList.AddHead(pData);
        }
        return pData;
    }

    int alignmentMinus1 = alignment - 1;
    int pos = (m_pos + alignmentMinus1) & ~alignmentMinus1;
    int newPos = pos + size;
    if (newPos >= m_segmentSize)
    {
        void* pSeg = m_allocHeap->MallocAlignedWrapper(m_segmentSize, kSegmentAlignment, 0, 0);
        if (pSeg)
        {
            m_allocList.AddTail(pSeg);
            m_pos = size;
        }
        return pSeg;
    }

    void* pData = (char*)ENodeList::GetData(m_allocList.Tail()) + pos;
    m_pos = newPos;
    return pData;
}

void EAllocGroup::Validate() {}

void EAllocGroup::DeallocateAll()
{
    NLIteratorPtrType* i = m_allocList.Tail();
    while (i)
    {
        m_allocHeap->Free((void*)ENodeList::GetData(i));
        i = ENodeList::Last(i);
    }

    m_allocList.RemoveAll();
    m_pos = m_segmentSize * 2;
}

void EAllocGroup::MoveContents(EAllocGroup& source)
{
    NLIteratorPtrType* i = m_allocList.Tail();
    while (i)
    {
        m_allocHeap->Free((void*)ENodeList::GetData(i));
        i = ENodeList::Last(i);
    }

    m_allocList.RemoveAll();
    m_pos = m_segmentSize * 2;

    m_pos = source.m_pos;
    m_segmentSize = source.m_segmentSize;
    m_allocHeap = source.m_allocHeap;
    source.m_pos = m_segmentSize * 2;
    m_allocList.MoveContents(source.m_allocList);
}

void EAllocGroup::RemoveAllocExternal(void* pData)
{
    NLIteratorPtrType* i = m_allocList.Search(pData);
    if (i)
    {
        m_allocList.Remove(i);
    }
}
