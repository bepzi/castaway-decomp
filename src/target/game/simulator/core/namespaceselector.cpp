#include "target/game/simulator/core/namespaceselector.h"
#include <EASTL/functional.h>
#include "common/engine/resource/e_redithtreeset.h"
#include "target/game/simulator/objectdata/ismartdatafactory.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "target/game/simulator/core/soundinfo.h"
#include "target/game/simulator/utility/strset.h"
#include "target/game/simulator/objectdata/behaviortree.h"
#include <limits.h>
#include "common/base/core/e_debug.h"
#include "common/base/e_standard_macros.h"

static const int kConstantsCacheSize = 3;
static const int kStringCacheSize = 2;
static const int kSoundCacheSize = 1;

const int NamespaceSelector::RESOURCE_TYPES[] = { kIID_ObjectDataBehaviorTree,
                                                  kIID_ObjectDataBehaviorConstants,
                                                  kIID_ITreeTable,
                                                  kIID_StringSet,
                                                  kIID_ObjectDataSlotDescList,
                                                  kIID_SoundInfo };

NamespaceSelector::~NamespaceSelector() { FlushAllCaches(); }

ObjectDataBehaviorConstants* NamespaceSelector::GetBehaviorConstants(short id)
{
    return (ObjectDataBehaviorConstants*)GetCacheItem(id, m_constantsCache, kIID_ObjectDataBehaviorConstants,
                                                      kConstantsCacheSize);
}

SoundInfo* NamespaceSelector::GetSoundInfo(short id)
{ return (SoundInfo*)GetCacheItem(id, m_soundCache, kIID_SoundInfo, kSoundCacheSize); }

StringSet* NamespaceSelector::GetStringSet(short id)
{ return (StringSet*)GetCacheItem(id, m_stringCache, kIID_StringSet, kStringCacheSize); }

bool NamespaceSelector::IsBehaviorConstantsCached(short id) { return IsCached(id, m_constantsCache); }

bool NamespaceSelector::IsSoundInfoCached(short id) { return IsCached(id, m_soundCache); }

bool NamespaceSelector::IsCached(short id, eastl::list<NamespaceSelector::DataCache, eastl::allocator>& dataCache)
{
    for (eastl::list<NamespaceSelector::DataCache, eastl::allocator>::iterator it = dataCache.begin();
         it != dataCache.end(); it++)
    {
        if (id == (*it).resID)
        {
            return true;
        }
    }
    return false;
}

bool NamespaceSelector::IsStringSetCached(short id) { return IsCached(id, m_stringCache); }

void NamespaceSelector::FlushAllCaches()
{
    m_constantsCache.clear();
    m_stringCache.clear();
    eastl::map<int, int, eastl::less<int> > tempStringSets;
    tempStringSets.swap(m_missingStringSets);
    m_soundCache.clear();
    if (m_treeSetResource)
    {
        m_treeSetResource->DelRef();
        m_treeSetResource = NULL;
    }
}

IObjectDataResource* NamespaceSelector::GetCacheItem(
    short id,
    eastl::list<NamespaceSelector::DataCache, eastl::allocator>& dataCache,
    unsigned int kCacheType,
    unsigned int kCacheSize)
{
    for (eastl::list<NamespaceSelector::DataCache, eastl::allocator>::iterator it = dataCache.begin();
         it != dataCache.end(); it++)
    {
        if ((*it).resID == id)
        {
            (*it).timesUsed++;
            return (*it).data;
        }
    }

    if (kCacheType == kIID_StringSet)
    {
        if (m_missingStringSets.find(id) != m_missingStringSets.end())
        {
            return NULL;
        }
    }

    if (dataCache.size() == kCacheSize)
    {
        int smallest = INT_MAX;
        eastl::list<NamespaceSelector::DataCache, eastl::allocator>::iterator lit = dataCache.end();
        for (eastl::list<NamespaceSelector::DataCache, eastl::allocator>::iterator it = dataCache.begin();
             it != dataCache.end(); it++)
        {
            if ((*it).timesUsed < smallest)
            {
                smallest = (*it).timesUsed;
                lit = it;
            }
        }

        if (lit != dataCache.end())
        {
            ObjectDataID objID(m_id, id);
            if (!(*lit).data->LoadFromDataID(objID))
            {
                (*lit).resID = 0;
                (*lit).timesUsed = 0;
                if (kCacheType == kIID_StringSet)
                {
                    m_missingStringSets[id]++;
                    E_ASSERT(m_missingStringSets[id] > 1);
                }

                return NULL;
            }

            (*lit).resID = id;
            (*lit).timesUsed = 1;
            return (*lit).data;
        }

        return NULL;
    }

    DataCache cacheItem;
    ObjectDataID objID(m_id, id);
    GetSmartDataFactory().CreateObject(kCacheType, objID, cacheItem.data.AsPPVoidParam());
    if (!cacheItem.data->LoadFromDataID(objID))
    {
        cacheItem.data = NULL;
        if (kCacheType == kIID_StringSet)
        {
            m_missingStringSets[id]++;
            E_ASSERT(m_missingStringSets[id] > 1);
        }

        return NULL;
    }

    cacheItem.resID = id;
    cacheItem.timesUsed = 1;
    dataCache.push_back(cacheItem);
    return cacheItem.data;
}

EREdithTreeSet* NamespaceSelector::GetTreeSetResource() { return m_treeSetResource; }

void NamespaceSelector::SetTreeSetResource(EREdithTreeSet* resource)
{
    if (m_treeSetResource && m_treeSetResource != resource)
    {
        m_treeSetResource->DelRef();
    }
    m_treeSetResource = resource;
    if (resource)
    {
        resource->AddRef();
    }
}
