#ifndef COMMON_ENGINE_MANAGER_E_FONTMAN_H
#define COMMON_ENGINE_MANAGER_E_FONTMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rfont.h"

class EFile;
class EResource;

class EFontManager : public EResourceManager
{
public:
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int, unsigned int id);
    ERFont* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERFont*)EResourceManager::AddRef(id, pFile, length); }
};

#endif
