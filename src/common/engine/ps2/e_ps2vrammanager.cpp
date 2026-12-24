#include "common/engine/ps2/e_ps2vrammanager.h"

TGrowPool<EPs2VramBlock> EPs2VramManager::s_blockPool;

EPs2VramManager::EPs2VramManager() : m_blockFreed(1)
{
    m_largestAvailable = -1;
    m_waitingSize = 0;
    m_unknown92 = 0;
}

EPs2VramManager::~EPs2VramManager() { m_blocks.DeleteAll(); }

void EPs2VramManager::Init(unsigned int start, unsigned int size)
{
    Lock();

    m_largestFree = 0;
    unsigned int alignedStart = (start + kPageSize - 1) & ~(kPageSize - 1);
    unsigned int padding = alignedStart - start;
    if (padding < size)
    {
        unsigned int alignedSize = (size - padding) & ~(kPageSize - 1);
        if (alignedSize)
        {
            m_largestFree = alignedSize;

            EPs2VramBlock* pBlock = new EPs2VramBlock;
            pBlock->address = alignedStart;
            pBlock->size = alignedSize;
            m_largestFree = alignedSize;
            pBlock->flags = EPs2VramBlock::kFree | EPs2VramBlock::kValid;
            m_blocks.AddTail(pBlock);
            m_freeBlocks.AddTail(pBlock);
        }
    }
    m_largestAvailable = FindLargestAvailable();

    Unlock();
}

EPs2VramBlock* EPs2VramManager::Alloc(const EPs2VramDef& def)
{
    EPs2VramBlock* pBlock;
    if (def.wait)
    {
        m_blockFreed.Reset();
        do
        {
            Lock();
            pBlock = AllocBlock(def);
            bool failed = !pBlock;
            if (failed)
            {
                m_waitingSize = def.size;
            }
            else
            {
                m_waitingSize = 0;
            }
            Unlock();

            if (failed)
            {
                m_blockFreed.Wait();
            }
        } while (!pBlock);
    }
    else
    {
        Lock();
        pBlock = AllocBlock(def);
        Unlock();
    }
    return pBlock;
}

EPs2VramBlock* EPs2VramManager::AllocBlock(const EPs2VramDef& def)
{
    unsigned int alignment = def.alignToPage ? kPageSize : kBlockSize;
    unsigned int mask = alignment - 1;
    unsigned int size = (def.size + alignment - 1) & ~mask;
    EPs2VramBlock* pBlock;
    if (size > m_largestFree)
    {
        if (m_unlockedBlocks.IsEmpty())
        {
            return NULL;
        }
        pBlock = NULL;
    }
    else
    {
        unsigned int largestFree = 0;
        pBlock = m_freeBlocks.Head();
        while (pBlock && !pBlock->CanHold(size, alignment))
        {
            if (largestFree < pBlock->size)
            {
                largestFree = pBlock->size;
            }
            pBlock = pBlock->pNext;
        }
        if (!pBlock)
        {
            m_largestFree = largestFree;
        }
    }

    if (!pBlock)
    {
        EPs2VramBlock* pNext;
        for (EPs2VramBlock* pUnlocked = m_unlockedBlocks.Head(); pUnlocked; pUnlocked = pNext)
        {
            pNext = pUnlocked->pNext;
            m_unlockedBlocks.Remove(pUnlocked);
            FreeBlock(pUnlocked);
            if (pUnlocked->CanHold(size, alignment))
            {
                pBlock = pUnlocked;
                break;
            }
        }
    }

    if (pBlock)
    {
        unsigned int padding = ((pBlock->address + mask) & ~mask) - pBlock->address;
        if (padding)
        {
            EPs2VramBlock* pPadding = new EPs2VramBlock;
            *pPadding = *pBlock;
            pPadding->size = padding;
            pBlock->size -= padding;
            pBlock->address += padding;
            m_blocks.InsertBefore(pBlock, pPadding);
            m_freeBlocks.AddHead(pPadding);
            Merge(pPadding, pPadding->pPrevAddress);
        }

        if (pBlock->size > size)
        {
            EPs2VramBlock* pRemainder = pBlock;
            pBlock = new EPs2VramBlock;
            pBlock->address = pRemainder->address;
            pRemainder->address += size;
            pRemainder->size -= size;
            m_blocks.InsertBefore(pRemainder, pBlock);
        }
        else
        {
            m_freeBlocks.Remove(pBlock);
        }

        pBlock->flags = EPs2VramBlock::kValid;
        pBlock->size = size;
        pBlock->locked = true;
        pBlock->pfnDiscard = def.pfnDiscard;
        pBlock->pDiscardParam = def.pDiscardParam;
        m_lockedBlocks.AddTail(pBlock);
        return pBlock;
    }
    return NULL;
}

