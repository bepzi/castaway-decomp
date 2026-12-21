#include "common/engine/manager/e_characterman.h"
#include "common/engine/resource/e_rcharacter.h"
#include "common/engine/manager/e_binaryman.h"

ECharacterManager _characterman;

EResource* ECharacterManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERCharacter* pRes = ::new (_characterman.Alloc(sizeof(ERCharacter), 8)) ERCharacter;
    pRes->SetResId(id);
    pRes->Load(*pFile);
    return pRes;
}
