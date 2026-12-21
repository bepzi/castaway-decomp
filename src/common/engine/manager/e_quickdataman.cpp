#include "common/base/core/e_file.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_scratchbuffman.h"
#include "common/base/core/e_automutex.h"
#include "common/engine/resource/e_resloader.h"

EQuickdataManager _quickdataman;

EAHeap* EQuickdataManager::GetHeap() { return ResourceHeap(); }

EResource* EQuickdataManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int id)
{
    ERQuickdata* pData = ::new (_quickdataman.Alloc(sizeof(ERQuickdata), 8)) ERQuickdata;
    pData->SetResId(id);
    unsigned int uOffs = pFile->Tell();
    pData->Load(pFile, m_iLanguage);
    pFile->Seek(uOffs + uLength, EFile::ST_SET);
    return pData;
}

void EQuickdataManager::Reload(unsigned int id)
{
    EResource* pRes = NULL;
    {
        EAutoMutex lock(m_dataMutex);
        m_resourceMap.Find(id, &pRes);
    }
    ERQuickdata* pResource = (ERQuickdata*)pRes;
    if (pResource)
    {
        _pResLoader->PauseLoads();
        unsigned int overrideLength;
        EFile* qdataFile = GetOverriddenFile(id, overrideLength);
        if (!qdataFile)
        {
            unsigned int pos;
            unsigned int length;
            LookupId(pResource->GetResId(), pos, length);
            GetArchiveFile();
            m_pArchiveFile->Seek(pos, EFile::ST_SET);
            qdataFile = m_pArchiveFile;
        }
        pResource->Reload(qdataFile);
        _pResLoader->UnPauseLoads();
    }
}
