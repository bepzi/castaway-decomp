#include "common/engine/manager/e_audiosampleman.h"

void EAudioSampleManager::Init(const char* szDataType) { EResourceManager::Init(szDataType); }

EAHeap* EAudioSampleManager::GetHeap() { return AudioHeap(); }

unsigned int EAudioSampleManager::MakeSpace()
{
    unsigned int nBytesFreed;
    if (m_freeResourceManager.GetUnreferencedResourceCount())
    {
        nBytesFreed = m_freeResourceManager.MakeSpace(25);
    }
    else
    {
        nBytesFreed = 0;
    }
    return nBytesFreed;
}
