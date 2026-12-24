#ifndef COMMON_ENGINE_MANAGER_E_SOUNDTRACKDATAMAN_H
#define COMMON_ENGINE_MANAGER_E_SOUNDTRACKDATAMAN_H

#include "common/engine/manager/e_resourceman.h"

class EFile;
class EResource;
class ERSoundTrackData;

class ESoundTrackDataManager : public EResourceManager
{
public:
    ERSoundTrackData* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERSoundTrackData*)EResourceManager::AddRef(id, pFile, length); }
    ERSoundTrackData* AddRef(const char* name, EFile* pFile, int length)
    { return (ERSoundTrackData*)EResourceManager::AddRef(name, pFile, length); }
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

#endif
