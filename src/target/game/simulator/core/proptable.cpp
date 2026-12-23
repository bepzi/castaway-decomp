#include "target/game/simulator/core/proptableimpl.h"
#include "resfile.h"
#include "tfindres.h"
#include "objectfolder.h"
#include "globs.h"
#include "target/game/simulator/qdata/propref.h"

inline signed short PropTableImpl::GetID() { return m_pPropRefTable->resID; }

inline int PropTableImpl::CountEntries() const { return m_pPropRefTable->size(); }

inline char* PropTableImpl::GetEntryName(int) { return NULL; }

PropTable* PropTable::CreateInstance() { return new PropTableImpl; }

void PropTable::DestroyInstance(PropTable* p) { delete p; }

PropTableImpl::PropTableImpl() { m_pPropRefTable = NULL; }

PropTableImpl::~PropTableImpl() {}

int PropTableImpl::Load(unsigned int fileID, short resID)
{
    const ResFile* pData = GetObjectFolder()->GetFileByID(fileID)->GetResFileData();
    const PropRefTable* pProp = FindRes<const PropRefTable>(pData->propTables.begin(), pData->propTables.end(), resID);
    if (pProp)
    {
        m_pPropRefTable = pProp;
        return 0;
    }
    return -1;
}

PropRef* PropTableImpl::GetEntry(int entryNum)
{
    if (entryNum < m_pPropRefTable->size())
    {
        return (*m_pPropRefTable)[entryNum];
    }
    return NULL;
}
