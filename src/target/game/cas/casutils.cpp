#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/base/core/e_vector.h"

#include "target/game/cas/casutils.h"
#include "target/game/gamedata.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/global.h"
#include "common/base/core/e_checksum.h"
#include "common/engine/manager/e_resourceman.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/qdata/createsimdata.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/quickdatas.h"
#include "target/game/cas/casmediator.h"

const Sim::BodyPartTypeInfoTableTSC6* CasUtils::GetBodyPartTypeInfoTable()
{
    ERQuickdata* pCASQuickdata = _globals.m_pCASQuickdata;
    if (pCASQuickdata == NULL)
    {
        pCASQuickdata = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);
    }

    const ERQTable<Sim::BodyPartTypeInfoTableTSC6>* pBodyPartTypeInfoTable;
    pCASQuickdata->GetTable("Sim::BodyPartTypeInfoTableTSC6", &pBodyPartTypeInfoTable);
    if (pBodyPartTypeInfoTable == NULL || pBodyPartTypeInfoTable->uNumRows == 0)
    {
        return NULL;
    }

    return pBodyPartTypeInfoTable->pData;
}

const Sim::SimPartsTSC6* CasUtils::GetBodyData(bool bMale)
{
    ERQuickdata* pCASQuickdata = _globals.m_pCASQuickdata;
    if (pCASQuickdata == NULL)
    {
        pCASQuickdata = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);
    }

    const ERQTable<Sim::SimPartsTSC6>* pSimPartsTableTemp;
    pCASQuickdata->GetTable("Sim::SimPartsTSC6", &pSimPartsTableTemp);

    const Sim::SimPartsTSC6* pBodyData = NULL;
    pCASQuickdata->GetRow(pSimPartsTableTemp, bMale ? "male" : "female", &pBodyData);
    return pBodyData;
}

const Sim::BodyPartGeometryTSC6* CasUtils::GetClothingSetData(bool bMale,
                                                              Character::eBodyPart bodyPart,
                                                              unsigned char nClothingSetIndex)
{
    unsigned char bodyPartIndex = GetBodyPartDBIndex(bodyPart);
    if (bodyPartIndex == Character::kINVALID_BODY_PART)
    {
        return NULL;
    }

    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (pBodyData == NULL)
    {
        return NULL;
    }

    if (pBodyData->bodyparts[bodyPartIndex].size() <= nClothingSetIndex)
    {
        return NULL;
    }

    return &pBodyData->bodyparts[bodyPartIndex][nClothingSetIndex];
}

const Sim::CostumesTSC6* CasUtils::GetCostumeData(const char* szCostumeName)
{
    ERQuickdata* pCASQuickdata = _globals.m_pCASQuickdata;
    if (pCASQuickdata == NULL)
    {
        pCASQuickdata = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);
    }

    const ERQTable<Sim::CostumesTSC6>* pCostumesTable;
    pCASQuickdata->GetTable("Sim::CostumesTSC6", &pCostumesTable);

    const Sim::CostumesTSC6* pCostumeData = NULL;
    pCASQuickdata->GetRow(pCostumesTable, szCostumeName, &pCostumeData);
    return pCostumeData;
}

unsigned char CasUtils::GetBodyPartIndex(Character::eBodyPart bodyPart)
{
    if (bodyPart >= Character::kSIM_HEAD_TSC6 && bodyPart <= Character::kSIM_UNUSED_BODY_PART_TSC6)
    {
        return bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN;
    }

    if (bodyPart >= Character::kSIM_GLASSES_S2C && bodyPart <= Character::kSIM_VEST_SCARF_S2C)
    {
        Character::eBodyPart equivalentBodyPart = GetS2CEquivalentBodyPart(bodyPart);
        return equivalentBodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN;
    }

    return Character::kSIM_UNUSED_BODY_PART_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN;
}

unsigned char CasUtils::GetBodyPartDBIndex(Character::eBodyPart bodyPart)
{
    if (bodyPart >= Character::kSIM_HEAD_TSC6 && bodyPart <= Character::kSIM_ADDON_LOWER_BODY_TSC6)
    {
        return bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB;
    }

    if (bodyPart >= Character::kSIM_GLASSES_S2C && bodyPart <= Character::kSIM_VEST_SCARF_S2C)
    {
        Character::eBodyPart equivalentBodyPart = GetS2CEquivalentBodyPart(bodyPart);
        if (equivalentBodyPart >= Character::kSIM_HEAD_TSC6 &&
            equivalentBodyPart <= Character::kSIM_ADDON_LOWER_BODY_TSC6)
        {
            return equivalentBodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB;
        }

        bodyPart = equivalentBodyPart;
    }

    if (bodyPart == Character::kSIM_SLEEVES_TSC6)
    {
        return Character::kSIM_TORSO_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB;
    }

    return Character::kINVALID_BODY_PART;
}

