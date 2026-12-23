#ifndef COMMON_ENGINE_MANAGER_E_RESOURCEMAN_H
#define COMMON_ENGINE_MANAGER_E_RESOURCEMAN_H

#include "common/base/core/e_string.h"
#include <EASTL/map.h>
#include "common/base/core/e_mutex.h"
#include "common/engine/manager/freeresourcemanager.h"

typedef unsigned int EResIndexWord;

namespace EA
{
    namespace Allocator
    {
        class GeneralAllocator;
    }
} // namespace EA
class EAHeap;
class EFile;
class EFlashManager;
class EFontManager;
class EResource;
class EResourceManager;
struct MapEntry;

class EResourceMap
{
public:
    EResourceMap();
    ~EResourceMap();
    bool Find(unsigned int id, EResource** ppRes);
    void SetCapacity(int capacity, const char*);
    bool Insert(EResourceManager* manager, unsigned int id, EResource* res, const char*);
    bool Remove(unsigned int id);
    void RemoveAll();

private:
    int FindIndex(unsigned int id);

    MapEntry* m_entries;
    int m_numEntries;
    int m_maxNumEntries;
    int m_maxLoaded;
    int m_maxUsed;
};

class EResourceManager
{
public:
    enum ManagerType
    {
        kManagerTypeNone = 0,
        kManagerTypeShaders = 1,
        kManagerTypeTextures = 2,
        kManagerTypeAnimations = 3,
        kManagerTypeModels = 4,
        kManagerTypeSamples = 5,
        kManagerTypeCharacters = 6,
        kManagerTypeDatasets = 7,
        kManagerTypeQuickDatas = 8,
        kManagerTypeFlashes = 9,
        kManagerTypeEmitters = 10,
        kManagerTypeEffectsAttachments = 11,
        kManagerTypeEffectsEmitters = 12,
        kManagerTypeEffectsSequencers = 13,
        kManagerTypeFonts = 14,
        kManagerTypeEdithTreeSets = 15,
        kManagerTypeAudioStreams = 16,
        kManagerTypeMovies = 17,
        kManagerTypeBinaries = 18,
        kManagerTypeAmbientScores = 19,
        kManagerTypeSoundTrackDatas = 20,
        kManagerTypeLevels = 21,
        kManagerTypeSocialAnimationSets = 22,
        kManagerTypeSoundEvents = 23,
        kManagerTypeSimDatas = 24
    };

    enum DelRefMode
    {
        DISABLE_CACHING = 0,
        ENABLE_CACHING = 1,
    };

private:
    friend class EResourceMap;

public:
    static void RefreshResource(EResource* pResource, EFile* pFile);

    virtual ~EResourceManager();
    virtual void Init(const char* dataType);
    virtual void Shutdown();
    virtual EResource* AddRefAsync(unsigned int id);
    virtual EResource* AddRefAsync(const char* name);
    virtual EFile* GetArchiveFile();
    virtual EAHeap* GetHeap();
    virtual int GetAllocationFlags() const { return 0; }
    virtual bool CanCache() { return false; }
    virtual bool CanCache(EResource*) { return CanCache(); }
    virtual EResource* AllocateAndLoadResource(EFile*, unsigned int, unsigned int) = 0;
    bool IsValid(unsigned int id) { return GetSize(id) != 0; }
    void SetDiscOffset(unsigned int offset) { m_DiscOffset = offset; }

    struct ResourceIndexRecord
    {
        static bool CheckPos(const EResourceManager::ResourceIndexRecord& a,
                             const EResourceManager::ResourceIndexRecord& b)
        { return a.m_pos < b.m_pos; }

        int m_id;
        unsigned int m_pos;
        unsigned int m_len;
    };

    struct ResourceIndexHeader
    {
        unsigned int m_zero;
        unsigned int m_count;
        unsigned int m_size;
        unsigned short m_unknown12;
        unsigned short m_extraSize;
        unsigned int m_unknown4;
    };

    struct ResourceIndexEntry
    {
        unsigned int m_pos;
        unsigned int m_len;
    };

