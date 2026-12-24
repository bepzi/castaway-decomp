#ifndef COMMON_ENGINE_MANAGER_E_AUDIOSAMPLEMAN_H
#define COMMON_ENGINE_MANAGER_E_AUDIOSAMPLEMAN_H

#include "common/engine/manager/e_resourceman.h"

class EAHeap;
class EFile;
class ERSampledata;
class EResource;

class EAudioSampleManager;
extern EAudioSampleManager* _pAudiosampleman;

class EAudioSampleManager : public EResourceManager
{
public:
    ERSampledata* AddRef(unsigned int id, EFile* pSourceFile, int length)
    { return (ERSampledata*)EResourceManager::AddRef(id, pSourceFile, length); }
    ERSampledata* AddRef(const char* name, EFile* pSourceFile, int length)
    { return (ERSampledata*)EResourceManager::AddRef(name, pSourceFile, length); }
    EAudioSampleManager();
    virtual ~EAudioSampleManager();
    virtual void Init(const char* szDataType);
    virtual void Shutdown() = 0;
    virtual EAHeap* GetHeap();
    virtual bool CanCache(EResource*) { return true; }
    virtual int EstimateSampleLength(unsigned int) { return -1; }
    virtual unsigned int MakeSpace();
};

#endif
