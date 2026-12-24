#ifndef COMMON_ENGINE_MANAGER_E_BINARYMAN_H
#define COMMON_ENGINE_MANAGER_E_BINARYMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERBinary;
class EResource;

class EBinaryManager : public EResourceManager
{
public:
    ERBinary* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERBinary*)EResourceManager::AddRef(id, pFile, length); }
    ERBinary* AddRef(const char* name, EFile* pFile, int length)
    { return (ERBinary*)EResourceManager::AddRef(name, pFile, length); }
    virtual EAHeap* GetHeap();
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EBinaryManager _binaryman;

#endif
