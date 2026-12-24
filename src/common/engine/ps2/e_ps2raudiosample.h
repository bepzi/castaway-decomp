#ifndef COMMON_ENGINE_PS2_E_PS2RAUDIOSAMPLE_H
#define COMMON_ENGINE_PS2_E_PS2RAUDIOSAMPLE_H

#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/resource/e_resource.h"

class EFile;

struct EPs2VagHeader
{
    static const int kBlockSize = 16;
    static const int kSamplesPerBlock = 28;
    static const int kMaxNameLength = 16;
    static const int kAlignment = 64;

    void* operator new(size_t size);
    void operator delete(void* p) { _pAudiosampleman->Free(p); }

    unsigned int m_magic;
    unsigned int m_version;
    unsigned int m_spuAddress;
    unsigned int m_dataSize;
    unsigned int m_sampleRate;
    unsigned short m_volumeLeft;
    unsigned short m_volumeRight;
    unsigned short m_pitch;
    unsigned short m_adsr1;
    unsigned short m_adsr2;
    unsigned short m_unknown30;
    char m_name[kMaxNameLength];
    char m_looping;
    char m_unknown49[15];
};

class ERSampledata : public EResource
{
public:
    ERSampledata();
    virtual ~ERSampledata();
    void* operator new(size_t size) { return _pAudiosampleman->Alloc(size, 8); }
    void operator delete(void* p) { _pAudiosampleman->Free(p); }

    bool Load(EFile* pFile, int offset);

protected:
    friend class EPs2Audio;
    friend class EPs2AudioSampleManager;

    bool Reload(EFile* pFile, int offset);
    void SetNoSample(const char* pszReason);
    void SetDefaultHeader(const char* pszName, unsigned int spuAddress);
    bool ReadHeader(EPs2VagHeader* pHeader, EFile* pFile, bool bAtEnd, int offset);

    EPs2VagHeader* m_pHeader;
    bool m_bLooping;
};

#endif
