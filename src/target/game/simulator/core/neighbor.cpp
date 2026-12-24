#include "target/game/cas/cassimdescription.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/relmatrix.h"
#include "objselector.h"
#include "neighborhood.h"
#include "globs.h"
#include "objectfolder.h"
#include "namespaceselector.h"
#include "recon.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/utility/srand.h"
#include "family.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/simmemory.h"

namespace Interests
{
    int sInterestMap[kNumInterests] = {
        Neighbor::kNeighborDataInterestTravel,   Neighbor::kNeighborDataInterestMoney,
        Neighbor::kNeighborDataInterestPolitics, Neighbor::kNeighborDataInterest60s,
        Neighbor::kNeighborDataInterestWeather,  Neighbor::kNeighborDataInterestSports,
        Neighbor::kNeighborDataInterestMusic,    Neighbor::kNeighborDataInterestOutdoors,
        Neighbor::kNeighborDataUnknown26,        Neighbor::kNeighborDataUnknown27,
        Neighbor::kNeighborDataUnknown28,        Neighbor::kNeighborDataUnknown29,
        Neighbor::kNeighborDataUnknown30,        Neighbor::kNeighborDataUnknown31
    };
} // namespace Interests

int Neighbor::sRelationshipLevelMin[Rel_NumTypes];
int Neighbor::sRelationshipLevelMax[Rel_NumTypes];
int Neighbor::sCrushMemoryThreshold;
int Neighbor::sLoverMemoryThreshold;
const int Neighbor::kLoveBit = 0x1;
const int Neighbor::kMasterBit = 0x1;
const int Neighbor::kMineBit = 0x1;
const int Neighbor::kPackBit = 0x2;
const int Neighbor::kMarriageBit = 0x10;
const int Neighbor::kParentBit = 0x20;
namespace Interests
{
    static const int kNumInterestCutoffs = 4;
    static const short kInterestCutoffs[kNumInterestCutoffs] = { 299, 499, 799, 1000 };
} // namespace Interests

namespace Interests
{
    void SetInterests(short* neighborPersonData)
    {
        int numInterestsPerCategory[kNumInterestCutoffs];
        signed short interestLevels[kNumInterests];
        int interestIndexes[kNumInterests];
        int i;
        int j;
        int nHighIndex;

        for (i = 0; i < kNumInterests; i++)
        {
            interestIndexes[i] = sInterestMap[i];
        }

        for (i = 0; i < kNumInterestCutoffs; i++)
        {
            numInterestsPerCategory[i] = kNumInterests / kNumInterestCutoffs;
        }
        numInterestsPerCategory[2] += kNumInterests % kNumInterestCutoffs;

        int nCurrentIndex = 0;
        for (i = 0; i < kNumInterestCutoffs; i++)
        {
            for (j = 0; j < numInterestsPerCategory[i]; j++)
            {
                int base = (i > 0 ? kInterestCutoffs[i - 1] + 1 : 0);
                int range = kInterestCutoffs[i] - (i > 0 ? kInterestCutoffs[i - 1] : -1);
                interestLevels[nCurrentIndex++] = SRand(range) + base;
            }
        }

        for (nHighIndex = kNumInterests, i = 0; i < kNumInterests; nHighIndex--, i++)
        {
            nCurrentIndex = SRand(nHighIndex);
            neighborPersonData[interestIndexes[nCurrentIndex]] = interestLevels[i];
            if (nCurrentIndex < nHighIndex - 1)
            {
                interestIndexes[nCurrentIndex] = interestIndexes[nHighIndex - 1];
            }
        }
    }
} // namespace Interests

ENeighborhoodCustomChar::ENeighborhoodCustomChar() : m_pSimDesc(NULL)
{
    m_pThumbnailTexturePtr = NULL;
    m_simGuid = 0;
    m_neighborId = 0;
    m_pFamily = NULL;
    m_nStartingLot = 0;
    m_bSimInSlot = false;
    m_bNewSimInSlot = false;
    m_neighborData.clear();
    m_pSimDesc = new CasSimDescription(false);
}

