#include "target/game/simulator/core/nghresfile.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "common/engine/core/e_app.h"
#include "target/game/simulator/utility/mhandle.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "common/engine/utility/e_memorycard.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_resloader.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/base/core/e_sleep.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngctextureutil.h"
#elif defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/core/e_string.h"
#include "globs.h"
#include "common/engine/utility/lzsscompressor.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/utility/swizzle.h"

static const int kVersion10NumHouses = 27;
static const int kVersion11NumHouses = kLotCount;
static const int kNumThumbnails = 6;
static const int kNumModifiableFamilies = 6;
static const int kNumSimsPerFamily = 6;
static const int kHouseHeaderReadSize = 1024;
static const int kNumNghHostEntries = 1;
static const int kNumHostEntriesPerHouse = 2;
static const int kOpenRetryDelayMS = 10;

#if defined(EA_PLATFORM_REVOLUTION)
const char* NghResFile::s_saveFileName = "SaveGame";
#else
const char* NghResFile::s_saveFileName = "TSC5SV";
const char* NghResFile::s_configFileName = "Config";
#endif

const int NghResFile::s_nghIndex[kNghResCount] = { 'NGBH', 'NBRS', 'TATT', 'FAMI' };
const int NghResFile::s_houseIndex[kHouseResCount] = { 'SIMI', 'HOUS', 'Arry', 'objt', 'ObjM', 'DUMP' };
const int NghResFile::s_userIndex[kUserResCount] = { 'User', 'thmb' };
const char NghResFile::s_ValidationValue[] = "VALID SAVE GAME";

