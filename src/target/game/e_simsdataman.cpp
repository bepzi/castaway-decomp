#include "target/game/e_simsdataman.h"
#include "target/game/esim.h"
#include "target/game/iobject.h"
#include "target/game/cas/cassimrenderer.h"
#include <EASTL/sort.h>
#include <EASTL/heap.h>
#include "target/game/simulator/core/recon.h"
#include "common/base/core/e_event.h"
#include "common/base/core/e_automutex.h"
#include "common/engine/resource/e_resloader.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objselector.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/assets/quickdatas.h"

class EDummyFile : public EFile
{
public:
    virtual void Destroy();
    virtual size_t Read(void*, size_t);
    virtual size_t Write(const void*, size_t);
    virtual size_t Seek(int uOffset, EFile::SeekType);
    virtual size_t Tell() const;
    virtual bool Flush();
    virtual EFile::ErrorCode GetLastError() const;
    virtual void* GetSystemHandle() const;

    unsigned int m_uOffset;
};

ESimsDataManager _simsdataman;
static EDummyFile _dummyFile;

size_t EDummyFile::Read(void*, size_t p1) { return p1; }

size_t EDummyFile::Write(const void*, size_t p1) { return p1; }

size_t EDummyFile::Seek(int uOffset, EFile::SeekType)
{
    m_uOffset = uOffset;
    return uOffset;
}

size_t EDummyFile::Tell() const { return m_uOffset; }

bool EDummyFile::Flush() { return true; }

EFile::ErrorCode EDummyFile::GetLastError() const { return EFile::ER_NONE; }

void* EDummyFile::GetSystemHandle() const { return NULL; }

void EDummyFile::Destroy() {}

bool isResInList(eastl::vector<unsigned int, eastl::allocator>& resList, unsigned int id)
{
    bool result = false;
    int iSize = resList.size();
    for (int i = 0; i < iSize; i++)
    {
        if (resList[i] == id)
        {
            result = true;
            break;
        }
    }

    return result;
}

void collectResInfoForSel(ObjSelector* pSel, eastl::vector<unsigned int, eastl::allocator>& resList)
{
    ERQuickdata* simsObjects = (ERQuickdata*)_quickdataman.GetRef(kQuickData_simsobjects);
    if (!simsObjects)
    {
        return;
    }

    const ResFile* pResFile = pSel->GetResFileData();
    if (!pResFile)
    {
        return;
    }

    const char* rowName = simsObjects->GetRowName(pResFile);
    if (!rowName)
    {
        return;
    }

    unsigned int datasetID = EResourceManager::CalcId(rowName, true);
    if (!isResInList(resList, datasetID))
    {
        resList.push_back(datasetID);
    }
}

void collectResInfoForMultSel(ObjSelector* pSel,
                              eastl::vector<unsigned int, eastl::allocator>& resList,
                              eastl::vector<ObjSelector*, eastl::allocator>* pSelList)
{
    if (!pSel->GetDefinition()->pResData)
    {
        ObjectFolder* const pFolder = GetObjectFolder();
        short masterID = pSel->GetDefinition()->masterID;
        for (ObjSelector* p = pFolder->GetNextSelector(NULL); p; p = pFolder->GetNextSelector(p))
        {
            if (p->GetDefinition()->masterID == masterID && p->GetDefinition()->pResData && p->TestFromSameFile(pSel))
            {
                collectResInfoForSel(p, resList);
                if (pSelList)
                {
                    pSelList->push_back(p);
                }
            }
        }

        return;
    }

    collectResInfoForSel(pSel, resList);
    if (pSelList)
    {
        pSelList->push_back(pSel);
    }
}

bool ESimsDataManager::compareID(const unsigned int& id1, const unsigned int& id2)
{
    unsigned int offs1 = 0;
    unsigned int offs2 = 0;
    unsigned int length1;
    unsigned int length2;
    EResourceManager::LookupId(&_datasetman, id1, offs1, length1);
    EResourceManager::LookupId(&_datasetman, id2, offs2, length2);

    return offs1 < offs2;
}

void addRefList(eastl::vector<unsigned int, eastl::allocator>& resList, unsigned int* pTotalCompleted)
{
    int iSize = resList.size();
    if (iSize == 0)
    {
        return;
    }

    eastl::sort(resList.begin(), resList.end(), ESimsDataManager::compareID);
    for (int i = 0; i < iSize; i++)
    {
        _datasetman.AddRef(resList[i], NULL, 0);
        if (pTotalCompleted)
        {
            (*pTotalCompleted)++;
        }
    }
}

void delRefList(eastl::vector<unsigned int, eastl::allocator>& resList)
{
    int iSize = resList.size();
    for (int i = 0; i < iSize; i++)
    {
        _datasetman.DelRef(resList[i], EResourceManager::DISABLE_CACHING);
    }
}

void ObjectSaveTypeTable2::DoStream(ReconBuffer* r, int version)
{
    BString tempStr;
    short type;
    short objectType;
    int guid;
    int initTreeVersion = 0;
    int mainTreeVersion = 0;

    ObjectFolder* const fFolder = GetObjectFolder();
    r->Recon32(&guid, 1);
    while (guid != 0)
    {
        if (version > 0)
        {
            r->Recon32(&initTreeVersion, 1);
            r->Recon32(&mainTreeVersion, 1);
        }

        r->Recon16(&type, 1);
        if (version > 1)
        {
            r->Recon16(&objectType, 1);
        }
        else
        {
            objectType = -1;
        }

        r->ReconString(tempStr);
        ObjSelector* sel = fFolder->GetSelectorByGUID(guid);
        if (sel)
        {
            collectResInfoForMultSel(sel, datasetList, NULL);
        }

        r->Recon32(&guid, 1);
    }
}

