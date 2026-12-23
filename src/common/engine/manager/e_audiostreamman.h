#ifndef COMMON_ENGINE_MANAGER_E_AUDIOSTREAMMAN_H
#define COMMON_ENGINE_MANAGER_E_AUDIOSTREAMMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_raudiostream.h"

class EFile;
class EResource;

class EAudioStreamManager : public EResourceManager
{
public:
    EAudioStreamManager() { m_bSeqAccess = true; }
    ERAudioStream* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERAudioStream*)EResourceManager::AddRef(id, pFile, length); }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EAudioStreamManager _audiostreamman;

#endif
