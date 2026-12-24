#include "target/game/simulator/core/animtable.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/animreftable.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/resource/resfile.h"

class AnimTableImpl : public AnimTable
{
public:
    virtual ~AnimTableImpl();
    virtual int Load(unsigned int fileID, short resID);
    virtual signed short GetID() { return m_pAnimRefTable->resID; }
    virtual AnimRef* GetEntry(int entryNum);
    virtual int CountEntries() const
    {
        if (m_pAnimRefTable)
        {
            return m_pAnimRefTable->animNames.size();
        }
        return 0;
    }
    virtual char* GetEntryName(int) { return NULL; }
    AnimTableImpl();

    const AnimRefTable* m_pAnimRefTable;
};

AnimTable* AnimTable::CreateInstance() { return new AnimTableImpl; }

void AnimTable::DestroyInstance(AnimTable* p) { delete p; }

AnimTableImpl::AnimTableImpl() { m_pAnimRefTable = NULL; }

AnimTableImpl::~AnimTableImpl() {}

int AnimTableImpl::Load(unsigned int fileID, short resID)
{
    iResFile* pFile = GetObjectFolder()->GetFileByID(fileID);
    const ResFile* pData = pFile->GetResFileData();
    const AnimRefTable* pAnim = FindRes(pData->animTables.begin(), pData->animTables.end(), resID);
    if (pAnim)
    {
        m_pAnimRefTable = pAnim;
        return 0;
    }
    return -1;
}

AnimRef* AnimTableImpl::GetEntry(int entryNum)
{
    if (entryNum < m_pAnimRefTable->animNames.size() && m_pAnimRefTable->animNames[entryNum])
    {
        return m_pAnimRefTable->animNames[entryNum]->animName;
    }
    return NULL;
}

const char* GetAnimTableEntryName(AnimTable* table, int entryNum)
{
    if (entryNum < 0 || entryNum >= table->CountEntries())
    {
        return "?";
    }
    return table->GetEntryName(entryNum);
}
