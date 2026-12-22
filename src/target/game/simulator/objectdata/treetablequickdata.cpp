#include "target/game/simulator/objectdata/treetablequickdata.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include <EASTL/algorithm.h>
#include "target/game/simulator/qdata/treetabdata.h"
#include "target/game/simulator/objectdata/objectdatafactory.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include <EASTL/functional.h>
#include "target/game/simulator/objectdata/behaviortree.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/resfile.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/treetab.h"

TreeTableAd TreeTableEntryQuickData::ZERO_AD;
TreeTableAdQuickData* TreeTableEntryQuickData::ZERO_AD_QD;

TreeTableAdQuickData::TreeTableAdQuickData(const TreeTableAd* pTreeTableAd)
{
    mpTreeTableAd = pTreeTableAd;
    mRefCount = 0;
}

TreeTableAdQuickData::~TreeTableAdQuickData() { mpTreeTableAd = NULL; }

TreeTableEntryQuickData::TreeTableEntryQuickData(const TreeTableEntry* pTreeTableEntry)
    : mpTreeTableEntry(pTreeTableEntry), mTreeTableAds(eastl::allocator("EASTL vector")), mRefCount(0)
{
    if (pTreeTableEntry)
    {
        mTreeTableAds.resize(pTreeTableEntry->CountAds());
    }
    if (!ZERO_AD_QD)
    {
        ZERO_AD_QD = new TreeTableAdQuickData(&ZERO_AD);
        ZERO_AD_QD->AddRef();
    }
}

TreeTableEntryQuickData::~TreeTableEntryQuickData()
{
    mpTreeTableEntry = NULL;
    mTreeTableAds.clear();
}

const ITreeTableAd* TreeTableEntryQuickData::GetAd(int motiveNum) const
{
    const ITreeTableAd* pTreeTableAd = mTreeTableAds[motiveNum];
    if (pTreeTableAd)
    {
        return pTreeTableAd;
    }

    const TreeTableAd* pTreeTableAdQD = GetImplementation()->GetAdByID(motiveNum);
    if (!pTreeTableAdQD)
    {
        return NULL;
    }

    if (pTreeTableAdQD->fMin == 0 && pTreeTableAdQD->fPersonalityAd == kPersonalityAdNone &&
        pTreeTableAdQD->fRange == 0)
    {
        mTreeTableAds[motiveNum] = ZERO_AD_QD;
        return ZERO_AD_QD;
    }

    TreeTableAdQuickData* p = new TreeTableAdQuickData(pTreeTableAdQD);
    mTreeTableAds[motiveNum] = p;
    return p;
}

const unsigned short* TreeTableEntryQuickData::GetName() const
{ return (const unsigned short*)GetImplementation()->GetName(); }

TreeTableQuickData::TreeTableQuickData()
    : mpTreeTable(NULL), mTreeTableEntries(eastl::allocator("EASTL vector")), mObjectDataID(0, 0), mRefCount(0)
{
}

TreeTableQuickData::~TreeTableQuickData()
{
    mpTreeTable = NULL;
    mTreeTableEntries.clear();
}

ObjectDataID TreeTableQuickData::GetDataID() const { return mObjectDataID; }

bool TreeTableQuickData::LoadFromDataID(const ObjectDataID& id)
{
    iResFile* pFile = GetObjectFolder()->GetFileByID(id.GetNamespaceID());
    if (!pFile)
    {
        return false;
    }

    const ResFile* pResFile = pFile->GetResFileData();
    if (!pResFile)
    {
        return false;
    }

    const TreeTable* pTreeTable = FindRes(pResFile->TTAB.begin(), pResFile->TTAB.end(), id.GetResourceID());
    if (!pTreeTable)
    {
        return false;
    }

    if (pTreeTable)
    {
        mpTreeTable = pTreeTable;
        mTreeTableEntries.clear();
        mTreeTableEntries.resize(pTreeTable->CountEntries());
        mObjectDataID = id;
    }
    return true;
}

bool TreeTableQuickData::SaveDataByID(const ObjectDataID&) { return false; }

tObjectDataType TreeTableQuickData::GetDataSourceType() const { return kObjectDataTypeQuickData; }

int TreeTableQuickData::Load(unsigned int fileID, short resID)
{
    ObjectDataID dataID(fileID, resID);
    return LoadFromDataID(dataID) ? 0 : -50;
}

ITreeTableEntry* TreeTableQuickData::GetNthEntry(int num) const
{
    if (!GetImplementation())
    {
        return NULL;
    }
    if (num < 0 || num >= (int)mTreeTableEntries.size())
    {
        return NULL;
    }

    const ITreeTableEntry* pTreeTableEntry = mTreeTableEntries[num];
    if (pTreeTableEntry)
    {
        return (ITreeTableEntry*)pTreeTableEntry;
    }

    const TreeTableEntry* pTreeTableEntryQD = GetImplementation()->GetNthEntry(num);
    if (!pTreeTableEntryQD)
    {
        return NULL;
    }

    TreeTableEntryQuickData* p = new TreeTableEntryQuickData(pTreeTableEntryQD);
    mTreeTableEntries[num] = p;
    return p;
}

ITreeTableEntry* TreeTableQuickData::GetEntryByIndex(int resID) const
{
    if (!GetImplementation())
    {
        return NULL;
    }
    int index = GetImplementation()->GetIndexOfResource(resID);
    return GetNthEntry(index);
}

ITreeTableEntry* TreeTableQuickData::GetEntryByTreeID(short checkTreeID, short actionTreeID) const
{
    if (!GetImplementation())
    {
        return NULL;
    }
    int index = GetImplementation()->GetIndexByTreeID(checkTreeID, actionTreeID);
    return GetNthEntry(index);
}

ITreeTableEntry* TreeTableQuickData::GetNthOrderedEntry(int num) const
{
    if (!GetImplementation())
    {
        return NULL;
    }
    int index = GetImplementation()->GetIndexOfNthOrderedEntry(num);
    return GetNthEntry(index);
}

IMPLEMENT_CONSOLE_UNKNOWN(TreeTableAdQuickData, kIID_ITreeTableAd)

IMPLEMENT_CONSOLE_UNKNOWN(TreeTableEntryQuickData, kIID_ITreeTableEntry)

IMPLEMENT_CONSOLE_UNKNOWN(TreeTableQuickData, kIID_ITreeTable)
