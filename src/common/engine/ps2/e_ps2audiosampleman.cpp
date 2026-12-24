#include <string.h>
#include "common/engine/ps2/e_ps2audiosampleman.h"
#include "common/engine/ps2/e_ps2raudiosample.h"
#include "common/engine/ps2/ps2discfileman.h"
#include "common/base/core/e_automutex.h"
#include "common/base/core/e_file.h"

static const int kDefaultAdsr1 = 15;
static const int kDefaultAdsr2 = 8128;
static const int kLoopTrimSize = 64;

inline void ERSampledata::SetDefaultHeader(const char* pszName, unsigned int spuAddress)
{
    m_pHeader->m_spuAddress = spuAddress;
    m_pHeader->m_adsr1 = kDefaultAdsr1;
    m_pHeader->m_adsr2 = kDefaultAdsr2;
    m_pHeader->m_volumeLeft = SOUND_MAX_VOLUME;
    m_pHeader->m_volumeRight = SOUND_MAX_VOLUME;
    m_pHeader->m_pitch = SOUND_BASE_PITCH;
    strcpy(m_pHeader->m_name, pszName);
}

EPs2AudioSampleManager _ps2AudioSampleMan;
EAudioSampleManager* _pAudiosampleman;
static int s_numBadSamples = 0;

EAudioSampleManager::EAudioSampleManager() { _pAudiosampleman = this; }

EAudioSampleManager::~EAudioSampleManager() {}

EPs2SpuBlock::EPs2SpuBlock() : m_pPrev(NULL), m_pNext(NULL), m_pPrevFree(NULL), m_pNextFree(NULL), m_address(0) {}

EPs2AudioSampleManager::EPs2AudioSampleManager()
{
    m_bSeqAccess = true;
    m_pFreeSpuBlocks = NULL;
    m_pSpuBlocks = NULL;
}

EPs2AudioSampleManager::~EPs2AudioSampleManager() {}

void EPs2AudioSampleManager::Init(const char* szDataType)
{
    m_unknown3396 = 0;
    m_unknown3392 = 0;
    InitSpuMemory();
    EAudioSampleManager::Init(szDataType);
}

bool EPs2AudioSampleManager::GetSampleHeader(unsigned int id, EPs2VagHeader* pHeader)
{
    if (!HasIndex() || !HasIndexExtraData())
    {
        return false;
    }

    int index = FindInIndex(id);
    if (index == -1)
    {
        return false;
    }

    unsigned int data = *(const unsigned int*)(GetIndexExtraData() + index * GetIndexExtraSize());
    unsigned int headerIndex = (data >> kHeaderIndexShift) & kHeaderIndexMask;
    unsigned int dataSize = data & kDataSizeMask;

    const EPs2VagHeader* pHeaders = (const EPs2VagHeader*)(GetIndexExtraData() + GetIndexCount() * GetIndexExtraSize());
    *pHeader = pHeaders[headerIndex];
    pHeader->m_dataSize = dataSize;
    pHeader->m_looping = false;
    return true;
}

int EPs2AudioSampleManager::EstimateSampleLength(unsigned int id)
{
    EPs2VagHeader header;
    if (!GetSampleHeader(id, &header))
    {
        return -1;
    }

    return (int)(header.m_dataSize * (1000.0f * EPs2VagHeader::kSamplesPerBlock / EPs2VagHeader::kBlockSize)) /
           header.m_sampleRate;
}

bool EPs2AudioSampleManager::GetSampleFormat(unsigned int id, unsigned int& dataSize, unsigned int& sampleRate)
{
    EPs2VagHeader header;
    if (!GetSampleHeader(id, &header))
    {
        return false;
    }

    dataSize = header.m_dataSize;
    sampleRate = header.m_sampleRate;
    return true;
}

void EPs2AudioSampleManager::Shutdown() { EResourceManager::Shutdown(); }

void EPs2AudioSampleManager::LogSamplePlay(ERSampledata*) {}

