#ifndef COMMON_ENGINE_MANAGER_E_EDITHTREESETMAN_H
#define COMMON_ENGINE_MANAGER_E_EDITHTREESETMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EREdithTreeSet;
class EResource;

class EEdithTreeSetMan : public EResourceManager
{
public:
    EREdithTreeSet* AddRef(unsigned int id, EFile* pFile, int length)
    { return (EREdithTreeSet*)EResourceManager::AddRef(id, pFile, length); }
    EREdithTreeSet* AddRef(const char* name, EFile* pFile, int length)
    { return (EREdithTreeSet*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EEdithTreeSetMan _edithtreesetman;

#endif
