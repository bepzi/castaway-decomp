#include "common/engine/ngc/e_ngcraudiosample.h"
#include "common/engine/ngc/e_ngcctrlmanager.h"

#include "common/engine/resource/e_resource.h"
#include "common/engine/ngc/sdspadpcm.h"
#include "common/base/core/e_file.h"
#include "common/base/e_standard_macros.h"

ERSampledata::ERSampledata()
{
    m_pHeader = NULL;
    m_pHeader2 = NULL;
}

ERSampledata::~ERSampledata()
{
    if (aram_location >= AramHeapBegin)
    {
        _ngcAudioSampleMan.Free((void*)aram_location);
        aram_location = 0;
    }
    SAFE_DELETE(m_pHeader);
    if (m_pHeader2)
    {
        SAFE_DELETE(m_pHeader2);
    }
}

void ERSampledata::Load(EFile* pFile)
{
    m_pHeader = new sDSPADPCM;
    pFile->Read(m_pHeader, sizeof(sDSPADPCM));
    if (m_pHeader->num_adpcm_nibbles & 1)
    {
        m_pHeader->num_adpcm_nibbles += 1;
    }
}

void ERSampledata::LoadStereo(EFile* pFile)
{
    m_pHeader2 = new sDSPADPCM;
    pFile->Read(m_pHeader2, sizeof(sDSPADPCM));
    if (m_pHeader2->num_adpcm_nibbles & 1)
    {
        m_pHeader2->num_adpcm_nibbles += 1;
    }
}