bool EPs2AudioSampleManager::CanCache(EResource* pRes)
{
    if (pRes && ((ERSampledata*)pRes)->m_pHeader->m_spuAddress == kNoSampleAddress)
    {
        return false;
    }
    return true;
}

void EPs2AudioSampleManager::FreeSampleMemory(ERSampledata* pSample)
{
    if (pSample->m_pHeader->m_spuAddress != kNoSampleAddress)
    {
        FreeSpuMemory(pSample->m_pHeader->m_spuAddress);
        pSample->m_pHeader->m_spuAddress = kNoSampleAddress;
    }
}

EResource* EPs2AudioSampleManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    EPs2VagHeader header;
    EPs2SpuBlock* pBlock;
    unsigned int address;
    int dataSize = uLength - sizeof(EPs2VagHeader);
    int allocSize = (dataSize + kSpuAllocAlign - 1) & ~(kSpuAllocAlign - 1);

    ERSampledata* pSample;
    do
    {
        address = AllocSpuMemory(allocSize, &pBlock);
    } while (!address && _pAudiosampleman->GetUnreferencedResourceCount() && _pAudiosampleman->MakeSpace());

    if (address)
    {
        pSample = new ERSampledata;
        pSample->SetResId(id);

        bool bHeaderRead;
        if (!HasIndex() || !HasIndexExtraData())
        {
            bHeaderRead = pSample->Load(pFile, -1);
        }
        else if (!GetSampleHeader(id, &header))
        {
            bHeaderRead = pSample->Load(pFile, -1);
        }
        else
        {
            pSample->m_pHeader = new EPs2VagHeader;
            *pSample->m_pHeader = header;
            bHeaderRead = true;
        }

        uLength -= sizeof(EPs2VagHeader);
        if (!bHeaderRead)
        {
            FreeSpuMemory(address);
            pSample->SetDefaultHeader("Load Failed", kNoSampleAddress);
            pFile->Seek(uLength, EFile::ST_CURRENT);
        }
        else
        {
            pSample->m_pHeader->m_spuAddress = address;
            if (!pSample->m_pHeader->m_adsr1 && !pSample->m_pHeader->m_adsr2)
            {
                pSample->m_pHeader->m_adsr1 = kDefaultAdsr1;
                pSample->m_pHeader->m_adsr2 = kDefaultAdsr2;
            }

            if (!pSample->m_pHeader->m_volumeLeft && !pSample->m_pHeader->m_volumeRight)
            {
                pSample->m_pHeader->m_volumeLeft = SOUND_MAX_VOLUME;
                pSample->m_pHeader->m_volumeRight = SOUND_MAX_VOLUME;
            }

            if (!pSample->m_pHeader->m_pitch)
            {
                if (pSample->m_pHeader->m_sampleRate)
                {
                    pSample->m_pHeader->m_pitch =
                        (int)(pSample->m_pHeader->m_sampleRate * SOUND_BASE_PITCH) / SOUND_BASE_SAMPLE_RATE;
                }
                else
                {
                    pSample->m_pHeader->m_pitch = SOUND_BASE_PITCH;
                }
            }

            unsigned int size = allocSize < uLength ? allocSize : uLength;
            if (LoadToSpu(pFile, size, address, pSample->m_pHeader->m_looping) <= 0)
            {
                FreeSpuMemory(pSample->m_pHeader->m_spuAddress);
                pSample->m_pHeader->m_spuAddress = kNoSampleAddress;
            }
        }
    }
    else
    {
        pSample = new ERSampledata;
        pSample->SetResId(id);

        pSample->m_pHeader = new EPs2VagHeader;
        pSample->SetDefaultHeader("OUT OF SPU MEM", kNoSampleAddress);
        pFile->Seek(uLength, EFile::ST_CURRENT);
    }

    return pSample;
}

void EPs2AudioSampleManager::SetBadSample(ERSampledata* pSample)
{
    if (pSample)
    {
        FreeSampleMemory(pSample);
        pSample->SetNoSample("Bad Sample");
        s_numBadSamples++;
    }
}

