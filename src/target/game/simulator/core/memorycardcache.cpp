#include "target/game/simulator/core/memorycardcache.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/utility/swizzle.h"
#include "target/game/simulator/core/nghresfile.h"
#include "common/base/core/bittricks.h"
#include "common/engine/utility/e_memorycard.h"

static const int kCacheSizeGranularity = 8 * 1024;
static const int kEmptySectionSize = 512;

EMC_OpStatus MemoryCardCache::Init(NghLayout* pLayout)
{
    if (m_systemInitialized)
    {
        return EMC_SUCCESS;
    }

    m_cacheValid = false;
    m_configValid = false;
    m_pLayout = pLayout;
    DestroySubsectionCache();

    unsigned int size = pLayout->GetSubSectionCnt() * sizeof(*m_cache);
    m_cache = (char**)MainHeap()->MallocAlignedWrapper(size, 4, 0, 0);
    memset(m_cache, 0, size);

    m_cacheSizes = (size_t*)MainHeap()->MallocWrapper(pLayout->GetSubSectionCnt() * sizeof(*m_cacheSizes), 0);
    memset(m_cacheSizes, 0, pLayout->GetSubSectionCnt() * sizeof(*m_cacheSizes));

    if (m_configCache == NULL)
    {
        m_configCache = (char*)ResourceHeap()->MallocAlignedWrapper(s_configCacheSize, kCardBufferAlign, 0, 0);
        if (m_configCache == NULL)
        {
            m_lastError = NotEnoughMemory;
            return EMC_FAILURE;
        }
    }

    m_systemInitialized = true;
    m_lastError = NoError;
    return EMC_SUCCESS;
}

void MemoryCardCache::Destroy()
{
    DestroySubsectionCache();
    if (m_configCache != NULL)
    {
        ResourceHeap()->Free(m_configCache);
        m_configCache = NULL;
    }
    m_cacheValid = false;
    m_configValid = false;
    m_systemInitialized = false;
}

void MemoryCardCache::DestroySubsectionCache()
{
    if (m_cache == NULL)
    {
        return;
    }

    for (unsigned int i = 0; i < m_pLayout->GetSubSectionCnt(); i++)
    {
        if (m_cache[i] != NULL)
        {
            MainHeap()->Free(m_cache[i]);
            m_cache[i] = NULL;
        }
    }

    if (m_cacheSizes != NULL)
    {
        MainHeap()->Free(m_cacheSizes);
        m_cacheSizes = NULL;
    }

    MainHeap()->Free(m_cache);
    m_cache = NULL;
}

bool MemoryCardCache::IsSubSectionCached(const NghLayout* pLayout, unsigned int section, int subSection)
{
    unsigned int subSectionSize = pLayout->GetSubSectionSize(section);
    NghResFileSectionHeader* header = (NghResFileSectionHeader*)m_cache[subSection];
    return header != NULL && header->GetSize() <= subSectionSize;
}

EMC_OpStatus MemoryCardCache::GetSection(const NghLayout* pLayout, char* buff, unsigned int offset, unsigned int size)
{
    NghResFileSectionHeader* header;
    if (!m_cacheValid)
    {
        m_lastError = CacheInvalid;
        return EMC_FAILURE;
    }

    int subSection = pLayout->GetSubSectionNumberForOffset(offset);
    if (m_cache != NULL && (header = (NghResFileSectionHeader*)m_cache[subSection]) != NULL)
    {
        unsigned int copySize = size;
        if (offset != 0 && offset != pLayout->GetSectionOffset(NghLayout::kLayoutValidation) &&
            size > header->GetSize())
        {
            copySize = header->GetSize();
            memset(buff, 0, size);
        }
        memcpy(buff, m_cache[subSection], copySize);
        return EMC_SUCCESS;
    }

    m_lastError = LoadError;
    return EMC_FAILURE;
}

