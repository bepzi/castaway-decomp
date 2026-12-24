#ifndef COMMON_ENGINE_MANAGER_E_QUICKDATAMAN_H
#define COMMON_ENGINE_MANAGER_E_QUICKDATAMAN_H

#include "common/base/core/e_version.h"
#include "common/engine/core/e_language.h"
#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EQuickdataManager;
class ERQuickdata;
class EResource;
class EScratchBuffMan;

class EQuickdataManager : public EResourceManager
{
public:
    EQuickdataManager() : m_iLanguage(0) {}
    ERQuickdata* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERQuickdata*)EResourceManager::AddRef(id, pFile, length); }
    ERQuickdata* AddRef(const char* name, EFile* pFile, int length)
    { return (ERQuickdata*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
    void Reload(unsigned int id);
    int GetCurrentLanguage() const { return m_iLanguage; }
    void SetCurrentLanguage(int iLanguage)
    {
        FreeUnreferencedResources();
        m_iLanguage = iLanguage;
    }

private:
    int m_iLanguage;
};

extern EQuickdataManager _quickdataman;

#endif
