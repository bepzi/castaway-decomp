#include "common/engine/resource/e_resloader.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/manager/e_datasetman.h"

// Stands for every dataset while loading is disabled.
static ERDataset* const kDummyDataset = (ERDataset*)1;

bool EDatasetManager::m_loadEnabled = true;

EDatasetManager _datasetman;

ERDataset* EDatasetManager::AddRef(const char* name, EFile* pFile, int flags)
{
    if (!m_loadEnabled)
    {
        return kDummyDataset;
    }
    return (ERDataset*)EResourceManager::AddRef(name, NULL, 0);
}

void EDatasetManager::AddRef(EResource* pResource)
{
    if (!pResource)
    {
        return;
    }
    if (pResource == kDummyDataset)
    {
        return;
    }
    EResourceManager::AddRef(pResource);
}

EResource* EDatasetManager::AddRefAsync(const char* name)
{
    if (!m_loadEnabled)
    {
        return kDummyDataset;
    }
    return EResourceManager::AddRefAsync(name);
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
    if (!pResource)
    {
        return;
    }
    if (pResource == kDummyDataset)
    {
        return;
    }
    EResourceManager::DelRef(pResource, mode);
}

EResource* EDatasetManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERDataset* pDataset = new ERDataset;
    pDataset->SetResId(id);
    pDataset->Load(pFile, uLength, (bool (*)(unsigned int, unsigned int, void*, int))m_pFilterCheckCB,
                   m_pFilterUserData, m_meta);
    return pDataset;
}

void EDatasetManager::SetLoadProgress(float loadProgress) { m_fLoadProgress = loadProgress; }

bool EDatasetManager::PreloadResource(const char* name)
{
    if (!m_loadEnabled)
    {
        return true;
    }
    return EResourceManager::PreloadResource(name);
}

EResource* EDatasetManager::GetRef(const char* name) { return GetRef(EResourceManager::CalcId(name, true)); }

EResource* EDatasetManager::GetRef(unsigned int id)
{
    if (!m_loadEnabled)
    {
        return kDummyDataset;
    }
    return EResourceManager::GetRef(id);
}

void EDatasetManager::SetLoadEnabled(bool bEnabled) { m_loadEnabled = bEnabled; }

bool EDatasetManager::IsLoadEnabled() { return m_loadEnabled; }
