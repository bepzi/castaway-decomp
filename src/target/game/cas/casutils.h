#ifndef TARGET_GAME_CAS_CASUTILS_H
#define TARGET_GAME_CAS_CASUTILS_H

#include "common/base/core/e_string.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/ui/targets/cas_archetype_target_enums.h"

class ClothingItem;
class InventoryItems;
namespace Sim
{
    struct BodyPartGeometryTSC6;
}
namespace Sim
{
    struct BodyPartTypeInfoTableTSC6;
}
namespace Sim
{
    struct CostumesTSC6;
}
namespace Sim
{
    struct SimPartsTSC6;
}

class CasUtils
{
public:
    static const Sim::BodyPartTypeInfoTableTSC6* GetBodyPartTypeInfoTable();
    static const Sim::SimPartsTSC6* GetBodyData(bool bMale);
    static const Sim::BodyPartGeometryTSC6* GetClothingSetData(bool bMale,
                                                               Character::eBodyPart bodyPart,
                                                               unsigned char nClothingSetIndex);
    static const Sim::CostumesTSC6* GetCostumeData(const char* szCostumeName);
    static unsigned char GetBodyPartIndex(Character::eBodyPart bodyPart);
    static unsigned char GetBodyPartDBIndex(Character::eBodyPart bodyPart);
    static Character::eBodyPart GetS2CEquivalentBodyPart(Character::eBodyPart bodyPart);
    static const char* GetBodyPartName(Character::eBodyPart bodyPart);
    static Character::eBodyPart GetBodyPartByName(const char* szBodyPartName);
    static unsigned char GetNumSkinColors();
    static unsigned char GetNumClothingSets(bool bMale, Character::eBodyPart bodyPart);
    static unsigned char GetClothingSetIndexByName(bool bMale,
                                                   Character::eBodyPart bodyPart,
                                                   const char* szClothingSetName);
    static unsigned char GetNumTattooTextures(bool bMale, Sim::eTattooLocation tattooLocation);
    static const char* GetTattooTextureName(bool bMale, Sim::eTattooLocation tattooLocation, unsigned char nIndex);
    static EString GetTattooIconTextureName(bool bMale, Sim::eTattooLocation tattooLocation, unsigned char nIndex);
    static unsigned int GetNoneIconTextureID();
    static bool IsHair(Character::eBodyPart bodyPart);
    static bool HasBodyTattoo(Character::eBodyPart bodyPart);
    static bool IsAccessory(Character::eBodyPart bodyPart);
    static bool UseArchetype();
    static signed short GetCASNeighborID();
    static InventoryItems* GetCASInventory();
    static unsigned char CalculateClothingSetIndexInfoFlags(Character::eBodyPart bodyPart,
                                                            bool bMale,
                                                            unsigned char nIndex,
                                                            ClothingItem* pItem);
    static EString GetArchetypeCostumeName(Sim::eArchetype archetype);
    static unsigned int GetGameStateTextureID(unsigned int id, bool bInGame);
    static unsigned int GetGameStateTextureID(const char* szBaseName, bool bInGame);
};

#endif