Character::eBodyPart CasUtils::GetS2CEquivalentBodyPart(Character::eBodyPart bodyPart)
{
    switch (bodyPart)
    {
        case Character::kSIM_GLASSES_S2C:
            return Character::kSIM_GLASSES_TSC6;
        case Character::kSIM_HEAD_S2C:
            return Character::kSIM_HEAD_TSC6;
        case Character::kSIM_HAIR_TOP_S2C:
            return Character::kSIM_HAIR_TSC6;
        case Character::kSIM_HAIR_BOTTOM_S2C:
            return Character::kSIM_HAIR_TSC6;
        case Character::kSIM_HAIR_ACCESSORY1_S2C:
            return Character::kSIM_HAIR_TSC6;
        case Character::kSIM_HAIR_ACCESSORY2_S2C:
            return Character::kSIM_HAIR_TSC6;
        case Character::kSIM_HAIR_ACCESSORY3_S2C:
            return Character::kSIM_HAIR_TSC6;
        case Character::kSIM_INNER_LAYER_TORSO_TORSO_S2C:
            return Character::kSIM_TORSO_TSC6;
        case Character::kSIM_INNER_LAYER_TORSO_SLEEVE_S2C:
            return Character::kSIM_SLEEVES_TSC6;
        case Character::kSIM_MID_LAYER_TORSO_TORSO_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_MID_LAYER_TORSO_COLLAR_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_MID_LAYER_TORSO_SLEEVE_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_OUTER_LAYER_TORSO_TORSO_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_OUTER_LAYER_TORSO_COLLAR_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_OUTER_LAYER_TORSO_SLEEVE_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_LOWERBODY_S2C:
            return Character::kSIM_LOWERBODY_TSC6;
        case Character::kSIM_SHOES_SHOE_S2C:
            return Character::kSIM_SHOES_TSC6;
        case Character::kSIM_SHOES_BOOTTOP_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_FACIALFEATURE_S2C:
            return Character::kSIM_FACIALFEATURE_TSC6;
        case Character::kSIM_HAT_S2C:
            return Character::kSIM_HAT_TSC6;
        case Character::kSIM_NECKLACE_EARRING_S2C:
            return Character::kSIM_NECKLACE_EARRING_TSC6;
        case Character::kSIM_ARM_ACCESSORY_S2C:
            return Character::kSIM_ARM_ACCESSORY_TSC6;
        case Character::kSIM_BELT_BELT_S2C:
            return Character::kSIM_BELT_TSC6;
        case Character::kSIM_BELT_MUSICPLAYER_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_BELT_EARBUDS_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
        case Character::kSIM_VEST_SCARF_S2C:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
    }

    return Character::kSIM_UNUSED_BODY_PART_TSC6;
}

const char* CasUtils::GetBodyPartName(Character::eBodyPart bodyPart)
{
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = GetBodyPartTypeInfoTable();
    if (!pBodyPartTypeInfoTable)
    {
        return "";
    }

    return pBodyPartTypeInfoTable->bodyPartTypeInfo[GetBodyPartIndex(bodyPart)].name;
}

Character::eBodyPart CasUtils::GetBodyPartByName(const char* szBodyPartName)
{
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = GetBodyPartTypeInfoTable();
    if (pBodyPartTypeInfoTable)
    {
        for (int i = 0; i < pBodyPartTypeInfoTable->bodyPartTypeInfo.size(); i++)
        {
            const Sim::BodyPartTypeInfoTSC6* pBodyPartTypeInfo = &pBodyPartTypeInfoTable->bodyPartTypeInfo[i];
            if (strnicmp(szBodyPartName, pBodyPartTypeInfo->name, 64) == 0)
            {
                return (Character::eBodyPart)(i + Character::kSIM_BODY_PARTS_TSC6_BEGIN);
            }
        }
    }

    return Character::kSIM_UNUSED_BODY_PART_TSC6;
}

unsigned char CasUtils::GetNumSkinColors()
{
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = GetBodyPartTypeInfoTable();
    if (pBodyPartTypeInfoTable)
    {
        return pBodyPartTypeInfoTable->skinColors.size();
    }

    return 0;
}

