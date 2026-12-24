#ifndef TARGET_GAME_SIMULATOR_CORE_NEIGHBOR_H
#define TARGET_GAME_SIMULATOR_CORE_NEIGHBOR_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include <EASTL/allocator.h>
#include <EASTL/functional.h>
#include <EASTL/map.h>
#include "common/base/core/bitflags.h"
#include "target/game/simulator/core/neighbor_enums.h"
#include "target/game/simulator/core/objselector_enums.h"
#include "target/game/simulator/utility/stringbuffer.h"
#include "target/game/simulator/core/motive.h"

class CasSimDescription;
class ENeighborhoodCustomChar;
class ETexture;
class Family;
class Motives;
class Neighbor;
class ObjSelector;
class ReconBuffer;
class RelMatrix;
class cXPerson;

class ENeighborhoodCustomChar
{
public:
    virtual ~ENeighborhoodCustomChar();
    void SetNeighborData(int nField, short val) { m_neighborData[nField] = val; }
    ETexture* GetThumbnailTexture() const { return m_pThumbnailTexturePtr; }
    void SetThumbnailTexture(ETexture* pTex) { m_pThumbnailTexturePtr = pTex; }
    ENeighborhoodCustomChar();
    void SetCustomSimDescription(CasSimDescription* pSimDesc);
    CasSimDescription& GetCustomSimDescription();
    void CopyFromNeighborData(Neighbor* pNeighbor, int nStartField, int nEndField);
    void CopyToNeighborData(Neighbor* pNeighbor, int nStartField, int nEndField);
    int GetGUID() const { return m_simGuid; }
    void SetGUID(int guid) { m_simGuid = guid; }
    int GetNeighborID() const { return m_neighborId; }
    void SetNeighborID(int id) { m_neighborId = id; }
    Family* GetFamily() const { return m_pFamily; }
    void SetFamily(Family* f) { m_pFamily = f; }

    int GetStartingLot() const { return m_nStartingLot; }

    void SetStartingLot(int lot) { m_nStartingLot = lot; }

    bool IsSimInSlot() const { return m_bSimInSlot; }

    void SetSimInSlot(bool b) { m_bSimInSlot = b; }

    bool IsNewSimInSlot() const { return m_bNewSimInSlot; }

    void SetNewSimInSlot(bool b) { m_bNewSimInSlot = b; }

private:
    CasSimDescription* m_pSimDesc;
    eastl::map<int, short, eastl::less<int>, eastl::allocator> m_neighborData;
    ETexture* m_pThumbnailTexturePtr;
    int m_simGuid;
    int m_neighborId;
    Family* m_pFamily;
    int m_nStartingLot;
    bool m_bSimInSlot;
    bool m_bNewSimInSlot;
};

class Neighbor
{
public:
    enum NeighborPersonData
    {
        kNeighborDataAspiration = 0,
        kNeighborDataNice = 1,
        kNeighborDataActive = 2,
        kNeighborDataGenerous = 3,
        kNeighborDataPlayful = 4,
        kNeighborDataOutgoing = 5,
        kNeighborDataNeat = 6,
        kNeighborDataZodiacSign = 7,
        kNeighborDataCleaningSkill = 8,
        kNeighborDataCookingSkill = 9,
        kNeighborDataSocialSkill = 10,
        kNeighborDataRepairSkill = 11,
        kNeighborDataGardeningSkill = 12,
        kNeighborDataMusicSkill = 13,
        kNeighborDataCreativitySkill = 14,
        kNeighborDataLiteracySkill = 15,
        kNeighborDataPhysicalSkill = 16,
        kNeighborDataLogicSkill = 17,
        kNeighborDataInterestTravel = 18,
        kNeighborDataInterestMoney = 19,
        kNeighborDataInterestPolitics = 20,
        kNeighborDataInterest60s = 21,
        kNeighborDataInterestWeather = 22,
        kNeighborDataInterestSports = 23,
        kNeighborDataInterestMusic = 24,
        kNeighborDataInterestOutdoors = 25,
        kNeighborDataUnknown26 = 26,
        kNeighborDataUnknown27 = 27,
        kNeighborDataUnknown28 = 28,
        kNeighborDataUnknown29 = 29,
        kNeighborDataUnknown30 = 30,
        kNeighborDataUnknown31 = 31,
        kNeighborDataJobID = 32,
        kNeighborDataJobLevel = 33,
        kNeighborDataCurrentLot = 34,
        kNeighborDataUnknown35 = 35,
        kNeighborDataUnknown36 = 36,
        kNeighborDataAge = 37,
        kNeighborDataSkinColor = 38,
        kNeighborDataGender = 39,
        kNeighborDataFamilyNum = 40,
        kNeighborDataHouseNum = 41,
        kNeighborDataFlags = 42,
        kNeighborDataTransitionLot = 43,
        kNeighborDataSimType = 44,
        kNeighborDataOldFamilyNum = 45,
        kNeighborDataLastTransition = 46,
        kNeighborDataHomeLot = 47,
        kNeighborDataArchetype = 48,

