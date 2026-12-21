#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/resource/e_rambientscore.h"

EAmbientScoreManager g_ambientscoreman;

EAHeap* EAmbientScoreManager::GetHeap() { return AudioHeap(); }

EResource* EAmbientScoreManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERAmbientScore* pRes = new ERAmbientScore;
    pRes->SetResId(id);
    pRes->Load(pFile, 0);
    return pRes;
}