NghSection NghResFile::s_nghSectionLayout11[7] = {
    { 1, 16384, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 8192, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 8192, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 40960, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { kNumThumbnails, 2048, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { kVersion11NumHouses, 32768, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 0, 0, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
};

NghSection NghResFile::s_nghSectionLayout10[7] = {
    { 1, 16384, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 8192, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 8192, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 1, 40960, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { kNumThumbnails, 2048, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { kVersion10NumHouses, 32768, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
    { 0, 0, 0, 0, NghResFile::RegistryNullId, NghResFile::SectionNullId },
};

NghLayout s_nghLayout11(NghLayout::kVersion11,
                        NghResFile::s_nghSectionLayout11,
                        kVersion11NumHouses,
                        kNumThumbnails,
                        kNumModifiableFamilies,
                        kNumSimsPerFamily);
NghLayout s_nghLayout10(NghLayout::kVersion10,
                        NghResFile::s_nghSectionLayout10,
                        kVersion10NumHouses,
                        kNumThumbnails,
                        1,
                        kNumSimsPerFamily);

#if defined(EA_PLATFORM_REVOLUTION)
const char* NghResFile::s_configFileName = NghResFile::s_saveFileName;
#endif

unsigned int NghResFile::m_uBothSectionChecksum = 0;
unsigned int NghResFile::m_uLastBothSectionChecksum = 0;
unsigned int NghResFile::s_nNumThumbnails = kNumThumbnails;
unsigned int NghResFile::s_nNumHouses = kLotCount;
unsigned int NghResFile::s_nNumModifiableFamilies = kNumModifiableFamilies;
unsigned int NghResFile::s_nNumSimsPerFamily = kNumSimsPerFamily;

NghResFile::NghResFile() : m_nSourceType(SOURCE_DISK)
{
    m_bStoreChecksum = true;
    m_uCurrentHouse = 0;
    m_ppNghWriteInfo = NULL;
    m_ppHouseWriteInfo = NULL;
    m_ppUserWriteInfo = NULL;
    m_pLastGetByIndexNode = NULL;
    m_pMemoryCardCache = NULL;
    m_pThumbGUID = NULL;
    m_pLayout = NULL;
    m_bConvertingFromV10ToV11 = false;
    m_pMemoryCardCache = new MemoryCardCache;
    m_pLayout = &s_nghLayout11;
    Init();
}

NghResFile::~NghResFile()
{
    reset();
    delete[] m_ppNghWriteInfo;
    delete[] m_ppUserWriteInfo;

    for (unsigned int i = 0; i < s_nNumHouses; i++)
    {
        delete[] m_ppHouseWriteInfo[i];
    }

    delete[] m_ppHouseWriteInfo;
    delete[] m_pThumbGUID;
    SAFE_DELETE(m_pMemoryCardCache);
}

int NghResFile::Create(const StringBuffer&)
{
    reset();
    return 0;
}

int NghResFile::Delete(const StringBuffer&) { return 0; }

int NghResFile::Open(const StringBuffer&) { return 0; }

int NghResFile::CloseForReopen() { return 0; }

int NghResFile::Reopen() { return 0; }

int NghResFile::Close() { return 0; }

void NghResFile::Update() {}

bool NghResFile::Writable() { return false; }

void NghResFile::GetFileName(StringBuffer& name) { name.copy(m_sSourceFilePath); }

int NghResFile::GetNghIndex(int id)
{
    for (int i = 0; i < kNghResCount; i++)
    {
        if (id == s_nghIndex[i])
        {
            return i;
        }
    }
    return -1;
}

int NghResFile::GetHouseIndex(int id)
{
    for (int i = 0; i < kHouseResCount; i++)
    {
        if (id == s_houseIndex[i])
        {
            return i;
        }
    }
    return -1;
}

int NghResFile::GetUserIndex(int id)
{
    for (int i = 0; i < kUserResCount; i++)
    {
        if (id == s_userIndex[i])
        {
            return i;
        }
    }
    return -1;
}

unsigned int* NghResFile::GetTableResArray(void* pData) { return (unsigned int*)pData; }

unsigned int* NghResFile::GetStartOffsetArray(void* pData, unsigned int numEntries)
{ return GetTableResArray(pData) + numEntries; }

unsigned int* NghResFile::GetChunkLengthArray(void* pData, unsigned int numEntries)
{ return GetStartOffsetArray(pData, numEntries) + numEntries; }

unsigned short* NghResFile::GetResIndexArray(void* pData, unsigned int numEntries)
{ return (unsigned short*)(GetChunkLengthArray(pData, numEntries) + numEntries); }

void NghResFile::DeleteList(NghResFile::NghResFileWriteInfo* pList)
{
    NghResFileWriteInfo* pNode;
    while ((pNode = pList) != NULL)
    {
        pList = pNode->pNext;
        delete pNode;
    }
}

unsigned int NghResFile::CalculateDataSizeForList(NghResFile::NghResFileWriteInfo* pList, int& iNumEntries)
{
    NghResFileWriteInfo* pNode = pList;
    unsigned int result = 0;
    int iCount = 0;

    while (pNode)
    {
        if (pNode->handle)
        {
            result = (result + 3) & ~3;
            result += Memory::HGetSize(pNode->handle);
            iCount++;
        }
        pNode = pNode->pNext;
    }

    iNumEntries = iCount;
    return result;
}

bool NghResFile::ValidFile() { return true; }

signed short NghResFile::CountTypes() { return 0; }

int NghResFile::GetIndType(short) { return 0; }

signed short NghResFile::Count(int type)
{
    NghResFileWriteInfo** ppList = FindListByResType(type);
    NghResFileWriteInfo* pNode = *ppList;
    int result = 0;

    while (pNode)
    {
        result++;
        pNode = pNode->pNext;
    }
    return result;
}

Memory::HandleNode* NghResFile::GetByID(int type, short id, void (*)(void*, int))
{
    NghResFileWriteInfo** ppList = FindListByResType(type);
    for (NghResFileWriteInfo* pNode = *ppList; pNode; pNode = pNode->pNext)
    {
        if (pNode->resIndex == id)
        {
            return pNode->handle;
        }
    }
    return NULL;
}

Memory::HandleNode* NghResFile::GetByName(int, const StringBuffer&, void (*)(void*, int)) { return NULL; }

Memory::HandleNode* NghResFile::GetByIndex(int type, short index, void (*)(void*, int))
{
    NghResFileWriteInfo** ppList = FindListByResType(type);
    NghResFileWriteInfo* pNode = *ppList;
    short count = 1;

    while (pNode)
    {
        if (count == index)
        {
            m_pLastGetByIndexNode = pNode;
            return pNode->handle;
        }

        pNode = pNode->pNext, count++;
    }

    return NULL;
}

void NghResFile::GetName(Memory::HandleNode*, StringBuffer&) {}

int NghResFile::GetResType(Memory::HandleNode*) { return 0; }

void NghResFile::GetID(Memory::HandleNode*, short* id) { *id = m_pLastGetByIndexNode->resIndex; }

void NghResFile::GetIndex(Memory::HandleNode*, short*) {}

void NghResFile::FindUniqueName(int, StringBuffer&) {}

signed short NghResFile::FindUniqueID(int) { return 0; }

void NghResFile::Detach(Memory::HandleNode*) {}

void NghResFile::Load(Memory::HandleNode*) {}

bool NghResFile::IsLittleEndian(Memory::HandleNode* res) { return true; }

void NghResFile::SetID(Memory::HandleNode*, short) {}

void NghResFile::Add(Memory::HandleNode* theHandle, int rType, short rID, const StringBuffer&, bool)
{
    NghResFileWriteInfo** ppList = FindListByResType(rType);
    NghResFileWriteInfo* pNode = *ppList;
    NghResFileWriteInfo* pPrev = NULL;
    while (pNode)
    {
        if (pNode->resIndex == rID)
        {
            break;
        }

        pPrev = pNode;
        pNode = pNode->pNext;
    }

    if (!pNode)
    {
        if (Memory::HGetSize(theHandle))
        {
            if (pPrev)
            {
                pNode = new NghResFileWriteInfo;
                pPrev->pNext = pNode;
            }
            else
            {
                pNode = new NghResFileWriteInfo;
                *ppList = pNode;
            }
            pNode->resIndex = rID;
            pNode->handle = theHandle;
        }
        else
        {
            Memory::HFree(theHandle);
        }
    }
    else if (Memory::HGetSize(theHandle) == 0)
    {
        Memory::HFree(theHandle);
        if (pPrev)
        {
            pPrev->pNext = pNode->pNext;
        }
        else
        {
            *ppList = pNode->pNext;
        }
        delete pNode;
    }
    else
    {
        Memory::HFree(pNode->handle);
        pNode->handle = theHandle;
    }
}

void NghResFile::Write(Memory::HandleNode*) {}

void NghResFile::Remove(Memory::HandleNode*) {}

void NghResFile::SetInfo(Memory::HandleNode*, short, const StringBuffer&, char) {}

void NghResFile::SetCurrentHouse(unsigned int house) { m_uCurrentHouse = house - 1; }

void NghResFile::FlushHouseData(unsigned int house) const
{
    for (int i = 0; i < kHouseResCount; i++)
    {
        DeleteList(m_ppHouseWriteInfo[house - 1][i]);
        m_ppHouseWriteInfo[house - 1][i] = NULL;
    }
}

void NghResFile::FlushCharacterData(bool flushThumbnails)
{
    for (int i = 0; i < kUserResCount; i++)
    {
        if (flushThumbnails || i != kUserResthmb)
        {
            DeleteList(m_ppUserWriteInfo[i]);
            m_ppUserWriteInfo[i] = NULL;
        }
    }

    if (flushThumbnails)
    {
        for (unsigned int i = 0; i < s_nNumThumbnails; i++)
        {
            m_pThumbGUID[i] = 0;
        }
    }
}

void NghResFile::FlushNeighborData()
{
    for (int i = 0; i < kNghResCount; i++)
    {
        DeleteList(m_ppNghWriteInfo[i]);
        m_ppNghWriteInfo[i] = NULL;
    }
}

void NghResFile::FlushAllData()
{
    if (_globals.m_bKeepCurrentNGHLoaded == true)
    {
        FlushCharacterData(true);
        FlushNeighborData();
        return;
    }

    FlushSection(kSectionHost);
    FlushSection(kSectionBoth);
    FlushSection(kSectionThumb);
    FlushSection(kSectionHouse);

    m_pMemoryCardCache->Destroy();
    FlushAllHouseContents();
    FlushCharacterData(true);
    FlushNeighborData();
}

void NghResFile::Init()
{
    s_nNumThumbnails = m_pLayout->GetNumThumbnails();
    s_nNumHouses = m_pLayout->GetNumHouses();
    s_nNumModifiableFamilies = m_pLayout->GetNumModifiableFamilies();
    s_nNumSimsPerFamily = m_pLayout->GetNumSimsPerFamily();

    m_ppNghWriteInfo = new NghResFileWriteInfo*[kNghResCount];
    int i;
    for (i = 0; i < kNghResCount; i++)
    {
        m_ppNghWriteInfo[i] = NULL;
    }

    m_ppHouseWriteInfo = new NghResFileWriteInfo**[s_nNumHouses];
    for (i = 0; i < (int)s_nNumHouses; i++)
    {
        m_ppHouseWriteInfo[i] = new NghResFileWriteInfo*[kHouseResCount];
        for (int j = 0; j < kHouseResCount; j++)
        {
            m_ppHouseWriteInfo[i][j] = NULL;
        }
    }

    m_ppUserWriteInfo = new NghResFileWriteInfo*[kUserResCount];
    for (i = 0; i < kUserResCount; i++)
    {
        m_ppUserWriteInfo[i] = NULL;
    }

    m_registry.clear();
    m_pThumbGUID = new unsigned int[s_nNumThumbnails];
    for (i = 0; i < (int)s_nNumThumbnails; i++)
    {
        m_pThumbGUID[i] = 0;
    }
}

void NghResFile::reset()
{
    int i;
    for (i = 0; i < kNghResCount; i++)
    {
        DeleteList(m_ppNghWriteInfo[i]);
        m_ppNghWriteInfo[i] = NULL;
    }

    for (i = 0; i < kUserResCount; i++)
    {
        DeleteList(m_ppUserWriteInfo[i]);
        m_ppUserWriteInfo[i] = NULL;
    }

    for (i = 0; i < (int)s_nNumHouses; i++)
    {
        for (int j = 0; j < kHouseResCount; j++)
        {
            DeleteList(m_ppHouseWriteInfo[i][j]);
            m_ppHouseWriteInfo[i][j] = NULL;
        }
    }

    for (i = 0; i < (int)s_nNumThumbnails; i++)
    {
        m_pThumbGUID[i] = 0;
    }

    m_uCurrentHouse = 0;
}

NghResFile::NghResFileWriteInfo** NghResFile::FindListByResType(unsigned int type)
{
    NghResFileWriteInfo** result = NULL;
    int index = GetNghIndex(type);
    if (index >= 0)
    {
        result = &m_ppNghWriteInfo[index];
    }
    else if ((index = GetHouseIndex(type)) >= 0)
    {
        result = &m_ppHouseWriteInfo[m_uCurrentHouse][index];
    }
    else if ((index = GetUserIndex(type)) >= 0)
    {
        result = &m_ppUserWriteInfo[index];
    }

    return result;
}

void NghResFile::WriteList(char* pDest,
                           unsigned int uResType,
                           unsigned int*& pTableResArray,
                           unsigned int*& pStartOffsetArray,
                           unsigned int*& pChunkLengthArray,
                           unsigned short*& pResIndexArray,
                           unsigned int& uDataOffset,
                           unsigned int& uEntryOffset)
{
    NghResFileWriteInfo* pNode = *FindListByResType(uResType);
    while (pNode)
    {
        if (pNode->handle)
        {
            *pTableResArray++ = uResType;
            uDataOffset = (uDataOffset + 3) & ~3;
            *pStartOffsetArray++ = uDataOffset;
            memcpy(pDest + uDataOffset, Memory::HLock(pNode->handle), Memory::HGetSize(pNode->handle));
            Memory::HUnlock(pNode->handle);
            uDataOffset += Memory::HGetSize(pNode->handle);
            *pChunkLengthArray++ = Memory::HGetSize(pNode->handle);
            *pResIndexArray++ = pNode->resIndex;
            uEntryOffset += kRES_ENTRY_SIZE;
        }
        pNode = pNode->pNext;
    }
}

bool NghResFile::IsSectionLoaded(unsigned int uSecType) const
{
    bool bLoaded = false;
    unsigned int i;
    switch (uSecType)
    {
        case kSectionHost:
            if (m_ppNghWriteInfo[kNghResTATT] == NULL)
            {
                for (i = 0; i < s_nNumHouses; i++)
                {
                    E_ASSERT(m_ppHouseWriteInfo[i] != NULL);
                }

                bLoaded = false;
            }
            else
            {
                for (i = 0; i < s_nNumHouses; i++)
                {
                    E_ASSERT(m_ppHouseWriteInfo[i] != NULL);
                }

                bLoaded = true;
            }
            break;

        case kSectionBoth:
            if (m_ppNghWriteInfo[kNghResNGBH] == NULL)
            {
                bLoaded = false;
            }
            else
            {
                bLoaded = true;
            }
            break;

        case kSectionThumb:
            bLoaded = m_ppUserWriteInfo[kUserResthmb] != NULL;
            break;

        case kSectionHouse:
            bLoaded = AreHouseContentsLoaded(GetCurrentHouse());
    }

    return bLoaded;
}

void NghResFile::FlushSection(unsigned int uSecType)
{
    unsigned int i;
    NghResFileWriteInfo** ppList;
    if (!IsSectionLoaded(uSecType))
    {
        return;
    }

    unsigned int uCurrentHouse = GetCurrentHouse();
    switch (uSecType)
    {
        case kSectionHost:
        {
            ppList = FindListByResType('TATT');
            DeleteList(*ppList);
            *ppList = NULL;

            for (i = 0; i < s_nNumHouses; i++)
            {
                SetCurrentHouse(i + 1);
                ppList = FindListByResType('SIMI');
                DeleteList(*ppList);
                *ppList = NULL;

                ppList = FindListByResType('HOUS');
                DeleteList(*ppList);
                *ppList = NULL;
            }

            SetCurrentHouse(uCurrentHouse);
            break;
        }

        case kSectionBoth:
        {
            ppList = FindListByResType('NGBH');
            DeleteList(*ppList);
            *ppList = NULL;

            ppList = FindListByResType('NBRS');
            DeleteList(*ppList);
            *ppList = NULL;

            ppList = FindListByResType('FAMI');
            DeleteList(*ppList);
            *ppList = NULL;

            ppList = FindListByResType('User');
            DeleteList(*ppList);
            *ppList = NULL;
            break;
        }

        case kSectionThumb:
        {
            ppList = FindListByResType('thmb');
            DeleteList(*ppList);
            *ppList = NULL;

            for (i = 0; i < s_nNumThumbnails; i++)
            {
                m_pThumbGUID[i] = 0;
            }
            break;
        }

        case kSectionHouse:
            FlushHouseContents(uCurrentHouse);
            break;
    }
}

char* NghResFile::ReadSection(unsigned int uSectionOffset,
                              unsigned int uSectionSize,
                              bool& isFromMemoryCard,
                              EMC_OpStatus& errReturn)
{
    char* pMemoryBlock = (char*)MainHeap()->MallocAlignedWrapper(uSectionSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    errReturn = EMC_FAILURE;

    if (m_nSourceType == SOURCE_DISK)
    {
        EFile* pFile = NULL;
        _eorFileSys.Create(pFile, m_sSourceFilePath.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
        if (pFile == NULL)
        {
            MainHeap()->Free(pMemoryBlock);
            errReturn = EMC_FAILURE;
            return NULL;
        }

        if (_pResLoader->ReadData(pFile, pMemoryBlock, uSectionOffset, uSectionSize, true, NULL) == uSectionSize)
        {
            errReturn = EMC_SUCCESS;
        }

        _eorFileSys.Destroy(pFile);
        isFromMemoryCard = false;
    }
    else
    {
        errReturn = GetMemoryCardCache()->GetSection(m_pLayout, pMemoryBlock, uSectionOffset, uSectionSize);
        isFromMemoryCard = true;
    }

    if (errReturn != EMC_SUCCESS)
    {
        MainHeap()->Free(pMemoryBlock);
        pMemoryBlock = NULL;
    }

    return pMemoryBlock;
}

NghResFileSectionHeader* NghResFile::DecompressSection(NghResFileSectionHeader* pSecHeader, bool bIgnoreEndian)
{
    unsigned int uSize = pSecHeader->m_uSize;
    unsigned int uCompressedDataSize = pSecHeader->m_uCompressedDataSize;

#if defined(EA_SYSTEM_BIG_ENDIAN)
    if (!bIgnoreEndian)
    {
        SwapFourByteNumber(&uSize);
        SwapFourByteNumber(&uCompressedDataSize);
        SwapFourByteNumber(&pSecHeader->m_uChecksum);
    }
#endif

    if (EMemoryCard::VerifyChecksum<NghResFileSectionHeader>(pSecHeader, uCompressedDataSize + uSize) != EMC_SUCCESS)
    {
        return NULL;
    }

#if defined(EA_SYSTEM_BIG_ENDIAN)
    if (!bIgnoreEndian)
    {
        SwapFourByteNumber(&pSecHeader->m_uSectionType);
        SwapFourByteNumber(&pSecHeader->m_uSize);
        SwapFourByteNumber(&pSecHeader->m_uDataSize);
        SwapFourByteNumber(&pSecHeader->m_uCompressedDataSize);
        SwapFourByteNumber(&pSecHeader->m_uVersion);
        SwapFourByteNumber(&pSecHeader->m_uNumEntries);
    }
#endif

    NghResFileSectionHeader* pHeaderCopy = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
        pSecHeader->m_uSize + pSecHeader->m_uDataSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    memcpy(pHeaderCopy, pSecHeader, pSecHeader->m_uSize);

    unsigned int uFinalSize;
    switch (pSecHeader->m_uVersion)
    {
        case NghLayout::kVersion10:
        case NghLayout::kVersion11:
            if (pSecHeader->m_uSectionType == kSectionThumb)
            {
                uFinalSize = ThumbnailCompresser::Decode(
                    (unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uCompressedDataSize,
                    (unsigned char*)pHeaderCopy + pSecHeader->m_uSize, pSecHeader->m_uDataSize);
                if (uFinalSize != pSecHeader->m_uDataSize)
                {
                    MainHeap()->Free(pHeaderCopy);
                    return NULL;
                }

#if defined(EA_PLATFORM_REVOLUTION)
                if (bIgnoreEndian || pSecHeader->m_uDataSize == 0)
                {
                    break;
                }

                NghResFileSectionHeader* pHeaderSwizzled = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
                    pHeaderCopy->m_uSize + pHeaderCopy->m_uDataSize, MemoryCardCache::kCardBufferAlign, 0, 0);
                if (!pHeaderSwizzled)
                {
                    break;
                }

                memcpy(pHeaderSwizzled, pHeaderCopy, pHeaderCopy->m_uSize + pHeaderCopy->m_uDataSize);
                ThumbNailImageFormat* pThumbnailDst =
                    (ThumbNailImageFormat*)((unsigned char*)pHeaderCopy + pHeaderCopy->m_uSize);
                ENgcTextureUtil::SwizzleToC8(
                    (unsigned char*)pHeaderSwizzled + pHeaderSwizzled->m_uSize + sizeof(pThumbnailDst->header),
                    ThumbNailImageFormat::kImageSize, ThumbNailImageFormat::kImageSize,
                    (unsigned char*)pThumbnailDst->image);

                for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
                {
                    unsigned char* ptr = (unsigned char*)&pThumbnailDst->paletteEntry[i];
                    unsigned char temp = ptr[0];
                    ptr[0] = ptr[2];
                    ptr[2] = temp;
                }

                MainHeap()->Free(pHeaderSwizzled);
#endif
            }
            else
            {
                uFinalSize = LZSSCompressor::Decode(
                    (unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uCompressedDataSize,
                    (unsigned char*)pHeaderCopy + pSecHeader->m_uSize, pSecHeader->m_uDataSize);
                if (uFinalSize != pSecHeader->m_uDataSize)
                {
                    MainHeap()->Free(pHeaderCopy);
                    return NULL;
                }
            }
            break;
        default:
            // POTENTIAL RETAIL BUG: leaks pHeaderCopy
            return NULL;
    }

    return pHeaderCopy;
}

EMC_OpStatus NghResFile::ValidateSaveGame(const char* fileName, const MemoryDevicePort_t& port_, bool bValidate) const
{
    unsigned int uOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutValidation);
    unsigned int uSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutValidation);

    EMC_OpStatus errReturn;
    char* pMem = (char*)ResourceHeap()->MallocAlignedWrapper(uSize, MemoryCardCache::kCardBufferAlign, 0, 0);

    if (bValidate)
    {
        // POTENTIAL RETAIL BUG: reads past s_ValidationValue
        memcpy(pMem, s_ValidationValue, uSize);
    }
    else
    {
        memset(pMem, 0, uSize);
    }

    errReturn = _pMemoryCard->OpenForIO(fileName, port_);
    if (errReturn == EMC_SUCCESS)
    {
        errReturn = _pMemoryCard->SaveDataChunkS(fileName, port_, uSize, uOffset, pMem);
        _pMemoryCard->CloseForIO(fileName, port_);
    }

    ResourceHeap()->Free(pMem);
    return errReturn;
}

EMC_OpStatus NghResFile::IsSaveGameValid(const char* fileName, const MemoryDevicePort_t& port_, bool& bIsValid)
{
    EMC_OpStatus errReturn;
    bIsValid = true;

    unsigned int uOffset = s_nghLayout11.GetSectionOffset(NghLayout::kLayoutValidation);
    unsigned int uSize = s_nghLayout11.GetSectionTotalSize(NghLayout::kLayoutValidation);
    char* pMem = (char*)ResourceHeap()->MallocAlignedWrapper(uSize, MemoryCardCache::kCardBufferAlign, 0, 0);

    errReturn = _pMemoryCard->OpenForIO(fileName, port_);
    if (errReturn == EMC_SUCCESS)
    {
        errReturn = _pMemoryCard->LoadDataChunkS(fileName, port_, uSize, uOffset, pMem);
        if (errReturn != EMC_SUCCESS)
        {
            bIsValid = false;
            errReturn = EMC_SUCCESS;
        }
        else if (memcmp(pMem, s_ValidationValue, strlen(s_ValidationValue)) == 0)
        {
            bIsValid = true;
        }
        else
        {
            bIsValid = false;
        }

        _pMemoryCard->CloseForIO(fileName, port_);
    }

    ResourceHeap()->Free(pMem);
    return errReturn;
}

EMC_OpStatus NghResFile::ReadHostSection(void* pSource, bool bIgnoreEndian)
{
    char* pEntryBase;
    if (IsSectionLoaded(kSectionHost))
    {
        return EMC_SUCCESS;
    }

    EMC_OpStatus errReturn = EMC_SUCCESS;
    char* pMemoryBlock = (char*)pSource;
    if (pSource == NULL)
    {
        unsigned int uSectionOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutHost);
        unsigned int uSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutHost);
        pMemoryBlock = ReadSection(uSectionOffset, uSectionSize, bIgnoreEndian, errReturn);
    }

    if (errReturn == EMC_SUCCESS)
    {
        // POTENTIAL RETAIL BUG: DecompressSection can return NULL
        NghResFileSectionHeader* pSecHeader = DecompressSection((NghResFileSectionHeader*)pMemoryBlock, bIgnoreEndian);
        unsigned int uEntries = pSecHeader->m_uNumEntries;
        pEntryBase = (char*)pSecHeader + pSecHeader->m_uSize;
        unsigned int* pTableResArray = GetTableResArray(pEntryBase);
        unsigned int* pStartOffsetArray = GetStartOffsetArray(pEntryBase, uEntries);
        unsigned int* pChunkLengthArray = GetChunkLengthArray(pEntryBase, uEntries);
        unsigned short* pResIndexArray = GetResIndexArray(pEntryBase, uEntries);

        StackString<64> empty;
        for (unsigned int i = 0; i < kNumNghHostEntries; i++)
        {
            int type = *pTableResArray++;
            unsigned int uStartOffset = *pStartOffsetArray++;
            unsigned int uChunkLength = *pChunkLengthArray++;
            unsigned short resIndex = *pResIndexArray++;

#if defined(EA_SYSTEM_BIG_ENDIAN)
            if (!bIgnoreEndian)
            {
                SwapFourByteNumber((unsigned int*)&type);
                SwapFourByteNumber(&uStartOffset);
                SwapFourByteNumber(&uChunkLength);
                SwapTwoByteNumber(&resIndex);
            }
#endif

            Memory::HandleNode* handle = Memory::HAlloc_nodbg(uChunkLength);
            memcpy(Memory::HLock(handle), (char*)pSecHeader + uStartOffset, uChunkLength);
            Memory::HUnlock(handle);
            Add(handle, type, resIndex, empty, true);
        }

        unsigned short resIndex_SIMIBuffer = 0;
        unsigned int uChunkLength_SIMIBuffer = 0;
        int type_HOUSBuffer = 0;
        unsigned short resIndex_HOUSBuffer = 0;
        int type_SIMIBuffer = 0;
        unsigned int uChunkLength_HOUSBuffer = 0;
        unsigned int uStartOffset_Buffer = 0;

        unsigned int uCurrentHouse = GetCurrentHouse();
        for (unsigned int j = 0; j < s_nNumHouses; j++)
        {
            SetCurrentHouse(j + 1);
            for (unsigned int i = 0; i < kNumHostEntriesPerHouse; i++)
            {
                int type = *pTableResArray++;
                unsigned int uStartOffset = *pStartOffsetArray++;
                unsigned int uChunkLength = *pChunkLengthArray++;
                unsigned short resIndex = *pResIndexArray++;

#if defined(EA_SYSTEM_BIG_ENDIAN)
                if (!bIgnoreEndian)
                {
                    SwapFourByteNumber((unsigned int*)&type);
                    SwapFourByteNumber(&uStartOffset);
                    SwapFourByteNumber(&uChunkLength);
                    SwapTwoByteNumber(&resIndex);
                }
#endif

                if (m_bConvertingFromV10ToV11)
                {
                    if (j == kVersion10NumHouses - 1)
                    {
                        if (i == kHouseResSIMI)
                        {
                            type_SIMIBuffer = type;
                            resIndex_SIMIBuffer = resIndex;
                            uChunkLength_SIMIBuffer = uChunkLength;
                        }
                        else if (i == kHouseResHOUS)
                        {
                            type_HOUSBuffer = type;
                            resIndex_HOUSBuffer = resIndex;
                            uChunkLength_HOUSBuffer = uChunkLength;
                        }

                        uStartOffset_Buffer = uStartOffset;
                    }
                    else if (j >= kVersion10NumHouses)
                    {
                        if (i == kHouseResSIMI)
                        {
                            type = type_SIMIBuffer;
                            resIndex = resIndex_SIMIBuffer;
                            uChunkLength = uChunkLength_SIMIBuffer;
                        }
                        else if (i == kHouseResHOUS)
                        {
                            type = type_HOUSBuffer;
                            resIndex = resIndex_HOUSBuffer;
                            uChunkLength = uChunkLength_HOUSBuffer;
                        }

                        uStartOffset_Buffer += uChunkLength + 2;
                        uStartOffset = uStartOffset_Buffer;
                    }
                }

                Memory::HandleNode* handle = Memory::HAlloc_nodbg(uChunkLength);
                memcpy(Memory::HLock(handle), (char*)pSecHeader + uStartOffset, uChunkLength);
                Memory::HUnlock(handle);
                Add(handle, type, resIndex, empty, true);
            }
        }

        MainHeap()->Free(pSecHeader);
        SetCurrentHouse(uCurrentHouse);
    }

    if (pSource == NULL)
    {
        MainHeap()->Free(pMemoryBlock);
    }

    return errReturn;
}

EMC_OpStatus NghResFile::ReadBothSection(void* pSource, bool bIgnoreEndian)
{
    char* pEntryBase;
    if (IsSectionLoaded(kSectionBoth))
    {
        return EMC_SUCCESS;
    }

    EMC_OpStatus errReturn = EMC_SUCCESS;
    char* pMemoryBlock = (char*)pSource;
    if (pSource == NULL)
    {
        unsigned int uSectionOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutBoth);
        unsigned int uSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutBoth);
        pMemoryBlock = ReadSection(uSectionOffset, uSectionSize, bIgnoreEndian, errReturn);
    }

    if (errReturn == EMC_SUCCESS)
    {
        // POTENTIAL RETAIL BUG: DecompressSection can return NULL
        NghResFileSectionHeader* pSecHeader = DecompressSection((NghResFileSectionHeader*)pMemoryBlock, bIgnoreEndian);
        unsigned int uEntries = pSecHeader->m_uNumEntries;
        pEntryBase = (char*)pSecHeader + pSecHeader->m_uSize;
        unsigned int* pTableResArray = GetTableResArray(pEntryBase);
        unsigned int* pStartOffsetArray = GetStartOffsetArray(pEntryBase, uEntries);
        unsigned int* pChunkLengthArray = GetChunkLengthArray(pEntryBase, uEntries);
        unsigned short* pResIndexArray = GetResIndexArray(pEntryBase, uEntries);

        StackString<64> empty;
        for (unsigned int i = 0; i < uEntries; i++)
        {
            int type = *pTableResArray++;
            unsigned int uStartOffset = *pStartOffsetArray++;
            unsigned int uChunkLength = *pChunkLengthArray++;
            unsigned short resIndex = *pResIndexArray++;

#if defined(EA_SYSTEM_BIG_ENDIAN)
            if (!bIgnoreEndian)
            {
                SwapFourByteNumber((unsigned int*)&type);
                SwapFourByteNumber(&uStartOffset);
                SwapFourByteNumber(&uChunkLength);
                SwapTwoByteNumber(&resIndex);
            }
#endif

            Memory::HandleNode* handle = Memory::HAlloc_nodbg(uChunkLength);
            memcpy(Memory::HLock(handle), (char*)pSecHeader + uStartOffset, uChunkLength);
            Memory::HUnlock(handle);
            Add(handle, type, resIndex, empty, true);
        }

        if (m_bStoreChecksum && m_nSourceType == SOURCE_CARD)
        {
            m_uBothSectionChecksum = pSecHeader->m_uChecksum;
        }

        MainHeap()->Free(pSecHeader);
    }

    if (pSource == NULL)
    {
        MainHeap()->Free(pMemoryBlock);
    }

    return errReturn;
}

void NghResFile::StoreThumbGUID(unsigned int index, unsigned int guid) { m_pThumbGUID[index] = guid; }

unsigned int NghResFile::GetThumbGUID(unsigned int index) const { return m_pThumbGUID[index]; }

unsigned short NghResFile::GetResIDFromThumbGUID(unsigned int guid) const
{
    for (unsigned int i = 0; i < s_nNumThumbnails; i++)
    {
        if (m_pThumbGUID[i] == guid)
        {
            return i + 1;
        }
    }
    return 0;
}

unsigned short NghResFile::GetResIDFromThumbID(int id) const { return id + 1; }

EMC_OpStatus NghResFile::ReadThumbSection(void* pSource, bool bIgnoreEndian)
{
    int iCount;
    char* pMemoryBlock;

    if (IsSectionLoaded(kSectionThumb))
    {
        return EMC_SUCCESS;
    }
    if (!IsSectionLoaded(kSectionBoth))
    {
        return EMC_FAILURE;
    }

    iCount = s_nNumThumbnails;
    unsigned int uSectionSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutThumb);
    EMC_OpStatus errReturn = EMC_SUCCESS;

    for (int i = 0; i < iCount; i++)
    {
        unsigned int uSectionOffset;
        errReturn = EMC_SUCCESS;
        if (pSource)
        {
            uSectionOffset = i * uSectionSize;
            pMemoryBlock = (char*)pSource + uSectionOffset;
        }
        else
        {
            uSectionOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutThumb) + i * uSectionSize;
            pMemoryBlock = ReadSection(uSectionOffset, uSectionSize, bIgnoreEndian, errReturn);
        }

        if (errReturn == EMC_SUCCESS)
        {
            errReturn = ReadThumbSubSection(pMemoryBlock, i, bIgnoreEndian);
        }

        if (pSource == NULL)
        {
            MainHeap()->Free(pMemoryBlock);
        }

        if (errReturn != EMC_SUCCESS)
        {
            break;
        }
    }

    return errReturn;
}

EMC_OpStatus NghResFile::ReadThumbSubSection(void* pMemoryBlock, int nIndex, bool bIgnoreEndian)
{
    if (pMemoryBlock == NULL)
    {
        return EMC_FAILURE;
    }
    if (!IsSectionLoaded(kSectionBoth))
    {
        return EMC_FAILURE;
    }

    // POTENTIAL RETAIL BUG: DecompressSection can return NULL
    NghResFileSectionHeader* pSecHeader = DecompressSection((NghResFileSectionHeader*)pMemoryBlock, bIgnoreEndian);
    unsigned int uEntryOffset = pSecHeader->m_uSize;
    StackString<64> empty;
    Memory::HandleNode* handle;
    unsigned int uChunkLength = pSecHeader->m_uDataSize;
    unsigned short resIndex = nIndex + 1;
    unsigned int thumbGuid = pSecHeader->m_uNumEntries;

    if (pSecHeader->m_uCompressedDataSize != 0)
    {
        handle = Memory::HAlloc_nodbg(uChunkLength);
        memcpy(Memory::HLock(handle), (char*)pSecHeader + uEntryOffset, uChunkLength);
        Memory::HUnlock(handle);

        // POTENTIAL RETAIL BUG: leaks handle
        if (thumbGuid != 0)
        {
            StoreThumbGUID(nIndex, thumbGuid);
            Add(handle, 'thmb', resIndex, empty, true);
        }
    }

    MainHeap()->Free(pSecHeader);
    return EMC_SUCCESS;
}

EMC_OpStatus NghResFile::WriteHostSection(void* pMemoryBlock)
{
    unsigned int uSize = 0;
    unsigned int uEntries = 0;
    int iNumEntries = 0;

    uSize += CalculateDataSizeForList(*FindListByResType('TATT'), iNumEntries);
    uSize = (uSize + 3) & ~3;
    uEntries += iNumEntries;

    unsigned int uCurrentHouse = GetCurrentHouse();
    for (unsigned int i = 0; i < s_nNumHouses; i++)
    {
        SetCurrentHouse(i + 1);
        uSize += CalculateDataSizeForList(*FindListByResType('SIMI'), iNumEntries);
        uSize = (uSize + 3) & ~3;
        uEntries += iNumEntries;

        uSize += CalculateDataSizeForList(*FindListByResType('HOUS'), iNumEntries);
        uSize = (uSize + 3) & ~3;
        uEntries += iNumEntries;
    }

    unsigned int uTableSize = uEntries * kRES_ENTRY_SIZE;
    uTableSize = (uTableSize + 3) & ~3;

    NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
        sizeof(*pSecHeader) + uSize + uTableSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    pSecHeader->m_uSectionType = kSectionHost;
    pSecHeader->m_uSize = sizeof(NghResFileSectionHeader);
    pSecHeader->m_uDataSize = uSize + uTableSize;
    pSecHeader->m_uChecksum = 0;
    pSecHeader->m_uVersion = m_pLayout->GetVersion();
    pSecHeader->m_uNumEntries = uEntries;

    unsigned int uEntryOffset = sizeof(NghResFileSectionHeader);
    unsigned int uDataOffset = uTableSize + sizeof(NghResFileSectionHeader);
    unsigned int* pTableResArray = GetTableResArray((char*)pSecHeader + uEntryOffset);
    unsigned int* pStartOffsetArray = GetStartOffsetArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned int* pChunkLengthArray = GetChunkLengthArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned short* pResIndexArray = GetResIndexArray((char*)pSecHeader + uEntryOffset, uEntries);

    WriteList((char*)pSecHeader, 'TATT', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);

    for (unsigned int i = 0; i < s_nNumHouses; i++)
    {
        SetCurrentHouse(i + 1);
        WriteList((char*)pSecHeader, 'SIMI', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
                  uDataOffset, uEntryOffset);
        WriteList((char*)pSecHeader, 'HOUS', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
                  uDataOffset, uEntryOffset);
    }

    SetCurrentHouse(uCurrentHouse);

    unsigned int hostSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutHost);
    char* pDest = (char*)MainHeap()->MallocAlignedWrapper(hostSectionSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    memset(pDest, 0, hostSectionSize);

    int uCompressedSize = 0;
    char* pCompressDest = pDest + pSecHeader->m_uSize;
    uCompressedSize = LZSSCompressor::Encode((unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uDataSize,
                                             (unsigned char*)pCompressDest, hostSectionSize - pSecHeader->m_uSize);
    if (uCompressedSize > 0)
    {
        pSecHeader->m_uCompressedDataSize = uCompressedSize;
        memcpy(pCompressDest - pSecHeader->m_uSize, pSecHeader, pSecHeader->m_uSize);
        MainHeap()->Free(pSecHeader);
        EMemoryCard::SetChecksum<NghResFileSectionHeader>((NghResFileSectionHeader*)pDest,
                                                          ((NghResFileSectionHeader*)pDest)->GetSize());
    }
    else
    {
        MainHeap()->Free(pSecHeader);
        MainHeap()->Free(pDest);
        return EMC_DATACORRUPTED;
    }

    EMC_OpStatus errReturn = EMC_FAILURE;
    if (pMemoryBlock)
    {
        memcpy(pMemoryBlock, pDest, hostSectionSize);
        errReturn = EMC_SUCCESS;
    }
    else
    {
        errReturn =
            GetMemoryCardCache()->PutSection(m_pLayout, pDest, m_pLayout->GetSectionOffset(NghLayout::kLayoutHost),
                                             ((NghResFileSectionHeader*)pDest)->GetSize());
    }

    MainHeap()->Free(pDest);
    return errReturn;
}

EMC_OpStatus NghResFile::WriteBothSection(void* pMemoryBlock)
{
    int iNumEntries;
    unsigned int m_uSize = 0;
    unsigned int uEntries = 0;

    m_uSize += CalculateDataSizeForList(*FindListByResType('NGBH'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('NBRS'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('FAMI'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('User'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    unsigned int uTableSize = uEntries * kRES_ENTRY_SIZE;
    uTableSize = (uTableSize + 3) & ~3;

    NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
        sizeof(*pSecHeader) + m_uSize + uTableSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    pSecHeader->m_uSectionType = kSectionBoth;
    pSecHeader->m_uSize = sizeof(NghResFileSectionHeader);
    pSecHeader->m_uDataSize = m_uSize + uTableSize;
    pSecHeader->m_uChecksum = 0;
    pSecHeader->m_uVersion = m_pLayout->GetVersion();
    pSecHeader->m_uNumEntries = uEntries;

    unsigned int uEntryOffset = sizeof(NghResFileSectionHeader);
    unsigned int uDataOffset = uTableSize + sizeof(NghResFileSectionHeader);
    unsigned int* pTableResArray = GetTableResArray((char*)pSecHeader + uEntryOffset);
    unsigned int* pStartOffsetArray = GetStartOffsetArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned int* pChunkLengthArray = GetChunkLengthArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned short* pResIndexArray = GetResIndexArray((char*)pSecHeader + uEntryOffset, uEntries);

    WriteList((char*)pSecHeader, 'NGBH', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'NBRS', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'FAMI', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'User', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);

    unsigned int bothSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutBoth);
    char* pDest = (char*)MainHeap()->MallocAlignedWrapper(bothSectionSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    memset(pDest, 0, bothSectionSize);

    int uCompressedSize = 0;
    unsigned char* pCompressDest = (unsigned char*)pDest + pSecHeader->m_uSize;
    uCompressedSize = LZSSCompressor::Encode((unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uDataSize,
                                             pCompressDest, bothSectionSize - pSecHeader->m_uSize);
    if (uCompressedSize > 0)
    {
        pSecHeader->m_uCompressedDataSize = uCompressedSize;
        memcpy(pCompressDest - pSecHeader->m_uSize, pSecHeader, pSecHeader->m_uSize);
        MainHeap()->Free(pSecHeader);
        EMemoryCard::SetChecksum<NghResFileSectionHeader>((NghResFileSectionHeader*)pDest,
                                                          ((NghResFileSectionHeader*)pDest)->GetSize());

        if (m_bStoreChecksum)
        {
            m_uLastBothSectionChecksum = m_uBothSectionChecksum;
            m_uBothSectionChecksum = ((NghResFileSectionHeader*)pDest)->m_uChecksum;
        }
    }
    else
    {
        MainHeap()->Free(pDest);
        MainHeap()->Free(pSecHeader);
        return EMC_DATACORRUPTED;
    }

    EMC_OpStatus errReturn = EMC_FAILURE;
    if (pMemoryBlock)
    {
        memcpy(pMemoryBlock, pDest, bothSectionSize);
        errReturn = EMC_SUCCESS;
    }
    else
    {
        errReturn =
            GetMemoryCardCache()->PutSection(m_pLayout, pDest, m_pLayout->GetSectionOffset(NghLayout::kLayoutBoth),
                                             ((NghResFileSectionHeader*)pDest)->GetSize());
    }

    MainHeap()->Free(pDest);
    if (errReturn == EMC_SUCCESS)
    {
        m_uLastBothSectionChecksum = m_uBothSectionChecksum;
    }

    return errReturn;
}

EMC_OpStatus NghResFile::WriteThumbSection(void* pMemoryBlock)
{
    EMC_OpStatus errReturn = EMC_FAILURE;
    unsigned int thumbChunkSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutThumb);
    signed short iCount = s_nNumThumbnails;

    for (int i = 0; i < iCount; i++)
    {
        void* pMemorySubBlock = NULL;
        if (pMemoryBlock)
        {
            pMemorySubBlock = (char*)pMemoryBlock + i * thumbChunkSize;
        }

        unsigned int nThumbDataSize = 0;
        unsigned int nThumbCompressedSize = 0;
        errReturn = WriteThumbSubSection(pMemorySubBlock, i, nThumbDataSize, nThumbCompressedSize);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }
    }

    return errReturn;
}

EMC_OpStatus NghResFile::WriteThumbSubSection(void* pMemoryBlock,
                                              int nIndex,
                                              unsigned int& nDataSize,
                                              unsigned int& nCompressedSize)
{
    unsigned int thumbChunkSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutThumb);
    char* pDest = (char*)MainHeap()->MallocAlignedWrapper(thumbChunkSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    memset(pDest, 0, thumbChunkSize);

    bool writeData = true;
    unsigned int uSize;
    Memory::HandleNode* handle = NULL;

    if (GetThumbGUID(nIndex) == 0)
    {
        writeData = false;
        uSize = 0;
    }
    else
    {
        handle = GetByID('thmb', GetResIDFromThumbID(nIndex), NULL);
        if (handle)
        {
            uSize = Memory::HGetSize(handle);
        }
        else
        {
            writeData = false;
            uSize = 0;
        }
    }

    NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
        uSize + sizeof(*pSecHeader), MemoryCardCache::kCardBufferAlign, 0, 0);
    pSecHeader->m_uSectionType = kSectionThumb;
    pSecHeader->m_uSize = sizeof(NghResFileSectionHeader);
    pSecHeader->m_uDataSize = uSize;
    pSecHeader->m_uChecksum = 0;
    pSecHeader->m_uVersion = m_pLayout->GetVersion();
    pSecHeader->m_uNumEntries = 0;
    pSecHeader->m_uCompressedDataSize = 0;

    nDataSize = uSize;
    nCompressedSize = 0;

    if (writeData)
    {
        pSecHeader->m_uNumEntries = GetThumbGUID(nIndex);
        unsigned int uDataOffset = pSecHeader->m_uSize;
        uDataOffset = (uDataOffset + 3) & ~3;
        memcpy((char*)pSecHeader + uDataOffset, Memory::HLock(handle), Memory::HGetSize(handle));
        Memory::HUnlock(handle);

        unsigned char* pCompressDest = (unsigned char*)pDest + pSecHeader->m_uSize;
        int compressedSize =
            ThumbnailCompresser::Encode((unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uDataSize,
                                        pCompressDest, thumbChunkSize - pSecHeader->m_uSize);
        if (compressedSize > 0)
        {
            pSecHeader->m_uCompressedDataSize = compressedSize;
            nCompressedSize = compressedSize;
            memcpy(pCompressDest - pSecHeader->m_uSize, pSecHeader, pSecHeader->m_uSize);
            MainHeap()->Free(pSecHeader);

            NghResFileSectionHeader* header = (NghResFileSectionHeader*)pDest;
            EMemoryCard::SetChecksum<NghResFileSectionHeader>(header, header->GetSize());
        }
        else
        {
            // POTENTIAL RETAIL BUG: leaks pDest
            MainHeap()->Free(pSecHeader);
            return EMC_DATACORRUPTED;
        }
    }
    else
    {
        memcpy(pDest, pSecHeader, pSecHeader->m_uSize);
        EMemoryCard::SetChecksum<NghResFileSectionHeader>((NghResFileSectionHeader*)pDest,
                                                          ((NghResFileSectionHeader*)pDest)->GetSize());
        MainHeap()->Free(pSecHeader);
    }

    EMC_OpStatus errReturn = EMC_FAILURE;
    if (pMemoryBlock)
    {
        memcpy(pMemoryBlock, pDest, thumbChunkSize);
        errReturn = EMC_SUCCESS;
    }
    else
    {
        errReturn = GetMemoryCardCache()->PutSection(
            m_pLayout, pDest, m_pLayout->GetSectionOffset(NghLayout::kLayoutThumb) + nIndex * thumbChunkSize,
            ((NghResFileSectionHeader*)pDest)->GetSize());
    }

    MainHeap()->Free(pDest);
    return errReturn;
}

EMC_OpStatus NghResFile::LoadHouseContents(unsigned int uHouseNum, void* pSource, bool bIgnoreEndian)
{
    if (AreHouseContentsLoaded(uHouseNum))
    {
        return EMC_SUCCESS;
    }

    void* pMemoryBlock = pSource;
    EMC_OpStatus errReturn = EMC_SUCCESS;

    if (pSource == NULL)
    {
        unsigned int uSectionOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutHouse) +
                                      (uHouseNum - 1) * m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse);
        unsigned int uSectionSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse);
        pMemoryBlock = MainHeap()->MallocAlignedWrapper(uSectionSize, MemoryCardCache::kCardBufferAlign, 0, 0);
        errReturn = EMC_FAILURE;

        if (m_nSourceType == SOURCE_DISK)
        {
            EFile* pFile;
            _eorFileSys.Create(pFile, m_sSourceFilePath.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
            if (pFile)
            {
                if (_pResLoader->ReadData(pFile, pMemoryBlock, uSectionOffset, uSectionSize, true, NULL) ==
                    uSectionSize)
                {
                    errReturn = EMC_SUCCESS;
                }
                _eorFileSys.Destroy(pFile);
            }
        }
        else
        {
            bIgnoreEndian = true;
            errReturn =
                GetMemoryCardCache()->GetSection(m_pLayout, (char*)pMemoryBlock, uSectionOffset, kHouseHeaderReadSize);
            if (errReturn != EMC_FAILURE)
            {
                unsigned int uReadSize = ((NghResFileSectionHeader*)pMemoryBlock)->GetSize();
                errReturn = GetMemoryCardCache()->GetSection(m_pLayout, (char*)pMemoryBlock, uSectionOffset, uReadSize);
            }
        }
    }

    if (errReturn == EMC_SUCCESS)
    {
        unsigned int uCurrentHouse = GetCurrentHouse();
        SetCurrentHouse(uHouseNum);

        NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)pMemoryBlock;
        unsigned int uSize = pSecHeader->m_uSize;
        unsigned int uCompressedDataSize = pSecHeader->m_uCompressedDataSize;

#if defined(EA_SYSTEM_BIG_ENDIAN)
        if (!bIgnoreEndian)
        {
            SwapFourByteNumber(&uSize);
            SwapFourByteNumber(&uCompressedDataSize);
            SwapFourByteNumber(&pSecHeader->m_uChecksum);
        }
#endif

        if (EMemoryCard::VerifyChecksum<NghResFileSectionHeader>(pSecHeader, uCompressedDataSize + uSize) !=
            EMC_SUCCESS)
        {
            // POTENTIAL RETAIL BUG: leaks pMemoryBlock
            return EMC_DATACORRUPTED;
        }

#if defined(EA_SYSTEM_BIG_ENDIAN)
        if (!bIgnoreEndian)
        {
            SwapFourByteNumber(&pSecHeader->m_uSectionType);
            SwapFourByteNumber(&pSecHeader->m_uSize);
            SwapFourByteNumber(&pSecHeader->m_uDataSize);
            SwapFourByteNumber(&pSecHeader->m_uCompressedDataSize);
            SwapFourByteNumber(&pSecHeader->m_uVersion);
            SwapFourByteNumber(&pSecHeader->m_uNumEntries);
        }
#endif

        char* pHeaderCopy = (char*)MainHeap()->MallocAlignedWrapper(pSecHeader->m_uSize + pSecHeader->m_uDataSize,
                                                                    MemoryCardCache::kCardBufferAlign, 0, 0);
        memcpy(pHeaderCopy, pSecHeader, pSecHeader->m_uSize);

        switch (pSecHeader->m_uVersion)
        {
            case NghLayout::kVersion10:
            case NghLayout::kVersion11:
            {
                unsigned int uFinalSize = LZSSCompressor::Decode(
                    (unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uCompressedDataSize,
                    (unsigned char*)pHeaderCopy + pSecHeader->m_uSize, pSecHeader->m_uDataSize);
                if (uFinalSize != pSecHeader->m_uDataSize)
                {
                    MainHeap()->Free(pHeaderCopy);
                    return EMC_DATACORRUPTED;
                }
                break;
            }

            default:
                return EMC_DATACORRUPTED;
        }

        unsigned int uEntries = ((NghResFileSectionHeader*)pHeaderCopy)->m_uNumEntries;
        char* pEntryBase = pHeaderCopy + ((NghResFileSectionHeader*)pHeaderCopy)->m_uSize;
        unsigned int* pTableResArray = GetTableResArray(pEntryBase);
        unsigned int* pStartOffsetArray = GetStartOffsetArray(pEntryBase, uEntries);
        unsigned int* pChunkLengthArray = GetChunkLengthArray(pEntryBase, uEntries);
        unsigned short* pResIndexArray = GetResIndexArray(pEntryBase, uEntries);

        StackString<64> empty;
        for (unsigned int i = 0; i < uEntries; i++)
        {
            int type = *pTableResArray++;
            unsigned int uStartOffset = *pStartOffsetArray++;
            unsigned int uChunkLength = *pChunkLengthArray++;
            unsigned short resIndex = *pResIndexArray++;

#if defined(EA_SYSTEM_BIG_ENDIAN)
            if (!bIgnoreEndian)
            {
                SwapFourByteNumber((unsigned int*)&type);
                SwapFourByteNumber(&uStartOffset);
                SwapFourByteNumber(&uChunkLength);
                SwapTwoByteNumber(&resIndex);
            }
#endif

            Memory::HandleNode* handle = Memory::HAlloc_nodbg(uChunkLength);
            memcpy(Memory::HLock(handle), pHeaderCopy + uStartOffset, uChunkLength);
            Memory::HUnlock(handle);
            Add(handle, type, resIndex, empty, true);
        }

        MainHeap()->Free(pHeaderCopy);
        SetCurrentHouse(uCurrentHouse);
    }

    if (pSource == NULL)
    {
        MainHeap()->Free(pMemoryBlock);
    }

    return errReturn;
}

EMC_OpStatus NghResFile::SaveHouseContents(unsigned int uHouseNum, void* pMemoryBlock)
{
    int iNumEntries;
    if (!AreHouseContentsLoaded(uHouseNum))
    {
        return EMC_FAILURE;
    }

    unsigned int uCurrentHouse = GetCurrentHouse();
    SetCurrentHouse(uHouseNum);

    unsigned int houseChunkSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse);
    char* pDest = (char*)MainHeap()->MallocAlignedWrapper(houseChunkSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    memset(pDest, 0, houseChunkSize);

    unsigned int m_uSize = 0;
    unsigned int uEntries = 0;

    m_uSize += CalculateDataSizeForList(*FindListByResType('Arry'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('objt'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('ObjM'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    m_uSize += CalculateDataSizeForList(*FindListByResType('DUMP'), iNumEntries);
    m_uSize = (m_uSize + 3) & ~3;
    uEntries += iNumEntries;

    unsigned int uTableSize = uEntries * kRES_ENTRY_SIZE;
    uTableSize = (uTableSize + 3) & ~3;

    NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)MainHeap()->MallocAlignedWrapper(
        sizeof(*pSecHeader) + m_uSize + uTableSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    pSecHeader->m_uSectionType = kSectionHouse;
    pSecHeader->m_uSize = sizeof(NghResFileSectionHeader);
    pSecHeader->m_uDataSize = m_uSize + uTableSize;
    pSecHeader->m_uCompressedDataSize = 0;
    pSecHeader->m_uChecksum = 0;
    pSecHeader->m_uVersion = m_pLayout->GetVersion();
    pSecHeader->m_uNumEntries = uEntries;

    unsigned int uEntryOffset = sizeof(NghResFileSectionHeader);
    unsigned int uDataOffset = uTableSize + sizeof(NghResFileSectionHeader);
    unsigned int* pTableResArray = GetTableResArray((char*)pSecHeader + uEntryOffset);
    unsigned int* pStartOffsetArray = GetStartOffsetArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned int* pChunkLengthArray = GetChunkLengthArray((char*)pSecHeader + uEntryOffset, uEntries);
    unsigned short* pResIndexArray = GetResIndexArray((char*)pSecHeader + uEntryOffset, uEntries);

    WriteList((char*)pSecHeader, 'Arry', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'objt', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'ObjM', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);
    WriteList((char*)pSecHeader, 'DUMP', pTableResArray, pStartOffsetArray, pChunkLengthArray, pResIndexArray,
              uDataOffset, uEntryOffset);

    int uCompressedSize = 0;
    char* pCompressDest = pDest + pSecHeader->m_uSize;
    uCompressedSize = LZSSCompressor::Encode((unsigned char*)pSecHeader + pSecHeader->m_uSize, pSecHeader->m_uDataSize,
                                             (unsigned char*)pCompressDest, houseChunkSize - pSecHeader->m_uSize);
    if (uCompressedSize > 0)
    {
        pSecHeader->m_uCompressedDataSize = uCompressedSize;
        memcpy(pCompressDest - pSecHeader->m_uSize, pSecHeader, pSecHeader->m_uSize);
        MainHeap()->Free(pSecHeader);
        EMemoryCard::SetChecksum<NghResFileSectionHeader>((NghResFileSectionHeader*)pDest,
                                                          ((NghResFileSectionHeader*)pDest)->GetSize());
    }
    else
    {
        MainHeap()->Free(pSecHeader);
        MainHeap()->Free(pDest);
        return EMC_DATACORRUPTED;
    }

    unsigned int uWriteSize = ((NghResFileSectionHeader*)pDest)->GetSize();
    EMC_OpStatus errReturn = EMC_FAILURE;
    unsigned int uOffset = 0;
    if (pMemoryBlock)
    {
        memcpy(pMemoryBlock, pDest, houseChunkSize);
        errReturn = EMC_SUCCESS;
    }
    else
    {
        uOffset = m_pLayout->GetSectionOffset(NghLayout::kLayoutHouse) + (uHouseNum - 1) * houseChunkSize;
        errReturn = GetMemoryCardCache()->PutSection(m_pLayout, pDest, uOffset, uWriteSize);
    }

    MainHeap()->Free(pDest);
    SetCurrentHouse(uCurrentHouse);
    return errReturn;
}

void NghResFile::FlushHouseContents(unsigned int house) const
{
    DeleteList(m_ppHouseWriteInfo[house - 1][kHouseResArry]);
    m_ppHouseWriteInfo[house - 1][kHouseResArry] = NULL;
    DeleteList(m_ppHouseWriteInfo[house - 1][kHouseResobjt]);
    m_ppHouseWriteInfo[house - 1][kHouseResobjt] = NULL;
    DeleteList(m_ppHouseWriteInfo[house - 1][kHouseResObjM]);
    m_ppHouseWriteInfo[house - 1][kHouseResObjM] = NULL;
    DeleteList(m_ppHouseWriteInfo[house - 1][kHouseResDUMP]);
    m_ppHouseWriteInfo[house - 1][kHouseResDUMP] = NULL;
}

void NghResFile::FlushAllHouseContents()
{
    for (unsigned int i = 0; i < s_nNumHouses; i++)
    {
        FlushHouseContents(i + 1);
    }
}

bool NghResFile::AreHouseContentsLoaded(unsigned int house) const
{
    if (m_ppHouseWriteInfo[house - 1][kHouseResArry] == NULL)
    {
        return false;
    }

    return true;
}

void NghResFile::SetLayout(NghLayout* pLayout)
{
    if (!pLayout)
    {
        return;
    }
    if (m_pLayout == pLayout)
    {
        return;
    }

    unsigned int nNewNumThumbnails = pLayout->GetNumThumbnails();
    unsigned int nOldNumHouses = m_pLayout->GetNumHouses();
    unsigned int nNewNumHouses = pLayout->GetNumHouses();

    GetMemoryCardCache()->Destroy();
    m_pMemoryCardCache->Init(pLayout);

    delete[] m_pThumbGUID;
    m_pThumbGUID = new unsigned int[nNewNumThumbnails];
    for (unsigned int i = 0; i < nNewNumThumbnails; i++)
    {
        m_pThumbGUID[i] = 0;
    }

    for (unsigned int i = 0; i < nOldNumHouses; i++)
    {
        delete[] m_ppHouseWriteInfo[i];
    }

    delete[] m_ppHouseWriteInfo;
    m_ppHouseWriteInfo = new NghResFileWriteInfo**[nNewNumHouses];
    for (unsigned int i = 0; i < nNewNumHouses; i++)
    {
        m_ppHouseWriteInfo[i] = new NghResFileWriteInfo*[kHouseResCount];
        for (int j = 0; j < kHouseResCount; j++)
        {
            m_ppHouseWriteInfo[i][j] = NULL;
        }
    }

    m_pLayout = pLayout;
    s_nNumThumbnails = pLayout->GetNumThumbnails();
    s_nNumHouses = m_pLayout->GetNumHouses();
    s_nNumModifiableFamilies = m_pLayout->GetNumModifiableFamilies();
    s_nNumSimsPerFamily = m_pLayout->GetNumSimsPerFamily();

    if (GetCurrentHouse() > s_nNumHouses)
    {
        SetCurrentHouse(kLotFirstBeach);
    }
}

int NghResFile::SaveToFileInMemoryBlocks(const char* szFileName)
{
    StackString<kMaxPathLength> nghName;
    GetDefaultNghPath(szFileName, nghName);

    EFile* pFile = NULL;
#if defined(EA_PLATFORM_PS2)
    FlushCache(WRITEBACK_DCACHE);
#endif
#if defined(EA_PLATFORM_REVOLUTION)
    if (_eorFileSys.Create(pFile, nghName.c_str(), "w", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
#else
    if (_eorFileSys.Create(pFile, nghName.c_str(), "wb", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
#endif
    {
        unsigned int nMaxSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutHost);
        unsigned int nSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutBoth);
        if (nSectionSize > nMaxSectionSize)
        {
            nMaxSectionSize = nSectionSize;
        }

        nSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutThumb);
        if (nSectionSize > nMaxSectionSize)
        {
            nMaxSectionSize = nSectionSize;
        }

        nSectionSize = m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse);
        if (nSectionSize > nMaxSectionSize)
        {
            nMaxSectionSize = nSectionSize;
        }

        char* pMem = (char*)MainHeap()->MallocWrapper(nMaxSectionSize, 0);
        memset(pMem, 0, nMaxSectionSize);

        EMC_OpStatus errReturn = WriteHostSection(pMem);
        if (errReturn != EMC_SUCCESS)
        {
            // POTENTIAL RETAIL BUG: leaks pFile on error
            MainHeap()->Free(pMem);
            return kResErrFailed;
        }

        pFile->Seek(m_pLayout->GetSectionOffset(NghLayout::kLayoutHost), EFile::ST_SET);
        pFile->Write(pMem, m_pLayout->GetSectionTotalSize(NghLayout::kLayoutHost));

        memset(pMem, 0, nMaxSectionSize);
        errReturn = WriteBothSection(pMem);
        if (errReturn != EMC_SUCCESS)
        {
            MainHeap()->Free(pMem);
            return kResErrFailed;
        }

        pFile->Seek(m_pLayout->GetSectionOffset(NghLayout::kLayoutBoth), EFile::ST_SET);
        pFile->Write(pMem, m_pLayout->GetSectionTotalSize(NghLayout::kLayoutBoth));

        memset(pMem, 0, nMaxSectionSize);
        errReturn = WriteThumbSection(pMem);
        if (errReturn != EMC_SUCCESS)
        {
            MainHeap()->Free(pMem);
            return kResErrFailed;
        }

        pFile->Seek(m_pLayout->GetSectionOffset(NghLayout::kLayoutThumb), EFile::ST_SET);
        pFile->Write(pMem, m_pLayout->GetSectionTotalSize(NghLayout::kLayoutThumb));

        unsigned int uCurrentHouse = GetCurrentHouse();
        for (unsigned int i = 0; i < s_nNumHouses; i++)
        {
            errReturn = LoadHouseContents(i + 1, NULL, false);
            if (errReturn != EMC_SUCCESS)
            {
                MainHeap()->Free(pMem);
                return kResErrFailed;
            }

            memset(pMem, 0, nMaxSectionSize);
            errReturn = SaveHouseContents(i + 1, pMem);
            if (errReturn != EMC_SUCCESS)
            {
                MainHeap()->Free(pMem);
                return kResErrFailed;
            }

            pFile->Seek(m_pLayout->GetSectionOffset(NghLayout::kLayoutHouse) +
                            i * m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse),
                        EFile::ST_SET);
            pFile->Write(pMem, m_pLayout->GetSubSectionSize(NghLayout::kLayoutHouse));

            if (i + 1 != uCurrentHouse)
            {
                FlushHouseContents(i + 1);
            }
        }

        _eorFileSys.Destroy(pFile);
#if defined(EA_PLATFORM_PS2)
        FlushCache(WRITEBACK_DCACHE);
#endif
        if (_eorFileSys.Create(pFile, nghName.c_str(), "ab", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
        {
            memset(pMem, 0, nMaxSectionSize);
            pFile->Seek(0, EFile::ST_END);
            int nFileSizeDiff = MemoryCardCache::GetTotalSaveGameSize() - pFile->GetLength();

            while (nFileSizeDiff > 0)
            {
                if (nFileSizeDiff > (int)nMaxSectionSize)
                {
                    pFile->Write(pMem, nMaxSectionSize);
                    nFileSizeDiff -= nMaxSectionSize;
                }
                else
                {
                    pFile->Write(pMem, nFileSizeDiff);
                    nFileSizeDiff = 0;
                }
            }

            _eorFileSys.Destroy(pFile);
        }

        MainHeap()->Free(pMem);
    }
    else
    {
        return kResErrCreateFailed;
    }

    return 0;
}

int NghResFile::LoadFromFile(const char* fileName)
{
    StackString<kMaxPathLength> nghName;
    GetDefaultNghPath(fileName, nghName);

    EFile* pDefaultNghFile;
    _eorFileSys.Create(pDefaultNghFile, nghName.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
#if defined(EA_PLATFORM_PS2)
    if (pDefaultNghFile == NULL)
    {
        ESleep sleeper;
        while (pDefaultNghFile == NULL)
        {
            sleeper.Sleep(kOpenRetryDelayMS);
            _eorFileSys.Create(pDefaultNghFile, nghName.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
        }
    }
#else
    if (pDefaultNghFile == NULL)
    {
        return -1;
    }
#endif

    GetEORGlobals()->BeginSaveGame();
    m_sSourceFilePath.copy(nghName.c_str());
    m_nSourceType = SOURCE_DISK;

    unsigned char* fileBuffer;
    EMC_OpStatus errReturn;

    FlushSection(kSectionHost);
    unsigned int hostSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutHost);
    fileBuffer = new unsigned char[hostSectionSize];
    if (_pResLoader->ReadData(pDefaultNghFile, fileBuffer, m_pLayout->GetSectionOffset(NghLayout::kLayoutHost),
                              hostSectionSize, true, NULL) != hostSectionSize)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    errReturn = ReadHostSection(fileBuffer, false);
    delete[] fileBuffer;
    if (errReturn != EMC_SUCCESS)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    FlushSection(kSectionBoth);
    unsigned int bothSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutBoth);
    fileBuffer = new unsigned char[bothSectionSize];
    if (_pResLoader->ReadData(pDefaultNghFile, fileBuffer, m_pLayout->GetSectionOffset(NghLayout::kLayoutBoth),
                              bothSectionSize, true, NULL) != bothSectionSize)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    errReturn = ReadBothSection(fileBuffer, false);
    delete[] fileBuffer;
    if (errReturn != EMC_SUCCESS)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    FlushSection(kSectionThumb);
    unsigned int thumbSectionSize = m_pLayout->GetSectionTotalSize(NghLayout::kLayoutThumb);
    fileBuffer = new unsigned char[thumbSectionSize];
    if (_pResLoader->ReadData(pDefaultNghFile, fileBuffer, m_pLayout->GetSectionOffset(NghLayout::kLayoutThumb),
                              thumbSectionSize, true, NULL) != thumbSectionSize)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    errReturn = ReadThumbSection(fileBuffer, false);
    delete[] fileBuffer;
    if (errReturn != EMC_SUCCESS)
    {
        GetEORGlobals()->EndSaveGame();
        m_sSourceFilePath.erase();
        _eorFileSys.Destroy(pDefaultNghFile);
        return -1;
    }

    FlushAllHouseContents();
    GetEORGlobals()->EndSaveGame();
    _eorFileSys.Destroy(pDefaultNghFile);
    return 0;
}

EMC_OpStatus NghResFile::LoadAllHouseContents()
{
    EMC_OpStatus errReturn = EMC_SUCCESS;
    for (unsigned int i = 0; i < s_nNumHouses; i++)
    {
        unsigned int uHouseNum = i + 1;
        if (AreHouseContentsLoaded(uHouseNum))
        {
            continue;
        }

        errReturn = LoadHouseContents(uHouseNum, NULL, false);
        if (errReturn != EMC_SUCCESS)
        {
            return errReturn;
        }
    }

    return errReturn;
}

EMC_OpStatus NghResFile::SaveToMemoryCardCache()
{
    GetEORGlobals()->BeginSaveGame();
    StackString<kMaxPathLength> sOldSourceFilePath(m_sSourceFilePath);

    EMC_OpStatus errReturn;
    do
    {
        unsigned int uCurrentHouse = GetCurrentHouse();
        m_sSourceFilePath.copy(s_saveFileName);
        errReturn = WriteHostSection(NULL);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        errReturn = WriteBothSection(NULL);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        errReturn = WriteThumbSection(NULL);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        unsigned int i;
        for (i = 0; i < s_nNumHouses; i++)
        {
            unsigned int uHouseNum = i + 1;
            if (!AreHouseContentsLoaded(uHouseNum))
            {
                continue;
            }

            errReturn = SaveHouseContents(uHouseNum, NULL);
            if (errReturn != EMC_SUCCESS)
            {
                break;
            }

            if (uHouseNum != uCurrentHouse)
            {
                FlushHouseContents(uHouseNum);
            }
        }

        if (i == s_nNumHouses)
        {
            m_nSourceType = SOURCE_CARD;
        }
    } while (0);

    GetEORGlobals()->EndSaveGame();
    if (errReturn != EMC_SUCCESS)
    {
        m_sSourceFilePath.copy(sOldSourceFilePath);
    }

    return errReturn;
}

unsigned int NghResFile::ReadNghVersion(EFile* pFile) const
{
    unsigned int nHeaderSize = sizeof(NghResFileSectionHeader);
    unsigned int nFileStartLocation = pFile->Tell();
    unsigned int nHostSectionOffset = s_nghLayout11.GetSectionOffset(NghLayout::kLayoutHost);
    pFile->Seek(nHostSectionOffset, EFile::ST_SET);

    void* buf = ResourceHeap()->MallocWrapper(nHeaderSize, 0);
    unsigned int nNghVersion = 0;
    if (pFile->Read(buf, nHeaderSize) == nHeaderSize)
    {
        nNghVersion = ((NghResFileSectionHeader*)buf)->m_uVersion;
#if defined(EA_SYSTEM_BIG_ENDIAN)
        Swizzle4(&nNghVersion);
#endif
    }

    ResourceHeap()->Free(buf);
    pFile->Seek(nFileStartLocation, EFile::ST_SET);
    return nNghVersion;
}

EMC_OpStatus NghResFile::CopyDefaultNghToCache(const char* inFileName)
{
    StackString<kMaxPathLength> nghName;
    GetDefaultNghPath(inFileName, nghName);

    EFile* pDefaultNghFile;
    _eorFileSys.Create(pDefaultNghFile, nghName.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
#if defined(EA_PLATFORM_PS2)
    if (pDefaultNghFile == NULL)
    {
        ESleep sleeper;
        while (pDefaultNghFile == NULL)
        {
            sleeper.Sleep(kOpenRetryDelayMS);
            _eorFileSys.Create(pDefaultNghFile, nghName.c_str(), "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
        }
    }
#endif
    EMC_OpStatus errReturn;

    // POTENTIAL RETAIL BUG: pDefaultNghFile can be NULL
    unsigned int nNghVersion = ReadNghVersion(pDefaultNghFile);
    switch (nNghVersion)
    {
        case NghLayout::kVersion10:
            errReturn = ConvertDefaultNghToVersion11(pDefaultNghFile);
            break;
        case NghLayout::kVersion11:
            errReturn = CopyDefaultNghToCache_Version11(pDefaultNghFile);
            break;
        default:
            errReturn = EMC_FAILURE;
            break;
    }

    _eorFileSys.Destroy(pDefaultNghFile);
    if (errReturn != EMC_SUCCESS)
    {
        return errReturn;
    }

    m_sSourceFilePath.copy(s_saveFileName);
    m_nSourceType = SOURCE_CARD;
    return errReturn;
}

EMC_OpStatus NghResFile::CopyDefaultNghToCache_Version11(EFile* pFile)
{
    SetLayout(&s_nghLayout11);
    GetEORGlobals()->BeginSaveGame();

    unsigned int uFileSize = pFile->GetLength();
    EMC_OpStatus errReturn = EMC_SUCCESS;
    int bytesRemaining = uFileSize;

    unsigned int uMaxWriteSize = m_pLayout->GetSectionMaxSize();
    void* pWriteBuf = MainHeap()->MallocAlignedWrapper(uMaxWriteSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    unsigned int readOffset = 0;
    NghSubSectionIterator iter(m_pLayout);

    FlushSection(kSectionHost);
    FlushSection(kSectionBoth);
    FlushSection(kSectionThumb);
    FlushAllHouseContents();

    uMaxWriteSize = 0;
    while (bytesRemaining > 0)
    {
        unsigned int uWriteSize = iter.GetCurrSubSectionSize();
        if (uWriteSize == 0)
        {
            break;
        }

        if (uWriteSize != _pResLoader->ReadData(pFile, pWriteBuf, readOffset, uWriteSize, true, NULL))
        {
            errReturn = EMC_FAILURE;
            break;
        }

        switch (iter.GetCurrSection())
        {
            case NghLayout::kLayoutUnknown0:
            case NghLayout::kLayoutValidation:
            {
                errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                                  s_nghLayout11.GetSectionOffset(iter.GetCurrSection()),
                                                                  uWriteSize, false);
                break;
            }

            case NghLayout::kLayoutHost:
            {
                ReadHostSection(pWriteBuf, false);
                if (kIsBigEndian)
                {
                    WriteHostSection(pWriteBuf);
                }

                errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                                  s_nghLayout11.GetSectionOffset(iter.GetCurrSection()),
                                                                  uWriteSize, true);
                break;
            }

            case NghLayout::kLayoutBoth:
            {
                ReadBothSection(pWriteBuf, false);
                if (kIsBigEndian)
                {
                    WriteBothSection(pWriteBuf);
                }

                GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                      s_nghLayout11.GetSectionOffset(iter.GetCurrSection()), uWriteSize,
                                                      true);
                break;
            }

            case NghLayout::kLayoutThumb:
            {
                ReadThumbSubSection(pWriteBuf, iter.GetCurrSubSection(), false);
#if defined(EA_SYSTEM_BIG_ENDIAN)
                unsigned int nThumbDataSize = 0;
                unsigned int nThumbCompressedSize = 0;
                WriteThumbSubSection(pWriteBuf, iter.GetCurrSubSection(), nThumbDataSize, nThumbCompressedSize);
#endif

                unsigned int nWriteOffset = s_nghLayout11.GetSectionOffset(iter.GetCurrSection()) +
                                            iter.GetCurrSubSection() * iter.GetCurrSubSectionSize();
                GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf, nWriteOffset, uWriteSize, true);
                break;
            }

            case NghLayout::kLayoutHouse:
            {
                unsigned int nCurrHouse = iter.GetCurrSubSection();
                if (kIsBigEndian)
                {
                    LoadHouseContents(nCurrHouse + 1, pWriteBuf, false);
                    SaveHouseContents(nCurrHouse + 1, pWriteBuf);
                    FlushHouseContents(nCurrHouse + 1);
                }

                unsigned int nWriteOffset = s_nghLayout11.GetSectionOffset(iter.GetCurrSection()) +
                                            s_nghLayout11.GetSubSectionSize(iter.GetCurrSection()) * nCurrHouse;
                errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf, nWriteOffset,
                                                                  uWriteSize, true);
                break;
            }

            case NghLayout::kLayoutUnknown6:
            case NghLayout::kLayoutUnknown7:
                break;
            default:
                errReturn = EMC_FAILURE;
                break;
        }

        if (errReturn == EMC_FAILURE)
        {
            break;
        }

        readOffset += uWriteSize;
        bytesRemaining -= uWriteSize;
        iter.Next();
    }

    MainHeap()->Free(pWriteBuf);
    GetEORGlobals()->EndSaveGame();
    return errReturn;
}

EMC_OpStatus NghResFile::ConvertDefaultNghToVersion11(EFile* pFile)
{
    m_bConvertingFromV10ToV11 = true;
    SetLayout(&s_nghLayout11);
    GetEORGlobals()->BeginSaveGame();

    unsigned int uFileSize = pFile->GetLength();
    EMC_OpStatus errReturn = EMC_SUCCESS;
    int bytesRemaining = uFileSize;

    unsigned int uMaxWriteSize = (s_nghLayout10.GetSectionMaxSize() > s_nghLayout11.GetSectionMaxSize()) ?
                                     s_nghLayout10.GetSectionMaxSize() :
                                     s_nghLayout11.GetSectionMaxSize();
    uMaxWriteSize =
        (uMaxWriteSize > s_nghLayout10.GetNumThumbnails() * s_nghLayout10.GetSubSectionSize(NghLayout::kLayoutThumb)) ?
            uMaxWriteSize :
            s_nghLayout10.GetNumThumbnails() * s_nghLayout10.GetSubSectionSize(NghLayout::kLayoutThumb);
    uMaxWriteSize =
        (uMaxWriteSize > s_nghLayout11.GetNumThumbnails() * s_nghLayout11.GetSubSectionSize(NghLayout::kLayoutThumb)) ?
            uMaxWriteSize :
            s_nghLayout11.GetNumThumbnails() * s_nghLayout11.GetSubSectionSize(NghLayout::kLayoutThumb);

    void* pWriteBuf = MainHeap()->MallocAlignedWrapper(uMaxWriteSize, MemoryCardCache::kCardBufferAlign, 0, 0);
    unsigned int readOffset = 0;
    bool bThumbSectionRead = false;
    NghSubSectionIterator iter(&s_nghLayout10);

    while (bytesRemaining > 0)
    {
        unsigned int uWriteSize = iter.GetCurrSubSectionSize();
        if (uWriteSize == 0)
        {
            break;
        }

        if (uWriteSize != _pResLoader->ReadData(pFile, pWriteBuf, readOffset, uWriteSize, true, NULL))
        {
            errReturn = EMC_FAILURE;
            break;
        }

        GetMemoryCardCache()->SetSourceIsFile();
        switch (iter.GetCurrSection())
        {
            case NghLayout::kLayoutUnknown0:
            case NghLayout::kLayoutValidation:
            {
                errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                                  s_nghLayout11.GetSectionOffset(iter.GetCurrSection()),
                                                                  uWriteSize, false);
                break;
            }

            case NghLayout::kLayoutHost:
            {
                FlushSection(kSectionHost);
                ReadHostSection(pWriteBuf, false);
                WriteHostSection(pWriteBuf);
                FlushSection(kSectionHost);
                GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                      s_nghLayout11.GetSectionOffset(iter.GetCurrSection()), uWriteSize,
                                                      true);

                m_nSourceType = SOURCE_CARD;
                errReturn = ReadHostSection(NULL, false);
                m_nSourceType = SOURCE_DISK;
                break;
            }

            case NghLayout::kLayoutBoth:
            {
                FlushSection(kSectionBoth);
                ReadBothSection(pWriteBuf, false);
                WriteBothSection(pWriteBuf);
                FlushSection(kSectionBoth);
                GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                      s_nghLayout11.GetSectionOffset(iter.GetCurrSection()), uWriteSize,
                                                      true);

                m_nSourceType = SOURCE_CARD;
                errReturn = ReadBothSection(NULL, false);
                m_nSourceType = SOURCE_DISK;
                break;
            }

            case NghLayout::kLayoutThumb:
            {
                if (bThumbSectionRead)
                {
                    break;
                }

                FlushSection(kSectionThumb);
                unsigned int nSubSectionSize = iter.GetCurrSubSectionSize();
                unsigned int nExpectedSize = nSubSectionSize * (kNumThumbnails - 1);
                unsigned int nActualSize = _pResLoader->ReadData(
                    pFile, (char*)pWriteBuf + nSubSectionSize, readOffset + nSubSectionSize, nExpectedSize, true, NULL);
                if (nExpectedSize != nActualSize)
                {
                    errReturn = EMC_FAILURE;
                    break;
                }

                s_nNumThumbnails = kNumThumbnails;
                ReadThumbSection(pWriteBuf, false);
                s_nNumThumbnails = kNumThumbnails;
                WriteThumbSection(pWriteBuf);
                FlushSection(kSectionThumb);

                for (unsigned int i = 0; i < kNumThumbnails; i++)
                {
                    unsigned int nWriteOffset =
                        s_nghLayout11.GetSectionOffset(iter.GetCurrSection()) + i * nSubSectionSize;
                    GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf + nSubSectionSize * i,
                                                          nWriteOffset, nSubSectionSize, true);
                }

                m_nSourceType = SOURCE_CARD;
                errReturn = ReadThumbSection(NULL, false);
                m_nSourceType = SOURCE_DISK;
                bThumbSectionRead = true;
                break;
            }

            case NghLayout::kLayoutHouse:
            {
                unsigned int nCurrHouse = iter.GetCurrSubSection();
                if (nCurrHouse >= kVersion11NumHouses)
                {
                    break;
                }

                FlushHouseContents(nCurrHouse + 1);
                LoadHouseContents(nCurrHouse + 1, pWriteBuf, false);
                SaveHouseContents(nCurrHouse + 1, pWriteBuf);
                FlushHouseContents(nCurrHouse + 1);

                unsigned int nWriteOffset = s_nghLayout11.GetSectionOffset(iter.GetCurrSection()) +
                                            s_nghLayout11.GetSubSectionSize(iter.GetCurrSection()) * nCurrHouse;
                errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf, nWriteOffset,
                                                                  uWriteSize, true);

                if (nCurrHouse == kVersion10NumHouses - 1)
                {
                    for (nCurrHouse = kVersion10NumHouses - 1; nCurrHouse < kVersion11NumHouses; nCurrHouse++)
                    {
                        unsigned int nWriteOffset = s_nghLayout11.GetSectionOffset(iter.GetCurrSection()) +
                                                    s_nghLayout11.GetSubSectionSize(iter.GetCurrSection()) * nCurrHouse;
                        errReturn = GetMemoryCardCache()->CacheNghSection(&s_nghLayout11, (char*)pWriteBuf,
                                                                          nWriteOffset, uWriteSize, true);
                    }
                }
                break;
            }

            case NghLayout::kLayoutUnknown6:
            case NghLayout::kLayoutUnknown7:
                break;
            default:
                errReturn = EMC_FAILURE;
                break;
        }

        if (errReturn == EMC_FAILURE)
        {
            break;
        }

        readOffset += uWriteSize;
        bytesRemaining -= uWriteSize;
        iter.Next();
    }

    MainHeap()->Free(pWriteBuf);
    SourceType storeSourceType = m_nSourceType;
    m_nSourceType = SOURCE_CARD;
    for (int i = kVersion10NumHouses + 1; i <= kVersion11NumHouses; i++)
    {
        FlushHouseData(i);
        FlushHouseContents(i);
        CopyHouse(i, *this, kVersion10NumHouses);
    }

    m_nSourceType = storeSourceType;
    GetEORGlobals()->EndSaveGame();
    m_bConvertingFromV10ToV11 = false;
    return errReturn;
}

EMC_OpStatus NghResFile::LoadFromMemoryCardCache()
{
    GetEORGlobals()->BeginSaveGame();
    m_sSourceFilePath.copy(s_saveFileName);

    EMC_OpStatus errReturn;
    do
    {
        m_nSourceType = SOURCE_CARD;
        FlushSection(kSectionHost);
        errReturn = ReadHostSection(NULL, false);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        FlushSection(kSectionBoth);
        errReturn = ReadBothSection(NULL, false);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        FlushSection(kSectionThumb);
        errReturn = ReadThumbSection(NULL, false);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        FlushAllHouseContents();
        m_nSourceType = SOURCE_CARD;
    } while (0);

    GetEORGlobals()->EndSaveGame();
    _pCtrlMan->Flush();
    return errReturn;
}

EMC_OpStatus NghResFile::CopyHouse(int dstHouseNum, NghResFile& srcFile, int srcHouseNum)
{
    unsigned int i;
    StackString<64> dummy;

    if (&srcFile != this)
    {
        EString filename;
        StackString<kMaxPathLength> fullname;
        srcFile.GetFileName(fullname);
        {
            EString efullname(fullname.c_str());
            filename = efullname.ExtractFilename();
        }

        if (srcFile.LoadFromFile(filename))
        {
            return EMC_FAILURE;
        }
    }

    EMC_OpStatus errReturn = srcFile.LoadHouseContents(srcHouseNum, NULL, false);
    if (errReturn != EMC_SUCCESS)
    {
        return errReturn;
    }

    for (i = 0; i < kHouseResCount; i++)
    {
        DeleteList(m_ppHouseWriteInfo[dstHouseNum - 1][i]);
        m_ppHouseWriteInfo[dstHouseNum - 1][i] = NULL;
    }

    unsigned int uPreviousHouseNumber = GetCurrentHouse();
    SetCurrentHouse(dstHouseNum);

    for (i = 0; i < kHouseResCount; i++)
    {
        NghResFileWriteInfo* pNode = srcFile.m_ppHouseWriteInfo[srcHouseNum - 1][i];
        for (; pNode; pNode = pNode->pNext)
        {
            if (&srcFile != this)
            {
                Memory::HIsOwner(pNode->handle);
            }

            Add(pNode->handle, s_houseIndex[i], pNode->resIndex, dummy, !kIsBigEndian);
            pNode->handle = Memory::HDuplicate_nodbg(pNode->handle);
        }
    }

    SetCurrentHouse(uPreviousHouseNumber);
    errReturn = SaveHouseContents(dstHouseNum, NULL);
    if (errReturn != EMC_SUCCESS)
    {
        return errReturn;
    }

    return WriteHostSection(NULL);
}

void NghResFile::GetDefaultNghPath(const char* fileName, StackString<kMaxPathLength>& outPath) const
{
    outPath = StackString<kMaxPathLength>(_pApp->GetRootDirectory());
    outPath.append(fileName, -1);
}

MemoryCardCache* NghResFile::GetMemoryCardCache()
{
    if (!m_pMemoryCardCache->IsInitialized())
    {
        m_pMemoryCardCache->Init(m_pLayout);
    }
    return m_pMemoryCardCache;
}

#if defined(EA_SYSTEM_BIG_ENDIAN)
void NghResFile::SwapTwoByteNumber(unsigned short* pNumber)
{
    unsigned char* pFakeArray = (unsigned char*)pNumber;
    unsigned char nBuffer = pFakeArray[1];
    pFakeArray[1] = pFakeArray[0];
    pFakeArray[0] = nBuffer;
}

void NghResFile::SwapFourByteNumber(unsigned int* pNumber)
{
    unsigned char* pFakeArray = (unsigned char*)pNumber;
    unsigned char nBuffer = pFakeArray[3];
    pFakeArray[3] = pFakeArray[0];
    pFakeArray[0] = nBuffer;

    nBuffer = pFakeArray[2];
    pFakeArray[2] = pFakeArray[1];
    pFakeArray[1] = nBuffer;
}
#endif

void NghResFileSectionHeader::EndianSwap()
{
    Swizzle4(&m_uSectionType);
    Swizzle4(&m_uSize);
    Swizzle4(&m_uDataSize);
    Swizzle4(&m_uCompressedDataSize);
    Swizzle4(&m_uChecksum);
    Swizzle4(&m_uVersion);
    Swizzle4(&m_uNumEntries);
}

bool NghResFile::HasSaveSection(NghResFile::RegistryID id)
{
    RegistryNode regNode;
    return FindNodeInRegistry(id, regNode) && regNode.saveSection;
}

bool NghResFile::RegisterSection(NghResFile::RegistryID id,
                                 void (*saveSection)(NghResFile::SectionID, NghResFile::SaveRecord&),
                                 void (*loadSection)(NghResFile::SectionID, const NghResFile::SaveRecord&),
                                 void (*saveComplete)(NghResFile::SectionID, const NghResFile::SaveRecord&))
{
    for (RegistryNode* iter = m_registry.begin(); iter < m_registry.end(); iter++)
    {
        if ((int)iter->id == (int)id)
        {
            return false;
        }
    }

    m_registry.push_back(RegistryNode(id, saveSection, loadSection, saveComplete));
    return true;
}

bool NghResFile::FindNodeInRegistry(NghResFile::RegistryID id, NghResFile::RegistryNode& node)
{
    bool found = false;
    for (RegistryNode* iter = m_registry.begin(); iter < m_registry.end(); iter++)
    {
        if ((int)iter->id == (int)id)
        {
            node = *iter;
            found = true;
            break;
        }
    }

    return found;
}

void NghResFile::SectionSaveViaRegistry(NghResFile::RegistryID id,
                                        NghResFile::SectionID section,
                                        NghResFile::SaveRecord& saveRec)
{
    RegistryNode regNode;
    if (FindNodeInRegistry(id, regNode) && regNode.saveSection)
    {
        regNode.saveSection(section, saveRec);
    }
}

void NghResFile::SaveCompleteViaRegistry(NghResFile::RegistryID id,
                                         NghResFile::SectionID section,
                                         NghResFile::SaveRecord& saveRec)
{
    RegistryNode regNode;
    if (FindNodeInRegistry(id, regNode) && regNode.saveComplete)
    {
        regNode.saveComplete(section, saveRec);
    }
}

void NghResFile::SectionLoadViaRegistry(NghResFile::RegistryID id,
                                        NghResFile::SectionID section,
                                        NghResFile::SaveRecord& saveRec)
{
    RegistryNode regNode;
    if (FindNodeInRegistry(id, regNode) && regNode.loadSection)
    {
        regNode.loadSection(section, saveRec);
    }
}

void NghResFile::SetStoreChecksum(bool storeChecksum) { m_bStoreChecksum = storeChecksum; }

void NghResFile::ResetChecksums()
{
    NghResFile::m_uBothSectionChecksum = 0;
    NghResFile::m_uLastBothSectionChecksum = 0;
}

int NghLayout::GetSectionNumberForOffset(unsigned int offset) const
{
    int sOffset = offset;
    int section;
    for (section = 0; m_section[section].m_subSectionSize != 0; section++)
    {
        sOffset -= m_section[section].m_sectionSize;
        if (sOffset < 0)
        {
            break;
        }
    }

    return section;
}

int NghLayout::GetSubSectionNumberForOffset(unsigned int offset) const
{
    int sOffset = offset;
    int subSection = 0;
    for (int s = 0; m_section[s].m_subSectionSize != 0; s++)
    {
        for (unsigned int i = 0; i < m_section[s].m_subSectionCnt; i++)
        {
            sOffset -= m_section[s].m_subSectionSize;
            if (sOffset < 0)
            {
                break;
            }

            subSection++;
        }

        if (sOffset < 0)
        {
            break;
        }
    }

    return subSection;
}

bool NghLayout::IsOffsetARegistrySubSection(unsigned int offset,
                                            NghResFile::RegistryID& registryId,
                                            NghResFile::SectionID& sectionId)
{
    bool valid = true;
    sectionId = NghResFile::SectionNullId;

    NghSubSectionIterator iter(this);
    while (iter.GetCurrOffset() != offset)
    {
        if (iter.GetCurrSubSectionSize() == 0)
        {
            break;
        }

        iter.Next();
    }

    registryId = m_section[iter.GetCurrSection()].m_registeryId;
    if (registryId == NghResFile::RegistryNullId)
    {
        return false;
    }

    NghResFile::SectionID firstSubSectionId = m_section[iter.GetCurrSection()].m_firstSubSectionId;
    unsigned int subSectionIndex = iter.GetCurrSubSection();

    if (firstSubSectionId == NghResFile::UIDBSection1ID)
    {
        switch (subSectionIndex)
        {
            case 0:
                sectionId = NghResFile::UIDBSection1ID;
                break;
            case 1:
                sectionId = NghResFile::UIDBSection2ID;
                break;
            case 2:
                sectionId = NghResFile::UIDBSection3ID;
                break;
            case 3:
                sectionId = NghResFile::UIDBSection4ID;
                break;
            default:
                valid = false;
                break;
        }
    }
    else if (firstSubSectionId == NghResFile::UIxxSection1ID)
    {
        switch (subSectionIndex)
        {
            case 0:
                sectionId = NghResFile::UIxxSection1ID;
                break;
            case 1:
                sectionId = NghResFile::UIxxSection2ID;
                break;
            case 2:
                sectionId = NghResFile::UIxxSection3ID;
                break;
            case 3:
                sectionId = NghResFile::UIxxSection4ID;
                break;
            default:
                valid = false;
                break;
        }
    }

    return valid;
}

int ThumbnailCompresser::Encode(unsigned char* inBuffer, int inBufferLen, unsigned char* outBuffer, int)
{
    if (inBufferLen >= (int)GetNghResFile()->GetLayout()->GetSubSectionSize(NghLayout::kLayoutThumb))
    {
        *outBuffer++ = kTHUMB_COMPRESSED;

        ThumbNailImageFormat* pThumbnail = (ThumbNailImageFormat*)inBuffer;
        ThumbNailCompressedImageFormat* pDest = (ThumbNailCompressedImageFormat*)outBuffer;

        memcpy(pDest->header, pThumbnail->header, sizeof(pDest->header));
        memcpy(pDest->image, pThumbnail->image, sizeof(pDest->image));

        memset(pDest->alphaMap, 0, sizeof(pDest->alphaMap));
        for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
        {
            unsigned int paletteEntry = pThumbnail->paletteEntry[i];
            int firstByte = ThumbNailImageFormat::kFirstColorByte;
            for (int byte = firstByte; byte < firstByte + ThumbNailImageFormat::kNumColors; byte++)
            {
                int shift = byte * ThumbNailImageFormat::kBitsPerColor;
                pDest->paletteEntry[i][byte - firstByte] =
                    (paletteEntry & (ThumbNailImageFormat::kColorMask << shift)) >> shift;
            }

            int j = i / 8;
            int k = i % 8;
            if ((paletteEntry & (ThumbNailImageFormat::kColorMask << ThumbNailImageFormat::kAlphaShift)) != 0)
            {
                pDest->alphaMap[j] |= 1 << k;
            }
        }

        return sizeof(*pDest) + 1;
    }

    if (inBufferLen > 0)
    {
        outBuffer[0] = kTHUMB_NO_COMPRESSION;
        memcpy(outBuffer + 1, inBuffer, inBufferLen);
        return inBufferLen + 1;
    }

    return 0;
}

int ThumbnailCompresser::Decode(unsigned char* inBuffer, int inBufferLen, unsigned char* outBuffer, int)
{
    if (inBufferLen == 0)
    {
        return 0;
    }

    if (inBuffer[0] == kTHUMB_NO_COMPRESSION)
    {
        memcpy(outBuffer, inBuffer + 1, inBufferLen - 1);
        return inBufferLen - 1;
    }
    else if (inBuffer[0] == kTHUMB_COMPRESSED)
    {
        inBuffer++;

        ThumbNailImageFormat* pThumbnail = (ThumbNailImageFormat*)outBuffer;
        ThumbNailCompressedImageFormat* pCompressedSrc = (ThumbNailCompressedImageFormat*)inBuffer;

        memcpy(pThumbnail->header, pCompressedSrc->header, sizeof(pThumbnail->header));
        memcpy(pThumbnail->image, pCompressedSrc->image, sizeof(pThumbnail->image));

        for (int i = 0; i < ThumbNailImageFormat::kNumPaletteEntries; i++)
        {
            unsigned int paletteEntry = 0;
            int firstByte = ThumbNailImageFormat::kFirstColorByte;
            for (int j = firstByte; j < firstByte + ThumbNailImageFormat::kNumColors; j++)
            {
                paletteEntry |= pCompressedSrc->paletteEntry[i][j - firstByte]
                                << (j * ThumbNailImageFormat::kBitsPerColor);
            }

            if (pCompressedSrc->alphaMap[i / 8] & (1 << (i % 8)))
            {
                paletteEntry |= ThumbNailImageFormat::kOpaqueAlpha << ThumbNailImageFormat::kAlphaShift;
            }

            pThumbnail->paletteEntry[i] = paletteEntry;
        }

        return sizeof(ThumbNailImageFormat);
    }

    return -1;
}
