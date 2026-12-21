#ifndef COMMON_ENGINE_MANAGER_E_BINARYMAN_H
#define COMMON_ENGINE_MANAGER_E_BINARYMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rbinary.h"

class EAHeap;
class EFile;
class EResource;

class EBinaryManager : public EResourceManager
{
public:
    virtual EAHeap* GetHeap();
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
    ERBinary* AddRef(unsigned int id, EFile* pFile, int n) { return (ERBinary*)EResourceManager::AddRef(id, pFile, n); }
};

extern EBinaryManager _binaryman;

#endif
