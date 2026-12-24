#ifndef COMMON_ENGINE_PS2_E_PS2VRAMMANAGER_H
#define COMMON_ENGINE_PS2_E_PS2VRAMMANAGER_H

#include <stddef.h>
#include "common/base/core/e_event.h"
#include "common/base/core/e_growpool.h"
#include "common/base/core/e_linkedlist.h"
#include "common/base/core/e_mutex.h"

typedef void (*EPs2VramDiscardCallback)(void* pParam);

struct EPs2VramDef
{
    EPs2VramDef()
    {
        size = 0;
        pDiscardParam = NULL;
        name = NULL;
        pfnDiscard = NULL;
        wait = false;
        alignToPage = true;
    }

    unsigned int size;
    EPs2VramDiscardCallback pfnDiscard;
    void* pDiscardParam;
    bool wait;
    bool alignToPage;
    const char* name;
};

struct EPs2VramBlock
{
    enum Flags
    {
        kFree = 1 << 0,
        kValid = 1 << 1
    };

    void* operator new(size_t size);
    void operator delete(void* p);
    bool CanHold(unsigned int neededSize, unsigned int alignment) const;

    unsigned int flags;
    unsigned int address;
    unsigned int size;
    bool locked;
    EPs2VramDiscardCallback pfnDiscard;
    void* pDiscardParam;
    EPs2VramBlock* pPrevAddress;
    EPs2VramBlock* pNextAddress;
    EPs2VramBlock* pPrev;
    EPs2VramBlock* pNext;
};

class EPs2VramManager
{
public:
    static const unsigned int kPageSize = 8192;
    static const unsigned int kBlockSize = 256;
    static const unsigned int kBlocksPerPage = kPageSize / kBlockSize;

    static unsigned int AlignUp(unsigned int value, unsigned int alignment)
    {
        unsigned int mask = alignment - 1;
        return (value + mask) & ~mask;
    }

    EPs2VramManager();
    ~EPs2VramManager();
    void Init(unsigned int start, unsigned int size);
    EPs2VramBlock* Alloc(const EPs2VramDef& def);
    void Free(EPs2VramBlock* pBlock, bool lock);
    void LockBlock(EPs2VramBlock* pBlock);
    void UnlockBlock(EPs2VramBlock* pBlock);
    void DiscardAll();
    void UpdateLargestAvailable();
    int GetLargestAvailable();
    void DebugPrint();
    void Lock() { m_mutex.Lock(); }
    void Unlock() { m_mutex.Unlock(); }

protected:
    typedef TLinkedList<EPs2VramBlock, offsetof(EPs2VramBlock, pPrevAddress), offsetof(EPs2VramBlock, pNextAddress)>
        AddressList;
    typedef TLinkedList<EPs2VramBlock, offsetof(EPs2VramBlock, pPrev), offsetof(EPs2VramBlock, pNext)> BlockList;

    EPs2VramBlock* AllocBlock(const EPs2VramDef& def);
    void Merge(EPs2VramBlock* pBlock, EPs2VramBlock* pNeighbor);
    void FreeBlock(EPs2VramBlock* pBlock);
    void WakeWaitingAlloc(EPs2VramBlock* pBlock, bool unlock);
    void DiscardUnlockedBlocks();
    int FindLargestAvailable();

    EMutex m_mutex;
    EEvent m_blockFreed;
    volatile unsigned int m_waitingSize;
    AddressList m_blocks;
    BlockList m_unlockedBlocks;
    BlockList m_freeBlocks;
    BlockList m_lockedBlocks;
    unsigned int m_largestFree;
    int m_unknown84;
    int m_largestAvailable;
    int m_unknown92;

    static TGrowPool<EPs2VramBlock> s_blockPool;

    friend struct EPs2VramBlock;
};

inline void* EPs2VramBlock::operator new(size_t size) { return EPs2VramManager::s_blockPool.Alloc(); }

inline void EPs2VramBlock::operator delete(void* p) { EPs2VramManager::s_blockPool.Free((EPs2VramBlock*)p); }

inline bool EPs2VramBlock::CanHold(unsigned int neededSize, unsigned int alignment) const
{
    if (size < neededSize)
    {
        return false;
    }

    if (size >= EPs2VramManager::AlignUp(address, alignment) - address + neededSize)
    {
        return true;
    }
    return false;
}

#endif
