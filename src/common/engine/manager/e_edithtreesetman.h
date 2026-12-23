#ifndef COMMON_ENGINE_MANAGER_E_EDITHTREESETMAN_H
#define COMMON_ENGINE_MANAGER_E_EDITHTREESETMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_redithtreeset.h"

class EAHeap;
class EFile;
class EResource;

class EEdithTreeSetMan : public EResourceManager
{
public:
    EREdithTreeSet* AddRef(unsigned int id, EFile* pFile, int n)
    { return (EREdithTreeSet*)EResourceManager::AddRef(id, pFile, n); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EEdithTreeSetMan _edithtreesetman;

#endif
