#include "common/engine/manager/e_textureman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/base/e_standard_heap.h"

ETextureManager _textureman;

EAHeap* ETextureManager::GetHeap() { return TextureHeap(); }

EResource* ETextureManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERTexture* pTexture = ::new (_textureman.Alloc(sizeof(ERTexture), 8)) ERTexture;
    pTexture->SetResId(id);
    pTexture->Load(*pFile);
    return pTexture;
}