EMC_OpStatus MemoryCardCache::PutSection(const NghLayout* pLayout,
                                         const char* buff,
                                         unsigned int offset,
                                         unsigned int size)
{
    unsigned int nNewAllocationSize;
    if (!m_systemInitialized || m_cache == NULL)
    {
        m_lastError = CacheInvalid;
        return EMC_FAILURE;
    }

    int subSection = pLayout->GetSubSectionNumberForOffset(offset);
    int nSection = pLayout->GetSectionNumberForOffset(offset);

    switch (nSection)
    {
        case NghLayout::kLayoutUnknown0:
        case NghLayout::kLayoutValidation:
            nNewAllocationSize = size;
            break;
        case NghLayout::kLayoutHost:
            nNewAllocationSize = pLayout->GetSectionTotalSize(NghLayout::kLayoutHost);
            break;
        case NghLayout::kLayoutBoth:
            nNewAllocationSize = EA::RoundUpTo<int, kCacheSizeGranularity>(size);
            break;
        case NghLayout::kLayoutThumb:
            nNewAllocationSize = size;
            break;
        case NghLayout::kLayoutHouse:
            nNewAllocationSize = EA::RoundUpTo<int, kCacheSizeGranularity>(size);
            break;
        default:
            nNewAllocationSize = size;
            break;
    }

    if (m_cache[subSection] != NULL && m_cacheSizes[subSection] != nNewAllocationSize)
    {
        MainHeap()->Free(m_cache[subSection]);
        m_cache[subSection] = NULL;
        m_cacheSizes[subSection] = 0;
    }

    if (m_cache[subSection] == NULL)
    {
        m_cache[subSection] = (char*)MainHeap()->MallocAlignedWrapper(nNewAllocationSize, kCardBufferAlign, 0, 0);
        m_cacheSizes[subSection] = nNewAllocationSize;
    }

    if (m_cache[subSection] == NULL)
    {
        m_cacheSizes[subSection] = 0;
        m_lastError = NotEnoughMemory;
        return EMC_FAILURE;
    }

    memcpy(m_cache[subSection], buff, size);
    m_cacheValid = true;
    return EMC_SUCCESS;
}

EMC_OpStatus MemoryCardCache::CacheNghSection(NghLayout* pLayout,
                                              char* buff,
                                              unsigned int offset,
                                              unsigned int bufsize,
                                              bool bIgnoreEndian)
{
    NghResFileSectionHeader* pSecHeader = (NghResFileSectionHeader*)buff;
    if (offset == 0 || offset == pLayout->GetSectionOffset(NghLayout::kLayoutValidation))
    {
        return PutSection(pLayout, buff, offset,
                          pLayout->GetSubSectionSize(pLayout->GetSubSectionNumberForOffset(offset)));
    }

    if (kIsBigEndian && m_sourceIsFile && !bIgnoreEndian)
    {
        pSecHeader->EndianSwap();
    }

    unsigned int datasize = pSecHeader->GetSize();
    if (!m_sourceIsFile)
    {
        if (datasize == 0 || datasize > bufsize)
        {
            m_lastError = SaveError;
            return EMC_FAILURE;
        }

        EMC_OpStatus verified = EMemoryCard::VerifyChecksum<NghResFileSectionHeader>(pSecHeader, datasize);
        if (verified != EMC_SUCCESS)
        {
            m_lastError = SaveError;
            return EMC_FAILURE;
        }
    }

    return PutSection(pLayout, buff, offset, datasize);
}

EMC_OpStatus MemoryCardCache::LoadCacheFromMemoryCard(const MemoryDevicePort_t& port)
{ return LoadCacheFromMemoryCard(port, GetNghResFile()); }

EMC_OpStatus MemoryCardCache::LoadCacheFromMemoryCard(const MemoryDevicePort_t& port, NghResFile* pFile)
{
    m_sourceIsFile = false;

    EMC_OpStatus errReturn;
    bool fileOpened = false;
    do
    {
        errReturn = _pMemoryCard->OpenForIO(NghResFile::s_saveFileName, port);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        fileOpened = true;
        unsigned int uMaxWriteSize = pFile->GetLayout()->GetSectionMaxSize();
        void* pWriteBuf = ResourceHeap()->MallocAlignedWrapper(uMaxWriteSize, kCardBufferAlign, 0, 0);

        NghSubSectionIterator iter(pFile->GetLayout());
        unsigned int offset = 0;
        unsigned int loadSize;
        while ((loadSize = iter.GetCurrSubSectionSize()) != 0)
        {
            errReturn = _pMemoryCard->LoadDataChunkS(NghResFile::s_saveFileName, port, loadSize, offset, pWriteBuf);
            if (errReturn != EMC_SUCCESS)
            {
                break;
            }

            NghResFile::RegistryID registryId;
            NghResFile::SectionID sectionId;
            NghResFile::SaveRecord saveRec;
            if (pFile->GetLayout()->IsOffsetARegistrySubSection(offset, registryId, sectionId))
            {
                saveRec.ptr = pWriteBuf;
                saveRec.size = loadSize;
                pFile->SectionLoadViaRegistry(registryId, sectionId, saveRec);
            }
            else if (!CacheNghSection(pFile->GetLayout(), (char*)pWriteBuf, offset, loadSize, false))
            {
                errReturn = EMC_FAILURE;
                break;
            }

            offset += loadSize;
            iter.Next();
        }

        ResourceHeap()->Free(pWriteBuf);
        if (errReturn == EMC_SUCCESS)
        {
            pFile->m_sSourceFilePath.copy(NghResFile::s_saveFileName);
            pFile->m_nSourceType = SOURCE_CARD;
        }
    } while (0);

    if (fileOpened)
    {
        _pMemoryCard->CloseForIO(NghResFile::s_saveFileName, port);
    }

    if (errReturn != EMC_SUCCESS)
    {
        m_lastError = LoadError;
    }
    else
    {
        m_cacheValid = true;
    }

    return errReturn;
}