ESimsDataManager::ESimsDataManager()
    : m_mode(kPreloadModeNone)
    , m_uTotalCompleted(0)
    , m_uTotalListSize(0)
    , m_iWorkQueued(0)
    , m_pCurrentSelector(NULL)
    , m_pSaveTable(NULL)
{
    m_initialized = true;
    m_dataType = "simdatas";
    m_nManagerType = kManagerTypeSimDatas;
}

ESimsDataManager::~ESimsDataManager() { m_initialized = false; }

float ESimsDataManager::GetLoadProgress()
{
    if (m_mode != kPreloadModeSavegame)
    {
        return -1.0f;
    }
    if (m_uTotalListSize == 0)
    {
        return 0.0f;
    }

    return (int)m_uTotalCompleted / (float)(int)m_uTotalListSize;
}

EResource* ESimsDataManager::AllocateAndLoadResource(EFile* pFile, unsigned int uLength, unsigned int)
{
    switch (m_mode)
    {
        case kPreloadModeSavegame:
            preloadResources(*(EEvent*)uLength);
            m_mode = kPreloadModeNone;
            break;

        case KPreloadModeSelector:
            if (pFile->Tell() == 0)
            {
                m_pCurrentSelector = (ObjSelector*)uLength;
                if (m_pCurrentSelector->fDesiredPreloadState == kDataLoaded)
                {
                    preload(m_pCurrentSelector);
                }

                m_pCurrentSelector = NULL;
            }
            else if (uLength <= kESimCommandChangeClothing)
            {
                ESim* pSim = (ESim*)pFile->Tell();
                pSim->tProcessCommand(uLength);

                EAutoMutex fmtx(m_dataMutex);
                pSim->m_iQueueCount--;
            }
            else if (uLength == kCASCommandChangeClothing)
            {
                CasSimRenderer* pSimRenderer = (CasSimRenderer*)pFile->Tell();
                pSimRenderer->ProcessDataManagerCommand(uLength);

                EAutoMutex fmtx(m_dataMutex);
                pSimRenderer->m_iQueueCount--;
            }

            decWorkQueued();
            break;
    }

    return NULL;
}

void ESimsDataManager::preloadResources(EEvent& event)
{
    NghResFile* const pNghFile = GetNghResFile();
    ReconLoadObject(m_pSaveTable, pNghFile, 'objt', 0, NULL);
    m_uTotalListSize = m_pSaveTable->datasetList.size();
    event.Signal();
    addRefList(m_pSaveTable->datasetList, &m_uTotalCompleted);
}

void ESimsDataManager::incWorkQueued()
{
    EAutoMutex fmtx(m_dataMutex);
    m_iWorkQueued++;
}

void ESimsDataManager::decWorkQueued()
{
    EAutoMutex fmtx(m_dataMutex);
    if (--m_iWorkQueued == 0)
    {
        m_mode = kPreloadModeNone;
    }
}

void ESimsDataManager::LoadSelectorData(ObjSelector* sel, bool bWait)
{
    sel->fDesiredPreloadState = kDataLoaded;
    if (m_mode != kPreloadModeNone || sel->fActualPreloadState != kDataLoaded)
    {
        incWorkQueued();
        m_mode = KPreloadModeSelector;
        _pResLoader->Load(this, 1, &_dummyFile, 0, (unsigned int)sel, bWait);
    }
}

void ESimsDataManager::UnloadSelectorData(ObjSelector* sel, bool)
{
    sel->fDesiredPreloadState = kNotLoaded;
    if (m_mode != kPreloadModeNone || sel->fActualPreloadState != kNotLoaded)
    {
        if (m_pCurrentSelector == sel)
        {
            _pResLoader->FlushCommandQueue();
        }

        undoPreload(sel);
    }
}

void ESimsDataManager::undoPreload(ObjSelector* sel)
{
    if (sel->fActualPreloadState == kNotLoaded)
    {
        return;
    }

    eastl::vector<unsigned int, eastl::allocator> resList;
    collectResInfoForMultSel(sel, resList, NULL);
    delRefList(resList);

    sel->fActualPreloadState = kNotLoaded;
}

void ESimsDataManager::preload(ObjSelector* sel)
{
    if (sel->fActualPreloadState == kDataLoaded)
    {
        return;
    }

    eastl::vector<unsigned int, eastl::allocator> resList;
    collectResInfoForMultSel(sel, resList, NULL);
    addRefList(resList, NULL);

    sel->fActualPreloadState = kDataLoaded;
}

void ESimsDataManager::QueueCommand(ESim* pSim, unsigned int command)
{
    incWorkQueued();
    m_mode = KPreloadModeSelector;

    switch (command)
    {
        case kESimCommandInitModel:
        case kESimCommandChangeClothing:
        {
            EAutoMutex fmtx(m_dataMutex);
            pSim->m_iQueueCount++;
            _pResLoader->Load(this, 1, &_dummyFile, (unsigned int)pSim, command, false);
            break;
        }
    }
}

void ESimsDataManager::QueueCASCommand(CasSimRenderer* pSimRenderer, unsigned int command)
{
    incWorkQueued();
    m_mode = KPreloadModeSelector;

    switch (command)
    {
        case kCASCommandChangeClothing:
        {
            EAutoMutex fmtx(m_dataMutex);
            pSimRenderer->m_iQueueCount++;
            _pResLoader->Load(this, 1, &_dummyFile, (unsigned int)pSimRenderer, command, false);
            break;
        }
    }
}

void ESimsDataManager::FlushCommands() { _pResLoader->FlushCommandQueue(); }
