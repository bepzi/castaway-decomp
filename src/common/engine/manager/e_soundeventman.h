#ifndef COMMON_ENGINE_MANAGER_E_SOUNDEVENTMAN_H
#define COMMON_ENGINE_MANAGER_E_SOUNDEVENTMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class EResource;
class ESoundEventManager;
class ESoundTrackDataManager;

class ESoundEventManager : public EResourceManager
{
public:
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
};

extern ESoundEventManager g_soundeventman;
extern ESoundTrackDataManager g_soundtrackdataman;

#endif
