#ifndef COMMON_ENGINE_PS2_E_PS2AUDIOSAMPLEMAN_H
#define COMMON_ENGINE_PS2_E_PS2AUDIOSAMPLEMAN_H

#include "common/engine/manager/e_audiosampleman.h"

struct EPs2VagHeader;

struct EPs2SpuBlock
{
    EPs2SpuBlock();
    void* operator new(size_t size) { return _pAudiosampleman->Alloc(size, 8); }
    void operator delete(void* p) { _pAudiosampleman->Free(p); }
    unsigned int GetSize() const { return m_pNext->m_address - m_address; }

    void UnlinkFree(EPs2SpuBlock*& pFirstFree)
    {
        if (m_pPrevFree)
        {
            m_pPrevFree->m_pNextFree = m_pNextFree;
        }
        else
        {
            pFirstFree = m_pNextFree;
        }
        if (m_pNextFree)
        {
            m_pNextFree->m_pPrevFree = m_pPrevFree;
        }
    }

    EPs2SpuBlock* m_pPrev;
    EPs2SpuBlock* m_pNext;
    EPs2SpuBlock* m_pPrevFree;
    EPs2SpuBlock* m_pNextFree;
    unsigned int m_address;
};

class EPs2AudioSampleManager : public EAudioSampleManager
{
public:
    static const unsigned int kNoSampleAddress = 0x5000;

    EPs2AudioSampleManager();
    virtual ~EPs2AudioSampleManager();
    virtual void Init(const char* szDataType);
    virtual void Shutdown();
    virtual bool CanCache(EResource* pRes);
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
    virtual int EstimateSampleLength(unsigned int id);
    void LogSamplePlay(ERSampledata* pSample);
    void FreeSpuMemory(unsigned int address);
    void FreeSampleMemory(ERSampledata* pSample);
    void SetBadSample(ERSampledata* pSample);
    bool GetSampleFormat(unsigned int id, unsigned int& dataSize, unsigned int& sampleRate);

private:
    static const unsigned int kSpuHeapStart = 0x25040;
    static const unsigned int kSpuHeapEnd = 0x1fffc0;
    static const int kSpuAllocAlign = 4096;

    static const unsigned int kDataSizeMask = 0xffffff;
    static const int kHeaderIndexShift = 24;
    static const int kHeaderIndexMask = 0x7f;

    bool GetSampleHeader(unsigned int id, EPs2VagHeader* pHeader);
    int LoadToSpu(EFile* pFile, int size, unsigned int address, bool bLooping);
    void InitSpuMemory();
    unsigned int AllocSpuMemory(int size, EPs2SpuBlock** ppBlock);
    void ResortShrunkBlock(EPs2SpuBlock* pBlock);
    void ResortGrownBlock(EPs2SpuBlock* pBlock);

    bool IsFree(const EPs2SpuBlock* pBlock) const
    { return pBlock->m_pNextFree || pBlock->m_pPrevFree || pBlock == m_pFreeSpuBlocks; }

    EPs2SpuBlock* m_pSpuBlocks;
    EPs2SpuBlock* m_pFreeSpuBlocks;
    int m_unknown3392;
    int m_unknown3396;
};

extern EPs2AudioSampleManager _ps2AudioSampleMan;

#endif
