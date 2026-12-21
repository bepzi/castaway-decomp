#include "common/engine/resource/e_resloader.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/manager/e_datasetman.h"

bool EDatasetManager::m_loadEnabled = true;

EDatasetManager _datasetman;

ERDataset* EDatasetManager::AddRef(const char* name, EFile* pFile, int flags)
{
    if (m_loadEnabled)
    {
        return (ERDataset*)EResourceManager::AddRef(name, NULL, 0);
    }
    return (ERDataset*)1;
}

EResource* EDatasetManager::AddRefAsync(const char* name)
{
    if (m_loadEnabled)
    {
        return EResourceManager::AddRefAsync(name);
    }
    return (EResource*)1;
}

void EDatasetManager::AddRefAsyncIfNotLoaded(const char* szName)
{
    if (!GetRef(szName))
    {
        _pResLoader->FreeUnreferencedResources();
        AddRefAsync(szName);
    }
}

void EDatasetManager::DelRef(EResource* pResource, EResourceManager::DelRefMode mode)
{
    if (pResource && pResource != (EResource*)1)
    {
        EResourceManager::DelRef(pResource, mode);
    }
}

EResource* EDatasetManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERDataset* pDataset = ::new (MainHeap()->MallocWrapper(sizeof(ERDataset), 0)) ERDataset;
    pDataset->SetResId(id);
    pDataset->Load(pFile, uLength, (bool (*)(unsigned int, unsigned int, void*, int))m_pFilterCheckCB,
                   m_pFilterUserData, m_meta);
    return pDataset;
}

void EDatasetManager::SetLoadProgress(float loadProgress) { m_fLoadProgress = loadProgress; }

bool EDatasetManager::PreloadResource(const char* name)
{
    if (m_loadEnabled)
    {
        return EResourceManager::PreloadResource(name);
    }
    return true;
}

EResource* EDatasetManager::GetRef(const char* name) { return GetRef(EResourceManager::CalcId(name, true)); }

EResource* EDatasetManager::GetRef(unsigned int id)
{
    if (m_loadEnabled)
    {
        return EResourceManager::GetRef(id);
    }
    return (EResource*)1;
}
