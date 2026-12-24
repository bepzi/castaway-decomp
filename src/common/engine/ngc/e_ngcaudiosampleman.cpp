#include <revolution/OS/OSCache.h>
#include <string.h>
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/ngc/e_ngcraudiosample.h"
#include "common/engine/ngc/sdspadpcm.h"
#include "common/base/core/e_file.h"
#include "common/base/e_standard_heap.h"

static void readStream(EFile* pFile, unsigned int length, unsigned int aram_address);

class ENgcAudioSampleManager : public EAudioSampleManager
{
public:
    ENgcAudioSampleManager() { m_bSeqAccess = true; }
    virtual ~ENgcAudioSampleManager();
    virtual void Init(const char* szDataType);
    virtual void Shutdown();
    virtual bool CanCache(EResource* pRes);
    virtual EResource* AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id);

    static const unsigned int kZeroBufferSize = 256;

    static unsigned int m_pZeroBuffer;
};

ENgcAudioSampleManager _ngcAudioSampleMan;
EAudioSampleManager* _pAudiosampleman;
unsigned int ENgcAudioSampleManager::m_pZeroBuffer;
static unsigned int AramHeapBegin;
static const int kSampleAllocAlign = 8192;

EAudioSampleManager::EAudioSampleManager() { _pAudiosampleman = this; }

EAudioSampleManager::~EAudioSampleManager() {}

ENgcAudioSampleManager::~ENgcAudioSampleManager() {}

void ENgcAudioSampleManager::Init(const char* szDataType)
{
    if (!m_pZeroBuffer)
    {
        void* mem = MainHeap()->MallocAlignedWrapper(kZeroBufferSize, 32, 0, 0);
        memset(mem, 0, kZeroBufferSize);
        DCFlushRange(mem, kZeroBufferSize);
        m_pZeroBuffer = (unsigned int)mem;
    }
    EAudioSampleManager::Init(szDataType);
}

void ENgcAudioSampleManager::Shutdown()
{
    EResourceManager::Shutdown();
    if (!m_pZeroBuffer)
    {
        return;
    }

    AudioHeap()->Free((void*)m_pZeroBuffer);
    m_pZeroBuffer = 0;
}

bool ENgcAudioSampleManager::CanCache(EResource* pRes)
{
    if (pRes && ((ERSampledata*)pRes)->aram_location == 0)
    {
        return false;
    }
    return true;
}

EResource* ENgcAudioSampleManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    void* aram;
    ERSampledata* result;
    unsigned int tell = pFile->Tell();
    unsigned int allocLength = ROUND_UP(uLength - sizeof(sDSPADPCM), kSampleAllocAlign);

    do
    {
        aram = Alloc(allocLength, 32);
    } while (!aram && _pAudiosampleman->GetUnreferencedResourceCount() && _pAudiosampleman->MakeSpace());

    if (aram)
    {
        result = new ERSampledata;
        result->m_pHeader = NULL;
        result->m_pHeader2 = NULL;
        result->Load(pFile);
        result->aram_location = (unsigned int)aram;
        result->bLooping = result->m_pHeader->pad[0] != 0;
        readStream(pFile, result->m_pHeader->num_adpcm_nibbles >> 1, (unsigned int)aram);

        unsigned int length = result->m_pHeader->num_adpcm_nibbles >> 1;
        if ((int)(length + sizeof(sDSPADPCM) - (uLength - 1)) >= (int)length)
        {
            pFile->Seek(tell + uLength / 2, EFile::ST_SET);
            result->LoadStereo(pFile);
            result->aram_location2 = (unsigned int)aram + (uLength >> 1) - sizeof(sDSPADPCM);
            readStream(pFile, result->m_pHeader2->num_adpcm_nibbles >> 1, result->aram_location2);
        }
        else
        {
            result->m_pHeader2 = NULL;
            result->aram_location2 = 0;
        }

        pFile->Seek(tell + uLength, EFile::ST_SET);
    }
    else
    {
        result = new ERSampledata;
        result->m_pHeader = new sDSPADPCM;
        result->aram_location = 0;
        result->aram_location2 = 0;
        memset(result->m_pHeader, 0, sizeof(sDSPADPCM));
        pFile->Seek(uLength, EFile::ST_CURRENT);
    }

    result->SetResId(id);
    return result;
}

static void readStream(EFile* pFile, unsigned int length, unsigned int aram_address)
{
    pFile->Read((void*)aram_address, length);
    DCFlushRange((void*)aram_address, length);
}
