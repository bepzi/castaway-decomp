#ifndef TARGET_GAME_CAS_SIMBODYPART_H
#define TARGET_GAME_CAS_SIMBODYPART_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/bitflags.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "common/base/core/e_rect.h"
#include "common/base/core/e_vector.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "common/base/core/e_string.h"
#include "common/base/core/e_vec3.h"

class CasSimDescription;
class ClothingItem;
class ETexture;
class EVec3;
class ReconBuffer;
namespace Sim
{
    struct BodyPartGeometryTSC6
    {
        char* setName;
        VECTOR<unsigned int> models;
        VECTOR<char*> textureVariations;
        unsigned int flags;
        unsigned int hitPoints;
        VECTOR<unsigned char> armor;
    };
    struct BodyPartStyleInfoTSC6
    {
        char* styleCode;
        unsigned char numDegradationStates;
        unsigned char nextStyleIndexDegrade;
        unsigned char nextStyleIndexRepair;
    };
    struct BodyPartModelInfoTSC6
    {
        char* modelCode;
        VECTOR<BodyPartStyleInfoTSC6> styles;
    };
    struct BodyPartTypeInfoTSC6
    {
        char* name;
        char* modelDir;
        VECTOR<BodyPartModelInfoTSC6> models;
        unsigned int flags;
        VECTOR<unsigned char> defaultClothingSetIndex;
        VECTOR<unsigned char> nudeClothingSetIndex;
    };
    struct CostumesTSC6
    {
        char* name;
        VECTOR<char*> maleClothingSets;
        VECTOR<char*> femaleClothingSets;
        unsigned int flags;
    };
    struct LatticeMorphTSC6
    {
        int numKeyframes;
        int keyframeIndexStart;
        int keyframeIndexEnd;
        VECTOR<int> keyframeForBodyType;
        float morphRangeBegin;
        float morphRangeEnd;
        VECTOR<float> morphValueForBodyType;
    };
    struct BodyPartTypeInfoTableTSC6
    {
        VECTOR<BodyPartTypeInfoTSC6> bodyPartTypeInfo;
        VECTOR<char*> typeCode;
        char* reflectionMaskCode;
        char* lowResCode;
        char* iconCode;
        VECTOR<char*> bodyTypes;
        VECTOR<LatticeMorphTSC6> latticeMorph;
        VECTOR<float> morphTargetValues;
        float morphTargetValueNormal;
        VECTOR<char*> skinColors;
        VECTOR<char*> skinStyleCodes;
        short skinHitPoints;
        float skinDamageReductionClothingHitPointThreshold;
        unsigned char skinNumDegradationStates;
    };
    struct BodyPartSkinTSC6
    {
        char* setName;
        VECTOR<unsigned int> textures;
        unsigned int hitPoints;
    };
    struct BodyPartTextureTSC6
    {
        char* setName;
        unsigned int texture;
        unsigned int textureIcon;
        unsigned int flags;
    };
    struct SimPartsTSC6
    {
        VECTOR<BodyPartGeometryTSC6> bodyparts[Character::kSIM_NUM_BODY_PARTS_TSC6_DB];
        VECTOR<BodyPartTextureTSC6> tattoos[kNUM_TATTOO_LOCATIONS_TSC6];
        VECTOR<BodyPartSkinTSC6> skin;
    };
} // namespace Sim
namespace Sim
{
    struct ClothingSetIndexInfo;
}
class SimBodyPart;
class SimModelTSC6;
namespace Weather
{
    struct DamageEvent;
}

class SimBodyPart
{
public:
    static const unsigned char kMaxArmorValue = 255;

