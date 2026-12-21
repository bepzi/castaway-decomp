#ifndef TARGET_GAME_SIMULATOR_UTILITY_MHANDLE_H
#define TARGET_GAME_SIMULATOR_UTILITY_MHANDLE_H

#include <string.h>
#include "common/base/e_standard_heap.h"

namespace Memory
{
    struct HandleNode
    {
        unsigned int allocSize;
        void* ptr;
        bool owned;
    };

    inline int Error() { return 0; }
    inline Memory::HandleNode* HAlloc_nodbg(int size)
    {
        HandleNode* ptr = (HandleNode*)MainHeap()->MallocWrapper(sizeof(*ptr), 0);
        ptr->allocSize = size;
        ptr->ptr = size ? MainHeap()->MallocWrapper(size, 0) : NULL;
        ptr->owned = true;
        return ptr;
    }
    inline Memory::HandleNode* HDuplicate_nodbg(Memory::HandleNode* mem)
    {
        HandleNode* ptr = (HandleNode*)MainHeap()->MallocWrapper(sizeof(*ptr), 0);
        ptr->allocSize = mem ? mem->allocSize : 0;
        ptr->ptr = mem ? mem->ptr : NULL;
        ptr->owned = false;
        return ptr;
    }
    inline int HSetSize_nodbg(Memory::HandleNode* mem, unsigned int newSize)
    {
        void* p = newSize ? MainHeap()->MallocWrapper(newSize, 0) : NULL;
        memcpy(p, mem->ptr, newSize < mem->allocSize ? newSize : mem->allocSize);
        if (mem->owned)
        {
            MainHeap()->Free(mem->ptr);
        }
        mem->ptr = p;
        mem->allocSize = newSize;
        mem->owned = true;
        return 0;
    }
    inline void HFree(Memory::HandleNode* mem)
    {
        if (mem)
        {
            if (mem->owned)
            {
                MainHeap()->Free(mem->ptr);
            }
            MainHeap()->Free(mem);
        }
    }
    inline unsigned int HGetSize(Memory::HandleNode* h)
    {
        if (h)
            return h->allocSize;
        return 0;
    }
    inline bool HIsOwner(Memory::HandleNode* mem)
    {
        bool b = false;
        if (mem && mem->owned)
        {
            b = true;
        }
        return b;
    }
    inline unsigned char* HLock(Memory::HandleNode* h) { return (unsigned char*)h->ptr; }
    inline void HUnlock(Memory::HandleNode*) {}
} // namespace Memory

#endif
