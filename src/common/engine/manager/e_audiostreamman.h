#ifndef COMMON_ENGINE_MANAGER_E_AUDIOSTREAMMAN_H
#define COMMON_ENGINE_MANAGER_E_AUDIOSTREAMMAN_H

#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_raudiostream.h"

class EFile;
class EResource;
class ERAudioStream;

class EAudioStreamManager : public EResourceManager
{
public:
    ERAudioStream* AddRef(unsigned int id, EFile* pFile, int length)
    { return (ERAudioStream*)EResourceManager::AddRef(id, pFile, length); }
    ERAudioStream* AddRef(const char* name, EFile* pFile, int length)
    { return (ERAudioStream*)EResourceManager::AddRef(name, pFile, length); }
    EAudioStreamManager() { m_bSeqAccess = true; }
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);
};

extern EAudioStreamManager _audiostreamman;

#endif