int EPs2AudioSampleManager::LoadToSpu(EFile* pFile, int size, unsigned int address, bool bLooping)
{
    EPs2DiscReadRequest request;
    request.m_structSize = sizeof(request);
    request.m_fields = EPs2DiscFileInfo::kFieldMode | EPs2DiscFileInfo::kFieldOffset;
    request.m_mode = EPs2DiscFileInfo::kModeToSpu;
    request.m_offset = pFile->Tell();
    request.m_flags = EPs2DiscReadRequest::kFlag_Unknown8;
    request.m_handle = (unsigned int)pFile->GetSystemHandle();
    request.m_pBuffer = (char*)address;
    request.m_size = size;

    if (bLooping)
    {
        request.m_size = size - kLoopTrimSize;
        request.m_flags |= EPs2DiscReadRequest::kFlag_Unknown2 | EPs2DiscReadRequest::kFlag_Unknown4;
    }
    return _discFileMan.Read(request);
}

void EPs2AudioSampleManager::InitSpuMemory()
{
    EPs2SpuBlock* pFirst = new EPs2SpuBlock;
    m_pSpuBlocks = pFirst;
    EPs2SpuBlock* pFree = new EPs2SpuBlock;
    m_pFreeSpuBlocks = pFree;
    EPs2SpuBlock* pEnd = new EPs2SpuBlock;

    pFirst->m_pPrev = NULL;
    pFirst->m_pNext = pFree;
    pFirst->m_pNextFree = NULL;
    pFirst->m_pPrevFree = NULL;
    pFirst->m_address = SOUND_SPU_START_ADDRESS;

    pFree->m_pPrev = pFirst;
    pFree->m_pNext = pEnd;
    pFree->m_pNextFree = NULL;
    pFree->m_pPrevFree = NULL;
    pFree->m_address = kSpuHeapStart;

    pEnd->m_pPrev = pFree;
    pEnd->m_pNext = NULL;
    pEnd->m_pNextFree = NULL;
    pEnd->m_pPrevFree = NULL;
    pEnd->m_address = kSpuHeapEnd;
}

unsigned int EPs2AudioSampleManager::AllocSpuMemory(int size, EPs2SpuBlock** ppBlock)
{
    EPs2SpuBlock* pNewBlock = new EPs2SpuBlock;
    unsigned int address = 0;
    EPs2SpuBlock* pUnusedBlock = pNewBlock;
    EAutoMutex lock(m_dataMutex);

    EPs2SpuBlock* pBlock = m_pFreeSpuBlocks;
    *ppBlock = NULL;
    for (; pBlock; pBlock = pBlock->m_pNextFree)
    {
        int rest = pBlock->GetSize() - size;
        if (rest < 0)
        {
            continue;
        }

        if (rest == 0)
        {
            pBlock->UnlinkFree(m_pFreeSpuBlocks);
            pBlock->m_pNextFree = NULL;
            pBlock->m_pPrevFree = NULL;
            address = pBlock->m_address;
            *ppBlock = pBlock;
        }
        else
        {
            pUnusedBlock = NULL;
            pNewBlock->m_pPrev = pBlock;
            pNewBlock->m_pNext = pBlock->m_pNext;
            pNewBlock->m_pNextFree = NULL;
            pNewBlock->m_pPrevFree = NULL;
            pNewBlock->m_address = pBlock->m_address + rest;

            pBlock->m_pNext->m_pPrev = pNewBlock;
            pBlock->m_pNext = pNewBlock;
            ResortShrunkBlock(pBlock);
            address = pNewBlock->m_address;
            *ppBlock = pNewBlock;
        }
        break;
    }

    delete pUnusedBlock;
    return address;
}