ENeighborhoodCustomChar::~ENeighborhoodCustomChar() { SAFE_DELETE(m_pSimDesc); }

void ENeighborhoodCustomChar::SetCustomSimDescription(CasSimDescription* pSimDesc)
{
    delete m_pSimDesc;
    m_pSimDesc = pSimDesc;
}

CasSimDescription& ENeighborhoodCustomChar::GetCustomSimDescription() { return *m_pSimDesc; }

void ENeighborhoodCustomChar::CopyFromNeighborData(Neighbor* pNeighbor, int nStartField, int nEndField)
{
    if (pNeighbor == NULL || nStartField < 0 || nEndField >= Neighbor::kNeighborDataCount)
    {
        return;
    }

    for (int i = nStartField; i <= nEndField; i++)
    {
        m_neighborData[i] = pNeighbor->GetNeighborPersonData(i);
    }
}

void ENeighborhoodCustomChar::CopyToNeighborData(Neighbor* pNeighbor, int nStartField, int nEndField)
{
    if (pNeighbor == NULL || nStartField < 0 || nEndField >= Neighbor::kNeighborDataCount)
    {
        return;
    }

    for (int i = nStartField; i <= nEndField; i++)
    {
        pNeighbor->SetNeighborPersonData(i, m_neighborData[i]);
    }
}

static void GatherRelationshipLevelValues()
{
    ObjectFolder* objFolder = GetObjectFolder();
    ObjectDataBehaviorConstants* bc = objFolder->GetNamespaceSelector(ObjectFolder::GetGlobNamespaceID())
                                          ->GetBehaviorConstants(kSocialsRelationshipThresholdsID);

    int i;
    for (i = 0; i < Rel_NumTypes; i++)
    {
        Neighbor::sRelationshipLevelMin[i] = bc->GetValue((i - 1) * 2);
        Neighbor::sRelationshipLevelMax[i] = bc->GetValue((i - 1) * 2 + 1);
    }
    Neighbor::sCrushMemoryThreshold = bc->GetValue((i - 1) * 2);
    Neighbor::sLoverMemoryThreshold = bc->GetValue((i - 1) * 2 + 1);

    eastl::swap(Neighbor::sRelationshipLevelMin[Rel_Crush], Neighbor::sRelationshipLevelMin[Rel_BestFriend]);
    eastl::swap(Neighbor::sRelationshipLevelMax[Rel_Crush], Neighbor::sRelationshipLevelMax[Rel_BestFriend]);
}

Neighbor::Neighbor() : fSelector(NULL), fFriendCount(0), fEnemyCount(0)
{
    m_relationshipDirty = true;
    fRelations = RelMatrix::CreateInstance();
    fMotives.Init();
}

Neighbor::~Neighbor() { RelMatrix::DestroyInstance(fRelations); }

Neighbor::Neighbor(short id, ObjSelector* sel) : fID(id), fSelector(sel)
{
    fGUID = fSelector->GetGUID();
    fRelations = RelMatrix::CreateInstance();
    sel->GetShortFilename(&fOriginalFileName);
    if (sel->GetSimDescription())
    {
        SetSimType(sel->GetSimDescription()->GetSimType());
    }
    else
    {
        SetSimType(PersistentData::kAdult);
    }
}

Neighbor::Neighbor(const Neighbor& other) : fRelations(RelMatrix::CreateInstance()) { *this = other; }

Neighbor& Neighbor::operator=(const Neighbor& other)
{
    if (this != &other)
    {
        other.fRelations->CopyTo(*fRelations);
        fPersonDataVersion = other.fPersonDataVersion;
        fID = other.fID;
        fGUID = other.fGUID;
        fSelector = other.fSelector;
        fCurrentHouse = other.fCurrentHouse;
        m_Person = other.m_Person;
        fFriendCount = other.fFriendCount;
        fEnemyCount = other.fEnemyCount;
        m_relationshipDirty = other.m_relationshipDirty;
        fOriginalFileName = other.fOriginalFileName;
        memcpy(fNeighborPersonData, other.fNeighborPersonData, sizeof(fNeighborPersonData));
        fMotives = other.fMotives;
    }
    return *this;
}

