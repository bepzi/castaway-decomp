#include "common/base/e_standard_heap.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/manager/e_shaderman.h"

EModelManager _modelman;

EAHeap* EModelManager::GetHeap() { return ModelHeap(); }

EResource* EModelManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERModel* pModel = new ERModel;
    pModel->SetResId(id);
    pModel->LoadModel(pFile);
    return pModel;
}
