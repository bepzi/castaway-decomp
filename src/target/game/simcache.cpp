#include "target/game/simcache.h"
#include "target/game/cas/simmodel.h"
#include "common/base/core/e_automutex.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/globs.h"

CachedSimData::CachedSimData()
{
    m_GUID = 0;
    m_pCachedModel = NULL;
}

CachedSimData::~CachedSimData()
{
    m_pCachedModel = NULL;
    m_GUID = 0;
}

unsigned int CachedSimData::GetGUID() const { return m_GUID; }

void CachedSimData::SetGUID(unsigned int gUID) { m_GUID = gUID; }

SimModelTSC6* CachedSimData::GetSimModel() const { return m_pCachedModel; }

void CachedSimData::SetSimModel(SimModelTSC6* pModel)
{
    if (m_pCachedModel != pModel)
    {
        m_pCachedModel = pModel;
    }
}

SimCache::SimCache() {}

SimCache::~SimCache() { ClearSimCache(); }

CachedSimData* SimCache::GetCachedSimFromGUID(unsigned int guid)
{
    for (CachedSimData* iter = m_SimsCache.begin(); iter != m_SimsCache.end(); iter++)
    {
        if (guid == iter->GetGUID())
        {
            return iter;
        }
    }

    return NULL;
}

SimModelTSC6* SimCache::GetModelFromCacheByGUID(unsigned int guid)
{
    CachedSimData* pCachedSim = GetCachedSimFromGUID(guid);
    if (!pCachedSim)
    {
        return NULL;
    }

    return pCachedSim->GetSimModel();
}

SimModelTSC6* SimCache::GetModelFromCacheByIndex(unsigned int index)
{
    EAutoMutex pcmut(m_simCacheMutex);
    return m_SimsCache[index].GetSimModel();
}

unsigned int SimCache::GetGUIDFromCacheByIndex(unsigned int index)
{
    EAutoMutex pcmut(m_simCacheMutex);
    return m_SimsCache[index].GetGUID();
}

unsigned int SimCache::GetNumCachedSims()
{
    EAutoMutex pcmut(m_simCacheMutex);
    return m_SimsCache.size();
}

void SimCache::CacheSim(unsigned int guid, SimModelTSC6* pModel)
{
    CachedSimData simCache;
    simCache.SetGUID(guid);
    simCache.SetSimModel(pModel);
    m_SimsCache.push_back(simCache);
}

void SimCache::ClearSimCache()
{
    EAutoMutex pcmut(m_simCacheMutex);
    for (CachedSimData* iter = m_SimsCache.begin(); iter != m_SimsCache.end(); iter++)
    {
        SimModelTSC6* pCachedModel = iter->GetSimModel();
        iter->SetSimModel(NULL);
        delete pCachedModel;
    }

    m_SimsCache.clear();
}

void SimCache::ClearOneSimFromCache(unsigned int guid)
{
    EAutoMutex pcmut(m_simCacheMutex);
    CachedSimData* iter;
    bool found = false;
    for (iter = m_SimsCache.begin(); !found && iter != m_SimsCache.end(); iter++)
    {
        if (guid != iter->GetGUID())
        {
            continue;
        }

        SimModelTSC6* pCachedModel = iter->GetSimModel();
        iter->SetSimModel(NULL);
        delete pCachedModel;

        m_SimsCache.erase(iter);
        found = true;
    }
}

void SimCache::TransferModelToCache(unsigned int guid, SimModelTSC6* pModel)
{
    EAutoMutex pcmut(m_simCacheMutex);
    int size = m_SimsCache.size();
    if (size > 0)
    {
        CachedSimData* pSimData = GetCachedSimFromGUID(guid);
        if (pSimData)
        {
            pSimData->SetSimModel(pModel);
        }
        else
        {
            CacheSim(guid, pModel);
        }
    }
    else
    {
        CacheSim(guid, pModel);
    }
}

void SimCache::ForceFillSimCache()
{
    NeighborList* pNeighbours = &GetNeighborhood()->fNeighbors;
    for (Neighbor** i = pNeighbours->begin(); i != pNeighbours->end(); i++)
    {
        Neighbor* pNeighbour = *i;
        if (!pNeighbour || !pNeighbour->IsCharacter())
        {
            continue;
        }

        int famNum = pNeighbour->GetFamily()->GetNumber();
        if (famNum < Neighborhood::kFirstIslandFamily || famNum > Neighborhood::kLastIslandFamily)
        {
            continue;
        }

        if (!GetModelFromCacheByGUID(pNeighbour->GetGUID()))
        {
            SimModelTSC6* pModel = new SimModelTSC6();
            pModel->Init(pNeighbour->GetSelector()->GetSimDescription(), false);
            TransferModelToCache(pNeighbour->GetGUID(), pModel);
        }
    }
}
