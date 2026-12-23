#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/engine/manager/e_soundeventman.h"

ESoundEventManager g_soundeventman;

EAHeap* ESoundEventManager::GetHeap() { return AudioHeap(); }

EResource* ESoundEventManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERSoundEvent* pEvent = new ERSoundEvent;
    pEvent->SetResId(id);
    pEvent->Load(pFile);
    return pEvent;
}