EMC_OpStatus MemoryCardCache::LoadConfigFromMemoryCard(const MemoryDevicePort_t& port)
{
    EMC_OpStatus errReturn;
    bool fileOpened = false;
    errReturn = _pMemoryCard->OpenForIO(NghResFile::s_configFileName, port);
    if (errReturn == EMC_SUCCESS)
    {
        fileOpened = true;
#if defined(EA_PLATFORM_REVOLUTION)
        errReturn = _pMemoryCard->LoadDataChunkS(NghResFile::s_configFileName, port, s_configCacheSize,
                                                 s_ngcSaveConfigPosition, m_configCache);
#else
        errReturn = _pMemoryCard->LoadDataS(NghResFile::s_configFileName, port, s_configCacheSize, m_configCache);
#endif
    }

    if (fileOpened)
    {
        _pMemoryCard->CloseForIO(NghResFile::s_configFileName, port);
    }

    if (errReturn != EMC_SUCCESS)
    {
        m_lastError = LoadError;
    }
    else
    {
        m_configValid = true;
    }

    return errReturn;
}

EMC_OpStatus MemoryCardCache::SaveAllToMemoryCard(const MemoryDevicePort_t& port)
{
    if (!m_cacheValid || !m_configValid)
    {
        m_lastError = CacheInvalid;
        return EMC_FAILURE;
    }

    EMC_OpStatus errReturn;
    bool fileOpened = false;
    do
    {
        errReturn = _pMemoryCard->CreateFileS(NghResFile::s_saveFileName, port, GetTotalSaveGameSize());
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        errReturn = GetNghResFile()->ValidateSaveGame(NghResFile::s_saveFileName, port, false);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        errReturn = _pMemoryCard->OpenForIO(NghResFile::s_saveFileName, port);
        if (errReturn != EMC_SUCCESS)
        {
            break;
        }

        fileOpened = true;
        unsigned int uMaxWriteSize = GetNghResFile()->GetLayout()->GetSectionMaxSize();
        void* pWriteBuf = ResourceHeap()->MallocAlignedWrapper(uMaxWriteSize, kCardBufferAlign, 0, 0);

        NghSubSectionIterator iter(GetNghResFile()->GetLayout());
        unsigned int offset = 0;
        unsigned int readSize;
        while ((readSize = iter.GetCurrSubSectionSize()) != 0)
        {
            unsigned int cardWriteSize;
            void* cardWriteBuff = pWriteBuf;
            bool usingRegistry = false;
            NghResFile::RegistryID registryId;
            NghResFile::SectionID sectionId;
            NghResFile::SaveRecord saveRec;

            if (GetNghResFile()->GetLayout()->IsOffsetARegistrySubSection(offset, registryId, sectionId))
            {
                GetNghResFile()->SectionSaveViaRegistry(registryId, sectionId, saveRec);
                cardWriteBuff = saveRec.ptr;
                usingRegistry = true;
                cardWriteSize = saveRec.size;

                if ((unsigned int)cardWriteBuff & (kCardBufferAlign - 1))
                {
                    memcpy(pWriteBuf, cardWriteBuff, cardWriteSize);
                    cardWriteBuff = pWriteBuf;
                }
            }
            else if (!GetSection(GetNghResFile()->GetLayout(), (char*)pWriteBuf, offset, readSize))
            {
                cardWriteSize = kEmptySectionSize;
                memset(pWriteBuf, 0, kEmptySectionSize);
            }
            else if (offset != 0 &&
                     offset != GetNghResFile()->GetLayout()->GetSectionOffset(NghLayout::kLayoutValidation))
            {
                cardWriteSize = ((NghResFileSectionHeader*)pWriteBuf)->GetSize();
            }
            else
            {
                cardWriteSize = readSize;
            }

#if defined(EA_PLATFORM_REVOLUTION)
            if (offset == 0)
            {
                cardWriteSize = 0;
            }
#endif

            if (cardWriteSize != 0)
            {
                if (GetNghResFile()->GetLayout()->GetSectionOffset(NghLayout::kLayoutValidation) != offset)
                {
                    errReturn = _pMemoryCard->SaveDataChunkS(NghResFile::s_saveFileName, port, cardWriteSize, offset,
                                                             cardWriteBuff);
                }
                if (errReturn != EMC_SUCCESS)
                {
                    break;
                }
            }

            if (usingRegistry)
            {
                GetNghResFile()->SaveCompleteViaRegistry(registryId, sectionId, saveRec);
            }

            offset += readSize;
            iter.Next();
        }

        ResourceHeap()->Free(pWriteBuf);
    } while (0);

    if (fileOpened)
    {
        _pMemoryCard->CloseForIO(NghResFile::s_saveFileName, port);
    }

    if (errReturn == EMC_SUCCESS)
    {
        do
        {
#if defined(EA_PLATFORM_REVOLUTION)
            errReturn = _pMemoryCard->SaveDataChunkS(NghResFile::s_configFileName, port, s_configCacheSize,
                                                     s_ngcSaveConfigPosition, m_configCache);
#else
            errReturn = _pMemoryCard->SaveDataS(NghResFile::s_configFileName, port, s_configCacheSize, m_configCache);
#endif
            if (errReturn != EMC_SUCCESS)
            {
                break;
            }

            errReturn = GetNghResFile()->ValidateSaveGame(NghResFile::s_saveFileName, port, true);
        } while (0);
    }

#if defined(EA_PLATFORM_PS2)
    _pMemoryCard->SetMemCardCopyProtection(port);
#endif

    if (errReturn != EMC_SUCCESS)
    {
        m_lastError = SaveError;
    }

    return errReturn;
}