        kNeighborDataCount
    };

    static const int kMaxSkillPoints = 1000;
    static const int kSkillPointsPerLevel = 100;
    static const int kMaxSkillLevel = kMaxSkillPoints / kSkillPointsPerLevel;
    static const int kPersonalityPointsPerLevel = 100;
    static const int kDefaultAge = 27;
    static const size_t kNumOldPersonDataFields = 80;

    enum NeighborFlag
    {
        kNeighborFlagInvisible = 1 << 0,
        kNeighborFlagGreen = 1 << 1,
        kNeighborFlagGhost = 1 << 2,
        kNeighborFlagInMotiveFailure = 1 << 4,
        kNeighborFlagJustCreated = 1 << 6
    };

    enum RelationshipVar
    {
        kRelVarValue = 0,
        kRelVarMiscFlags = 1,
        kRelVarMemory = 2
    };

    static const int kLoveBit;
    static const int kMasterBit;
    static const int kMineBit;
    static const int kPackBit;
    static const int kMarriageBit;
    static const int kParentBit;

public:
    void* operator new(size_t size) { return MainHeap()->CallocWrapper(1, size, 0); }
    void operator delete(void* ptr) { MainHeap()->Free(ptr); }
    signed short GetID() const { return fID; }
    ObjSelector* GetSelector() const { return fSelector; }
    signed short* GetNeighborPersonDataArray() { return fNeighborPersonData; }
    signed short GetNeighborPersonData(int i) const { return fNeighborPersonData[i]; }
    cXPerson* GetPerson() const { return m_Person; }
    void SetPerson(cXPerson* p) { m_Person = p; }
    Motives* GetMotives() { return &fMotives; }
    Neighbor();
    ~Neighbor();
    Neighbor(short id, ObjSelector* sel);
    Neighbor(const Neighbor& other);
    Neighbor& operator=(const Neighbor& other);
    RelMatrix& GetRelations() const;
    static int GetLatestPersDataVersion();
    void DoStream(ReconBuffer* r, int version);
    int GetGUID() const;
    Family* GetFamily();
    bool IsCharacter();
    void RecalculateRelationshipData();
    static bool RelCountsAsRel(tRelationshipType level, tRelationshipType type);
    static int CalculateRelationshipLevel(int relValue, int memoryFullValue);
    int CalculateRelationshipLevel(Neighbor* pNeighbor) const;
    int CountRelationshipsOfType(tRelationshipType relTypeToTest, bool simsOnly) const;
    signed short GetFriendCount();
    int GetMiscRelFlags(short otherNeighborID) const;
    bool GetMiscRelFlag(const Neighbor* pOther, int flag) const;
    void SetMiscRelFlag(short otherNeighborID, int flag, bool b);
    bool IsMarriedTo(Neighbor* pOtherNeighbor) const;
    bool IsMasterTo(Neighbor* pDog) const;
    bool IsMineTo(Neighbor* pCat) const;
    bool IsPackTo(Neighbor* pDog) const;
    void SetMarriedTo(Neighbor* pOtherNeighbor);
    void SetMasterTo(Neighbor* pDog);
    void SetMineTo(Neighbor* pCat);
    void SetPackTo(Neighbor* pDog);
    void SetParentTo(Neighbor* pChild);
    bool GetRelationship(const Neighbor* pOther, int& value) const;
    bool GetRelationshipById(int otherNeighborId, int& value) const;
    void SetRelationshipById(int otherNeighborId, int value);
    void RemoveAllRelationships();
    Neighbor* GetBestFriend() const;
    void SetSimType(PersistentData::tSimType type);
    PersistentData::tSimType GetSimType() const;
    bool IsPet() const;
    bool IsDog() const;
    bool IsCat() const;
    bool IsChimp() const;
    bool IsBoar() const;
    void LoadFromCharacter(ENeighborhoodCustomChar& data);
    void SaveToCharacter(ENeighborhoodCustomChar& data);
    void RandomizePersonality(int points);
    void ResetInterests();
    void InitDefaultValues();
    void SetAspiration(float value);
    static bool isValidNeighborPersonDataField(short idx);
    static int TranslasteToNewNeighborPersonDataIndex(int idx, bool);
    static int TranslasteToOldNeighborPersonDataIndex(int idx, bool);
    void SetNeighborPersonData(int index, short value);
    bool UpdateSimModel(BitFlags<unsigned int> simDamageResult);
    void SetPersonDataVersion(int version) { fPersonDataVersion = version; }

