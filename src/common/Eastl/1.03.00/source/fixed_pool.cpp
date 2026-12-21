// common/Eastl/1.03.00/source/fixed_pool.cpp
// Object: common/Eastl/1.03.00/source/fixed_pool.cpp

#include <EASTL/internal/fixed_pool.h>

namespace eastl
{

    void fixed_pool_base::init(void* pMemory, size_t memorySize, size_t nodeSize,
                               size_t alignment, size_t /*alignmentOffset*/)
    {
        // Make sure alignment is a valid value.
        if(alignment < 1)
            alignment = 1;

        // The node size must be at least as big as a Link, which itself is sizeof(void*).
        if(nodeSize < sizeof(Link))
            nodeSize = ((sizeof(Link) + (alignment - 1))) & ~(alignment - 1);

        // If the user passed in a memory size that wasn't a multiple of the node size,
        // we need to chop down the memory size so that the last node is a whole node.
        memorySize = (memorySize / nodeSize) * nodeSize;

        mpHead = (Link*)(((uintptr_t)pMemory + (alignment - 1)) & ~(alignment - 1));

        Link* const pEnd = (Link*)((uintptr_t)pMemory + memorySize - nodeSize);
        Link* pCurrent;

        for(pCurrent = mpHead; pCurrent < pEnd; pCurrent = pCurrent->mpNext)
            pCurrent->mpNext = (Link*)((uintptr_t)pCurrent + nodeSize);

        pCurrent->mpNext = NULL;
    }

} // namespace eastl