unsigned char CasUtils::GetNumClothingSets(bool bMale, Character::eBodyPart bodyPart)
{
    unsigned char bodyPartIndex = GetBodyPartDBIndex(bodyPart);
    if (bodyPartIndex == Character::kINVALID_BODY_PART)
    {
        return 0;
    }

    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (pBodyData == NULL)
    {
        return 0;
    }

    return pBodyData->bodyparts[bodyPartIndex].size();
}

unsigned char CasUtils::GetClothingSetIndexByName(bool bMale,
                                                  Character::eBodyPart bodyPart,
                                                  const char* szClothingSetName)
{
    unsigned char bodyPartIndex = GetBodyPartDBIndex(bodyPart);
    if (bodyPartIndex == Character::kINVALID_BODY_PART)
    {
        return 0;
    }

    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (pBodyData == NULL)
    {
        return 0;
    }

    for (int i = 0; i < pBodyData->bodyparts[bodyPartIndex].size(); i++)
    {
        if (strnicmp(pBodyData->bodyparts[bodyPartIndex][i].setName, szClothingSetName, 128) == 0)
        {
            return i;
        }
    }

    return 0;
}

unsigned char CasUtils::GetNumTattooTextures(bool bMale, Sim::eTattooLocation tattooLocation)
{
    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (!pBodyData)
    {
        return 0;
    }

    return pBodyData->tattoos[(unsigned char)tattooLocation].size();
}

const char* CasUtils::GetTattooTextureName(bool bMale, Sim::eTattooLocation tattooLocation, unsigned char nIndex)
{
    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (nIndex >= (unsigned char)pBodyData->tattoos[(unsigned char)tattooLocation].size())
    {
        return NULL;
    }

    return pBodyData->tattoos[(unsigned char)tattooLocation][nIndex].setName;
}

static const int kTattooTypeInfoIndex = 15;

EString CasUtils::GetTattooIconTextureName(bool bMale, Sim::eTattooLocation tattooLocation, unsigned char nIndex)
{
    EString strTattooIconName;
    const Sim::SimPartsTSC6* pBodyData = GetBodyData(bMale);
    if (nIndex >= (unsigned char)pBodyData->tattoos[(unsigned char)tattooLocation].size())
    {
        return strTattooIconName;
    }

    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = GetBodyPartTypeInfoTable();
    if (pBodyPartTypeInfoTable == NULL)
    {
        return strTattooIconName;
    }

    strTattooIconName.Format("%s_tt_%s_%s_1%s",
                             bMale ? pBodyPartTypeInfoTable->typeCode[Character::kSimMale] :
                                     pBodyPartTypeInfoTable->typeCode[Character::kSimFemale],
                             pBodyData->tattoos[(unsigned char)tattooLocation][nIndex].setName,
                             pBodyPartTypeInfoTable->bodyPartTypeInfo[kTattooTypeInfoIndex]
                                 .models[0]
                                 .styles[(unsigned char)tattooLocation]
                                 .styleCode,
                             "_ICON");

    return strTattooIconName;
}

unsigned int CasUtils::GetNoneIconTextureID()
{
    char szName[128];
    Snprintf(szName, sizeof(szName), "%s%s", "none", "_ICON");
    return EResourceManager::CalcId(szName, true);
}

bool CasUtils::IsHair(Character::eBodyPart bodyPart) { return bodyPart == Character::kSIM_HAIR_TSC6; }

bool CasUtils::HasBodyTattoo(Character::eBodyPart bodyPart)
{
    switch (bodyPart)
    {
        case Character::kSIM_TORSO_TSC6:
        case Character::kSIM_LOWERBODY_TSC6:
        case Character::kSIM_SLEEVES_TSC6:
            return true;
    }

    return false;
}

bool CasUtils::IsAccessory(Character::eBodyPart bodyPart)
{
    switch (bodyPart)
    {
        case Character::kSIM_GLASSES_TSC6:
        case Character::kSIM_HAT_TSC6:
        case Character::kSIM_NECKLACE_EARRING_TSC6:
        case Character::kSIM_ARM_ACCESSORY_TSC6:
        case Character::kSIM_BELT_TSC6:
            return true;
    }

    return false;
}

bool CasUtils::UseArchetype()
{
    bool bUsingArchetype = false;
    if (_gd.m_pCAFTarget || _gd.m_pCharacterTarget)
    {
        const int nCASMode = UIDB::UIDBGetInt("CAS_mode");
        switch (nCASMode)
        {
            case CasMediator::kCasModeNewGame:
            case CasMediator::kCasModeCreateAFamily:
            case CasMediator::kCasModeCAFNewSim:
            case CasMediator::kCasModeCAFEditSim:
            case CasMediator::kCasModeCAFEditFashion:
                bUsingArchetype = true;
                break;
        }
    }

    return bUsingArchetype;
}

