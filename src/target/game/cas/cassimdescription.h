#ifndef TARGET_GAME_CAS_CASSIMDESCRIPTION_H
#define TARGET_GAME_CAS_CASSIMDESCRIPTION_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/bitflags.h"
#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/cassimdescription_enums.h"
#include "target/game/cas/ezodiac.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/simmodelpart_enums.h"
#include "target/game/simulator/core/objselector_enums.h"
#include "common/base/core/e_string.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/cas/caseventchangecharacter.h"

class CasEventChangeCharacter;
class InventoryItems;
class ReconBuffer;
namespace Sim
{
    struct BodyPartTypeInfoTableTSC6;
}
namespace Sim
{
    struct ClothingSetIndexInfo;
}
namespace Sim
{
    struct SimPartsTSC6;
}
class SimBodyPart;
struct TextureBlendInfo;
namespace Weather
{
    struct DamageEvent;
}

enum PersonalityEnum
{
    kPersonalityOutgoing = 0,
    kPersonalityNice,
    kPersonalityPlayful,
    kPersonalityNeat,
    kPersonalityActive
};

enum CharDescVersion
{
    kCharDescVersionBodyParts = 3,
    kCharDescVersionTSC6 = 4,
    kCharDescVersionThumbnailIndex = 5,
    kCharDescVersionSkinHitPoints = 6,
    kCharDescVersionHairHitPoints = 7,
    kCharDescVersionCurrent = 7
};