RelMatrix& Neighbor::GetRelations() const { return *fRelations; }

int Neighbor::GetLatestPersDataVersion() { return 9; }

void Neighbor::DoStream(ReconBuffer* r, int version)
{
    int nver;
    int dummy_StartedStoryTreeFlags;
    if (version < 106)
    {
        if (version < 30)
        {
            nver = 0;
        }
        else
        {
            nver = 4;
            r->Recon32(&nver, 1);
        }
    }

    r->ReconString(fOriginalFileName);
    r->ReconInt(&fCurrentHouse, 1);
    r->ReconInt(&fPersonDataVersion, 1);
    if (fPersonDataVersion != 0)
    {
        r->Recon16(fNeighborPersonData, kNeighborDataCount);
    }

    r->ReconFloat(fMotives.Motive, kMotiveCount);
    r->ReconFloat(fMotives.oldMotive, kMotiveCount);
    r->Recon16(&fID, 1);
    r->Recon32(&fGUID, 1);
    if (r->IsReading())
    {
        fSelector = GetObjectFolder()->GetSelectorByGUID(fGUID);
    }

    fRelations->DoStream(r, version);
    if (version >= 95 && version < 103)
    {
        dummy_StartedStoryTreeFlags = 0;
        r->Recon32(&dummy_StartedStoryTreeFlags, 1);
    }

    if (version < 128 && r->IsReading())
    {
        int oldNumBookmarks = 0;
        int oldNumWantFearSlots = 0;
        if (version < 106)
        {
            oldNumBookmarks = 20;
            oldNumWantFearSlots = 7;
        }
        else if (version >= 106)
        {
            r->ReconInt(&oldNumBookmarks, 1);
            r->ReconInt(&oldNumWantFearSlots, 1);
        }

        for (int i = 0; i < oldNumBookmarks; i++)
        {
            signed short dummy;
            r->Recon16(&dummy, 1);
            r->Recon16(&dummy, 1);
            if (version >= 104)
            {
                r->Recon16(&dummy, 1);
            }
            if (version >= 96)
            {
                r->Recon16(&dummy, 1);
            }
            r->Recon16(&dummy, 1);
        }

        int* dummyIndices = new int[oldNumWantFearSlots];
        r->ReconInt(dummyIndices, oldNumWantFearSlots);
        delete dummyIndices;
    }

    if (fSelector->GetServiceNPC() != NULL)
    {
        SetSimType((PersistentData::tSimType)(int)fSelector->GetServiceNPC()->age);
    }

    if (version >= 129 && IsChimp())
    {
        if (r->IsReading())
        {
            BString2 chimpName;
            BString2 defaultChimpName((const unsigned short*)L"Chimp");
            r->ReconString(chimpName);
            if (chimpName != defaultChimpName)
            {
                fSelector->SetUserName(chimpName);
            }
        }
        else
        {
            BString2 chimpName(fSelector->GetUserName());
            r->ReconString(chimpName);
        }
    }
}

int Neighbor::GetGUID() const { return fGUID; }

Family* Neighbor::GetFamily()
{
    Family* result;
    int numFamilies = GetNeighborhood()->GetNumFamilies();
    for (int i = 0; i < numFamilies; i++)
    {
        result = GetNeighborhood()->GetFamilyByIndex(i);
        if (result->TestMember(fGUID))
        {
            return result;
        }
    }

    return NULL;
}

bool Neighbor::IsCharacter() { return fSelector && fSelector->FromUserObject(); }

