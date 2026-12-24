#ifndef TARGET_GAME_SIMULATOR_CORE_NAMESPACESELECTOR_H
#define TARGET_GAME_SIMULATOR_CORE_NAMESPACESELECTOR_H

#include "target/game/simulator/objectdata/behaviortree_enums.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "target/game/simulator/objectdata/objectdataid.h"
#include "target/game/simulator/objectdata/iobjectdataresource.h"
#include "common/base/core/iconsoleunknown.h"
#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/list.h>
#include <EASTL/map.h>

class EREdithTreeSet;
class IObjectDataResource;
class ObjectDataBehaviorConstants;
class ObjectDataID;
class SoundInfo;
class StringBuffer;
class StringSet;

class NamespaceSelector
{
public:
    static const int RESOURCE_TYPES[];

public:
    struct DataCache;
    struct DataCache
    {
        unsigned short resID;
        ConsoleAutoRefCount<IObjectDataResource> data;
        int timesUsed;
    };

    ~NamespaceSelector();
    ObjectDataBehaviorConstants* GetBehaviorConstants(short id);
    SoundInfo* GetSoundInfo(short id);
    StringSet* GetStringSet(short id);
    bool IsBehaviorConstantsCached(short id);
    bool IsSoundInfoCached(short id);
    bool IsCached(short id, eastl::list<NamespaceSelector::DataCache, eastl::allocator>& dataCache);
    bool IsStringSetCached(short id);
    void FlushAllCaches();
    IObjectDataResource* GetCacheItem(short id,
                                      eastl::list<NamespaceSelector::DataCache, eastl::allocator>& dataCache,
                                      unsigned int kCacheType,
                                      unsigned int kCacheSize);
    EREdithTreeSet* GetTreeSetResource();
    void SetTreeSetResource(EREdithTreeSet* resource);
    NamespaceSelector() : m_id(-1), m_loaded(false), m_treeSetResource(NULL) {}
    NamespaceSelector(unsigned int id) : m_id(id), m_loaded(false), m_treeSetResource(NULL) {}

private:
    unsigned int m_id;
    bool m_loaded;
    eastl::list<NamespaceSelector::DataCache, eastl::allocator> m_stringCache;
    eastl::list<NamespaceSelector::DataCache, eastl::allocator> m_constantsCache;
    eastl::list<NamespaceSelector::DataCache, eastl::allocator> m_soundCache;
    eastl::map<int, int, eastl::less<int>, eastl::allocator> m_missingStringSets;
    EREdithTreeSet* m_treeSetResource;
};

#endif