class CasSimDescription
{
public:
    static const size_t kMaxNameLength = 32;
    static const int kNumSkinColors = 5;
    static const int kINVALID_THUMBNAIL_INDEX = -1;
    static const signed short sCharDescDefaultUniqueIdentifier = 0xFEED;
    static const char s_SimPartsMapNames[Sim::kSIMPARTS_NUM_MAPS][4];
    static const unsigned char s_nudeTattooIndex[Sim::kNUM_TATTOO_LOCATIONS_TSC6][Character::kNumSimGenders];

public:
    virtual ~CasSimDescription() {}
    bool GetFlag(int i) const { return m_nCharacterDescriptionFlags[i]; }
    void SetFlag(int i, bool b) { m_nCharacterDescriptionFlags.setFlag(i, b); }
    virtual Character::eSpecies GetSpecies() const
    { return GetFlag(kCharacterFlagMale) ? Character::kSimMale : Character::kSimFemale; }
    virtual PersistentData::tSimType GetSimType() const { return PersistentData::kAdult; }
    virtual void DoStream(ReconBuffer* r, int, bool bStreamUID);
    virtual void DoStreamTSC5Pet(ReconBuffer* r, int, bool bStreamUID);
    virtual void Verify();
    virtual void Randomize(Character::eSpecies species, bool bPreserveName, bool bRandomizeClothing);
    virtual void ClearSim(bool bMale, bool bClearClothingItemsOnly, bool bClearCharDesc);
    virtual void CopyFrom(const CasSimDescription& srcSimDesc);
    virtual unsigned char GetClothingSetIndex(Character::eBodyPart part) const;
    virtual void SetClothingSetIndex(Character::eBodyPart part, unsigned char newIndex);
    virtual unsigned char GetTextureIndex(Character::eBodyPart part) const;
    virtual void SetTextureIndex(Character::eBodyPart part, unsigned char newIndex);
    virtual unsigned char& TextureIndex(Character::eBodyPart part);
    virtual unsigned char GetStyleIndex(Character::eBodyPart part) const;
    virtual void SetStyleIndex(Character::eBodyPart part, unsigned char newIndex);
    virtual unsigned char& StyleIndex(Character::eBodyPart part);
    virtual unsigned char GetModelCodeIndex(Character::eBodyPart part) const;
    virtual void SetModelCodeIndex(Character::eBodyPart part, unsigned char newIndex);
    virtual unsigned char& ModelCodeIndex(Character::eBodyPart part);
    virtual unsigned char GetTattooIndex(Sim::eTattooLocation l) const { return m_nTattooIndex[l]; }
    virtual unsigned char& TattooIndex(Sim::eTattooLocation l) { return m_nTattooIndex[l]; }
    virtual float GetLatticeMorphValue(Sim::eLatticeMorphRegion r) const { return m_fLatticeMorphValues[r]; }
    virtual float& LatticeMorphValue(Sim::eLatticeMorphRegion r) { return m_fLatticeMorphValues[r]; }
    virtual float GetMorphTargetValue(Sim::eMorphTargetRegion region) const;
    virtual void SetMorphTargetValue(Sim::eMorphTargetRegion region, float f);
    virtual float& MorphTargetValue(Sim::eMorphTargetRegion region);
    virtual float GetMorphTargetWeightScaleFactor() { return 1.0f; }
    virtual unsigned char GetPersonalityValue(PersonalityEnum e) const { return m_nPersonalityVal[e]; }
    virtual unsigned char& PersonalityValue(PersonalityEnum e) { return m_nPersonalityVal[e]; }
    virtual unsigned char* GetPersonalityArray() { return m_nPersonalityVal; }
    virtual unsigned char GetArchetype() const { return m_nArchetype; }
    virtual unsigned char& Archetype() { return m_nArchetype; }
    virtual unsigned char GetBodyType() const { return m_nBodyType; }
    virtual unsigned char& BodyType() { return m_nBodyType; }
    virtual unsigned char GetSkinColor() const { return m_nSkinColor; }
    virtual unsigned char& SkinColor() { return m_nSkinColor; }
    virtual char* GetTypeCode() const;
    virtual SimBodyPart* GetBodyPart(Character::eBodyPart bodyPart) const;
    virtual SimBodyPart* GetBodyPartByIndex(unsigned char i) const;
    virtual unsigned int GetSkinTextureID(Sim::eSimPartsMapLocation nQuadrantNumber, bool bInGame) const;
    virtual EString GetSkinTextureName(Sim::eSimPartsMapLocation nQuadrantNumber, bool bInGame) const;
    virtual EString GetTattooClothingSetName(Sim::eTattooLocation tattooLocation) const;
    virtual unsigned int GetTattooTextureID(Sim::eTattooLocation tattooLocation, bool bInGame) const;
    virtual unsigned int GetTattooTextureInfo(Sim::eSimPartsMapLocation loc,
                                              TextureBlendInfo* textureInfo,
                                              bool bInGame) const;
    virtual unsigned int GetClothingTextureInfo(Sim::eSimPartsMapLocation loc,
                                                TextureBlendInfo* textureInfo,
                                                bool bInGame) const;
    virtual EString GetCompositeTextureBaseName() const;
    virtual EString GetCompositeTextureName(const char* szBaseName, Sim::eSimPartsMapLocation quadrant) const;
    virtual unsigned int GetCompositeTextureID(const char* szBaseName, Sim::eSimPartsMapLocation quadrant) const;
    virtual unsigned int GetValidClothingSetIndexes(Character::eBodyPart bodyPart,
                                                    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l);
    virtual unsigned int GetValidTattooIndexes(Sim::eTattooLocation tattooTextureIndex,
                                               eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l);
    virtual void SwitchToFirstAvailableStyle(Character::eBodyPart bodyPart);
    virtual void AdjustToLegalStyle(Character::eBodyPart bodyPart);
    virtual void SetBodyTypeMorphValues();
    virtual void InitializeToDefaultCostume(bool bMale);
    virtual void RemoveClothesForTattoo();
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter& event,
                                            unsigned char& oldIndex,
                                            unsigned char& newIndex);
    virtual bool ChangeEventTypeHasMoreThanOneOption(CasEventChangeCharacter::CharacterPart nSimPart);
    virtual bool UseDyesForTextureVariation(Character::eBodyPart bodyPart);
    virtual bool ChangeToCostume(const char* szCostumeName);
    virtual BitFlags<unsigned int> ApplyDamage(short nNeighborID,
                                               const Weather::DamageEvent& damage,
                                               short nArmorMultiplier);
    virtual char* GetBodyPartName(Character::eBodyPart bodyPart) const;
    virtual unsigned int GetNumBodyParts() const { return Character::kSIM_NUM_BODY_PARTS_TSC6; }
    virtual unsigned char GetBodyPartIndex(Character::eBodyPart bodyPart) const;
    virtual void CreateWornClothingItemsInInventory(InventoryItems* pInventory,
                                                    short nNeighborID,
                                                    int nNumDegradations);
    virtual void SetAllClothingItemsFromInventory(short nNeighborID);
    virtual unsigned char GetClothingSetUIIndex(Character::eBodyPart bodyPart) const;
    const Sim::SimPartsTSC6* GetBodyData() const { return m_pBodyData; }
    const Sim::BodyPartTypeInfoTableTSC6* GetBodyPartTypeInfoTable() const { return m_pBodyPartTypeInfoTable; }
    CasSimDescription(bool bMale);
    CasSimDescription(const CasSimDescription& srcSimDesc);
    void Init();
    void InitQuickdataPointers();
    void InitBodyPartData();
    void CopyBodyPart(Character::eBodyPart bodyPart, const CasSimDescription& srcSimDesc);
    static signed short StreamReadUniqueIdentifier(ReconBuffer* r, int);
    void DoStreamTSC5(ReconBuffer* r);
    void AssertWithInfo(const char* error) const;
    unsigned char GetModelIndex(Character::eBodyPart part) const;
    void SetModelIndex(Character::eBodyPart part, unsigned char newIndex);
    unsigned char& ModelIndex(Character::eBodyPart part);
    unsigned char GetDegradationState(Character::eBodyPart part) const;
    void SetDegradationState(Character::eBodyPart part, unsigned char newState);
    unsigned char& DegradationState(Character::eBodyPart part);
    EString GetFullName() const;
    const char* GetBodyTypeName() const;
    const char* GetSkinColorName() const;
    const char* GetClothingSetName(Character::eBodyPart bodyPart) const;
    void FillInTextureBlendInfo(Character::eBodyPart bodyPart, bool bInGame, TextureBlendInfo* pTextureInfo) const;
    unsigned int GetModelID(Character::eBodyPart bodyPart) const;
    unsigned int GetTextureID(Character::eBodyPart bodyPart, bool bLowRes) const;
    unsigned int GetSkinTexturesDatasetID(bool bLowRes) const;
    unsigned char GetNumPossibleModelCodes(Character::eBodyPart bodyPart) const;
    unsigned char GetNumPossibleStyles(Character::eBodyPart bodyPart, unsigned char nModelCodeIndex) const;
    void ChoosePersonalityTraits();
    BitFlags<unsigned int> Degrade(Character::eBodyPart bodyPart);
    BitFlags<unsigned int> Repair(Character::eBodyPart bodyPart);
    BitFlags<unsigned int> DegradeSkin();
    BitFlags<unsigned int> RepairSkin();
    unsigned char GetAdjacentIndex(const CasEventChangeCharacter& event, bool bNext);
    bool WearClothingItem(unsigned char bodyPartIndex, short nNeighborID, short nClothingItemInstanceID);
    EString GetBodyPartInfo(Character::eBodyPart bodyPart) const;

    unsigned short m_firstName[kMaxNameLength];
    unsigned short m_lastName[kMaxNameLength];
    int m_nThumbnailIndex;

