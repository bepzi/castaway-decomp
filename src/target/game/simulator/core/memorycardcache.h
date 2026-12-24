#ifndef TARGET_GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H
#define TARGET_GAME_SIMULATOR_CORE_MEMORYCARDCACHE_H

#include "target/game/simulator/core/nghresfile_enums.h"

class MemoryDevicePort_t;
class NghLayout;
class NghResFile;

enum MCCError
{
    NoError = 0,
    CacheInvalid = 1,
    NotEnoughMemory = 2,
    LoadError = 3,
    SaveError = 4,
    InvalidSize = 5
};

class MemoryCardCache
{
public:
    static const int kCardBufferAlign = 64;
    static const unsigned int s_configCacheSize = 8 * 1024;
    static const unsigned int s_ngcSaveConfigPosition = 8 * 1024;

public:
    EMC_OpStatus Init(NghLayout* pLayout);
    void Destroy();
    void DestroySubsectionCache();
    bool IsSubSectionCached(const NghLayout* pLayout, unsigned int section, int subSection);
    EMC_OpStatus GetSection(const NghLayout* pLayout, char* buff, unsigned int offset, unsigned int size);
    EMC_OpStatus PutSection(const NghLayout* pLayout, const char* buff, unsigned int offset, unsigned int size);
    EMC_OpStatus CacheNghSection(NghLayout* pLayout,
                                 char* buff,
                                 unsigned int offset,
                                 unsigned int bufsize,
                                 bool bIgnoreEndian);
    EMC_OpStatus LoadCacheFromMemoryCard(const MemoryDevicePort_t& port);
    EMC_OpStatus LoadCacheFromMemoryCard(const MemoryDevicePort_t& port, NghResFile* pFile);
    EMC_OpStatus LoadConfigFromMemoryCard(const MemoryDevicePort_t& port);
    EMC_OpStatus SaveAllToMemoryCard(const MemoryDevicePort_t& port);
    EMC_OpStatus GetConfig(char* buff, unsigned int size, const MemoryDevicePort_t& port);
    EMC_OpStatus PutConfig(const char* buff, unsigned int size);
    static unsigned int GetCurrentBuildVerNum(int a, int b, int c, int d);
    static EMC_OpStatus LoadMemoryCardToCache(const MemoryDevicePort_t& port_);
    static EMC_OpStatus SaveMemoryCardCacheToCard(const MemoryDevicePort_t& port_);
    static unsigned int GetTotalSaveGameSize();
    static unsigned int GetNumSections();
    MemoryCardCache()
        : m_configCache(NULL)
        , m_cache(NULL)
        , m_cacheSizes(NULL)
        , m_pLayout(NULL)
        , m_lastError(NoError)
        , m_cacheValid(false)
        , m_configValid(false)
        , m_systemInitialized(false)
        , m_sourceIsFile(false)
    {
    }

    ~MemoryCardCache() { Destroy(); }
    void SetSourceIsFile() { m_sourceIsFile = true; }
    bool IsInitialized() { return m_systemInitialized; }

    static unsigned int s_xboxSaveConfigPosition;

private:
    char* m_configCache;
    char** m_cache;
    size_t* m_cacheSizes;
    NghLayout* m_pLayout;
    MCCError m_lastError;
    bool m_cacheValid;
    bool m_configValid;
    bool m_systemInitialized;
    bool m_sourceIsFile;
};

#endif
