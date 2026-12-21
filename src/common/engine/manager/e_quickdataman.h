#ifndef COMMON_ENGINE_MANAGER_E_QUICKDATAMAN_H
#define COMMON_ENGINE_MANAGER_E_QUICKDATAMAN_H

#include "common/engine/core/e_language.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rquickdata.h"

class EAHeap;
class EFile;
class EQuickdataManager;
class EResource;
class EScratchBuffMan;

class EQuickdataManager : public EResourceManager
{
public:
    EQuickdataManager() : m_iLanguage(0) {}
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
    void Reload(unsigned int id);
    ERQuickdata* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERQuickdata*)EResourceManager::AddRef(id, pFile, length); }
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
