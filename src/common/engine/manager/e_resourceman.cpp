#include "common/engine/manager/e_resourceman.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_automutex.h"
#include <EASTL/internal/red_black_tree.h>
#include "common/base/core/e_string.h"
#include <EASTL/sort.h>
#include <EASTL/heap.h>
#include <EASTL/algorithm.h>
#include <EASTL/vector.h>
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/mapentry.h"
#include "common/engine/manager/e_flashman.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/resource/e_resloader.h"
#include "common/engine/resource/hddthread.h"
#include "common/base/core/e_checksum.h"

#include <string.h>
#include "common/base/core/e_platformfilesystem.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/core/e_app.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/base/core/e_file.h"
#include "target/game/assets/shaders.h"

static const int kResourcesToFree = 3;

EResourceManager::EResourceManager() : m_nManagerType(kManagerTypeNone), m_freeResourceManager(&m_dataMutex)
{
    m_initialized = false;
    m_pArchiveFile = NULL;
    m_pIndex = NULL;
    m_bSeqAccess = false;
}

EResourceManager::~EResourceManager()
{
    if (m_initialized)
    {
        Shutdown();
    }
}

void EResourceManager::Shutdown()
{
    m_resourceMap.RemoveAll();
    m_path.Empty();
    if (_pResLoader)
    {
        _pResLoader->RemoveManager(this);
    }
    CloseArchiveFile();
    m_initialized = false;
}