void EPs2AudioSampleManager::ResortShrunkBlock(EPs2SpuBlock* pBlock)
{
    unsigned int size = pBlock->GetSize();
    EPs2SpuBlock* pSmaller = pBlock->m_pPrevFree;
    if (!pSmaller)
    {
        return;
    }

    do
    {
        if (pSmaller->GetSize() <= size)
        {
            if (pSmaller != pBlock->m_pPrevFree)
            {
                if ((pBlock->m_pPrevFree->m_pNextFree = pBlock->m_pNextFree) != NULL)
                {
                    pBlock->m_pNextFree->m_pPrevFree = pBlock->m_pPrevFree;
                }

                pBlock->m_pPrevFree = pSmaller;
                pBlock->m_pNextFree = pSmaller->m_pNextFree;
                pSmaller->m_pNextFree = pBlock;
                pBlock->m_pNextFree->m_pPrevFree = pBlock;
            }
            return;
        }

        pSmaller = pSmaller->m_pPrevFree;
    } while (pSmaller);

    if ((pBlock->m_pPrevFree->m_pNextFree = pBlock->m_pNextFree) != NULL)
    {
        pBlock->m_pNextFree->m_pPrevFree = pBlock->m_pPrevFree;
    }

    pBlock->m_pPrevFree = NULL;
    pBlock->m_pNextFree = m_pFreeSpuBlocks;
    if (pBlock->m_pNextFree)
    {
        m_pFreeSpuBlocks->m_pPrevFree = pBlock;
    }
    m_pFreeSpuBlocks = pBlock;
}

inline void EPs2AudioSampleManager::ResortGrownBlock(EPs2SpuBlock* pBlock)
{
    unsigned int size = pBlock->GetSize();
    EPs2SpuBlock* pLast;
    EPs2SpuBlock* pLarger = pBlock->m_pNextFree;
    if (!pLarger)
    {
        return;
    }

    do
    {
        if (pLarger->GetSize() >= size)
        {
            if (pLarger != pBlock->m_pNextFree)
            {
                pBlock->UnlinkFree(m_pFreeSpuBlocks);
                pBlock->m_pNextFree = pLarger;
                pBlock->m_pPrevFree = pLarger->m_pPrevFree;
                pLarger->m_pPrevFree = pBlock;
                pBlock->m_pPrevFree->m_pNextFree = pBlock;
            }
            return;
        }

        pLast = pLarger;
        pLarger = pLast->m_pNextFree;
    } while (pLarger);

    if (pBlock->m_pPrevFree)
    {
        pBlock->m_pPrevFree->m_pNextFree = pBlock->m_pNextFree;
    }
    else
    {
        m_pFreeSpuBlocks = pBlock->m_pNextFree;
    }
    pBlock->m_pNextFree->m_pPrevFree = pBlock->m_pPrevFree;

    pLast->m_pNextFree = pBlock;
    pBlock->m_pPrevFree = pLast;
    pBlock->m_pNextFree = NULL;
}

void EPs2AudioSampleManager::FreeSpuMemory(unsigned int address)
{
    EAutoMutex lock(m_dataMutex);

    EPs2SpuBlock* pBlock = m_pSpuBlocks;
    while (pBlock && pBlock->m_address != address)
    {
        pBlock = pBlock->m_pNext;
    }

    EPs2SpuBlock* pFreeBlock = pBlock;
    if (IsFree(pFreeBlock->m_pNext))
    {
        EPs2SpuBlock* pNext = pBlock->m_pNext;
        pBlock->m_pNext = pNext->m_pNext;
        pNext->m_pNext->m_pPrev = pBlock;
        pNext->UnlinkFree(m_pFreeSpuBlocks);
        delete pNext;
    }

    if (IsFree(pBlock->m_pPrev))
    {
        EPs2SpuBlock* pPrev = pBlock->m_pPrev;
        pPrev->m_pNext = pBlock->m_pNext;
        pBlock->m_pNext->m_pPrev = pPrev;
        delete pBlock;
        pFreeBlock = pPrev;
    }
    else
    {
        pBlock->m_pNextFree = m_pFreeSpuBlocks;
        if (pBlock->m_pNextFree)
        {
            pBlock->m_pNextFree->m_pPrevFree = pBlock;
        }
        m_pFreeSpuBlocks = pBlock;
    }

    ResortGrownBlock(pFreeBlock);
}