    SimBodyPart();
    virtual ~SimBodyPart();
    unsigned char GetClothingSetIndex() { return m_nClothingSetIndex; }
    unsigned char& ModelCodeIndex() { return m_nModelCodeIndex; }
    unsigned char& ModelIndex() { return m_nModelIndex; }
    unsigned char& StyleIndex() { return m_nStyleIndex; }
    unsigned char& TextureIndex() { return m_nTextureIndex; }
    unsigned char& DegradationState() { return m_nDegradationState; }
    BitFlags<unsigned int>& Flags() { return m_nFlags; }
    ClothingItem* GetClothingItem() { return m_pClothingItem; }
    void SetClothingItem(ClothingItem* pItem) { m_pClothingItem = pItem; }
    bool GetFlag(int n) { return m_nFlags[n]; }
    void SetFlag(int n, bool b) { m_nFlags.setFlag(n, b); }
    virtual void DoStream(ReconBuffer* r, int version);
    virtual void CopyFrom(const SimBodyPart* pBodyPart);
    virtual bool IsValid(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidClothingSetIndex(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidModelIndex(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidModelCodeIndex(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidStyleIndex(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidTextureIndex(bool bAutoFix, bool bThrowBombs);
    virtual bool IsValidDegradationState(bool bAutoFix, bool bThrowBombs);
    virtual void Validate();
    virtual void SetClothingSetIndex(unsigned char nClothingSetIndex);
    virtual Character::eBodyPart GetType() const = 0;
    virtual unsigned char GetBodyPartIndex() const = 0;
    virtual unsigned char GetBodyPartDBIndex() const = 0;
    virtual Sim::eTattooLocation GetTattooLocation() const = 0;
    virtual bool IsLayered() const { return false; }
    virtual bool UseStyleCodeInTextureName() const { return true; }
    virtual bool IsRequiredBodyPart() const { return false; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const = 0;
    virtual TRect<unsigned short> GetLayoutMapRect() const = 0;
    virtual Sim::eImageModelSetType GetImageModelSetType() const = 0;
    virtual EVec3 GetDefaultCameraPos() const { return EVec3(0.3f, -3.05f, 1.52f); }
    virtual EVec3 GetDefaultCameraTarget() const { return EVec3(-1.52f, 2.74f, 0.61f); }
    virtual unsigned int GetIconPoseAnimID() const { return 0; }
    virtual unsigned char GetNumPossibleClothingSets() const;
    virtual unsigned char GetNumPossibleModelCodes() const;
    virtual unsigned char GetNumPossibleStyles(unsigned char nModelCodeIndex) const;
    virtual unsigned char GetNumValidStyles(unsigned char nModelCodeIndex) const;
    virtual unsigned char GetNumPossibleModels() const;
    virtual unsigned char GetNumPossibleTextureVariations() const;
    virtual unsigned char GetNumPossibleDegradationStates() const;
    virtual bool IsGeneric() const;
    virtual const char* GetModelCode() const;
    virtual const char* GetStyleCode() const;
    virtual const char* GetClothingSetName() const;
    virtual const char* GetTextureVariationName() const;
    virtual EString GetModelName() const;
    virtual EString GetTextureName(bool bLowRes) const;
    virtual EString GetReflectionMaskName(bool bLowRes) const;
    virtual EString GetIconTextureName() const;
    virtual unsigned int GetModelID() const;
    virtual unsigned int GetTextureID(bool bLowRes) const;
    virtual unsigned int GetReflectionMaskID(bool bLowRes) const;
    virtual unsigned int GetIconTextureID() const;
    virtual unsigned char GetDefaultClothingSetIndex(bool bMale) const;
    virtual void SetToDefault(bool bMale);
    virtual unsigned char GetNudeClothingSetIndex(bool bMale) const;
    virtual void SetToNude(bool bMale);
    virtual void SetToRandom(int nChanceForBodyPart);
    virtual unsigned char CalculateModelCodeIndexFromStyleIndex(unsigned char) const;
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char, unsigned char) const;
    virtual unsigned char CalculateModelCodeIndexFromModelIndex(unsigned char) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char) const;
    virtual void SwitchToFirstAvailableDegradationStage();
    virtual void SwitchToFirstAvailableStyle();
    virtual void AdjustToLegalStyle();
    virtual void UpdateRelatedData() {}
    virtual unsigned char GetArmorValue(Weather::eDamageType armorType);
    virtual unsigned int GetHitPointsPerDegradationState();
    virtual bool GetIsDamaged();
    virtual void SetIsDamaged(bool b);
    virtual int GetCurrentHitPoints();
    virtual void SetCurrentHitPoints(int n);
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier);
    virtual BitFlags<unsigned int> Degrade();
    virtual BitFlags<unsigned int> Repair();
    virtual ETexture* CreateIcon(SimModelTSC6* pSimModel,
                                 EVec3* pCameraPos,
                                 EVec3* pCameraTarget,
                                 float fCameraFOV,
                                 unsigned int nBackgroundImageID,
                                 unsigned int,
                                 int nIconWidth,
                                 int nIconHeight,
                                 int nIconDepth,
                                 bool bUseShadowMap);
    virtual void GetRequiredDyesForTextureVariation(unsigned char nTextureIndex, short* nDyesRequired);
    virtual unsigned int GetValidClothingSetIndexes(eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l);
    virtual unsigned char GetClothingSetUIIndex() const;
    virtual unsigned char GetDegradationModelCodeIndex() const { return m_nModelCodeIndex; }
    void Init(CasSimDescription* pSimDesc);
    void Init(bool bMale);
    void CopyFromClothingItem(ClothingItem* pClothingItem);
    static SimBodyPart* CreateInstance(Character::eBodyPart eType, bool bMale);
    bool GetCharacterFlag(int i) const;
    void SetCharacterFlag(int i, bool b);
    const char* GetCharacterType() const;
    void AssertWithInfo(const char* szErr);
    const Sim::BodyPartGeometryTSC6* GetClothingSetData() const;
    const Sim::BodyPartTypeInfoTSC6* GetBodyPartTypeInfo() const;
    void CalculateNameBase(char* szBuffer) const;
    void CalculateNameStyle(char* szBuffer) const;
    void CalculateNameTextureVariation(char* szBuffer) const;
    void CalculateNameDegradationState(char* szBuffer) const;
    void CalculateNameLowRes(char* szBuffer) const;

protected:
    CasSimDescription* m_pSimDesc;
    BitFlags<unsigned int> m_nFlags;
    const VECTOR<Sim::BodyPartGeometryTSC6>* m_pBodyPartData;
    const Sim::BodyPartTypeInfoTSC6* m_pBodyPartTypeInfo;
    const Sim::BodyPartGeometryTSC6* m_pClothingSetData;
    ClothingItem* m_pClothingItem;
    unsigned char m_nClothingSetIndex;
    unsigned char m_nModelCodeIndex;
    unsigned char m_nModelIndex;
    unsigned char m_nStyleIndex;
    unsigned char m_nTextureIndex;
    unsigned char m_nDegradationState;
    BitFlags<unsigned short> m_nCharacterFlags;
};

class SimBodyPartHead : public SimBodyPart
{
public:
    SimBodyPartHead() {}
    virtual ~SimBodyPartHead() {}
    virtual void Validate();
    virtual bool IsLayered() const { return true; }
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HEAD_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_HEAD_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_HEAD_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_FACE; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_UL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const { return TRect<unsigned short>(0, 0, 64, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_HEAD; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateModelCodeIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual bool GetIsDamaged() { return false; }
    virtual int GetCurrentHitPoints() { return 0; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartFacialFeature : public SimBodyPart
{
public:
    SimBodyPartFacialFeature()
    {
        m_nCurrentHitPoints = 0;
        m_bIsDamaged = false;
    }
    virtual ~SimBodyPartFacialFeature() {}
    virtual void DoStream(ReconBuffer* r, int version);
    virtual void CopyFrom(const SimBodyPart* pBodyPart);
    virtual Character::eBodyPart GetType() const { return Character::kSIM_FACIALFEATURE_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_FACIALFEATURE_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_FACIALFEATURE_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 64, Sim::kLayoutMapSize, 96); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_FACIALFEATURE; }
    virtual EString GetTextureName(bool bLowRes) const;
    virtual unsigned int GetReflectionMaskID(bool) const { return 0; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual void SwitchToFirstAvailableDegradationStage();
    virtual unsigned char GetArmorValue(Weather::eDamageType armorType);
    virtual bool GetIsDamaged() { return m_bIsDamaged; }
    virtual void SetIsDamaged(bool isDamaged) { m_bIsDamaged = isDamaged; }
    virtual int GetCurrentHitPoints() { return m_nCurrentHitPoints; }
    virtual void SetCurrentHitPoints(int currentHitPoints) { m_nCurrentHitPoints = currentHitPoints; }
    virtual unsigned int GetValidClothingSetIndexes(eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l);
    virtual unsigned char GetClothingSetUIIndex() const;

private:
    int m_nCurrentHitPoints;
    bool m_bIsDamaged;
};

class SimBodyPartHair : public SimBodyPart
{
public:
    static const int kHairBottomModelCodeIndex = 1;

    SimBodyPartHair()
    {
        m_nCurrentHitPoints = 0;
        m_bIsDamaged = false;
    }
    virtual ~SimBodyPartHair() {}
    virtual void DoStream(ReconBuffer* r, int version);
    virtual void CopyFrom(const SimBodyPart* pBodyPart);
    virtual void Validate();
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HAIR_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_HAIR_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_HAIR_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 0, Sim::kLayoutMapSize, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_HAIR; }
    virtual const char* GetModelCode() const;
    virtual EString GetTextureName(bool bLowRes) const;
    virtual EString GetReflectionMaskName(bool bLowRes) const;
    virtual EString GetIconTextureName() const;
    virtual unsigned int GetModelID() const;
    virtual unsigned int GetReflectionMaskID(bool) const { return 0; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateModelCodeIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual void SwitchToFirstAvailableDegradationStage();
    virtual void UpdateRelatedData();
    virtual unsigned char GetArmorValue(Weather::eDamageType armorType);
    virtual bool GetIsDamaged() { return m_bIsDamaged; }
    virtual void SetIsDamaged(bool isDamaged) { m_bIsDamaged = isDamaged; }
    virtual int GetCurrentHitPoints() { return m_nCurrentHitPoints; }
    virtual void SetCurrentHitPoints(int currentHitPoints) { m_nCurrentHitPoints = currentHitPoints; }
    virtual unsigned int GetValidClothingSetIndexes(eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l);
    virtual unsigned char GetClothingSetUIIndex() const;
    virtual unsigned char GetDegradationModelCodeIndex() const { return 0; }
    char* GetModelCodeForTexture() const;

private:
    int m_nCurrentHitPoints;
    bool m_bIsDamaged;
};

class SimBodyPartGlasses : public SimBodyPart
{
public:
    SimBodyPartGlasses() {}
    virtual ~SimBodyPartGlasses() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_GLASSES_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_GLASSES_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_GLASSES_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const { return TRect<unsigned short>(0, 32, 32, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_GLASSES; }
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartTorso : public SimBodyPart
{
public:
    SimBodyPartTorso() {}
    virtual ~SimBodyPartTorso() {}
    virtual void Validate();
    virtual Character::eBodyPart GetType() const { return Character::kSIM_TORSO_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_TORSO_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_TORSO_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_TORSO; }
    virtual bool IsLayered() const { return true; }
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_UR; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(0, 0, Sim::kLayoutMapSize, Sim::kLayoutMapSize); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_TORSO; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual void UpdateRelatedData();
    virtual BitFlags<unsigned int> Degrade();
    virtual BitFlags<unsigned int> Repair();
};

class SimBodyPartLowerBody : public SimBodyPart
{
public:
    SimBodyPartLowerBody() {}
    virtual ~SimBodyPartLowerBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_LOWERBODY_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_LOWERBODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_LOWERBODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_LOWER_BODY; }
    virtual bool IsLayered() const { return true; }
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LR; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(0, 0, Sim::kLayoutMapSize, Sim::kLayoutMapSize); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_LOWERBODY; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
};

class SimBodyPartShoes : public SimBodyPart
{
public:
    SimBodyPartShoes() {}
    virtual ~SimBodyPartShoes() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_SHOES_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_SHOES_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_SHOES_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual bool IsLayered() const { return true; }
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_UL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 0, Sim::kLayoutMapSize, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_SHOES; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
};

class SimBodyPartHat : public SimBodyPart
{
public:
    SimBodyPartHat() {}
    virtual ~SimBodyPartHat() {}
    virtual void Validate();
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HAT_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_HAT_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_HAT_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual bool UseStyleCodeInTextureName() const { return false; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(0, 64, 64, Sim::kLayoutMapSize); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_HAT; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual void UpdateRelatedData();
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartNecklaceEarring : public SimBodyPart
{
public:
    SimBodyPartNecklaceEarring() {}
    virtual ~SimBodyPartNecklaceEarring() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_NECKLACE_EARRING_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_NECKLACE_EARRING_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_NECKLACE_EARRING_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const { return TRect<unsigned short>(32, 32, 64, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_NECKLACE_EARRING; }
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartArmAccessory : public SimBodyPart
{
public:
    SimBodyPartArmAccessory() {}
    virtual ~SimBodyPartArmAccessory() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ARM_ACCESSORY_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_ARM_ACCESSORY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_ARM_ACCESSORY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_ARM; }
    virtual bool UseStyleCodeInTextureName() const { return false; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const { return TRect<unsigned short>(0, 0, 32, 32); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_ARM_ACCESSORY; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartBelt : public SimBodyPart
{
public:
    SimBodyPartBelt() {}
    virtual ~SimBodyPartBelt() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_BELT_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_BELT_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_BELT_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const { return TRect<unsigned short>(32, 0, 64, 32); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_BELT; }
    virtual unsigned int GetModelID() const;
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartAddonUpperBody : public SimBodyPart
{
public:
    SimBodyPartAddonUpperBody() {}
    virtual ~SimBodyPartAddonUpperBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ADDON_UPPER_BODY_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_ADDON_UPPER_BODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_ADDON_UPPER_BODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 96, Sim::kLayoutMapSize, Sim::kLayoutMapSize); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_ADDON_UPPER_BODY; }
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartAddonLowerBody : public SimBodyPart
{
public:
    SimBodyPartAddonLowerBody() {}
    virtual ~SimBodyPartAddonLowerBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ADDON_LOWER_BODY_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_ADDON_LOWER_BODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_ADDON_LOWER_BODY_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_LL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 64, Sim::kLayoutMapSize, 96); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_ADDON_LOWER_BODY; }
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
};

class SimBodyPartSleeves : public SimBodyPart
{
public:
    static const int kDefaultModelIndexOffset = 2;

    SimBodyPartSleeves() { m_nModelIndexOffset = kDefaultModelIndexOffset; }
    virtual ~SimBodyPartSleeves() {}
    virtual void Validate();
    virtual Character::eBodyPart GetType() const { return Character::kSIM_SLEEVES_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_SLEEVES_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const
    { return Character::kSIM_TORSO_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_ARM; }
    virtual bool IsLayered() const { return true; }
    virtual bool IsRequiredBodyPart() const { return true; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_UL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(0, 64, Sim::kLayoutMapSize, Sim::kLayoutMapSize); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_TORSO; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                             unsigned char nStyleIndex) const;
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const;
    virtual void SwitchToFirstAvailableDegradationStage();
    virtual bool GetIsDamaged() { return false; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
    virtual BitFlags<unsigned int> Degrade() { return BitFlags<unsigned int>(0); }
    virtual BitFlags<unsigned int> Repair() { return BitFlags<unsigned int>(0); }
    void CalculateModelOffset();
    void SwitchToMatchTorsoSettings();

private:
    unsigned char m_nModelIndexOffset;
};

class SimBodyPartUnused : public SimBodyPart
{
public:
    SimBodyPartUnused() {}
    virtual ~SimBodyPartUnused() {}
    virtual bool IsValid(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidClothingSetIndex(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidModelIndex(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidModelCodeIndex(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidStyleIndex(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidTextureIndex(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual bool IsValidDegradationState(bool bAutoFix, bool bThrowBombs) { return true; }
    virtual void Validate() {}
    virtual void SetClothingSetIndex(unsigned char) {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_UNUSED_BODY_PART_TSC6; }
    virtual unsigned char GetBodyPartIndex() const
    { return Character::kSIM_UNUSED_BODY_PART_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN; }
    virtual unsigned char GetBodyPartDBIndex() const { return Character::kINVALID_BODY_PART; }
    virtual Sim::eTattooLocation GetTattooLocation() const { return Sim::kTATTOO_INVALID_LOCATION; }
    virtual Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return Sim::kSIMPARTS_MAP_UL; }
    virtual TRect<unsigned short> GetLayoutMapRect() const
    { return TRect<unsigned short>(64, 0, Sim::kLayoutMapSize, 64); }
    virtual Sim::eImageModelSetType GetImageModelSetType() const { return Sim::kIMAGE_MODEL_SET_TYPE_SHOES; }
    virtual unsigned char GetNumPossibleClothingSets() const { return 0; }
    virtual unsigned char GetNumPossibleModelCodes() const { return 0; }
    virtual unsigned char GetNumPossibleStyles(unsigned char) const { return 0; }
    virtual unsigned char GetNumPossibleModels() const { return 0; }
    virtual unsigned char GetNumPossibleTextureVariations() const { return 0; }
    virtual unsigned char GetNumPossibleDegradationStates() const { return 0; }
    virtual bool IsGeneric() const { return false; }
    virtual const char* GetModelCode() const { return ""; }
    virtual const char* GetStyleCode() const { return ""; }
    virtual const char* GetClothingSetName() const { return ""; }
    virtual const char* GetTextureVariationName() const { return ""; }
    virtual EString GetModelName() const { return EString(""); }
    virtual EString GetTextureName(bool) const { return EString(""); }
    virtual EString GetReflectionMaskName(bool) const { return EString(""); }
    virtual EString GetIconTextureName() const { return EString(""); }
    virtual unsigned int GetModelID() const { return 0; }
    virtual unsigned int GetTextureID(bool) const { return 0; }
    virtual unsigned int GetReflectionMaskID(bool) const { return 0; }
    virtual unsigned int GetIconTextureID() const { return 0; }
    virtual unsigned char GetDefaultClothingSetIndex(bool) const { return 0; }
    virtual void SetToDefault(bool) {}
    virtual unsigned char GetNudeClothingSetIndex(bool) const { return 0; }
    virtual void SetToNude(bool) {}
    virtual void SetToRandom(int) {}
    virtual unsigned char CalculateModelCodeIndexFromStyleIndex(unsigned char) const { return 0; }
    virtual unsigned char CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char, unsigned char) const
    { return 0; }
    virtual unsigned char CalculateModelCodeIndexFromModelIndex(unsigned char) const { return 0; }
    virtual unsigned char CalculateStyleIndexFromModelIndex(unsigned char) const { return 0; }
    virtual void SwitchToFirstAvailableDegradationStage() {}
    virtual void SwitchToFirstAvailableStyle() {}
    virtual void AdjustToLegalStyle() {}
    virtual void UpdateRelatedData() {}
    virtual unsigned char GetArmorValue(Weather::eDamageType armorType) { return kMaxArmorValue; }
    virtual unsigned int GetHitPointsPerDegradationState() { return 1000; }
    virtual bool GetIsDamaged() { return false; }
    virtual int GetCurrentHitPoints() { return 0; }
    virtual BitFlags<unsigned int> ApplyDamage(const Weather::DamageEvent&, short) { return BitFlags<unsigned int>(0); }
    virtual BitFlags<unsigned int> Degrade() { return BitFlags<unsigned int>(0); }
    virtual BitFlags<unsigned int> Repair() { return BitFlags<unsigned int>(0); }
    virtual unsigned char GetClothingSetUIIndex() const { return 0; }
};

#endif