void Neighbor::RecalculateRelationshipData()
{
    if (!m_relationshipDirty)
    {
        return;
    }

    signed short neighborID = 0;
    while ((neighborID = GetNeighborhood()->GetNextNeighborID(neighborID)) != 0)
    {
        Neighbor* pOtherNeighbor = GetNeighborhood()->FindNeighborByID(neighborID);
        if (!pOtherNeighbor || pOtherNeighbor == this)
        {
            continue;
        }

        if (pOtherNeighbor->IsCharacter() && pOtherNeighbor->GetNeighborPersonData(kNeighborDataFamilyNum) != 0)
        {
            RelMatrix& ourMatrix = GetRelations();
            int theirKey = pOtherNeighbor->GetID();
            if (ourMatrix.GetArraySize(theirKey))
            {
                ourMatrix.GetValue(theirKey, kRelVarValue);
            }
        }
    }

    fFriendCount = CountRelationshipsOfType(Rel_Friend, false);
    fEnemyCount = CountRelationshipsOfType(Rel_Enemy, false);
    m_relationshipDirty = false;
}

bool Neighbor::RelCountsAsRel(tRelationshipType level, tRelationshipType type)
{
    switch (type)
    {
        case Rel_All:
            return true;
        case Rel_NemesisUnused:
            return false;
        case Rel_Enemy:
            return level == Rel_Enemy;
        case Rel_Dislike:
            return level == Rel_Enemy || level == Rel_Dislike;
        case Rel_Neutral:
            return level == Rel_Neutral;
        case Rel_LikeUnused:
            return false;
        case Rel_Friend:
            return level == Rel_Friend || level == Rel_BestFriend || level == Rel_Crush || level == Rel_Lover;
        case Rel_BestFriend:
            return level == Rel_BestFriend;
        case Rel_Crush:
            return level == Rel_Crush;
        case Rel_Lover:
            return level == Rel_Lover;
    }

    return false;
}

int Neighbor::CalculateRelationshipLevel(int relValue, int memoryFullValue)
{
    static bool initialized = false;
    if (!initialized)
    {
        GatherRelationshipLevelValues();
        initialized = true;
    }

    if (relValue >= sRelationshipLevelMin[Rel_Lover] && relValue <= sRelationshipLevelMax[Rel_Lover] &&
        GetIndividualMemory(memoryFullValue, ObjectModule::kSimMemoryLove) >= sLoverMemoryThreshold)
    {
        return Rel_Lover;
    }
    if (relValue >= sRelationshipLevelMin[Rel_Crush] && relValue <= sRelationshipLevelMax[Rel_Crush] &&
        GetIndividualMemory(memoryFullValue, ObjectModule::kSimMemoryCrush) >= sCrushMemoryThreshold)
    {
        return Rel_Crush;
    }

    for (int type = Rel_Enemy; type < Rel_Crush; type++)
    {
        if (type != Rel_LikeUnused && relValue >= sRelationshipLevelMin[type] &&
            relValue <= sRelationshipLevelMax[type])
        {
            return type;
        }
    }

    return Rel_Neutral;
}

int Neighbor::CalculateRelationshipLevel(Neighbor* pNeighbor) const
{
    int numValues = GetRelations().GetArraySize(pNeighbor->GetID());
    int relValue;
    int memoryFullValue = 0;
    if (numValues > kRelVarMemory)
    {
        memoryFullValue = GetRelations().GetValue(pNeighbor->GetID(), kRelVarMemory);
    }

    if (numValues > kRelVarValue)
    {
        relValue = GetRelations().GetValue(pNeighbor->GetID(), kRelVarValue);
    }
    else
    {
        return Rel_Neutral;
    }

    return CalculateRelationshipLevel(relValue, memoryFullValue);
}

