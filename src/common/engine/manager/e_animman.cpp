#include "common/engine/manager/e_animman.h"
#include "common/engine/resource/e_ranim.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/manager/effects_attachmentman.h"

EAnimManager _animman;

EAHeap* EAnimManager::GetHeap() { return AnimationHeap(); }

EResource* EAnimManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERAnim* pRes = ::new (_animman.Alloc(sizeof(ERAnim), 8)) ERAnim;
    pRes->SetResId(id);
    pRes->Load(pFile);
    return pRes;
}
