#ifndef COMMON_ENGINE_NGC_E_NGCRAUDIOSAMPLE_H
#define COMMON_ENGINE_NGC_E_NGCRAUDIOSAMPLE_H

#include "common/engine/ngc/e_ngcctrlmanager.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_audiosampleman.h"

class EFile;
struct sDSPADPCM;

class ERSampledata : public EResource
{
public:
    virtual ~ERSampledata();
    ERSampledata();
    void Load(EFile* pFile);
    void LoadStereo(EFile* pFile);
    void* operator new(size_t size) { return _pAudiosampleman->Alloc(size, 8); }
    void operator delete(void* p) { _pAudiosampleman->Free(p); }

protected:
    friend class ENgcAudio;
    friend class ENgcAudioSampleManager;
    friend class ENgcSFXStreamer;

    sDSPADPCM* m_pHeader;
    sDSPADPCM* m_pHeader2;
    unsigned int aram_location;
    unsigned int aram_location2;
    bool bLooping;
};

#endif
