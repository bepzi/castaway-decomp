#include "target/game/simulator/core/animtable.h"
#include "target/game/simulator/core/tfindres.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/animreftable.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/behavior.h"
#include "target/game/simulator/core/objectfolder.h"
#include "common/engine/resource/resfile.h"

class AnimTableImpl : public AnimTable
{
public:
    virtual ~AnimTableImpl();
    virtual int Load(unsigned int fileID, short resID);
    virtual signed short GetID();
    virtual AnimRef* GetEntry(int entryNum);
    virtual char* GetEntryName(int);
    virtual int CountEntries() const;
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

signed short AnimTableImpl::GetID() { return m_pAnimRefTable->resID; }

int AnimTableImpl::CountEntries() const
{
    if (m_pAnimRefTable)
        return m_pAnimRefTable->animNames.size();
    return 0;
}

char* AnimTableImpl::GetEntryName(int) { return NULL; }

const char* GetAnimTableEntryName(AnimTable* table, int entryNum)
{
    char* name = table->GetEntryName(entryNum);
    return name ? name : "?";
}
