#ifndef COMMON_BASE_CORE_E_CHUNKPOOL_H
#define COMMON_BASE_CORE_E_CHUNKPOOL_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

template <class T, int kChunkSize>
class TChunkPool
{
public:
    TChunkPool() : m_pChunks(NULL), m_pFreeItems(NULL) {}
    ~TChunkPool() { FreeChunks(); }

    void* Alloc()
    {
        Item* pItem = m_pFreeItems;
        if (!pItem)
        {
            AllocChunk();
            pItem = m_pFreeItems;
        }
        m_pFreeItems = m_pFreeItems->pNext;
        return pItem;
    }

    void Free(void* p)
    {
        Item* pItem = (Item*)p;
        pItem->pNext = m_pFreeItems;
        m_pFreeItems = pItem;
    }

protected:
    union Item
    {
        Item* pNext;
        char data[sizeof(T)];
    };

    struct Chunk
    {
        Chunk* pNext;
        Item items[kChunkSize];
    };

    void AllocChunk()
    {
        Chunk* pChunk = (Chunk*)MainHeap()->MallocWrapper(sizeof(Chunk), 0);
        pChunk->pNext = m_pChunks;
        m_pChunks = pChunk;

        Item* pItem = pChunk->items;
        for (int i = 0; i < kChunkSize - 1; i++, pItem++)
        {
            pItem->pNext = pItem + 1;
        }
        pItem->pNext = m_pFreeItems;
        m_pFreeItems = pChunk->items;
    }

    void FreeChunks()
    {
        while (Chunk* pChunk = m_pChunks)
        {
            m_pChunks = pChunk->pNext;
            MainHeap()->Free(pChunk);
        }
        m_pFreeItems = NULL;
    }

    int m_unknown0;
    Chunk* m_pChunks;
    Item* m_pFreeItems;
};

#endif
