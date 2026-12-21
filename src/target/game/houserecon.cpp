#include "target/game/houserecon.h"
#include "target/game/simulator/utility/bstring.h"

class ObjectSaveIDTable
{
public:
    void DoStream(ReconBuffer* r, int);
    HRSelector* findHRSel(short id) const;
    ObjectSaveIDTable(HouseRecon* pOwner);

    HouseRecon* const m_pOwner;
};

class ObjectSaveTypeTable3
{
public:
    void DoStream(ReconBuffer* r, int version);
    ObjectSaveTypeTable3(HouseRecon* pOwner);

    HouseRecon* const m_pOwner;
};

void ObjectSaveTypeTable3::DoStream(ReconBuffer* r, int version)
{
    HRSelector* const pHRSel = m_pOwner->m_selectors;
    int& iNumSelectors = m_pOwner->m_iNumSelectors;
    ObjectFolder* const fFolder = GetObjectFolder();
    iNumSelectors = 0;
    if (!r->IsReading())
    {
        for (; pHRSel[iNumSelectors].guid != 0 && pHRSel[iNumSelectors].bDiscard; iNumSelectors++) {}
    }
    r->Recon32(&pHRSel[iNumSelectors].guid, 1);
    while (pHRSel[iNumSelectors].guid != 0)
    {
        if (version > 0)
        {
            r->Recon32(&pHRSel[iNumSelectors].initTreeVersion, 1);
            r->Recon32(&pHRSel[iNumSelectors].mainTreeVersion, 1);
        }
        r->Recon16(&pHRSel[iNumSelectors].type, 1);
        if (version > 1)
        {
            r->Recon16(&pHRSel[iNumSelectors].objectType, 1);
        }
        else
        {
            pHRSel[iNumSelectors].objectType = -1;
        }
        r->ReconString(pHRSel[iNumSelectors].tempStr);
        pHRSel[iNumSelectors].pObjSel = fFolder->GetSelectorByGUID(pHRSel[iNumSelectors].guid);
        pHRSel[iNumSelectors].bDiscard = false;
        iNumSelectors++;
        if (!r->IsReading())
        {
            for (; pHRSel[iNumSelectors].guid != 0 && pHRSel[iNumSelectors].bDiscard; iNumSelectors++) {}
        }
        r->Recon32(&pHRSel[iNumSelectors].guid, 1);
    }
}

void ObjectSaveIDTable::DoStream(ReconBuffer* r, int)
{
    HRObject* const pHRObj = m_pOwner->m_objects;
    int& iNumObjects = m_pOwner->m_iNumObjects;
    bool compress = true;
    short id;
    short selID;
    r->ReconBool(&compress);
    if (compress)
        r->EnableCompression();
    r->Recon16(&id, 1);
    iNumObjects = 0;
    while (id != 0)
    {
        r->Recon16(&selID, 1);
        pHRObj[iNumObjects].pHRSel = findHRSel(selID);
        pHRObj[iNumObjects].id = id;
        iNumObjects++;
        r->Recon16(&id, 1);
    }
}

HRSelector* ObjectSaveIDTable::findHRSel(short id) const
{
    HRSelector* result = NULL;
    HRSelector* const pHRSel = m_pOwner->m_selectors;
    for (int i = 0; i < m_pOwner->m_iNumSelectors; i++)
    {
        if (id == pHRSel[i].type)
        {
            result = &pHRSel[i];
            break;
        }
    }
    return result;
}

HouseRecon::HouseRecon() : m_iNumObjects(0), m_iNumSelectors(0) {}

HouseRecon::~HouseRecon() {}

int HouseRecon::findHRSelector(int guid) const
{
    int iNumSelectors = m_iNumSelectors;
    for (int i = 0; i < iNumSelectors; i++)
    {
        if (guid == m_selectors[i].guid)
            return i;
    }
    return -1;
}

void HouseRecon::LoadHouseData(iResFile* pFile)
{
    ObjectSaveTypeTable3 saveTable(this);
    ObjectSaveIDTable saveIDTable(this);
    ReconLoadObject(&saveTable, pFile, 'objt', 0, NULL);
    ReconLoadObject(&saveIDTable, pFile, 'ObjM', 1, NULL);
    Memory::HandleNode* handle = pFile->GetByID('DUMP', 1, NULL);
    if (Memory::HGetSize(handle) != 0)
    {
        int* pGuid = (int*)Memory::HLock(handle);
        int iSize = Memory::HGetSize(handle) / 4;
        for (int i = 0; i < iSize; i++)
        {
            int iIndex = findHRSelector(*pGuid);
            if (iIndex >= 0)
                m_selectors[iIndex].bDiscard = true;
            pGuid++;
        }
        Memory::HUnlock(handle);
    }
}

inline ObjectSaveIDTable::ObjectSaveIDTable(HouseRecon* pOwner) : m_pOwner(pOwner) {}

inline ObjectSaveTypeTable3::ObjectSaveTypeTable3(HouseRecon* pOwner) : m_pOwner(pOwner) {}

void HouseRecon::SaveHouseData(iResFile* pFile, int) const
{
    int iNumSelectors = m_iNumSelectors;
    int iNumDiscards = 0;
    for (int i = 0; i < iNumSelectors; i++)
    {
        if (m_selectors[i].bDiscard)
            iNumDiscards++;
    }
    Memory::HandleNode* handle = NULL;
    if (iNumDiscards != 0)
    {
        handle = Memory::HAlloc_nodbg(iNumDiscards * sizeof(int));
        int* pGuid = (int*)Memory::HLock(handle);
        for (int i = 0; i < iNumSelectors; i++)
        {
            if (m_selectors[i].bDiscard)
            {
                *pGuid = m_selectors[i].guid;
                pGuid++;
            }
        }
        Memory::HUnlock(handle);
    }
    StackString<64> dummy;
    pFile->Add(handle, 'DUMP', 1, dummy, false);
}

int HouseRecon::GetFlagFromTable(int index)
{
    int table[8] = { 0, 0, 1, 0, 1, 1, 0, 1 };
    return table[index];
}
