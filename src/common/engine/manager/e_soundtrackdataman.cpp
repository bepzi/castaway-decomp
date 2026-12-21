#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rsoundtrackdata.h"
#include "common/engine/manager/e_soundtrackdataman.h"

ESoundTrackDataManager g_soundtrackdataman;

EResource* ESoundTrackDataManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERSoundTrackData* pData = ::new (MainHeap()->MallocWrapper(sizeof(ERSoundTrackData), 0)) ERSoundTrackData;
    pData->SetResId(id);
    pData->Load(pFile);
    return pData;
}
