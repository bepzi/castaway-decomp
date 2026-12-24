#ifndef TARGET_GAME_SIMCACHE_H
#define TARGET_GAME_SIMCACHE_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_mutex.h"

class CachedSimData;
class SimModelTSC6;

class CachedSimData
{
public:
    CachedSimData();
    ~CachedSimData();
    unsigned int GetGUID() const;
    void SetGUID(unsigned int gUID);
    SimModelTSC6* GetSimModel() const;
    void SetSimModel(SimModelTSC6* pModel);

private:
    unsigned int m_GUID;
    SimModelTSC6* m_pCachedModel;
};

class SimCache
{
public:
    SimCache();
    ~SimCache();
    CachedSimData* GetCachedSimFromGUID(unsigned int guid);
    SimModelTSC6* GetModelFromCacheByGUID(unsigned int guid);
    SimModelTSC6* GetModelFromCacheByIndex(unsigned int index);
    unsigned int GetGUIDFromCacheByIndex(unsigned int index);
    unsigned int GetNumCachedSims();
    void CacheSim(unsigned int guid, SimModelTSC6* pModel);
    void ClearSimCache();
    void ClearOneSimFromCache(unsigned int guid);
    void TransferModelToCache(unsigned int guid, SimModelTSC6* pModel);
    void ForceFillSimCache();

private:
    eastl::vector<CachedSimData, eastl::allocator> m_SimsCache;
    EMutex m_simCacheMutex;
};

#endif