int Neighbor::CountRelationshipsOfType(tRelationshipType relTypeToTest, bool simsOnly) const
{
    int count = 0;
    RelMatrix& relMatrix = GetRelations();
    int numTotalRelations = relMatrix.CountKeys();

    for (int i = 0; i < numTotalRelations; i++)
    {
        int key = relMatrix.GetNthKey(i);
        int numValues = relMatrix.GetArraySize(key);
        int memoryFullValue = 0;
        if (numValues > kRelVarMemory)
        {
            memoryFullValue = relMatrix.GetValue(key, kRelVarMemory);
        }

        if (numValues <= kRelVarValue)
        {
            continue;
        }

        int relValue = relMatrix.GetValue(key, kRelVarValue);
        tRelationshipType relType = (tRelationshipType)CalculateRelationshipLevel(relValue, memoryFullValue);
        if (!RelCountsAsRel(relType, relTypeToTest))
        {
            continue;
        }

        if (simsOnly)
        {
            Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID((short)key);
            if (pNeighbor->IsCharacter())
            {
                count++;
            }
        }
        else
        {
            count++;
        }
    }

    return count;
}

signed short Neighbor::GetFriendCount()
{
    if (m_relationshipDirty)
    {
        RecalculateRelationshipData();
    }
    return fFriendCount;
}

int Neighbor::GetMiscRelFlags(signed short otherNeighborID) const
{
    int arraySize = fRelations->GetArraySize(otherNeighborID);
    if (arraySize > kRelVarMiscFlags)
    {
        return fRelations->GetValue(otherNeighborID, kRelVarMiscFlags);
    }
    return 0;
}

bool Neighbor::GetMiscRelFlag(const Neighbor* pOther, int flag) const
{
    int value = GetMiscRelFlags(pOther->GetID());
    return (value & flag) != 0;
}

void Neighbor::SetMiscRelFlag(short otherNeighborID, int flag, bool b)
{
    int flags = GetMiscRelFlags(otherNeighborID);
    if (b)
    {
        flags |= flag;
    }
    else
    {
        flags &= ~flag;
    }
    fRelations->SetValue(otherNeighborID, kRelVarMiscFlags, flags);
}

bool Neighbor::IsMarriedTo(Neighbor* pOtherNeighbor) const
{
    if (pOtherNeighbor && !IsPet() && !pOtherNeighbor->IsPet())
    {
        return GetMiscRelFlag(pOtherNeighbor, kMarriageBit);
    }
    return false;
}

bool Neighbor::IsMasterTo(Neighbor* pDog) const
{
    if (pDog && pDog->IsDog() && !IsPet())
    {
        return pDog->GetMiscRelFlag(this, kMasterBit);
    }
    return false;
}

bool Neighbor::IsMineTo(Neighbor* pCat) const
{
    if (pCat && pCat->IsCat() && !IsPet())
    {
        return pCat->GetMiscRelFlag(this, kMineBit);
    }
    return false;
}

bool Neighbor::IsPackTo(Neighbor* pDog) const
{
    if (pDog && pDog->IsDog())
    {
        return pDog->GetMiscRelFlag(this, kPackBit);
    }
    return false;
}

void Neighbor::SetMarriedTo(Neighbor* pOtherNeighbor)
{
    if (pOtherNeighbor)
    {
        SetMiscRelFlag(pOtherNeighbor->GetID(), kMarriageBit, true);
    }
}

void Neighbor::SetMasterTo(Neighbor* pDog)
{
    if (pDog)
    {
        pDog->SetMiscRelFlag(GetID(), kMasterBit, true);
    }
}

void Neighbor::SetMineTo(Neighbor* pCat)
{
    if (pCat)
    {
        pCat->SetMiscRelFlag(GetID(), kMineBit, true);
    }
}

void Neighbor::SetPackTo(Neighbor* pDog)
{
    if (pDog)
    {
        pDog->SetMiscRelFlag(GetID(), kPackBit, true);
    }
}

void Neighbor::SetParentTo(Neighbor* pChild)
{
    if (pChild)
    {
        pChild->SetMiscRelFlag(GetID(), kParentBit, true);
    }
}

bool Neighbor::GetRelationship(const Neighbor* pOther, int& value) const
{
    if (!pOther)
    {
        value = 0;
        return false;
    }

    int key = pOther->GetID();
    return GetRelationshipById(key, value);
}

