#include "target/game/simulator/core/treetab.h"
#include "target/game/simulator/core/iconsoleunknown.h"
#include "target/game/simulator/qdata/treetabdata.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/simulator/core/person.h"

float gLowAttenuation = 0.002f;
float gModerateAttenuation = 0.02f;
float gHighAttenuation = 0.1f;
float gVisLowAttenuation = 0.002f;
float gVisModerateAttenuation = 0.02f;
float gVisHighAttenuation = 0.1f;

float CalculateAttenuationValue(bool visitor, int attenuation, float customValue)
{
    if (visitor)
    {
        switch (attenuation)
        {
            case ITreeTableEntry::kCustom:
                return customValue;
            case ITreeTableEntry::kNone:
                return 0.0f;
            case ITreeTableEntry::kLow:
                return gVisLowAttenuation;
            case ITreeTableEntry::kModerate:
                return gVisModerateAttenuation;
            case ITreeTableEntry::kHigh:
                return gVisHighAttenuation;
            default:
                return 0.02f;
        }
    }
    else
    {
        switch (attenuation)
        {
            case ITreeTableEntry::kCustom:
                return customValue;
            case ITreeTableEntry::kNone:
                return 0.0f;
            case ITreeTableEntry::kLow:
                return gLowAttenuation;
            case ITreeTableEntry::kModerate:
                return gModerateAttenuation;
            case ITreeTableEntry::kHigh:
                return gHighAttenuation;
            default:
                return 0.02f;
        }
    }
}

TreeTableEntry* TreeTable::GetNthEntry(int index) const
{
    if (index >= 0 && index < fEntries.size())
    {
        return (TreeTableEntry*)&fEntries[index];
    }
    return NULL;
}

float TreeTableEntry::GetAttenuationValue(bool visitor) const
{ return CalculateAttenuationValue(visitor, fAttenuation, fAttenuationVal); }

TTabScratchEntry::TTabScratchEntry()
{
    mRefCount = 0;
    fFlags = 0;
    fCheckTreeID = 0;
    fActionTreeID = 0;
    fMinAutonomy = 50;
    fJoinIndex = -1;
    fAttenuation = kModerate;
}

TTabScratchEntry::~TTabScratchEntry() {}

void TTabScratchEntry::CopyFrom(const ITreeTableEntry* other)
{
    fCheckTreeID = other->GetCheckTreeID();
    fActionTreeID = other->GetActionTreeID();
    int adsToCopy = CountAds();
    if (adsToCopy > other->CountAds())
    {
        adsToCopy = other->CountAds();
    }
    for (int i = 0; i < adsToCopy; i++)
    {
        SetAd(i, *other->GetAd(i));
    }
    fIndex = other->GetIndex();
    fAttenuation = other->GetAttenuation();
    fAttenuationVal = other->GetCustomAttenuationValue();
    fFlags = other->GetFlags();
    fJoinIndex = other->GetJoinIndex();
}

float TTabScratchEntry::GetAttenuationValue(bool visitor) const
{ return CalculateAttenuationValue(visitor, fAttenuation, fAttenuationVal); }

IMPLEMENT_CONSOLE_UNKNOWN(TreeTableAdScratch, kIID_ITreeTableAd)

IMPLEMENT_CONSOLE_UNKNOWN(TTabScratchEntry, kIID_ITreeTableEntry)

int TreeTable::GetIndexOfResource(short resID) const
{
    const TreeTableEntry* pEntry = FindRes(fEntries.begin(), fEntries.end(), resID);
    if (pEntry)
    {
        return pEntry - fEntries.begin();
    }
    return -1;
}

int TreeTable::GetIndexByTreeID(short checkTreeID, short actionTreeID) const
{
    int iNumEntries = fEntries.size();
    for (short cnt = 0; cnt < iNumEntries; cnt++)
    {
        const TreeTableEntry* srch = &fEntries[cnt];
        if (srch->fCheckTreeID == checkTreeID && srch->fActionTreeID == actionTreeID)
        {
            return cnt;
        }
    }
    return -1;
}

int TreeTable::GetIndexOfNthOrderedEntry(int num) const
{
    int iNumEntries = fEntries.size();
    if (num >= 0 && num < iNumEntries)
    {
        const TreeTableEntry* srch = &fEntries[num];
        return srch->fOrderIndex;
    }
    return -1;
}
