#include "common/engine/resource/e_rflash.h"
#include "common/engine/manager/e_flashman.h"

EFlashManager _flashman;

EAHeap* EFlashManager::GetHeap() { return FlashesHeap(); }

EResource* EFlashManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERFlash* pFlash = ::new (_flashman.Alloc(sizeof(ERFlash), 8)) ERFlash;
    pFlash->SetResId(id);
    pFlash->Load(pFile, uLength);
    return pFlash;
}
