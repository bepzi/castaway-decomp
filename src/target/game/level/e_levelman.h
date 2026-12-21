#ifndef TARGET_GAME_LEVEL_E_LEVELMAN_H
#define TARGET_GAME_LEVEL_E_LEVELMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class ERLevel;
class EResource;

class ELevelManager : public EResourceManager
{
public:
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int);
    ERLevel* AddRef(unsigned int id, EFile* f, int n) { return (ERLevel*)EResourceManager::AddRef(id, f, n); }
    ERLevel* AddRef(const char* name, EFile* f, int n) { return (ERLevel*)EResourceManager::AddRef(name, f, n); }
};

extern ELevelManager _levelman;

#endif
