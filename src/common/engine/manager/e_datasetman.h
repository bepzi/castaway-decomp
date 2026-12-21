#ifndef COMMON_ENGINE_MANAGER_E_DATASETMAN_H
#define COMMON_ENGINE_MANAGER_E_DATASETMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rdataset.h"

class EFile;
class EResource;

class EDatasetManager : public EResourceManager
{
public:
    EDatasetManager() : m_pFilterCheckCB(NULL), m_pFilterUserData(NULL), m_fLoadProgress(-1.0f) {}
    virtual EResource* AddRefAsync(unsigned int id) { return EResourceManager::AddRefAsync(id); }
    virtual EResource* AddRefAsync(const char* name);
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
    ERDataset* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERDataset*)EResourceManager::AddRef(id, pFile, length); }
    void DelRef(unsigned int id, EResourceManager::DelRefMode mode) { EResourceManager::DelRef(id, mode); }
    void DelRef(const char* name, EResourceManager::DelRefMode mode) { EResourceManager::DelRef(name, mode); }
    ERDataset* AddRef(const char* name, EFile* pFile, int flags);
    void AddRefAsyncIfNotLoaded(const char* szName);
    void DelRef(EResource* pResource, EResourceManager::DelRefMode mode);
    void SetLoadProgress(float loadProgress);
    bool PreloadResource(const char* name);
    EResource* GetRef(const char* name);
    EResource* GetRef(unsigned int id);

protected:
    unsigned char (*m_pFilterCheckCB)(unsigned int, unsigned int, void*, int);
    void* m_pFilterUserData;
    int m_meta;
    float m_fLoadProgress;

    static bool m_outputEnabled;
    static bool m_loadEnabled;
};

extern EDatasetManager _datasetman;

#endif