bool Neighbor::GetRelationshipById(int otherNeighborId, int& value) const
{
    int size = fRelations->GetArraySize(otherNeighborId);
    if (size == 0)
    {
        value = 0;
        return false;
    }

    value = fRelations->GetValue(otherNeighborId, kRelVarValue);
    return true;
}

void Neighbor::SetRelationshipById(int otherNeighborId, int value)
{
    if (fRelations->GetArraySize(otherNeighborId) == 0)
    {
        fRelations->SetArraySize(otherNeighborId, kRelVarValue + 1);
    }
    fRelations->SetValue(otherNeighborId, kRelVarValue, value);
}

void Neighbor::RemoveAllRelationships() { fRelations->Clear(); }

Neighbor* Neighbor::GetBestFriend() const
{
    Neighbor* bestFriend = NULL;
    int highestLevel = Rel_None;
    RelMatrix& relMatrix = GetRelations();
    int numTotalRelations = relMatrix.CountKeys();

    for (int i = 0; i < numTotalRelations; i++)
    {
        int key = relMatrix.GetNthKey(i);
        int numValues = relMatrix.GetArraySize(key);
        int memoryFullValue = 0;
        if (numValues > kRelVarMemory)
        {
            memoryFullValue = relMatrix.GetValue(key, kRelVarMemory);
        }

        if (numValues <= kRelVarValue)
        {
            continue;
        }

        int relValue = relMatrix.GetValue(key, kRelVarValue);
        int level = CalculateRelationshipLevel(relValue, memoryFullValue);
        if (level > highestLevel)
        {
            highestLevel = level;
            bestFriend = GetNeighborhood()->FindNeighborByID((short)key);
        }
    }

    return bestFriend;
}

void Neighbor::SetSimType(PersistentData::tSimType type) { SetNeighborPersonData(kNeighborDataSimType, type); }

PersistentData::tSimType Neighbor::GetSimType() const
{ return (PersistentData::tSimType)GetNeighborPersonData(kNeighborDataSimType); }

bool Neighbor::IsPet() const
{
    PersistentData::tSimType type = GetSimType();
    return type == PersistentData::kCat || type == PersistentData::kLargeDog || type == PersistentData::kSmallDog;
}

bool Neighbor::IsDog() const
{
    PersistentData::tSimType type = GetSimType();
    return type == PersistentData::kLargeDog || type == PersistentData::kSmallDog;
}

bool Neighbor::IsCat() const { return GetSimType() == PersistentData::kCat; }

bool Neighbor::IsChimp() const { return GetSimType() == PersistentData::kChimp; }

bool Neighbor::IsBoar() const { return GetSimType() == PersistentData::kBoar; }

void Neighbor::LoadFromCharacter(ENeighborhoodCustomChar& data)
{
    data.CopyToNeighborData(this, kNeighborDataAspiration, kNeighborDataActive);
    data.CopyToNeighborData(this, kNeighborDataPlayful, kNeighborDataNeat);
    data.CopyToNeighborData(this, kNeighborDataCleaningSkill, kNeighborDataLogicSkill);
    data.CopyToNeighborData(this, kNeighborDataJobID, kNeighborDataUnknown35);
    data.CopyToNeighborData(this, kNeighborDataAge, kNeighborDataAge);
    data.CopyToNeighborData(this, kNeighborDataArchetype, kNeighborDataArchetype);

    SetNeighborPersonData(kNeighborDataZodiacSign, ComputeZodiacSign(GetNeighborPersonDataArray()));
    fPersonDataVersion = GetLatestPersDataVersion();

    CasSimDescription& srcSimDesc = data.GetCustomSimDescription();
    if (fSelector->GetSimDescription())
    {
        fSelector->GetSimDescription()->CopyFrom(srcSimDesc);
    }

    SetNeighborPersonData(kNeighborDataGender, srcSimDesc.GetFlag(kCharacterFlagMale) ? Sim::kMale : Sim::kFemale);
    fSelector->SetThumbnail(data.GetThumbnailTexture());
}