EMC_OpStatus MemoryCardCache::GetConfig(char* buff, unsigned int size, const MemoryDevicePort_t& port)
{
    if (!m_configValid)
    {
        if (m_configCache == NULL)
        {
            m_configCache = (char*)ResourceHeap()->MallocAlignedWrapper(s_configCacheSize, kCardBufferAlign, 0, 0);
            if (m_configCache == NULL)
            {
                m_lastError = NotEnoughMemory;
                return EMC_FAILURE;
            }
        }

        if (!LoadConfigFromMemoryCard(port))
        {
            m_lastError = CacheInvalid;
            return EMC_FAILURE;
        }
    }

    memcpy(buff, m_configCache, size);
    return EMC_SUCCESS;
}

EMC_OpStatus MemoryCardCache::PutConfig(const char* buff, unsigned int size)
{
    if (!m_systemInitialized)
    {
        m_lastError = CacheInvalid;
        return EMC_FAILURE;
    }

    if (m_configCache == NULL)
    {
        m_configCache = (char*)ResourceHeap()->MallocAlignedWrapper(s_configCacheSize, kCardBufferAlign, 0, 0);
        if (m_configCache == NULL)
        {
            m_lastError = NotEnoughMemory;
            return EMC_FAILURE;
        }
    }

    memcpy(m_configCache, buff, size);
    m_configValid = true;
    return EMC_SUCCESS;
}

unsigned int MemoryCardCache::GetCurrentBuildVerNum(int a, int b, int c, int d)
{ return (a << 24) | ((b & 0xFF) << 16) | ((c & 0xFF) << 8) | (d & 0xFF); }

EMC_OpStatus MemoryCardCache::LoadMemoryCardToCache(const MemoryDevicePort_t& port_)
{ return GetNghResFile()->GetMemoryCardCache()->LoadCacheFromMemoryCard(port_); }

EMC_OpStatus MemoryCardCache::SaveMemoryCardCacheToCard(const MemoryDevicePort_t& port_)
{ return GetNghResFile()->GetMemoryCardCache()->SaveAllToMemoryCard(port_); }

unsigned int MemoryCardCache::GetTotalSaveGameSize() { return GetNghResFile()->GetLayout()->GetTotalSize(); }

unsigned int MemoryCardCache::GetNumSections() { return GetNghResFile()->GetLayout()->GetSectionCnt(); }
