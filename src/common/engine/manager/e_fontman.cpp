#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/manager/e_fontman.h"

EFontManager _fontman;

EResource* EFontManager::AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id)
{
    ERFont* pFont = ::new (MainHeap()->MallocAlignedWrapper(sizeof(ERFont), 16, 0, 0)) ERFont;
    pFont->SetResId(id);
    pFont->Load(*pFile);
    return pFont;
}