private:
    friend class SimModelTSC6;

    signed short m_nUniqueIdentifier;
    signed char m_nVersion;
    BitFlags<unsigned int> m_nCharacterDescriptionFlags;
    const Sim::SimPartsTSC6* m_pBodyData;
    const Sim::BodyPartTypeInfoTableTSC6* m_pBodyPartTypeInfoTable;
    SimBodyPart* m_pBodyPart[Character::kSIM_NUM_BODY_PARTS_TSC6];
    float m_fLatticeMorphValues[Sim::kNUM_LATTICE_MORPH_REGIONS];
    float m_fMorphTargetValues[Sim::kNUM_MORPH_TARGET_REGIONS_SIM];
    unsigned char m_nTattooIndex[Sim::kTATTOO_END];
    unsigned char m_nPersonalityVal[kNumPersonalityTraits];
    unsigned char m_nArchetype;
    unsigned char m_nBodyType;
    unsigned char m_nSkinColor;
    unsigned char m_nSkinDegradationState;
    signed short m_nCurrentSkinHitPoints;
    SimBodyPartHead m_bodyPartHead;
    SimBodyPartFacialFeature m_bodyPartFacialFeature;
    SimBodyPartHair m_bodyPartHair;
    SimBodyPartGlasses m_bodyPartGlasses;
    SimBodyPartTorso m_bodyPartTorso;
    SimBodyPartLowerBody m_bodyPartLowerBody;
    SimBodyPartShoes m_bodyPartShoes;
    SimBodyPartHat m_bodyPartHat;
    SimBodyPartNecklaceEarring m_bodyPartNecklaceEarring;
    SimBodyPartArmAccessory m_bodyPartArmAccessory;
    SimBodyPartBelt m_bodyPartBelt;
    SimBodyPartAddonUpperBody m_bodyPartAddonUpperBody;
    SimBodyPartAddonLowerBody m_bodyPartAddonLowerBody;
    SimBodyPartSleeves m_bodyPartSleeves;
    SimBodyPartUnused m_bodyPartUnused;

    static signed short sSimDescUniqueIdentifier;
};

#endif