    static bool LookupId(EResourceManager* pMan, unsigned int id, unsigned int& pos, unsigned int& len)
    { return pMan->LookupId(id, pos, len); }
    EResourceManager();
    void CalcPath();
    void CloseArchiveFile();
    bool IsIndexExtended() const { return !m_pIndex[0]; }
    EResIndexWord* GetIndexIds() const
    {
        int headerSize = IsIndexExtended() ? sizeof(ResourceIndexHeader) : sizeof(EResIndexWord);
        return (EResIndexWord*)((char*)m_pIndex + headerSize);
    }
    ResourceIndexEntry* GetIndexEntries() const { return (ResourceIndexEntry*)(GetIndexIds() + GetIndexCount()); }
    void GetIndexRecord(int index, ResourceIndexRecord& record) const
    {
        record.m_id = GetIndexIds()[index];
        if (m_pIndex)
        {
            const ResourceIndexEntry& entry = GetIndexEntries()[index];
            record.m_pos = entry.m_pos;
            record.m_len = entry.m_len;
        }
    }
    int GetIndexCount() const;
    const ResourceIndexHeader* GetIndexHeader() const { return (const ResourceIndexHeader*)m_pIndex; }
    bool HasIndexExtraData() const { return IsIndexExtended() ? GetIndexHeader()->m_extraSize != 0 : false; }
    char* GetIndexExtraData() const
    { return (char*)GetIndexIds() + GetIndexCount() * (sizeof(EResIndexWord) + sizeof(ResourceIndexEntry)); }
    static int BinarySearch(unsigned int id, EResIndexWord* ids, int count);
    int FindInIndex(unsigned int id) const;
    bool LookupId(unsigned int id, unsigned int& posOut, unsigned int& lengthOut);
    void AddRefAll();
    void AddDelRefAll();
    void DelRefAll();
    EResource* GetRef(unsigned int id);
    EResource* GetRef(const char* szName);
    size_t ReadData(void* pBuffer, unsigned int pos, unsigned int len);
    bool PreloadResource(unsigned int id);
    bool PreloadResource(const char* szName);
    EResource* addRef(unsigned int id, EFile* pSourceFile, unsigned int length, bool bWait);
    bool TryIncrementResource(unsigned int id, EResource** pResource);
    void AddResource(EResource* pResource, unsigned int id);
    void LogResourceLoad(EResource*);
    void AddResource(EResource* pResource, unsigned int id, bool loadable);
    EResource* AddRef(unsigned int id, EFile* pSourceFile, int length);
    EResource* AddRef(const char* name, EFile* pSourceFile, int length);
    void AddRef(EResource* pResource);
    void DelRef(unsigned int id, DelRefMode allowCaching);
    void DelRef(const char* name, DelRefMode allowCaching);
    void DelRefAsync(const char* name, DelRefMode allowCaching);
    void DelRefAsync(unsigned int id, DelRefMode allowCaching);
    void DelRef(EResource* pResource, DelRefMode allowCaching);
    void Detach(EResource* pResource);
    unsigned int GetPos(unsigned int id);
    unsigned int GetSize(unsigned int id);
    bool IsLoaded(unsigned int id);
    void ResourceDestructing(EResource*);
    static unsigned int CalcId(const char* szName, bool);
    unsigned int MakeSpace();
    bool FreeOverFlowUnreferencedResources();
    bool FreeUnreferencedResources();
    int GetUnreferencedResourceCount();
    void* Alloc(unsigned long bytes, unsigned int align);
    void Free(void* ptr);
    EFile* GetOverriddenFile(unsigned int id, unsigned int& length);

    EThreadMutex m_dataMutex;
    char* m_dataType;
    unsigned int m_nManagerType;

protected:
    EString m_path;
    bool m_initialized;
    EResIndexWord* m_pIndex;
    EFile* m_pArchiveFile;
    bool m_bSeqAccess;
    FreeResourceManager m_freeResourceManager;
    unsigned int m_DiscOffset;

public:
    EResourceManager* m_pLast;
    EResourceManager* m_pNext;

    friend class EQuickdataManager;
    friend class EResourceLoaderImpl;
    friend class FreeResourceManager;

private:
    EResourceMap m_resourceMap;
    eastl::map<unsigned int, unsigned int> m_resIdTranslation;
};

bool ResourceHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t, size_t, void*);
bool AudioHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool ShaderHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool TextureHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool AnimationHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool ModelHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool FlashesHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
bool AptHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*);
extern EFlashManager _flashman;
extern EFontManager _fontman;

#endif