void EPs2VramManager::Merge(EPs2VramBlock* pBlock, EPs2VramBlock* pNeighbor)
{
    if (pNeighbor && (pNeighbor->flags & EPs2VramBlock::kFree))
    {
        if (pNeighbor->address < pBlock->address)
        {
            pBlock->address = pNeighbor->address;
        }
        pBlock->size += pNeighbor->size;

        m_blocks.Remove(pNeighbor);
        m_freeBlocks.Remove(pNeighbor);
        pNeighbor->flags = 0;
        delete pNeighbor;
    }
}

void EPs2VramManager::FreeBlock(EPs2VramBlock* pBlock)
{
    if (pBlock->pfnDiscard)
    {
        pBlock->pfnDiscard(pBlock->pDiscardParam);
    }

    Merge(pBlock, pBlock->pPrevAddress);
    Merge(pBlock, pBlock->pNextAddress);

    pBlock->flags |= EPs2VramBlock::kFree;
    if (m_largestFree < pBlock->size)
    {
        m_largestFree = pBlock->size;
    }
    m_freeBlocks.AddHead(pBlock);
}

void EPs2VramManager::Free(EPs2VramBlock* pBlock, bool lock)
{
    if (!pBlock)
    {
        return;
    }

    if (lock)
    {
        Lock();
    }

    if (pBlock->locked)
    {
        pBlock->locked = false;
        m_lockedBlocks.Remove(pBlock);
    }
    else
    {
        m_unlockedBlocks.Remove(pBlock);
    }
    FreeBlock(pBlock);

    WakeWaitingAlloc(pBlock, lock);
}

void EPs2VramManager::WakeWaitingAlloc(EPs2VramBlock* pBlock, bool unlock)
{
    if (m_waitingSize)
    {
        bool enough = true;
        unsigned int size = pBlock->size;
        if (size < m_waitingSize)
        {
            enough = false;
            for (EPs2VramBlock* p = pBlock->pPrevAddress; p && !p->locked; p = p->pPrevAddress)
            {
                size += p->size;
                if (size >= m_waitingSize)
                {
                    enough = true;
                    break;
                }
            }

            if (!enough)
            {
                for (EPs2VramBlock* p = pBlock->pNextAddress; p && !p->locked; p = p->pNextAddress)
                {
                    size += p->size;
                    if (size >= m_waitingSize)
                    {
                        enough = true;
                        break;
                    }
                }
            }
        }

        if (enough)
        {
            if (unlock)
            {
                Unlock();
            }
            m_blockFreed.Signal();
            return;
        }
    }

    if (unlock)
    {
        Unlock();
    }
}

void EPs2VramManager::LockBlock(EPs2VramBlock* pBlock)
{
    Lock();
    if (!pBlock->locked)
    {
        pBlock->locked = true;
        m_unlockedBlocks.Remove(pBlock);
        m_lockedBlocks.AddTail(pBlock);
    }
    Unlock();
}

void EPs2VramManager::UnlockBlock(EPs2VramBlock* pBlock)
{
    if (!pBlock)
    {
        return;
    }

    Lock();
    if (pBlock->locked)
    {
        pBlock->locked = false;
        m_lockedBlocks.Remove(pBlock);
        m_unlockedBlocks.AddTail(pBlock);
    }
    WakeWaitingAlloc(pBlock, true);
}

void EPs2VramManager::DiscardUnlockedBlocks()
{
    EPs2VramBlock* pNext;
    for (EPs2VramBlock* pBlock = m_unlockedBlocks.Head(); pBlock; pBlock = pNext)
    {
        pNext = pBlock->pNext;
        m_unlockedBlocks.Remove(pBlock);
        FreeBlock(pBlock);
    }
}

void EPs2VramManager::DiscardAll()
{
    Lock();
    DiscardUnlockedBlocks();
    Unlock();
}

int EPs2VramManager::FindLargestAvailable()
{
    int largest = 0;
    int size = 0;
    for (EPs2VramBlock* pBlock = m_blocks.Head(); pBlock; pBlock = pBlock->pNextAddress)
    {
        if (pBlock->locked && !(pBlock->flags & EPs2VramBlock::kFree))
        {
            if (largest < size)
            {
                largest = size;
            }
            size = 0;
        }
        else
        {
            size += pBlock->size;
        }
    }
    if (largest < size)
    {
        largest = size;
    }
    return largest;
}

int EPs2VramManager::GetLargestAvailable()
{
    Lock();
    int largest = FindLargestAvailable();
    Unlock();
    return largest;
}

void EPs2VramManager::UpdateLargestAvailable()
{
    Lock();
    DiscardUnlockedBlocks();
    m_largestAvailable = FindLargestAvailable();
    Unlock();
}

void EPs2VramManager::DebugPrint()
{
    for (EPs2VramBlock* pBlock = m_blocks.Head(); pBlock; pBlock = pBlock->pNextAddress) {}
}