void Neighbor::SaveToCharacter(ENeighborhoodCustomChar& data)
{
    data.CopyFromNeighborData(this, kNeighborDataAspiration, kNeighborDataActive);
    data.CopyFromNeighborData(this, kNeighborDataPlayful, kNeighborDataNeat);
    data.CopyFromNeighborData(this, kNeighborDataCleaningSkill, kNeighborDataLogicSkill);
    data.CopyFromNeighborData(this, kNeighborDataJobID, kNeighborDataUnknown35);
    data.CopyFromNeighborData(this, kNeighborDataAge, kNeighborDataAge);
    data.CopyFromNeighborData(this, kNeighborDataArchetype, kNeighborDataArchetype);

    const BString2& name = fSelector->GetUserName();
    ewcscpy(data.GetCustomSimDescription().m_firstName, name.c_str());
    const BString2& lastName = fSelector->GetUserLastName();
    ewcscpy(data.GetCustomSimDescription().m_lastName, lastName.c_str());

    if (fSelector->GetSimDescription())
    {
        data.GetCustomSimDescription().CopyFrom(*fSelector->GetSimDescription());
    }

    ERShader* thumbShader = NULL;
    fSelector->GetThumbnail(&thumbShader);
    if (thumbShader)
    {
        data.SetThumbnailTexture(thumbShader->GetShader()->GetTexture(0));
    }
    SAFE_DEL_REF(thumbShader);
}

void Neighbor::RandomizePersonality(int points)
{
    int i;
    for (i = kNeighborDataNice; i <= kNeighborDataNeat; i++)
    {
        SetNeighborPersonData(i, 0);
    }

    while (points > 0)
    {
        i = SRand(kNeighborDataNeat - kNeighborDataNice + 1) + kNeighborDataNice;
        if (GetNeighborPersonData(i) < kMaxSkillPoints)
        {
            SetNeighborPersonData(i, GetNeighborPersonData(i) + kPersonalityPointsPerLevel);
            points--;
        }
    }
}

void Neighbor::ResetInterests()
{
    if (!IsPet())
    {
        Interests::SetInterests(fNeighborPersonData);
    }
}

void Neighbor::InitDefaultValues()
{
    ResetInterests();
    fMotives.Motive[kMotiveAspiration] = 0.0f;
    fMotives.oldMotive[kMotiveAspiration] = 0.0f;

    SetNeighborPersonData(kNeighborDataCleaningSkill, 0);
    SetNeighborPersonData(kNeighborDataCookingSkill, 0);
    SetNeighborPersonData(kNeighborDataSocialSkill, 0);
    SetNeighborPersonData(kNeighborDataRepairSkill, 0);
    SetNeighborPersonData(kNeighborDataGardeningSkill, 0);
    SetNeighborPersonData(kNeighborDataMusicSkill, 0);
    SetNeighborPersonData(kNeighborDataCreativitySkill, 0);
    SetNeighborPersonData(kNeighborDataLiteracySkill, 0);
    SetNeighborPersonData(kNeighborDataPhysicalSkill, 0);
    SetNeighborPersonData(kNeighborDataLogicSkill, 0);
    SetNeighborPersonData(kNeighborDataCurrentLot, 0);
    SetNeighborPersonData(kNeighborDataJobID, 0);
    SetNeighborPersonData(kNeighborDataJobLevel, 0);
    SetNeighborPersonData(kNeighborDataUnknown35, 0);

    GetNeighborhood()->RemoveNeighborRelationships(this);
    SetJustCreated(true);
}

signed char Neighbor::sOldNeighborPersondataIndexArray[kNumOldPersonDataFields] = {
    -1, -1, 1,  2,  3,  4,  5,  6,  -1, 8,  9,  10, 11, 12, 13, 14, 15, 16, 17, -1, 0,  -1, -1, -1, 34, -1, 43,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 18, 19, 20, 21, 22, 23, 24, 25,
    26, 27, 32, 33, 37, -1, 38, 40, -1, 35, -1, 39, -1, 41, 44, 36, 7,  -1, -1, -1, 42, -1, 28, 29, 30, 31
};

