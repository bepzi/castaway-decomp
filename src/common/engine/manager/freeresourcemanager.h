#ifndef COMMON_ENGINE_MANAGER_FREERESOURCEMANAGER_H
#define COMMON_ENGINE_MANAGER_FREERESOURCEMANAGER_H

#include "common/base/core/e_mutex.h"

class EAHeap;
class EResource;
class EThreadMutex;

class FreeResourceManager
{
public:
    FreeResourceManager(EThreadMutex* resMutex);
    void AddItem(EResource* res);
    bool RemoveItem(EResource* res);
    unsigned int MakeSpaceExceptInThisHeap(EAHeap* myHeap, int max);
    unsigned int MakeSpace(int max);
    int GetUnreferencedResourceCount();

private:
    EMutex m_mutex;
    EThreadMutex* m_resMutex;
    EResource* m_entries[800];
    int m_numEntries;
    int m_maxNumEntries;
};

extern int _lastCtrlUpdate;
extern unsigned int gUnsafeToFreeResourceEncountered;

#endif