void EResourceManager::Init(const char* dataType)
{
    m_dataType = (char*)dataType;
    CalcPath();
    m_pIndex = _pResLoader->AddManager(this);

    if (!strcmp("shaders", m_dataType))
    {
        m_resourceMap.SetCapacity(800, m_dataType);
        m_nManagerType = kManagerTypeShaders;
#if defined(EA_PLATFORM_REVOLUTION)
        m_resIdTranslation.insert(
            eastl::pair<const unsigned int, unsigned int>(kShader_feetportal1, kShader_feetportal1_wii));
#endif
    }
    else if (!strcmp("textures", m_dataType))
    {
        m_resourceMap.SetCapacity(800, m_dataType);
        m_nManagerType = kManagerTypeTextures;
    }
    else if (!strcmp("animations", m_dataType))
    {
        m_resourceMap.SetCapacity(500, m_dataType);
        m_nManagerType = kManagerTypeAnimations;
    }
    else if (!strcmp("models", m_dataType))
    {
        m_resourceMap.SetCapacity(250, m_dataType);
        m_nManagerType = kManagerTypeModels;
    }
    else if (!strcmp("samples", m_dataType))
    {
        m_resourceMap.SetCapacity(125, m_dataType);
        m_nManagerType = kManagerTypeSamples;
    }
    else if (!strcmp("characters", m_dataType))
    {
        m_resourceMap.SetCapacity(100, m_dataType);
        m_nManagerType = kManagerTypeCharacters;
    }
    else if (!strcmp("datasets", m_dataType))
    {
        m_resourceMap.SetCapacity(100, m_dataType);
        m_nManagerType = kManagerTypeDatasets;
    }
    else if (!strcmp("quickdatas", m_dataType))
    {
        m_resourceMap.SetCapacity(10, m_dataType);
        m_nManagerType = kManagerTypeQuickDatas;
    }
    else if (!strcmp("flashes", m_dataType))
    {
        m_resourceMap.SetCapacity(50, m_dataType);
        m_nManagerType = kManagerTypeFlashes;
    }
    else if (!strcmp("emitters", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeEmitters;
    }
    else if (!strcmp("effectsAttachments", m_dataType))
    {
        m_resourceMap.SetCapacity(475, m_dataType);
        m_nManagerType = kManagerTypeEffectsAttachments;
    }
    else if (!strcmp("effectsEmitters", m_dataType))
    {
        m_resourceMap.SetCapacity(50, m_dataType);
        m_nManagerType = kManagerTypeEffectsEmitters;
    }
    else if (!strcmp("effectsSequencers", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeEffectsSequencers;
    }
    else if (!strcmp("fonts", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeFonts;
    }
    else if (!strcmp("edithtreesets", m_dataType))
    {
        m_resourceMap.SetCapacity(600, m_dataType);
        m_nManagerType = kManagerTypeEdithTreeSets;
    }
    else if (!strcmp("audiostreams", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeAudioStreams;
    }
    else if (!strcmp("movies", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeMovies;
    }
    else if (!strcmp("binaries", m_dataType))
    {
        m_resourceMap.SetCapacity(10, m_dataType);
        m_nManagerType = kManagerTypeBinaries;
    }
    else if (!strcmp("ambientscores", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeAmbientScores;
    }
    else if (!strcmp("soundtrackdatas", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeSoundTrackDatas;
    }
    else if (!strcmp("levels", m_dataType))
    {
        m_resourceMap.SetCapacity(4, m_dataType);
        m_nManagerType = kManagerTypeLevels;
    }
    else if (!strcmp("socialanimationsets", m_dataType))
    {
        m_resourceMap.SetCapacity(125, m_dataType);
        m_nManagerType = kManagerTypeSocialAnimationSets;
    }
    else if (!strcmp("soundevents", m_dataType))
    {
        m_resourceMap.SetCapacity(2400, m_dataType);
        m_nManagerType = kManagerTypeSoundEvents;
    }
    else
    {
        m_resourceMap.SetCapacity(16, m_dataType);
    }

    m_initialized = true;
}

static const int kMaxArchiveNameLength = 8;

void EResourceManager::CalcPath()
{
    m_path = m_dataType;
    if (m_path.GetLength() > kMaxArchiveNameLength)
    {
        m_path = m_path.Left(kMaxArchiveNameLength);
    }

    EString m_pathPrefix;
    m_pathPrefix = "DATA/";
    m_path = m_pathPrefix + m_path + ".arc";
    m_path.MakeUpper();
}

EFile* EResourceManager::GetArchiveFile()
{
    while (!m_pArchiveFile)
    {
        EAutoMutex lock(m_dataMutex);
        EFile::AccessMode accessMode = m_bSeqAccess ? EFile::AM_SEQUENTIAL_SCAN : EFile::AM_RANDOM_ACCESS;
        if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized() && !m_bSeqAccess &&
            g_hddThread.ArcIsCurrent(m_path))
        {
            _eorFileSys.Create(m_pArchiveFile, m_path, "rb", EFile::DT_HD0, accessMode, 0);
        }
        else
        {
            _eorFileSys.Create(m_pArchiveFile, m_path, "rb", EFile::DT_UNSPECIFIED, accessMode, 0);
        }
    }
    return m_pArchiveFile;
}

bool EResourceManager::OpenArchiveFile() { return GetArchiveFile() != NULL; }

bool EResourceManager::IsArchiveFileOpen()
{
    EAutoMutex lock(m_dataMutex);
    return m_pArchiveFile != NULL;
}

void EResourceManager::CloseArchiveFile()
{
    m_dataMutex.Acquire(ESyncObject::kWaitForever);
    EFile* pArchiveFile = m_pArchiveFile;
    m_pArchiveFile = NULL;
    m_dataMutex.Release();
    if (pArchiveFile)
    {
        _eorFileSys.Destroy(pArchiveFile);
    }
}

int EResourceManager::GetIndexCount() const
{
    if (IsIndexExtended())
    {
        return m_pIndex[1];
    }
    return m_pIndex[0];
}

#pragma auto_inline off
int EResourceManager::BinarySearch(unsigned int id, EResIndexWord* ids, int count)
{
    if (count)
    {
        int left = 0;
        int right = count - 1;
        while (left < right)
        {
            int mid = (left + right) >> 1;
            if (ids[mid] < id)
            {
                left = mid + 1;
            }
            else
            {
                right = mid;
            }
        }
        return ids[left] == id ? left : -1;
    }
    return -1;
}
#pragma auto_inline reset

int EResourceManager::FindInIndex(unsigned int id) const { return BinarySearch(id, GetIndexIds(), GetIndexCount()); }

bool EResourceManager::LookupId(unsigned int id, unsigned int& posOut, unsigned int& lengthOut)
{
    if (m_pIndex)
    {
        int index = FindInIndex(id);
        if (index != -1)
        {
            if (m_pIndex)
            {
                const ResourceIndexEntry& entry = GetIndexEntries()[index];
                posOut = entry.m_pos;
                lengthOut = entry.m_len;
            }
            return true;
        }
    }
    return false;
}

void EResourceManager::AddRefAll()
{
    if (!m_pIndex)
    {
        return;
    }

    eastl::vector<ResourceIndexRecord> tempArray;
    int count = GetIndexCount();
    tempArray.reserve(count);
    for (int cur = 0; cur < count; cur++)
    {
        ResourceIndexRecord rec;
        GetIndexRecord(cur, rec);
        tempArray.push_back(rec);
    }

    eastl::quick_sort(tempArray.begin(), tempArray.end(), ResourceIndexRecord::CheckPos);
    for (int cur = 0; cur < count; cur++)
    {
        AddRef(tempArray[cur].m_id, NULL, 0);
    }
}

void EResourceManager::AddDelRefAll()
{
    if (!m_pIndex)
    {
        return;
    }

    eastl::vector<ResourceIndexRecord> tempArray;
    int count = GetIndexCount();
    tempArray.reserve(count);
    for (int cur = 0; cur < count; cur++)
    {
        ResourceIndexRecord rec;
        GetIndexRecord(cur, rec);
        tempArray.push_back(rec);
    }

    eastl::quick_sort(tempArray.begin(), tempArray.end(), ResourceIndexRecord::CheckPos);
    for (int cur = 0; cur < count; cur++)
    {
        AddRef(tempArray[cur].m_id, NULL, 0);
        DelRef(tempArray[cur].m_id, ENABLE_CACHING);
    }
}

void EResourceManager::AddRefAllAsync()
{
    if (!m_pIndex)
    {
        return;
    }

    int count = GetIndexCount();
    for (int cur = 0; cur < count; cur++)
    {
        AddRefAsync(GetIndexIds()[cur]);
    }
}

void EResourceManager::DelRefAll()
{
    if (!m_pIndex)
    {
        return;
    }

    int count = GetIndexCount();
    for (int cur = 0; cur < count; cur++)
    {
        DelRef(GetIndexIds()[cur], ENABLE_CACHING);
    }
}

static inline bool IsReferenced(const EResource* pResource)
{
    if (pResource->GetNumRefs() != 0)
    {
        return true;
    }
    return false;
}

#pragma auto_inline off
EResource* EResourceManager::GetRef(unsigned int id)
{
    if (id == 0)
    {
        return NULL;
    }

    EAutoMutex mutex(m_dataMutex);
    EResource* pResource;
    bool isLoaded = m_resourceMap.Find(id, &pResource);
    if (isLoaded && IsReferenced(pResource))
    {
        return pResource;
    }
    return NULL;
}
#pragma auto_inline reset

EResource* EResourceManager::GetRef(const char* szName)
{
    unsigned int id = CalcId(szName, true);
    return GetRef(id);
}

size_t EResourceManager::ReadData(void* pBuffer, unsigned int pos, unsigned int len)
{ return _pResLoader->ReadData(this, pBuffer, pos, len, true, NULL); }

bool EResourceManager::PreloadResource(unsigned int id)
{
    if (IsLoaded(id))
    {
        return true;
    }
    if (!_pResLoader->IsInQueue(this, id))
    {
        AddRefAsync(id);
        _pResLoader->Unload(this, id);
    }
    return IsLoaded(id);
}

bool EResourceManager::PreloadResource(const char* szName)
{
    unsigned int id = CalcId(szName, true);
    if (IsLoaded(id))
    {
        return true;
    }
    if (!_pResLoader->IsInQueue(this, id))
    {
        AddRefAsync(id);
        _pResLoader->Unload(this, id);
    }
    return IsLoaded(id);
}

EResource* EResourceManager::addRef(unsigned int id, EFile* pSourceFile, unsigned int length, bool bWait)
{
    if (_pApp)
    {
        E_ASSERT(_pApp->IsCallingThread());
    }
    _pResLoader->AreLoadsPaused();

    if (id == 0)
    {
        return NULL;
    }

    eastl::map<unsigned int, unsigned int>::iterator iter = m_resIdTranslation.find(id);
    if (iter != m_resIdTranslation.end())
    {
        id = iter->second;
    }

    EResource* pResource = NULL;
    if (TryIncrementResource(id, &pResource))
    {
        if (length && pSourceFile)
        {
            pSourceFile->Seek(length, EFile::ST_CURRENT);
        }
    }
    else
    {
        pResource = _pResLoader->Load(this, id, pSourceFile, 0, length, bWait);
    }

    return pResource;
}

bool EResourceManager::TryIncrementResource(unsigned int id, EResource** pResource)
{
    *pResource = NULL;
    m_dataMutex.Acquire(ESyncObject::kWaitForever);
    bool isFound = m_resourceMap.Find(id, pResource);
    bool result = false;

    if (isFound)
    {
        if ((*pResource)->GetNumRefs() == 0)
        {
            if (_pResLoader->IsCallingThread())
            {
                if ((*pResource)->m_loadingCount == 0)
                {
                    m_freeResourceManager.RemoveItem(*pResource);
                }
                (*pResource)->IncLoadingCount();
                m_dataMutex.Release();
                (*pResource)->AddRefSubResources();
                m_dataMutex.Acquire(ESyncObject::kWaitForever);
                (*pResource)->m_nRefs++;
                (*pResource)->DecLoadingCount();
                result = true;
            }
            else if ((*pResource)->m_loadingCount == 0)
            {
                bool bWasInFreeList = m_freeResourceManager.RemoveItem(*pResource);
                if ((*pResource)->TryIncrementSubResources())
                {
                    (*pResource)->m_nRefs++;
                    result = true;
                }
                else if (bWasInFreeList)
                {
                    m_freeResourceManager.AddItem(*pResource);
                }
            }
        }
        else
        {
            (*pResource)->m_nRefs++;
            result = true;
        }
    }

    m_dataMutex.Release();
    if (!result)
    {
        *pResource = NULL;
    }
    return result;
}

void EResourceManager::AddResource(EResource* pResource, unsigned int id) { AddResource(pResource, id, false); }

void EResourceManager::LogResourceLoad(EResource*) {}

void EResourceManager::AddResource(EResource* pResource, unsigned int id, bool loadable)
{
    if (!pResource)
    {
        return;
    }

    EAutoMutex mutex(m_dataMutex);
    bool ok = m_resourceMap.Insert(this, id, pResource, m_dataType);
    if (!ok)
    {
        EResource* pAlreadyThere;
        bool ok2 = m_resourceMap.Find(id, &pAlreadyThere);
        if (ok2)
        {
            pResource->m_nRefs++;
        }
    }
    else
    {
        pResource->m_pManager = this;
        pResource->m_resId = id;
        pResource->m_loadable = loadable;
    }

    pResource->Init();
}

void EResourceManager::RefreshResource(EResource* pResource, EFile* pFile) { pResource->Refresh(pFile); }

EResource* EResourceManager::AddRef(unsigned int id, EFile* pSourceFile, int length)
{ return addRef(id, pSourceFile, length, true); }

EResource* EResourceManager::AddRef(const char* name, EFile* pSourceFile, int length)
{
    unsigned int id = CalcId(name, true);
    EResource* res = addRef(id, pSourceFile, length, true);
    return res;
}

EResource* EResourceManager::AddRefAsync(const char* name)
{
    unsigned int id = CalcId(name, true);
    return addRef(id, NULL, 0, false);
}

EResource* EResourceManager::AddRefAsync(unsigned int id) { return addRef(id, NULL, 0, false); }

bool EResourceManager::TryAddRef(const char* name, EResource** ppResource)
{
    unsigned int id = CalcId(name, true);
    EAutoMutex mutex(m_dataMutex);
    return TryIncrementResource(id, ppResource);
}

void EResourceManager::AddRef(EResource* pResource)
{
    EAutoMutex mutex(m_dataMutex);
    pResource->m_nRefs++;
}

#pragma auto_inline off
void EResourceManager::DelRef(unsigned int id, DelRefMode allowCaching)
{
    EResource* pResource = NULL;
    EAutoMutex lock(m_dataMutex);
    eastl::map<unsigned int, unsigned int>::iterator iter = m_resIdTranslation.find(id);
    if (iter != m_resIdTranslation.end())
    {
        id = iter->second;
    }

    m_resourceMap.Find(id, &pResource);
    if (!pResource)
    {
        return;
    }

    DelRef(pResource, allowCaching);
}
#pragma auto_inline reset

void EResourceManager::DelRef(const char* name, EResourceManager::DelRefMode allowCaching)
{
    unsigned int id = CalcId(name, true);
    DelRef(id, allowCaching);
}

void EResourceManager::DelRefAsync(const char* name, EResourceManager::DelRefMode allowCaching)
{ DelRefAsync(CalcId(name, true), allowCaching); }

void EResourceManager::DelRefAsync(unsigned int id, EResourceManager::DelRefMode allowCaching)
{
    if (_pResLoader && _pResLoader->CollapseDelRef(this, id))
    {
        return;
    }

    {
        EResource* pResource = NULL;
        EAutoMutex mutex(m_dataMutex);
        m_resourceMap.Find(id, &pResource);
        if (pResource && pResource->GetNumRefs() && !pResource->m_loadingCount)
        {
            DelRef(pResource, allowCaching);
            return;
        }
    }

    _pResLoader->Unload(this, id);
}

void EResourceManager::DelRef(EResource* pResource, EResourceManager::DelRefMode allowCaching)
{
    if (_pResLoader && _pResLoader->CollapseDelRef(this, pResource->m_resId))
    {
        return;
    }
    if (!m_initialized)
    {
        return;
    }

    m_dataMutex.Acquire(ESyncObject::kWaitForever);
    if (pResource->GetNumRefs() <= 0)
    {
        m_dataMutex.Release();
        return;
    }

    pResource->m_nRefs--;
    if (CanCache(pResource) && allowCaching)
    {
        if (pResource->GetNumRefs() == 0)
        {
            pResource->DelRefSubResources();
            if (pResource->m_loadingCount == 0)
            {
                m_freeResourceManager.AddItem(pResource);
            }
        }
        m_dataMutex.Release();
        return;
    }

    if (pResource->GetNumRefs() != 0)
    {
        m_dataMutex.Release();
        return;
    }

    m_resourceMap.Remove(pResource->m_resId);
    m_dataMutex.Release();
    pResource->SafeDelete();
}

void EResourceManager::Detach(EResource* pResource)
{
    if (m_initialized)
    {
        m_dataMutex.Acquire(ESyncObject::kWaitForever);
        m_resourceMap.Remove(pResource->m_resId);
        m_dataMutex.Release();
    }
}

unsigned int EResourceManager::GetPos(unsigned int id)
{
    unsigned int pos = 0;
    unsigned int length = 0;
    LookupId(id, pos, length);
    return pos;
}

unsigned int EResourceManager::GetSize(unsigned int id)
{
    unsigned int pos = 0;
    unsigned int length = 0;
    LookupId(id, pos, length);
    return length;
}

bool EResourceManager::IsLoaded(unsigned int id)
{
    EAutoMutex lock(m_dataMutex);
    bool isFound = m_resourceMap.Find(id, NULL);
    return isFound;
}

void EResourceManager::ResourceDestructing(EResource*) {}

unsigned int EResourceManager::CalcId(const char* szName, bool)
{
    if (!szName)
    {
        return 0;
    }
    if (stricmp(szName, "undefined") == 0)
    {
        return 0;
    }
    unsigned int nID = EChecksum::ComputeSymbol(szName, 0);
    return nID;
}

EAHeap* EResourceManager::GetHeap() { return ResourceHeap(); }

unsigned int EResourceManager::MakeSpace()
{
    if (m_freeResourceManager.GetUnreferencedResourceCount())
    {
        return m_freeResourceManager.MakeSpace(kResourcesToFree);
    }
    return 0;
}

bool EResourceManager::FreeOverFlowUnreferencedResources()
{
    unsigned int nBytesFreed =
        m_freeResourceManager.MakeSpaceExceptInThisHeap(GetHeap(), FreeResourceManager::kFreeAllResources);
    return nBytesFreed != 0;
}

bool EResourceManager::FreeUnreferencedResources()
{
    unsigned int nBytesFreed = m_freeResourceManager.MakeSpace(FreeResourceManager::kFreeAllResources);
    return nBytesFreed != 0;
}

int EResourceManager::GetUnreferencedResourceCount() { return m_freeResourceManager.GetUnreferencedResourceCount(); }

void* EResourceManager::Alloc(unsigned long bytes, unsigned int align)
{
    EAHeap* heap = GetHeap();
    void* mem = heap->MallocAlignedWrapper(bytes, align, 0, GetAllocationFlags());
    return mem;
}

void EResourceManager::Free(void* ptr)
{
    if (ptr)
    {
        GetHeap()->Free(ptr);
    }
}

EFile* EResourceManager::GetOverriddenFile(unsigned int id, unsigned int& length) { return NULL; }

bool ResourceHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t, size_t, void*)
{
    if (_pResLoader->FreeOverFlowUnreferencedResources())
    {
        _pGfx->Flush();
        return true;
    }
    return false;
}

bool AudioHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{
    unsigned int totalFreed = 0;
    unsigned int freed;
    do
    {
        freed = g_soundeventman.MakeSpace();
#if !defined(EA_PLATFORM_REVOLUTION)
        freed += _pAudiosampleman->MakeSpace();
        freed += g_ambientscoreman.MakeSpace();
#endif
        totalFreed += freed;
    } while (freed && totalFreed < failSize);
    return totalFreed != 0;
}

bool FreeManagerMemory(EResourceManager& manager, size_t failSize)
{
    if (manager.GetUnreferencedResourceCount())
    {
        unsigned int totalFreed = 0;
        unsigned int freed;
        do
        {
            freed = manager.MakeSpace();
            totalFreed += freed;
        } while (freed && totalFreed < failSize * 3);
        return true;
    }
    return false;
}

bool ShaderHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{ return FreeManagerMemory(_shaderman, failSize); }

bool TextureHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{
    if (FreeManagerMemory(_textureman, failSize))
    {
        _pGfx->Flush();
        return true;
    }
    return false;
}

bool AnimationHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{ return FreeManagerMemory(_animman, failSize); }

bool ModelHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{
    if (FreeManagerMemory(_modelman, failSize))
    {
        _pGfx->Flush();
        return true;
    }
    return false;
}

bool FlashesHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{ return FreeManagerMemory(_flashman, failSize); }

bool AptHeapFreeMemory(EA::Allocator::GeneralAllocator*, size_t failSize, size_t, void*)
{ return FreeManagerMemory(_flashman, failSize); }

EResourceMap::EResourceMap() : m_entries(NULL), m_numEntries(0), m_maxNumEntries(0), m_maxLoaded(0), m_maxUsed(0) {}

EResourceMap::~EResourceMap() { RemoveAll(); }

inline int EResourceMap::FindIndex(unsigned int id)
{
    int lo = 0;
    int hi = m_numEntries;
    int mid = 0;

    while (lo < hi)
    {
        mid = (lo + hi) >> 1;
        if (id > m_entries[mid].id)
        {
            lo = mid + 1;
        }
        else if (id < m_entries[mid].id)
        {
            hi = mid;
        }
        else
        {
            return mid;
        }
    }

    return lo;
}

bool EResourceMap::Find(unsigned int id, EResource** ppRes)
{
    int i = FindIndex(id);
    if (i < m_numEntries && m_entries[i].id == id)
    {
        if (ppRes)
        {
            *ppRes = m_entries[i].res;
        }
        return true;
    }
    return false;
}

void EResourceMap::SetCapacity(int capacity, const char*)
{
    if (capacity <= m_maxNumEntries)
    {
        return;
    }

    MapEntry* newEntries = (MapEntry*)MainHeap()->MallocWrapper(capacity * sizeof(*newEntries), 0);
    if (newEntries)
    {
        memcpy(newEntries, m_entries, m_maxNumEntries * sizeof(*newEntries));
        MainHeap()->Free(m_entries);
        m_entries = newEntries;
        m_maxNumEntries = capacity;
    }
}

static inline void GrowEntries(MapEntry*& entries, int& maxNum, int newMax)
{
    if (newMax <= maxNum)
    {
        return;
    }

    MapEntry* pNew = (MapEntry*)MainHeap()->MallocWrapper(newMax * sizeof(*pNew), 0);
    if (pNew)
    {
        memcpy(pNew, entries, maxNum * sizeof(*pNew));
        MainHeap()->Free(entries);
        entries = pNew;
        maxNum = newMax;
    }
}

bool EResourceMap::Insert(EResourceManager* manager, unsigned int id, EResource* res, const char*)
{
    if (m_numEntries == m_maxNumEntries)
    {
        GrowEntries(m_entries, m_maxNumEntries, m_maxNumEntries + m_maxNumEntries / 2);
    }
    if (m_numEntries == m_maxNumEntries)
    {
        if (manager->m_freeResourceManager.GetUnreferencedResourceCount())
        {
            if (manager->m_freeResourceManager.GetUnreferencedResourceCount())
            {
                manager->m_freeResourceManager.MakeSpace(kResourcesToFree);
            }
        }
        else
        {
            return false;
        }
    }

    int ix = 0;
    if (m_numEntries)
    {
        if (id > m_entries[m_numEntries - 1].id)
        {
            ix = m_numEntries;
        }
        else
        {
            ix = FindIndex(id);
            if (m_entries[ix].id == id)
            {
                return false;
            }

            for (int i = m_numEntries - 1; i >= ix; i--)
            {
                m_entries[i + 1] = m_entries[i];
            }
        }
    }

    m_entries[ix].id = id;
    m_entries[ix].res = res;
    m_numEntries++;

    if (m_numEntries > m_maxLoaded)
    {
        m_maxLoaded = m_numEntries;
    }
    if (m_numEntries - manager->m_freeResourceManager.GetUnreferencedResourceCount() > m_maxUsed)
    {
        m_maxUsed = m_numEntries - manager->m_freeResourceManager.GetUnreferencedResourceCount();
    }

    return true;
}

#pragma auto_inline off
bool EResourceMap::Remove(unsigned int id)
{
    int i = FindIndex(id);
    // POTENTIAL RETAIL BUG: missing bounds check
    if (m_entries[i].id != id)
    {
        return false;
    }

    m_entries[i].res->m_pManager = NULL;
    for (; i < m_numEntries - 1; i++)
    {
        m_entries[i] = m_entries[i + 1];
    }
    m_numEntries--;
    m_entries[m_numEntries].id = 0;
    m_entries[m_numEntries].res = NULL;
    return true;
}
#pragma auto_inline reset

void EResourceMap::RemoveAll()
{
    if (m_entries)
    {
        MainHeap()->Free(m_entries);
    }
    m_entries = NULL;
    m_numEntries = 0;
    m_maxNumEntries = 0;
    m_maxLoaded = 0;
    m_maxUsed = 0;
}