void Neighbor::SetAspiration(float value)
{
    fMotives.Motive[kMotiveAspiration] = value;
    fMotives.oldMotive[kMotiveAspiration] = value;
}

bool Neighbor::isValidNeighborPersonDataField(short idx)
{ return TranslasteToNewNeighborPersonDataIndex(idx, false) != -1; }

int Neighbor::TranslasteToNewNeighborPersonDataIndex(int idx, bool) { return sOldNeighborPersondataIndexArray[idx]; }

int Neighbor::TranslasteToOldNeighborPersonDataIndex(int idx, bool)
{
    switch (idx)
    {
        case kNeighborDataAspiration:
            return 20;
        case kNeighborDataNice:
            return 2;
        case kNeighborDataActive:
            return 3;
        case kNeighborDataGenerous:
            return 4;
        case kNeighborDataPlayful:
            return 5;
        case kNeighborDataOutgoing:
            return 6;
        case kNeighborDataNeat:
            return 7;
        case kNeighborDataZodiacSign:
            return 70;
        case kNeighborDataCleaningSkill:
            return 9;
        case kNeighborDataCookingSkill:
            return 10;
        case kNeighborDataSocialSkill:
            return 11;
        case kNeighborDataRepairSkill:
            return 12;
        case kNeighborDataGardeningSkill:
            return 13;
        case kNeighborDataMusicSkill:
            return 14;
        case kNeighborDataCreativitySkill:
            return 15;
        case kNeighborDataLiteracySkill:
            return 16;
        case kNeighborDataPhysicalSkill:
            return 17;
        case kNeighborDataLogicSkill:
            return 18;
        case kNeighborDataInterestTravel:
            return 46;
        case kNeighborDataInterestMoney:
            return 47;
        case kNeighborDataInterestPolitics:
            return 48;
        case kNeighborDataInterest60s:
            return 49;
        case kNeighborDataInterestWeather:
            return 50;
        case kNeighborDataInterestSports:
            return 51;
        case kNeighborDataInterestMusic:
            return 52;
        case kNeighborDataInterestOutdoors:
            return 53;
        case kNeighborDataUnknown26:
            return 54;
        case kNeighborDataUnknown27:
            return 55;
        case kNeighborDataUnknown28:
            return 76;
        case kNeighborDataUnknown29:
            return 77;
        case kNeighborDataUnknown30:
            return 78;
        case kNeighborDataUnknown31:
            return 79;
        case kNeighborDataJobID:
            return 56;
        case kNeighborDataJobLevel:
            return 57;
        case kNeighborDataCurrentLot:
            return 24;
        case kNeighborDataUnknown35:
            return 63;
        case kNeighborDataUnknown36:
            return 69;
        case kNeighborDataAge:
            return 58;
        case kNeighborDataSkinColor:
            return 60;
        case kNeighborDataGender:
            return 65;
        case kNeighborDataFamilyNum:
            return 61;
        case kNeighborDataHouseNum:
            return 67;
        case kNeighborDataFlags:
            return 74;
        case kNeighborDataTransitionLot:
            return 26;
        case kNeighborDataSimType:
            return 68;
    }

    return -1;
}

void Neighbor::SetNeighborPersonData(int index, short value) { fNeighborPersonData[index] = value; }

bool Neighbor::UpdateSimModel(BitFlags<unsigned int> simDamageResult)
{
    CasSimDescription* pSimDesc = GetSelector()->GetSimDescription();
    if (!pSimDesc)
    {
        return false;
    }

    cXPerson* pPerson = GetPerson();
    if (!pPerson)
    {
        return false;
    }

    ESim* pESim = pPerson->GetESimPerson();
    if (!pESim)
    {
        return false;
    }

    if (simDamageResult[Sim::kDegRepResultDegradationStateChanged] || simDamageResult[Sim::kDegRepResultStyleChanged])
    {
        pESim->UpdateSimModel();
    }

    return true;
}
