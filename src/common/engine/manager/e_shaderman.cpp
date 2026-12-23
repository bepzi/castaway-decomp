#include "common/engine/manager/e_shaderman.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/e_standard_heap.h"

EShaderManager _shaderman;

EAHeap* EShaderManager::GetHeap() { return ShaderHeap(); }

EResource* EShaderManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERShader* pShader = new ERShader;
    pShader->SetResId(id);
    pShader->Load(*pFile);
    return pShader;
}
