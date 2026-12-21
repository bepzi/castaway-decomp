#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rsoundevent.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/manager/e_soundtrackdataman.h"

ESoundEventManager g_soundeventman;

EAHeap* ESoundEventManager::GetHeap() { return AudioHeap(); }

EResource* ESoundEventManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERSoundEvent* pEvent = ::new (g_soundeventman.Alloc(sizeof(ERSoundEvent), 8)) ERSoundEvent;
    pEvent->SetResId(id);
    pEvent->Load(pFile);
    return pEvent;
}