signed short CasUtils::GetCASNeighborID()
{
    int nNeighborID = 0;
    if (_gd.m_pCAFTarget || _gd.m_pCharacterTarget)
    {
        nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
    }

    return nNeighborID;
}

InventoryItems* CasUtils::GetCASInventory()
{
    InventoryItems* pInventory;
    bool bUsingArchetype = UseArchetype();
    if (bUsingArchetype)
    {
        pInventory = InventoryItems::GetInitialFamilyInventory();
    }
    else
    {
        signed short nNeighborID = GetCASNeighborID();
        if (nNeighborID <= 0)
        {
            pInventory = InventoryItems::GetInitialFamilyInventory();
        }
        else
        {
            pInventory = InventoryItems::GetInventoryByNeighborID(nNeighborID);
            if (pInventory == NULL)
            {
                pInventory = InventoryItems::GetInitialFamilyInventory();
            }
        }
    }

    return pInventory;
}

unsigned char CasUtils::CalculateClothingSetIndexInfoFlags(Character::eBodyPart bodyPart,
                                                           bool bMale,
                                                           unsigned char nIndex,
                                                           ClothingItem* pItem)
{
    unsigned char nFlags = 0;
    switch (bodyPart)
    {
        case Character::kSIM_HEAD_TSC6:
        case Character::kSIM_FACIALFEATURE_TSC6:
        case Character::kSIM_HAIR_TSC6:
            nFlags |= Sim::ClothingSetIndexInfo::kFlagUndeletable;
            break;

        case Character::kSIM_GLASSES_TSC6:
        case Character::kSIM_TORSO_TSC6:
        case Character::kSIM_LOWERBODY_TSC6:
        case Character::kSIM_SHOES_TSC6:
        case Character::kSIM_HAT_TSC6:
        case Character::kSIM_NECKLACE_EARRING_TSC6:
        case Character::kSIM_ARM_ACCESSORY_TSC6:
        case Character::kSIM_BELT_TSC6:
        case Character::kSIM_ADDON_UPPER_BODY_TSC6:
        case Character::kSIM_ADDON_LOWER_BODY_TSC6:
        case Character::kSIM_SLEEVES_TSC6:
        {
            if (!pItem)
            {
                break;
            }

            const Sim::BodyPartGeometryTSC6* pClothingSetData = GetClothingSetData(bMale, bodyPart, nIndex);
            if (pClothingSetData && (pClothingSetData->flags & Sim::kBodyPartFlagUnknown15))
            {
                nFlags |= Sim::ClothingSetIndexInfo::kFlagUndeletable;
            }
            break;
        }
    }

    return nFlags;
}

EString CasUtils::GetArchetypeCostumeName(Sim::eArchetype archetype)
{
    EString strName("");
    switch (archetype)
    {
        case Sim::kCHARACTER_ARCHETYPE_RANGER:
            strName = "ranger";
            break;
        case Sim::kCHARACTER_ARCHETYPE_TEACHER:
            strName = "teacher";
            break;
        case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
            strName = "mechanic";
            break;
        case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
            strName = "exec";
            break;
        case Sim::kCHARACTER_ARCHETYPE_CHEF:
            strName = "chef";
            break;
        case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
            strName = "musician";
            break;
        case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
            strName = "doctor";
            break;
    }

    return strName;
}

unsigned int CasUtils::GetGameStateTextureID(unsigned int id, bool bInGame)
{
    if (_globals.Cheats.m_display_game_assets_in_cas)
    {
        if (id != 0)
        {
            return EChecksum::ComputeSymbol("_GAME", id);
        }
    }
    else if (id != 0 && bInGame)
    {
        return EChecksum::ComputeSymbol("_GAME", id);
    }

    return id;
}

unsigned int CasUtils::GetGameStateTextureID(const char* szBaseName, bool bInGame)
{
    if (_globals.Cheats.m_display_game_assets_in_cas)
    {
        EString strName;
        strName.Format("%s%s", szBaseName, "_GAME");
        return EResourceManager::CalcId(strName.c_str(), true);
    }

    if (bInGame)
    {
        EString strName;
        strName.Format("%s%s", szBaseName, "_GAME");
        return EResourceManager::CalcId(strName.c_str(), true);
    }

    return EResourceManager::CalcId(szBaseName, true);
}
