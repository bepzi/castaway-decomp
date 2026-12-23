#ifndef COMMON_ENGINE_MANAGER_E_CHARACTERMAN_H
#define COMMON_ENGINE_MANAGER_E_CHARACTERMAN_H

#include "common/engine/manager/e_resourceman.h"

class EBinaryManager;
class ECharacterManager;
class EFile;
class ERCharacter;
class EResource;

class ECharacterManager : public EResourceManager
{
public:
    ERCharacter* AddRef(unsigned int id, EFile* pFile, int n)
    { return (ERCharacter*)EResourceManager::AddRef(id, pFile, n); }
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern ECharacterManager _characterman;

#endif