    void SetIsGhost(bool b)
    {
        if (b)
            SetNeighborPersonData(kNeighborDataFlags, GetNeighborPersonData(kNeighborDataFlags) | kNeighborFlagGhost);
        else
            SetNeighborPersonData(kNeighborDataFlags, GetNeighborPersonData(kNeighborDataFlags) & ~kNeighborFlagGhost);
    }

    bool IsGhost() { return (GetNeighborPersonData(kNeighborDataFlags) & kNeighborFlagGhost) != 0; }

    bool IsGreen() { return (GetNeighborPersonData(kNeighborDataFlags) & kNeighborFlagGreen) != 0; }

    bool IsInvisible() { return !!(GetNeighborPersonData(kNeighborDataFlags) & kNeighborFlagInvisible); }

    bool IsInMotiveFailure() { return (GetNeighborPersonData(kNeighborDataFlags) & kNeighborFlagInMotiveFailure) != 0; }

    void SetJustCreated(bool b)
    {
        if (b)
            SetNeighborPersonData(kNeighborDataFlags,
                                  GetNeighborPersonData(kNeighborDataFlags) | kNeighborFlagJustCreated);
        else
            SetNeighborPersonData(kNeighborDataFlags,
                                  GetNeighborPersonData(kNeighborDataFlags) & ~kNeighborFlagJustCreated);
    }

    static signed char sOldNeighborPersondataIndexArray[kNumOldPersonDataFields];
    static int sRelationshipLevelMin[Rel_NumTypes];
    static int sRelationshipLevelMax[Rel_NumTypes];
    static int sCrushMemoryThreshold;
    static int sLoverMemoryThreshold;

private:
    friend class Neighborhood;

    int fPersonDataVersion;
    signed short fID;
    int fGUID;
    ObjSelector* fSelector;
    RelMatrix* fRelations;
    int fCurrentHouse;
    cXPerson* m_Person;
    signed short fFriendCount;
    signed short fEnemyCount;
    bool m_relationshipDirty;
    StackString<64> fOriginalFileName;
    signed short fNeighborPersonData[kNeighborDataCount];
    Motives fMotives;
};

namespace Interests
{
    void SetInterests(short* neighborPersonData);
}
namespace Interests
{
    static const int kNumInterests = 14;
    extern int sInterestMap[kNumInterests];
} // namespace Interests

#endif
