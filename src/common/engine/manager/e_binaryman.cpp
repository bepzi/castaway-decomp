#include "common/engine/manager/e_binaryman.h"
#include "common/engine/resource/e_rbinary.h"

EBinaryManager _binaryman;

EAHeap* EBinaryManager::GetHeap() { return ResourceHeap(); }

EResource* EBinaryManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERBinary* pRes = new ERBinary;
    pRes->SetResId(id);
    pRes->Load(pFile, uLength);
    return pRes;
}
