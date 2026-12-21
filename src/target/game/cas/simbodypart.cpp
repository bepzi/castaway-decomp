#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "casutils.h"
#include "common/engine/manager/e_resourceman.h"
#include <string.h>
#include "target/game/simulator/qdata/createsimdata.h"
#include "common/base/stdio/ea_printf.h"

SimBodyPart::SimBodyPart()
    : m_pSimDesc(NULL)
    , m_nFlags(0)
    , m_pBodyPartData(NULL)
    , m_pBodyPartTypeInfo(NULL)
    , m_pClothingSetData(NULL)
    , m_pClothingItem(NULL)
    , m_nClothingSetIndex(0)
    , m_nModelCodeIndex(0)
    , m_nModelIndex(0)
    , m_nStyleIndex(0)
    , m_nTextureIndex(0)
    , m_nDegradationState(0)
    , m_nCharacterFlags(0)
{
}

SimBodyPart::~SimBodyPart() {}

void SimBodyPart::Init(CasSimDescription* pSimDesc)
{
    if (pSimDesc == NULL)
    {
        Init(false);
        return;
    }
    m_pSimDesc = pSimDesc;
    if (GetBodyPartDBIndex() != Character::kINVALID_BODY_PART)
    {
        m_pBodyPartData =
            &CasUtils::GetBodyData(m_pSimDesc->GetFlag(kCharacterFlagMale))->bodyparts[GetBodyPartDBIndex()];
    }
    m_pBodyPartTypeInfo = &CasUtils::GetBodyPartTypeInfoTable()->bodyPartTypeInfo[GetBodyPartIndex()];
    m_nCharacterFlags.setFlag(kCharacterFlagMale, m_pSimDesc->GetFlag(kCharacterFlagMale));
    SetClothingSetIndex(m_nClothingSetIndex);
}

void SimBodyPart::Init(bool bMale)
{
    m_pSimDesc = NULL;
    if (GetBodyPartDBIndex() != Character::kINVALID_BODY_PART)
    {
        m_pBodyPartData = &CasUtils::GetBodyData(bMale)->bodyparts[GetBodyPartDBIndex()];
    }
    m_pBodyPartTypeInfo = &CasUtils::GetBodyPartTypeInfoTable()->bodyPartTypeInfo[GetBodyPartIndex()];
    m_nCharacterFlags.setFlag(kCharacterFlagMale, bMale);
    SetClothingSetIndex(m_nClothingSetIndex);
}

void SimBodyPart::DoStream(ReconBuffer* r, int version)
{
    if (version >= 3)
    {
        r->Recon32((int*)&m_nFlags, 1);
        r->Recon8((signed char*)&m_nClothingSetIndex, 1);
        r->Recon8((signed char*)&m_nModelCodeIndex, 1);
        r->Recon8((signed char*)&m_nModelIndex, 1);
        r->Recon8((signed char*)&m_nStyleIndex, 1);
        r->Recon8((signed char*)&m_nTextureIndex, 1);
        r->Recon8((signed char*)&m_nDegradationState, 1);
        if (r->IsReading() && m_pBodyPartData)
        {
            SetClothingSetIndex(m_nClothingSetIndex);
        }
    }
}

void SimBodyPart::CopyFrom(const SimBodyPart* pBodyPart)
{
    m_nFlags = pBodyPart->m_nFlags;
    SetClothingSetIndex(pBodyPart->m_nClothingSetIndex);
    m_nModelCodeIndex = pBodyPart->m_nModelCodeIndex;
    m_nModelIndex = pBodyPart->m_nModelIndex;
    m_nStyleIndex = pBodyPart->m_nStyleIndex;
    m_nTextureIndex = pBodyPart->m_nTextureIndex;
    m_nDegradationState = pBodyPart->m_nDegradationState;
    m_pClothingItem = pBodyPart->m_pClothingItem;
    UpdateRelatedData();
}

void SimBodyPart::CopyFromClothingItem(ClothingItem* pClothingItem)
{
    if (pClothingItem)
    {
        SetClothingSetIndex(pClothingItem->GetClothingSetIndex());
        m_nStyleIndex = pClothingItem->GetStyleIndex();
        m_nModelCodeIndex = CalculateModelCodeIndexFromStyleIndex(m_nStyleIndex);
        m_nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(m_nModelCodeIndex, m_nStyleIndex);
        m_nTextureIndex = pClothingItem->GetTextureIndex();
        m_nDegradationState = pClothingItem->GetDegradationState();
        m_nCharacterFlags.setFlag(kCharacterFlagMale, pClothingItem->IsMale());
        Validate();
        UpdateRelatedData();
    }
}

SimBodyPart* SimBodyPart::CreateInstance(Character::eBodyPart eType, bool bMale)
{
    SimBodyPart* pBodyPart;
    switch (eType)
    {
        case Character::kSIM_HEAD_TSC6:
            pBodyPart = new SimBodyPartHead();
            break;
        case Character::kSIM_FACIALFEATURE_TSC6:
            pBodyPart = new SimBodyPartFacialFeature();
            break;
        case Character::kSIM_HAIR_TSC6:
            pBodyPart = new SimBodyPartHair();
            break;
        case Character::kSIM_GLASSES_TSC6:
            pBodyPart = new SimBodyPartGlasses();
            break;
        case Character::kSIM_TORSO_TSC6:
            pBodyPart = new SimBodyPartTorso();
            break;
        case Character::kSIM_LOWERBODY_TSC6:
            pBodyPart = new SimBodyPartLowerBody();
            break;
        case Character::kSIM_SHOES_TSC6:
            pBodyPart = new SimBodyPartShoes();
            break;
        case Character::kSIM_HAT_TSC6:
            pBodyPart = new SimBodyPartHat();
            break;
        case Character::kSIM_NECKLACE_EARRING_TSC6:
            pBodyPart = new SimBodyPartNecklaceEarring();
            break;
        case Character::kSIM_ARM_ACCESSORY_TSC6:
            pBodyPart = new SimBodyPartArmAccessory();
            break;
        case Character::kSIM_BELT_TSC6:
            pBodyPart = new SimBodyPartBelt();
            break;
        case Character::kSIM_ADDON_UPPER_BODY_TSC6:
            pBodyPart = new SimBodyPartAddonLowerBody();
            break;
        case Character::kSIM_ADDON_LOWER_BODY_TSC6:
            pBodyPart = new SimBodyPartAddonUpperBody();
            break;
        case Character::kSIM_SLEEVES_TSC6:
            pBodyPart = new SimBodyPartSleeves();
            break;
        case Character::kSIM_UNUSED_BODY_PART_TSC6:
            pBodyPart = new SimBodyPartUnused();
            break;
        default:
            pBodyPart = new SimBodyPartUnused();
            break;
    }
    pBodyPart->Init(bMale);
    return pBodyPart;
}

bool SimBodyPart::GetCharacterFlag(int i) const
{
    if (m_pSimDesc)
    {
        return m_pSimDesc->GetFlag(i);
    }
    return m_nCharacterFlags[i];
}

void SimBodyPart::SetCharacterFlag(int i, bool b)
{
    if (m_pSimDesc)
    {
        m_pSimDesc->SetFlag(i, b);
    }
    else
    {
        m_nCharacterFlags.setFlag(i, b);
    }
}

const char* SimBodyPart::GetCharacterType() const
{
    if (m_pSimDesc)
    {
        return m_pSimDesc->GetTypeCode();
    }
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable();
    if (pBodyPartTypeInfoTable)
    {
        if (m_nCharacterFlags[kCharacterFlagMale])
        {
            return pBodyPartTypeInfoTable->typeCode[0];
        }
        return pBodyPartTypeInfoTable->typeCode[1];
    }
    return "";
}

void SimBodyPart::AssertWithInfo(const char* szErr)
{
    if (m_pSimDesc)
    {
        m_pSimDesc->AssertWithInfo(szErr);
    }
}

bool SimBodyPart::IsValid(bool bAutoFix, bool bThrowBombs)
{
    return m_pBodyPartData && m_pBodyPartTypeInfo && IsValidClothingSetIndex(bAutoFix, bThrowBombs) &&
           IsValidModelIndex(bAutoFix, bThrowBombs) && IsValidModelCodeIndex(bAutoFix, bThrowBombs) &&
           IsValidStyleIndex(bAutoFix, bThrowBombs) && IsValidTextureIndex(bAutoFix, bThrowBombs) &&
           IsValidDegradationState(bAutoFix, bThrowBombs);
}

bool SimBodyPart::IsValidClothingSetIndex(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (m_nClothingSetIndex >= m_pBodyPartData->size())
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid index %d into %s model array, which only has %d models", m_nClothingSetIndex,
                    m_pBodyPartTypeInfo->name, m_pBodyPartData->size());
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            SetClothingSetIndex(GetDefaultClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)));
            return IsValidClothingSetIndex(false, false);
        }
        return false;
    }
    return true;
}

bool SimBodyPart::IsValidModelIndex(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (!IsValidClothingSetIndex(bAutoFix, bThrowBombs))
    {
        return false;
    }
    if (m_nModelIndex >= m_pClothingSetData->models.size() ||
        (IsRequiredBodyPart() && m_pClothingSetData->models[m_nModelIndex] == 0))
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid model index %d in clothing set %s of %s model array, which only has %d models",
                    m_nModelIndex, m_pClothingSetData->setName, m_pBodyPartTypeInfo->name, m_pBodyPartData->size());
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            SwitchToFirstAvailableStyle();
            return IsValidModelIndex(false, false);
        }
        return false;
    }
    return true;
}

bool SimBodyPart::IsValidModelCodeIndex(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (m_nModelCodeIndex >= m_pBodyPartTypeInfo->models.size())
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid model code index %d for body part %s", m_nModelCodeIndex,
                    m_pBodyPartTypeInfo->name);
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            SwitchToFirstAvailableStyle();
            return IsValidModelCodeIndex(false, false);
        }
        return false;
    }
    return true;
}

bool SimBodyPart::IsValidStyleIndex(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (m_nModelCodeIndex >= m_pBodyPartTypeInfo->models.size() ||
        m_nStyleIndex >= m_pBodyPartTypeInfo->models[m_nModelCodeIndex].styles.size())
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid style code index %d for body part %s", m_nStyleIndex, m_pBodyPartTypeInfo->name);
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            SwitchToFirstAvailableStyle();
            return IsValidStyleIndex(false, false);
        }
        return false;
    }
    return true;
}

bool SimBodyPart::IsValidTextureIndex(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (!IsValidClothingSetIndex(bAutoFix, bThrowBombs))
    {
        return false;
    }
    if (m_nTextureIndex >= m_pClothingSetData->textureVariations.size())
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid texture index %d into clothing-set %s of the %s array, which only has %d textures",
                    m_nTextureIndex, m_pClothingSetData->setName, m_pBodyPartTypeInfo->name,
                    m_pClothingSetData->textureVariations.size());
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            m_nTextureIndex = 0;
            return IsValidTextureIndex(false, false);
        }
        return false;
    }
    return true;
}

bool SimBodyPart::IsValidDegradationState(bool bAutoFix, bool bThrowBombs)
{
    char szErr[512];
    if (m_nModelCodeIndex >= m_pBodyPartTypeInfo->models.size() ||
        m_nStyleIndex >= m_pBodyPartTypeInfo->models[m_nModelCodeIndex].styles.size() ||
        m_nDegradationState >=
            m_pBodyPartTypeInfo->models[m_nModelCodeIndex].styles[m_nStyleIndex].numDegradationStates)
    {
        if (bThrowBombs)
        {
            Sprintf(szErr, "Invalid degradation state %d for body part %s", m_nDegradationState,
                    m_pBodyPartTypeInfo->name);
            AssertWithInfo(szErr);
        }
        if (bAutoFix)
        {
            m_nDegradationState = 0;
            return IsValidDegradationState(false, false);
        }
        return false;
    }
    return true;
}

void SimBodyPart::Validate() { IsValid(true, false); }

void SimBodyPart::SetClothingSetIndex(unsigned char nClothingSetIndex)
{
    if (m_nClothingSetIndex >= m_pBodyPartData->size())
    {
        // RETAIL BUG: GetFlag reads the clothing set's flags, not the Sim's; male was meant (retail-bugs.md 30)
        nClothingSetIndex = GetNudeClothingSetIndex(GetFlag(0));
    }
    m_nClothingSetIndex = nClothingSetIndex;
    m_pClothingSetData = &(*m_pBodyPartData)[nClothingSetIndex];
    m_nFlags = m_pClothingSetData->flags;
}

const Sim::BodyPartGeometryTSC6* SimBodyPart::GetClothingSetData() const { return m_pClothingSetData; }

const Sim::BodyPartTypeInfoTSC6* SimBodyPart::GetBodyPartTypeInfo() const { return m_pBodyPartTypeInfo; }

unsigned char SimBodyPart::GetNumPossibleClothingSets() const
{
    if (GetBodyPartDBIndex() == Character::kINVALID_BODY_PART)
    {
        return 0;
    }
    return m_pBodyPartData->size();
}

unsigned char SimBodyPart::GetNumPossibleModelCodes() const { return m_pBodyPartTypeInfo->models.size(); }

unsigned char SimBodyPart::GetNumPossibleStyles(unsigned char nModelCodeIndex) const
{ return m_pBodyPartTypeInfo->models[nModelCodeIndex].styles.size(); }

unsigned char SimBodyPart::GetNumValidStyles(unsigned char nModelCodeIndex) const
{
    unsigned char nNumPossibleStyles = GetNumPossibleStyles(nModelCodeIndex);
    unsigned char nNumValidStyles = nNumPossibleStyles;
    for (int i = 0; i < nNumPossibleStyles; i++)
    {
        unsigned char nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(nModelCodeIndex, i);
        if (m_pClothingSetData && m_pClothingSetData->models.size() > nModelIndex)
        {
            if (m_pClothingSetData->models[nModelIndex] == 0)
            {
                nNumValidStyles--;
            }
        }
        else
        {
            nNumValidStyles--;
        }
    }
    return nNumValidStyles;
}

unsigned char SimBodyPart::GetNumPossibleModels() const { return GetNumPossibleModelCodes() * GetNumPossibleStyles(0); }

unsigned char SimBodyPart::GetNumPossibleTextureVariations() const
{ return m_pClothingSetData->textureVariations.size(); }

unsigned char SimBodyPart::GetNumPossibleDegradationStates() const
{ return m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex].numDegradationStates; }

bool SimBodyPart::IsGeneric() const
{
    if (m_nClothingSetIndex >= m_pBodyPartData->size())
    {
        return false;
    }
    switch (m_nStyleIndex)
    {
        case 1:
            if (m_pClothingSetData->flags & Sim::kBodyPartFlagStyle1)
                return true;
            break;
        case 2:
            if (m_pClothingSetData->flags & Sim::kBodyPartFlagStyle2)
                return true;
            break;
        case 3:
            if (m_pClothingSetData->flags & Sim::kBodyPartFlagStyle3)
                return true;
            break;
        case 4:
            if (m_pClothingSetData->flags & Sim::kBodyPartFlagStyle4)
                return true;
            break;
        case 5:
            if (m_pClothingSetData->flags & Sim::kBodyPartFlagStyle5)
                return true;
            break;
    }
    return false;
}

void SimBodyPart::CalculateNameBase(char* szBuffer) const
{ Sprintf(szBuffer, "%s_%s_%s", GetCharacterType(), GetModelCode(), GetClothingSetName()); }

void SimBodyPart::CalculateNameStyle(char* szBuffer) const
{
    const char* szStyleCode = GetStyleCode();
    if (*szStyleCode)
    {
        Sprintf(szBuffer, "_%s", szStyleCode);
    }
}

void SimBodyPart::CalculateNameTextureVariation(char* szBuffer) const
{
    const char* szTextureVariation = GetTextureVariationName();
    if (szTextureVariation && strlen(szTextureVariation) && *szTextureVariation)
    {
        Sprintf(szBuffer, "_%s", szTextureVariation);
    }
    else
    {
        Sprintf(szBuffer, "_n");
    }
}

void SimBodyPart::CalculateNameDegradationState(char* szBuffer) const
{ Sprintf(szBuffer, "_%i", m_nDegradationState + 1); }

void SimBodyPart::CalculateNameLowRes(char* szBuffer) const { Sprintf(szBuffer, "_GAME"); }

const char* SimBodyPart::GetModelCode() const
{
    if (m_nModelCodeIndex < m_pBodyPartTypeInfo->models.size())
    {
        return m_pBodyPartTypeInfo->models[m_nModelCodeIndex].modelCode;
    }
    return "";
}

const char* SimBodyPart::GetStyleCode() const
{
    if (m_nModelCodeIndex < m_pBodyPartTypeInfo->models.size())
    {
        if (m_nStyleIndex < m_pBodyPartTypeInfo->models[m_nModelCodeIndex].styles.size())
        {
            return m_pBodyPartTypeInfo->models[m_nModelCodeIndex].styles[m_nStyleIndex].styleCode;
        }
    }
    return "";
}

const char* SimBodyPart::GetClothingSetName() const
{
    if (IsGeneric())
    {
        return "generic";
    }
    if (m_nClothingSetIndex < (unsigned char)m_pBodyPartData->size())
    {
        return m_pClothingSetData->setName;
    }
    return "";
}

const char* SimBodyPart::GetTextureVariationName() const
{
    if (m_nClothingSetIndex < m_pBodyPartData->size())
    {
        if (m_nTextureIndex < m_pClothingSetData->textureVariations.size())
        {
            return m_pClothingSetData->textureVariations[m_nTextureIndex];
        }
    }
    return "";
}

EString SimBodyPart::GetModelName() const
{
    char szBuffer[256];
    CalculateNameBase(szBuffer);
    char* p = szBuffer;
    CalculateNameStyle(p + strlen(szBuffer));
    EString strName;
    strName.Format("%s", p);
    return strName;
}

EString SimBodyPart::GetTextureName(bool bLowRes) const
{
    char szBuffer[256];
    if (m_nClothingSetIndex == GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)))
    {
        return EString("");
    }
    CalculateNameBase(szBuffer);
    if (UseStyleCodeInTextureName())
    {
        CalculateNameStyle(szBuffer + strlen(szBuffer));
    }
    CalculateNameTextureVariation(szBuffer + strlen(szBuffer));
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    if (bLowRes)
    {
        CalculateNameLowRes(szBuffer + strlen(szBuffer));
    }
    EString strName;
    strName.Format("%s", szBuffer);
    return strName;
}

EString SimBodyPart::GetReflectionMaskName(bool bLowRes) const
{
    char szBuffer[256];
    if (m_nClothingSetIndex == GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)))
    {
        return EString("");
    }
    CalculateNameBase(szBuffer);
    if (UseStyleCodeInTextureName())
    {
        CalculateNameStyle(szBuffer + strlen(szBuffer));
    }
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    Sprintf(szBuffer + strlen(szBuffer), "_RFL");
    if (bLowRes)
    {
        CalculateNameLowRes(szBuffer + strlen(szBuffer));
    }
    EString strName;
    strName.Format("%s", szBuffer);
    return strName;
}

EString SimBodyPart::GetIconTextureName() const
{
    char szBuffer[256];
    CalculateNameBase(szBuffer);
    CalculateNameStyle(szBuffer + strlen(szBuffer));
    CalculateNameTextureVariation(szBuffer + strlen(szBuffer));
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    Sprintf(szBuffer + strlen(szBuffer), "_ICON");
    EString strName;
    strName.Format("%s", szBuffer);
    return strName;
}

unsigned int SimBodyPart::GetModelID() const
{
    if (m_nClothingSetIndex >= m_pBodyPartData->size())
    {
        return 0;
    }
    if (m_nModelIndex >= m_pClothingSetData->models.size())
    {
        return 0;
    }
    return m_pClothingSetData->models[m_nModelIndex];
}

unsigned int SimBodyPart::GetTextureID(bool bLowRes) const
{
    if (GetModelID() == 0)
    {
        return 0;
    }
    EString strTextureName = GetTextureName(bLowRes);
    return EResourceManager::CalcId(strTextureName.c_str(), true);
}

unsigned int SimBodyPart::GetReflectionMaskID(bool bLowRes) const
{
    if (GetModelID() == 0)
    {
        return 0;
    }
    EString strReflectionMaskName = GetReflectionMaskName(bLowRes);
    return EResourceManager::CalcId(strReflectionMaskName.c_str(), true);
}

unsigned int SimBodyPart::GetIconTextureID() const
{
    EString strIconTextureName = GetIconTextureName();
    return EResourceManager::CalcId(strIconTextureName.c_str(), true);
}

unsigned char SimBodyPart::GetDefaultClothingSetIndex(bool bMale) const
{
    const Sim::CostumesTSC6* pCostumeData = CasUtils::GetCostumeData("default");
    if (pCostumeData)
    {
        const VECTOR<char*>* v = bMale ? &pCostumeData->maleClothingSets : &pCostumeData->femaleClothingSets;
        if (strlen((*v)[GetBodyPartDBIndex()]) != 0)
        {
            unsigned char nClothingSetIndex =
                CasUtils::GetClothingSetIndexByName(bMale, GetType(), (*v)[GetBodyPartDBIndex()]);
            return nClothingSetIndex;
        }
    }
    return m_pBodyPartTypeInfo->defaultClothingSetIndex[!bMale];
}

void SimBodyPart::SetToDefault(bool bMale)
{
    SetClothingSetIndex(GetDefaultClothingSetIndex(bMale));
    SwitchToFirstAvailableDegradationStage();
}

unsigned char SimBodyPart::GetNudeClothingSetIndex(bool bMale) const
{ return m_pBodyPartTypeInfo->nudeClothingSetIndex[!bMale]; }

void SimBodyPart::SetToNude(bool bMale)
{
    SetClothingSetIndex(GetNudeClothingSetIndex(bMale));
    SwitchToFirstAvailableDegradationStage();
}

void SimBodyPart::SetToRandom(int nChanceForBodyPart)
{
    int nRandom = rand() % 100 + 1;
    if (nRandom > nChanceForBodyPart)
    {
        SetToNude(GetCharacterFlag(kCharacterFlagMale));
        return;
    }
    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator> clothingSetlist;
    GetValidClothingSetIndexes(clothingSetlist);
    int nNumClothingSets = clothingSetlist.size();
    if (nNumClothingSets < 2)
    {
        SetToDefault(GetCharacterFlag(kCharacterFlagMale));
        return;
    }
    unsigned char nNudeClothingIndex = GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale));
    bool bDone = false;
    while (!bDone)
    {
        int r = rand() % nNumClothingSets;
        if (clothingSetlist[r].m_nClothingSetIndex != nNudeClothingIndex)
        {
            bDone = true;
            SetClothingSetIndex(clothingSetlist[r].m_nClothingSetIndex);
            SwitchToFirstAvailableDegradationStage();
            int nNumPossibleTextureVariations = GetNumPossibleTextureVariations();
            if (nNumPossibleTextureVariations > 1)
            {
                TextureIndex() = rand() % nNumPossibleTextureVariations;
            }
        }
    }
}

unsigned char SimBodyPart::CalculateModelCodeIndexFromStyleIndex(unsigned char) const { return 0; }

unsigned char SimBodyPart::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char, unsigned char) const
{ return 0; }

unsigned char SimBodyPart::CalculateModelCodeIndexFromModelIndex(unsigned char) const { return 0; }

unsigned char SimBodyPart::CalculateStyleIndexFromModelIndex(unsigned char) const { return 0; }

void SimBodyPart::SwitchToFirstAvailableDegradationStage()
{
    m_nModelCodeIndex = 0;
    m_nModelIndex = 0;
    m_nStyleIndex = 0;
    m_nTextureIndex = 0;
    m_nDegradationState = 0;
    m_nFlags = 0;
    if (IsValidClothingSetIndex(false, true))
    {
        m_nFlags = m_pClothingSetData->flags;
        for (unsigned char i = 0; i < (unsigned char)m_pClothingSetData->models.size(); i++)
        {
            if (m_pClothingSetData->models[i] != 0)
            {
                m_nModelIndex = i;
                m_nModelCodeIndex = CalculateModelCodeIndexFromModelIndex(i);
                m_nStyleIndex = CalculateStyleIndexFromModelIndex(i);
                break;
            }
        }
        UpdateRelatedData();
    }
}

void SimBodyPart::SwitchToFirstAvailableStyle()
{
    if (IsValidClothingSetIndex(false, true))
    {
        m_nFlags = m_pClothingSetData->flags;
        for (unsigned char i = 0; i < (unsigned char)m_pClothingSetData->models.size(); i++)
        {
            if (m_pClothingSetData->models[i] != 0)
            {
                m_nModelIndex = i;
                m_nModelCodeIndex = CalculateModelCodeIndexFromModelIndex(i);
                m_nStyleIndex = CalculateStyleIndexFromModelIndex(i);
                break;
            }
        }
        if (m_nTextureIndex >= m_pClothingSetData->textureVariations.size())
        {
            m_nTextureIndex = 0;
        }
        if (m_nDegradationState >=
            m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex].numDegradationStates)
        {
            m_nDegradationState = (m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()]
                                           .styles[m_nStyleIndex]
                                           .numDegradationStates -
                                       1 <
                                   0) ?
                                      0 :
                                      m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()]
                                              .styles[m_nStyleIndex]
                                              .numDegradationStates -
                                          1;
        }
        UpdateRelatedData();
    }
}

void SimBodyPart::AdjustToLegalStyle()
{
    if (IsValidClothingSetIndex(false, true))
    {
        m_nFlags = m_pClothingSetData->flags;
        bool bFoundLegalSyle = false;
        for (unsigned char i = 0; i < (unsigned char)m_pClothingSetData->models.size(); i++)
        {
            if (m_pClothingSetData->models[i] != 0 && i >= m_nModelIndex)
            {
                m_nModelIndex = i;
                m_nModelCodeIndex = CalculateModelCodeIndexFromModelIndex(i);
                m_nStyleIndex = CalculateStyleIndexFromModelIndex(i);
                bFoundLegalSyle = true;
                break;
            }
        }
        if (!bFoundLegalSyle)
        {
            SwitchToFirstAvailableStyle();
            return;
        }
        if (m_nTextureIndex >= m_pClothingSetData->textureVariations.size())
        {
            m_nTextureIndex = 0;
        }
        if (m_nDegradationState >=
            m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex].numDegradationStates)
        {
            m_nDegradationState = (m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()]
                                           .styles[m_nStyleIndex]
                                           .numDegradationStates -
                                       1 <
                                   0) ?
                                      0 :
                                      m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()]
                                              .styles[m_nStyleIndex]
                                              .numDegradationStates -
                                          1;
        }
        UpdateRelatedData();
    }
}

unsigned char SimBodyPart::GetArmorValue(Weather::eDamageType armorType)
{
    if (!IsValidClothingSetIndex(false, true))
    {
        return 0xff;
    }
    if (armorType >= Weather::kDAMAGE_TYPE_SUN)
    {
        return 0;
    }
    return m_pClothingSetData->armor[armorType];
}

unsigned int SimBodyPart::GetHitPointsPerDegradationState()
{
    if (IsValidClothingSetIndex(false, true))
    {
        return m_pClothingSetData->hitPoints;
    }
    return 0;
}

bool SimBodyPart::GetIsDamaged()
{
    if (m_pClothingItem)
    {
        return m_pClothingItem->GetIsDamaged();
    }
    return false;
}

void SimBodyPart::SetIsDamaged(bool b)
{
    if (m_pClothingItem)
    {
        m_pClothingItem->SetIsDamaged(b);
    }
}

int SimBodyPart::GetCurrentHitPoints()
{
    if (m_pClothingItem)
    {
        return m_pClothingItem->GetCurrentHitPoints();
    }
    return 0;
}

void SimBodyPart::SetCurrentHitPoints(int n)
{
    if (m_pClothingItem)
    {
        m_pClothingItem->SetCurrentHitPoints(n);
    }
}

BitFlags<unsigned int> SimBodyPart::Degrade()
{
    BitFlags<unsigned int> nDegRepResult(0);
    if (IsValidModelCodeIndex(false, true))
    {
        if (!IsValidStyleIndex(false, true))
        {
            return nDegRepResult;
        }
        if (!(m_pBodyPartTypeInfo->flags & Sim::kTypeInfoFlagDegradable))
        {
            return nDegRepResult;
        }
        const Sim::BodyPartStyleInfoTSC6* pBodyPartStyleInfoCurrent =
            &m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex];
        if (m_nDegradationState + 1 < GetNumPossibleDegradationStates())
        {
            m_nDegradationState++;
            nDegRepResult.setFlag(1, true);
            return nDegRepResult;
        }
        unsigned char nOriginalStyleIndex = m_nStyleIndex;
        if (nOriginalStyleIndex != pBodyPartStyleInfoCurrent->nextStyleIndexDegrade)
        {
            if (nOriginalStyleIndex + 1 >= m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles.size())
            {
                return nDegRepResult;
            }
            m_nStyleIndex = pBodyPartStyleInfoCurrent->nextStyleIndexDegrade;
            if (!IsValidModelCodeIndex(false, true) || !IsValidStyleIndex(false, true))
            {
                m_nStyleIndex = nOriginalStyleIndex;
                return nDegRepResult;
            }
            unsigned char nOriginalModelIndex = m_nModelIndex;
            m_nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(m_nModelCodeIndex, m_nStyleIndex);
            if (m_pClothingSetData->models.size() <= m_nModelIndex || m_pClothingSetData->models[m_nModelIndex] == 0)
            {
                m_nStyleIndex = nOriginalStyleIndex;
                m_nModelIndex = nOriginalModelIndex;
                return nDegRepResult;
            }
            nDegRepResult.setFlag(0, true);
            const Sim::BodyPartStyleInfoTSC6* pBodyPartStyleInfoNext =
                &m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex];
            if (m_nDegradationState == 0 && pBodyPartStyleInfoNext->numDegradationStates > 1)
            {
                nDegRepResult.setFlag(1, true);
                m_nDegradationState++;
            }
        }
    }
    return nDegRepResult;
}

BitFlags<unsigned int> SimBodyPart::Repair()
{
    BitFlags<unsigned int> nDegRepResult(0);
    if (IsValidModelCodeIndex(false, true))
    {
        if (!IsValidStyleIndex(false, true))
        {
            return nDegRepResult;
        }
        if (!(m_pBodyPartTypeInfo->flags & Sim::kTypeInfoFlagDegradable))
        {
            return nDegRepResult;
        }
        const Sim::BodyPartStyleInfoTSC6* pBodyPartStyleInfoCurrent =
            &m_pBodyPartTypeInfo->models[GetDegradationModelCodeIndex()].styles[m_nStyleIndex];
        if (m_nDegradationState != 0)
        {
            m_nDegradationState = 0;
            nDegRepResult.setFlag(1, true);
            return nDegRepResult;
        }
        if (m_nStyleIndex != pBodyPartStyleInfoCurrent->nextStyleIndexRepair)
        {
            unsigned char nOriginalStyleIndex = m_nStyleIndex;
            if (nOriginalStyleIndex - 1 < 0)
            {
                return nDegRepResult;
            }
            m_nStyleIndex = pBodyPartStyleInfoCurrent->nextStyleIndexRepair;
            if (!IsValidModelCodeIndex(false, true) || !IsValidStyleIndex(false, true))
            {
                m_nStyleIndex = nOriginalStyleIndex;
                return nDegRepResult;
            }
            m_nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(m_nModelCodeIndex, m_nStyleIndex);
            nDegRepResult.setFlag(0, true);
        }
    }
    return nDegRepResult;
}

BitFlags<unsigned int> SimBodyPart::ApplyDamage(const Weather::DamageEvent& damage, short nArmorMultiplier)
{
    BitFlags<unsigned int> nDegRepResult(0);
    signed short nDamageTaken;
    if (!(GetBodyPartTypeInfo()->flags & Sim::kTypeInfoFlagDegradable))
    {
        return nDegRepResult;
    }
    nDamageTaken = 0;
    for (int i = 0; i < 3; i++)
    {
        signed short nArmor = GetArmorValue((Weather::eDamageType)i) * nArmorMultiplier;
        if (nArmor < nArmorMultiplier * 0xff)
        {
            signed short nDamageTemp = damage.nAmount[i] - nArmor;
            if (nDamageTemp > 0)
            {
                nDamageTaken += nDamageTemp;
            }
        }
    }
    while (nDamageTaken > 0)
    {
        SetIsDamaged(true);
        if (GetCurrentHitPoints() - nDamageTaken <= 0)
        {
            nDamageTaken = nDamageTaken - (signed short)GetCurrentHitPoints();
            signed short nMaxHitPoints = GetHitPointsPerDegradationState();
            BitFlags<unsigned int> nTempDegRepResult = Degrade();
            if (nTempDegRepResult)
            {
                nDegRepResult.setMask(nTempDegRepResult);
                if (m_pClothingItem)
                {
                    m_pClothingItem->CopyFromSimBodyPart(this);
                }
                if (nMaxHitPoints - nDamageTaken > 0)
                {
                    SetCurrentHitPoints(nMaxHitPoints - nDamageTaken);
                    nDamageTaken = 0;
                }
                else
                {
                    SetCurrentHitPoints(nMaxHitPoints);
                }
            }
            else
            {
                nDamageTaken = 0;
            }
        }
        else
        {
            SetCurrentHitPoints(GetCurrentHitPoints() - nDamageTaken);
            nDamageTaken = 0;
        }
    }
    return nDegRepResult;
}

ETexture* SimBodyPart::CreateIcon(SimModelTSC6* pSimModel,
                                  EVec3* pCameraPos,
                                  EVec3* pCameraTarget,
                                  float fCameraFOV,
                                  unsigned int nBackgroundImageID,
                                  unsigned int,
                                  int nIconWidth,
                                  int nIconHeight,
                                  int nIconDepth,
                                  bool bUseShadowMap)
{
    if (!pSimModel)
    {
        return NULL;
    }
    EVec3 cameraPos;
    EVec3 cameraTarget;
    if (pCameraPos)
    {
        cameraPos = *pCameraPos;
    }
    else
    {
        cameraPos = GetDefaultCameraPos();
    }
    if (pCameraTarget)
    {
        cameraTarget = *pCameraTarget;
    }
    else
    {
        cameraTarget = GetDefaultCameraTarget();
    }
    unsigned int nAnimID = GetIconPoseAnimID();
    Character::eSpecies species = pSimModel->GetSimDescription()->GetSpecies();
    SimImageMaker simImageMaker(pSimModel);
    simImageMaker.SetSpecies(species);
    simImageMaker.SetImageModels(GetImageModelSetType());
    simImageMaker.OverrideCamera(cameraPos, cameraTarget, CharacterImageMaker::kDefaultCameraUp, fCameraFOV);
    if (nAnimID)
    {
        simImageMaker.OverridePose(nAnimID);
    }
    simImageMaker.OverrideImageSize(nIconWidth, nIconHeight, nIconDepth);
    simImageMaker.SetUseShadowMapAsRenderSurface(bUseShadowMap);
    if (nBackgroundImageID)
    {
        simImageMaker.OverrideBackground(nBackgroundImageID);
    }
    ETexture* pImage = simImageMaker.CreateImage(false);
    return pImage;
}

void SimBodyPart::GetRequiredDyesForTextureVariation(unsigned char nTextureIndex, short* nDyesRequired)
{
    nDyesRequired[0] = 0;
    nDyesRequired[1] = 0;
    nDyesRequired[2] = 0;
    nDyesRequired[3] = 0;
    nDyesRequired[4] = 0;
    nDyesRequired[5] = 0;
    nDyesRequired[6] = 0;
    nDyesRequired[7] = 0;
    nDyesRequired[8] = 0;
    if (GetType() == Character::kSIM_HAIR_TSC6 || GetType() == Character::kSIM_FACIALFEATURE_TSC6 ||
        GetClothingSetIndex() != GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)))
    {
        if (m_pClothingSetData && nTextureIndex < m_pClothingSetData->textureVariations.size())
        {
            for (const char* pTextureNamePtr = m_pClothingSetData->textureVariations[nTextureIndex];
                 pTextureNamePtr && *pTextureNamePtr; pTextureNamePtr++)
            {
                signed short color = *pTextureNamePtr;
                switch (color)
                {
                    case 'b':
                        nDyesRequired[1] = 1;
                        break;
                    case 'g':
                        nDyesRequired[2] = 1;
                        break;
                    case 'l':
                        nDyesRequired[3] = 1;
                        break;
                    case 'o':
                        nDyesRequired[4] = 1;
                        break;
                    case 'p':
                        nDyesRequired[5] = 1;
                        break;
                    case 'r':
                        nDyesRequired[6] = 1;
                        break;
                    case 'w':
                        nDyesRequired[7] = 1;
                        break;
                    case 'y':
                        nDyesRequired[8] = 1;
                        break;
                }
            }
        }
    }
}

unsigned int SimBodyPart::GetValidClothingSetIndexes(eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l)
{
    unsigned int numParts = 0;
    bool bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    SimBodyPart* pBodyPart = SimBodyPart::CreateInstance(GetType(), bIsMale);
    unsigned char numOptions = GetNumPossibleClothingSets();
    unsigned char nNudeIndex = GetNudeClothingSetIndex(bIsMale);
    if (nNudeIndex < numOptions)
    {
        pBodyPart->SetClothingSetIndex(nNudeIndex);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        Sim::ClothingSetIndexInfo info;
        info.m_nClothingSetIndex = nNudeIndex;
        info.m_nClothingItemInstanceID = 0;
        info.m_nFlags =
            CasUtils::CalculateClothingSetIndexInfoFlags(pBodyPart->GetType(), bIsMale, info.m_nClothingSetIndex, NULL);
        info.m_nIconTextureID = CasUtils::GetNoneIconTextureID();
        l.push_back(info);
        numParts = 1;
    }
    if (bUseArchetype || _globals.Cheats.m_cheatEnableClothingCatalog)
    {
        for (unsigned char i = 0; i < numOptions; i++)
        {
            const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
            if (i != nNudeIndex && strncmp("generic", pClothingSetData->setName, 10) != 0 &&
                ((pClothingSetData->flags & Sim::kBodyPartFlagInCatalog) ||
                 _globals.Cheats.m_cheatEnableClothingCatalog))
            {
                pBodyPart->SetClothingSetIndex(i);
                pBodyPart->SwitchToFirstAvailableDegradationStage();
                Sim::ClothingSetIndexInfo info;
                info.m_nClothingSetIndex = i;
                info.m_nClothingItemInstanceID = 0;
                info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
                info.m_nIconTextureID = pBodyPart->GetIconTextureID();
                l.push_back(info);
                numParts++;
            }
        }
    }
    else
    {
        signed short nNeighborID = CasUtils::GetCASNeighborID();
        if (nNeighborID <= 0)
        {
            return 0;
        }
        InventoryItems* pInventory = InventoryItems::GetInventoryByNeighborID(nNeighborID);
        if (!pInventory)
        {
            pInventory = InventoryItems::GetInitialFamilyInventory();
            if (!pInventory)
            {
                return 0;
            }
        }
        eastl::vector<ClothingItem*, eastl::allocator> clothingItemList;
        pInventory->GetChooseableClothingItems(clothingItemList, GetType(), bIsMale, nNeighborID);
        for (ClothingItem** iter = clothingItemList.begin(); iter != clothingItemList.end(); iter++)
        {
            ClothingItem* pClothingItem = *iter;
            Sim::ClothingSetIndexInfo info;
            info.m_nClothingSetIndex = pClothingItem->GetClothingSetIndex();
            info.m_nClothingItemInstanceID = pClothingItem->GetInstanceID();
            info.m_nFlags = CasUtils::CalculateClothingSetIndexInfoFlags(pBodyPart->GetType(), bIsMale,
                                                                         info.m_nClothingSetIndex, pClothingItem);
            pBodyPart->CopyFromClothingItem(pClothingItem);
            info.m_nIconTextureID = pBodyPart->GetIconTextureID();
            l.push_back(info);
            numParts++;
        }
    }
    delete pBodyPart;
    return numParts;
}

unsigned char SimBodyPart::GetClothingSetUIIndex() const
{
    bool bIsMale;
    bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    unsigned char numOptions = GetNumPossibleClothingSets();
    unsigned char nNudeIndex = GetNudeClothingSetIndex(bIsMale);
    if (m_nClothingSetIndex == nNudeIndex)
    {
        return 0;
    }
    if (bUseArchetype || _globals.Cheats.m_cheatEnableClothingCatalog)
    {
        int nUIIndex = 1;
        for (unsigned char i = 0; i < numOptions; i++)
        {
            const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
            if (i != nNudeIndex && strncmp("generic", pClothingSetData->setName, 10) != 0 &&
                ((pClothingSetData->flags & Sim::kBodyPartFlagInCatalog) ||
                 _globals.Cheats.m_cheatEnableClothingCatalog))
            {
                if (i == m_nClothingSetIndex)
                {
                    return nUIIndex;
                }
                nUIIndex++;
            }
        }
    }
    else
    {
        short nNeighborID = CasUtils::GetCASNeighborID();
        if (nNeighborID <= 0)
        {
            return 0;
        }
        InventoryItems* pInventory = InventoryItems::GetInventoryByNeighborID(nNeighborID);
        if (pInventory == NULL)
        {
            pInventory = InventoryItems::GetInitialFamilyInventory();
            if (pInventory == NULL)
            {
                return 0;
            }
        }
        eastl::vector<ClothingItem*, eastl::allocator> clothingItemList(eastl::allocator("EASTL vector"));
        pInventory->GetChooseableClothingItems(clothingItemList, GetType(), bIsMale, nNeighborID);
        ClothingItem** iter;
        int nUIIndex = 1;
        short nClothingInstanceID = 0;
        if (m_pClothingItem)
        {
            nClothingInstanceID = m_pClothingItem->GetInstanceID();
        }
        for (iter = clothingItemList.begin(); iter != clothingItemList.end(); iter++)
        {
            ClothingItem* pClothingItem = *iter;
            if ((nClothingInstanceID > 0 && nClothingInstanceID == pClothingItem->GetInstanceID()) ||
                (nClothingInstanceID == 0 && m_nClothingSetIndex == pClothingItem->GetClothingSetIndex()))
            {
                return nUIIndex;
            }
            nUIIndex++;
        }
    }
    return 0;
}

void SimBodyPartHead::Validate()
{
    char szErr[512];
    if (IsValid(true, false))
    {
        if (m_nModelCodeIndex != 0 || m_nModelIndex != 0 || m_nStyleIndex != 0 || m_nTextureIndex != 0 ||
            m_nDegradationState != 0)
        {
            Sprintf(szErr, "Head has invalid model or model code index of non-zero.  Resetting.");
            AssertWithInfo(szErr);
            SetToDefault(GetCharacterFlag(kCharacterFlagMale));
        }
    }
}

unsigned char SimBodyPartHead::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                                  unsigned char nStyleIndex) const
{
    if (nModelCodeIndex == 0)
    {
        return 0;
    }
    return (nModelCodeIndex - 1) * GetNumPossibleStyles(nModelCodeIndex) + 1 + nStyleIndex;
}

unsigned char SimBodyPartHead::CalculateModelCodeIndexFromModelIndex(unsigned char nModelIndex) const
{
    if (nModelIndex == 0)
    {
        return 0;
    }
    return (nModelIndex - 1) / GetNumPossibleStyles(1) + 1;
}

unsigned char SimBodyPartHead::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{
    if (nModelIndex == 0)
    {
        return 0;
    }
    return (nModelIndex - 1) % GetNumPossibleStyles(1);
}

#pragma push
#ifdef FORCE_WII_MATCH
#pragma opt_propagation off
#endif

void SimBodyPartFacialFeature::DoStream(ReconBuffer* r, int version)
{
    if (version >= 3)
    {
        r->Recon32((int*)&m_nFlags, 1);
        r->Recon8((signed char*)&m_nClothingSetIndex, 1);
        r->Recon8((signed char*)&m_nModelCodeIndex, 1);
        r->Recon8((signed char*)&m_nModelIndex, 1);
        r->Recon8((signed char*)&m_nStyleIndex, 1);
        r->Recon8((signed char*)&m_nTextureIndex, 1);
        r->Recon8((signed char*)&m_nDegradationState, 1);
        if (r->IsReading() && m_pBodyPartData)
        {
            SetClothingSetIndex(m_nClothingSetIndex);
        }
    }
    if (version >= 7)
    {
        r->Recon32(&m_nCurrentHitPoints, 1);
        r->ReconBool(&m_bIsDamaged);
    }
}

void SimBodyPartFacialFeature::CopyFrom(const SimBodyPart* pBodyPart)
{
    const SimBodyPartFacialFeature* pBodyPartFacialFeature = (const SimBodyPartFacialFeature*)pBodyPart;
    m_nFlags = pBodyPartFacialFeature->m_nFlags;
    SetClothingSetIndex(pBodyPartFacialFeature->m_nClothingSetIndex);
    m_nModelCodeIndex = pBodyPartFacialFeature->m_nModelCodeIndex;
    m_nModelIndex = pBodyPartFacialFeature->m_nModelIndex;
    m_nStyleIndex = pBodyPartFacialFeature->m_nStyleIndex;
    m_nTextureIndex = pBodyPartFacialFeature->m_nTextureIndex;
    m_nDegradationState = pBodyPartFacialFeature->m_nDegradationState;
    m_pClothingItem = pBodyPartFacialFeature->m_pClothingItem;
    if (pBodyPart->GetType() == Character::kSIM_FACIALFEATURE_TSC6)
    {
        m_nCurrentHitPoints = pBodyPartFacialFeature->m_nCurrentHitPoints;
        m_bIsDamaged = pBodyPartFacialFeature->m_bIsDamaged;
    }
    UpdateRelatedData();
}

EString SimBodyPartFacialFeature::GetTextureName(bool bLowRes) const
{
    char szBuffer[256];
    if (!GetCharacterFlag(kCharacterFlagMale))
    {
        return EString("");
    }
    CalculateNameBase(szBuffer);
    if (UseStyleCodeInTextureName())
    {
        CalculateNameStyle(szBuffer + strlen(szBuffer));
    }
    CalculateNameTextureVariation(szBuffer + strlen(szBuffer));
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    if (bLowRes)
    {
        CalculateNameLowRes(szBuffer + strlen(szBuffer));
    }
    EString strName;
    strName.Format("%s", szBuffer);
    return strName;
}

unsigned char SimBodyPartFacialFeature::CalculateModelIndexFromModelCodeIndexAndStyleIndex(
    unsigned char,
    unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartFacialFeature::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex; }

void SimBodyPartFacialFeature::SwitchToFirstAvailableDegradationStage()
{
    SimBodyPart::SwitchToFirstAvailableDegradationStage();
    m_nCurrentHitPoints = m_pClothingSetData->hitPoints;
    m_bIsDamaged = false;
}

unsigned char SimBodyPartFacialFeature::GetArmorValue(Weather::eDamageType armorType)
{
    if (!IsValidClothingSetIndex(false, true))
    {
        return 0xff;
    }
    switch (armorType)
    {
        case Weather::kDAMAGE_TYPE_CUTTING:
        case Weather::kDAMAGE_TYPE_CORROSION:
        case Weather::kDAMAGE_TYPE_SUN:
            return 0xff;
        case Weather::kDAMAGE_TYPE_TIME:
            return m_pClothingSetData->armor[armorType];
        default:
            return 0;
    }
}

unsigned int SimBodyPartFacialFeature::GetValidClothingSetIndexes(
    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l)
{
    unsigned int numParts = 0;
    bool bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    SimBodyPart* pBodyPart = SimBodyPart::CreateInstance(GetType(), bIsMale);
    unsigned char numOptions = GetNumPossibleClothingSets();
    unsigned char nNudeIndex = GetNudeClothingSetIndex(bIsMale);
    if (nNudeIndex < numOptions)
    {
        pBodyPart->SetClothingSetIndex(nNudeIndex);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        Sim::ClothingSetIndexInfo info;
        info.m_nClothingSetIndex = nNudeIndex;
        info.m_nClothingItemInstanceID = 0;
        info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
        info.m_nIconTextureID = CasUtils::GetNoneIconTextureID();
        l.push_back(info);
        numParts = 1;
    }
    short nCurrentCreativitySkill = 0;
    if (!bUseArchetype)
    {
        int nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
        if (pNeighbor)
        {
            nCurrentCreativitySkill = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill);
        }
    }
    for (unsigned char i = 0; i < numOptions; i++)
    {
        const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
        if (i == nNudeIndex || strncmp("generic", pClothingSetData->setName, 10) == 0)
        {
            continue;
        }
        if (!bUseArchetype)
        {
            unsigned char nRequiredHairBeardLength =
                (pClothingSetData->flags >> Sim::kBodyPartFlagRequirementShift) & Sim::kBodyPartFlagRequirementMask;
            if ((short)(nRequiredHairBeardLength * 100) > nCurrentCreativitySkill)
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        if (!bUseArchetype)
        {
            if (m_nStyleIndex < pBodyPart->StyleIndex())
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        Sim::ClothingSetIndexInfo info;
        info.m_nClothingSetIndex = i;
        info.m_nClothingItemInstanceID = 0;
        info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
        info.m_nIconTextureID = pBodyPart->GetIconTextureID();
        l.push_back(info);
        numParts++;
    }
    delete pBodyPart;
    return numParts;
}

unsigned char SimBodyPartFacialFeature::GetClothingSetUIIndex() const
{
    SimBodyPart* pBodyPart;
    signed short nCurrentCreativitySkill;
    bool bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    pBodyPart = SimBodyPart::CreateInstance(GetType(), bIsMale);
    unsigned char numOptions = GetNumPossibleClothingSets();
    unsigned char nNudeIndex = GetNudeClothingSetIndex(bIsMale);
    if (m_nClothingSetIndex == nNudeIndex)
    {
        return 0;
    }
    nCurrentCreativitySkill = 0;
    if (!bUseArchetype)
    {
        int nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
        if (pNeighbor)
        {
            nCurrentCreativitySkill = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill);
        }
    }
    int nUIIndex = 1;
    for (unsigned char i = 0; i < numOptions; i++)
    {
        const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
        if (i == nNudeIndex || strncmp("generic", pClothingSetData->setName, 10) == 0)
        {
            continue;
        }
        if (!bUseArchetype)
        {
            unsigned char nRequiredHairBeardLength =
                (pClothingSetData->flags >> Sim::kBodyPartFlagRequirementShift) & Sim::kBodyPartFlagRequirementMask;
            if ((short)(nRequiredHairBeardLength * 100) > nCurrentCreativitySkill)
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        if (!bUseArchetype)
        {
            if (m_nStyleIndex < pBodyPart->StyleIndex())
            {
                continue;
            }
        }
        if (i == m_nClothingSetIndex)
        {
            return nUIIndex;
        }
        nUIIndex++;
    }
    delete pBodyPart;
    return 0;
}

void SimBodyPartHair::DoStream(ReconBuffer* r, int version)
{
    if (version >= 3)
    {
        r->Recon32((int*)&m_nFlags, 1);
        r->Recon8((signed char*)&m_nClothingSetIndex, 1);
        r->Recon8((signed char*)&m_nModelCodeIndex, 1);
        r->Recon8((signed char*)&m_nModelIndex, 1);
        r->Recon8((signed char*)&m_nStyleIndex, 1);
        r->Recon8((signed char*)&m_nTextureIndex, 1);
        r->Recon8((signed char*)&m_nDegradationState, 1);
        if (r->IsReading() && m_pBodyPartData)
        {
            SetClothingSetIndex(m_nClothingSetIndex);
        }
    }
    if (version >= 7)
    {
        r->Recon32(&m_nCurrentHitPoints, 1);
        r->ReconBool(&m_bIsDamaged);
    }
}

void SimBodyPartHair::CopyFrom(const SimBodyPart* pBodyPart)
{
    const SimBodyPartHair* pSimBodyPartHair = (const SimBodyPartHair*)pBodyPart;
    m_nFlags = pSimBodyPartHair->m_nFlags;
    SetClothingSetIndex(pSimBodyPartHair->m_nClothingSetIndex);
    m_nModelCodeIndex = pSimBodyPartHair->m_nModelCodeIndex;
    m_nModelIndex = pSimBodyPartHair->m_nModelIndex;
    m_nStyleIndex = pSimBodyPartHair->m_nStyleIndex;
    m_nTextureIndex = pSimBodyPartHair->m_nTextureIndex;
    m_nDegradationState = pSimBodyPartHair->m_nDegradationState;
    m_pClothingItem = pSimBodyPartHair->m_pClothingItem;
    if (pBodyPart->GetType() == Character::kSIM_FACIALFEATURE_TSC6)
    {
        m_nCurrentHitPoints = pSimBodyPartHair->m_nCurrentHitPoints;
        m_bIsDamaged = pSimBodyPartHair->m_bIsDamaged;
    }
    UpdateRelatedData();
}

void SimBodyPartHair::Validate()
{
    char szErr[512];
    if (IsValid(true, false))
    {
        if (m_nModelCodeIndex == 1 || CalculateModelCodeIndexFromModelIndex(m_nModelIndex) == 1)
        {
            Sprintf(
                szErr,
                "Hair cannot be set to Hair-Bottom ModelCode - this is controlled only by the CasSimDescription::kHairBottomDisplayed flag.  Resetting to HH");
            AssertWithInfo(szErr);
            m_nModelCodeIndex = 0;
            GetNumPossibleStyles(0);
            m_nModelIndex = m_nStyleIndex;
        }
    }
}

EString SimBodyPartHair::GetTextureName(bool bLowRes) const
{
    char szBuffer[256];
    Sprintf(szBuffer, "%s_%s_%s", GetCharacterType(), GetModelCodeForTexture(), GetClothingSetName());
    if (UseStyleCodeInTextureName())
    {
        CalculateNameStyle(szBuffer + strlen(szBuffer));
    }
    CalculateNameTextureVariation(szBuffer + strlen(szBuffer));
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    if (bLowRes)
    {
        CalculateNameLowRes(szBuffer + strlen(szBuffer));
    }
    EString r;
    r.Format("%s", szBuffer);
    return r;
}

EString SimBodyPartHair::GetReflectionMaskName(bool bLowRes) const
{
    char szBuffer[256];
    if (m_nClothingSetIndex == GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)))
    {
        return EString("");
    }
    Sprintf(szBuffer, "%s_%s_%s", GetCharacterType(), GetModelCodeForTexture(), GetClothingSetName());
    if (UseStyleCodeInTextureName())
    {
        CalculateNameStyle(szBuffer + strlen(szBuffer));
    }
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    Sprintf(szBuffer + strlen(szBuffer), "_RFL");
    if (bLowRes)
    {
        CalculateNameLowRes(szBuffer + strlen(szBuffer));
    }
    EString strName;
    strName.Format("%s", szBuffer);
    return strName;
}

EString SimBodyPartHair::GetIconTextureName() const
{
    char szBuffer[256];
    Sprintf(szBuffer, "%s_%s_%s", GetCharacterType(), GetModelCodeForTexture(), GetClothingSetName());
    CalculateNameStyle(szBuffer + strlen(szBuffer));
    CalculateNameTextureVariation(szBuffer + strlen(szBuffer));
    CalculateNameDegradationState(szBuffer + strlen(szBuffer));
    Sprintf(szBuffer + strlen(szBuffer), "_ICON");
    EString r;
    r.Format("%s", szBuffer);
    return r;
}

const char* SimBodyPartHair::GetModelCode() const
{
    unsigned char nModelCodeIndex = m_nModelCodeIndex;
    if (GetCharacterFlag(2))
    {
        nModelCodeIndex = 1;
    }
    if (nModelCodeIndex < m_pBodyPartTypeInfo->models.size())
    {
        return m_pBodyPartTypeInfo->models[nModelCodeIndex].modelCode;
    }
    return "";
}

char* SimBodyPartHair::GetModelCodeForTexture() const { return m_pBodyPartTypeInfo->models[0].modelCode; }

unsigned int SimBodyPartHair::GetModelID() const
{
    if (m_nClothingSetIndex >= m_pBodyPartData->size())
    {
        return 0;
    }
    unsigned char nModelIndex = m_nModelIndex;
    if (nModelIndex >= m_pClothingSetData->models.size())
    {
        return 0;
    }
    if (GetCharacterFlag(2))
    {
        nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(1, m_nStyleIndex);
    }
    return m_pClothingSetData->models[nModelIndex];
}

unsigned char SimBodyPartHair::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                                  unsigned char nStyleIndex) const
{ return nStyleIndex + nModelCodeIndex * GetNumPossibleStyles(nModelCodeIndex); }

unsigned char SimBodyPartHair::CalculateModelCodeIndexFromModelIndex(unsigned char nModelIndex) const
{
    unsigned char nNumStyles = GetNumPossibleStyles(0);
    return nModelIndex / nNumStyles;
}

unsigned char SimBodyPartHair::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex % GetNumPossibleStyles(0); }

void SimBodyPartHair::SwitchToFirstAvailableDegradationStage()
{
    SimBodyPart::SwitchToFirstAvailableDegradationStage();
    m_nCurrentHitPoints = m_pClothingSetData->hitPoints;
    m_bIsDamaged = false;
}

void SimBodyPartHair::UpdateRelatedData()
{
    if (GetCharacterFlag(kCharacterFlagMale) && m_pSimDesc)
    {
        SimBodyPart* pSimBodyPart = m_pSimDesc->GetBodyPart(Character::kSIM_FACIALFEATURE_TSC6);
        if (pSimBodyPart)
        {
            if (pSimBodyPart->GetClothingSetIndex() == pSimBodyPart->GetNudeClothingSetIndex(true) &&
                pSimBodyPart->StyleIndex() == 0)
            {
                pSimBodyPart->TextureIndex() = TextureIndex();
            }
        }
    }
}

unsigned char SimBodyPartHair::GetArmorValue(Weather::eDamageType armorType)
{
    if (!IsValidClothingSetIndex(false, true))
    {
        return 0xff;
    }
    switch (armorType)
    {
        case Weather::kDAMAGE_TYPE_CUTTING:
        case Weather::kDAMAGE_TYPE_CORROSION:
        case Weather::kDAMAGE_TYPE_SUN:
            return 0xff;
        case Weather::kDAMAGE_TYPE_TIME:
            return m_pClothingSetData->armor[armorType];
    }
    return 0;
}

unsigned int SimBodyPartHair::GetValidClothingSetIndexes(eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l)
{
    unsigned int numParts = 0;
    bool bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    SimBodyPart* pBodyPart = SimBodyPart::CreateInstance(GetType(), bIsMale);
    unsigned char numOptions = GetNumPossibleClothingSets();
    short nCurrentCreativitySkill = 0;
    if (!bUseArchetype)
    {
        int nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
        if (pNeighbor)
        {
            nCurrentCreativitySkill = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill);
        }
    }
    for (unsigned char i = 0; i < numOptions; i++)
    {
        const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
        if (strncmp("generic", pClothingSetData->setName, 10) == 0)
        {
            continue;
        }
        if (!bUseArchetype)
        {
            unsigned char nRequiredHairBeardLength =
                (pClothingSetData->flags >> Sim::kBodyPartFlagRequirementShift) & Sim::kBodyPartFlagRequirementMask;
            if ((short)(nRequiredHairBeardLength * 100) > nCurrentCreativitySkill)
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        if (!bUseArchetype)
        {
            if (m_nStyleIndex < pBodyPart->StyleIndex())
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        Sim::ClothingSetIndexInfo info;
        info.m_nClothingSetIndex = i;
        info.m_nClothingItemInstanceID = 0;
        info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
        info.m_nIconTextureID = pBodyPart->GetIconTextureID();
        l.push_back(info);
        numParts++;
    }
    delete pBodyPart;
    return numParts;
}

unsigned char SimBodyPartHair::GetClothingSetUIIndex() const
{
    bool bIsMale = GetCharacterFlag(kCharacterFlagMale);
    bool bUseArchetype = CasUtils::UseArchetype();
    SimBodyPart* pBodyPart = SimBodyPart::CreateInstance(GetType(), bIsMale);
    unsigned char numOptions = GetNumPossibleClothingSets();
    signed short nCurrentCreativitySkill = 0;
    if (!bUseArchetype)
    {
        int nNeighborID = UIDB::UIDBGetInt("CAS_neighborID");
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
        if (pNeighbor)
        {
            nCurrentCreativitySkill = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill);
        }
    }
    int nUIIndex = 0;
    for (unsigned char i = 0; i < numOptions; i++)
    {
        const Sim::BodyPartGeometryTSC6* pClothingSetData = &(*m_pBodyPartData)[i];
        if (strncmp("generic", pClothingSetData->setName, 10) == 0)
        {
            continue;
        }
        if (!bUseArchetype)
        {
            unsigned char nRequiredHairBeardLength =
                (pClothingSetData->flags >> Sim::kBodyPartFlagRequirementShift) & Sim::kBodyPartFlagRequirementMask;
            if ((signed short)(nRequiredHairBeardLength * 100) > nCurrentCreativitySkill)
            {
                continue;
            }
        }
        pBodyPart->SetClothingSetIndex(i);
        pBodyPart->SwitchToFirstAvailableDegradationStage();
        if (!bUseArchetype)
        {
            if (m_nStyleIndex < pBodyPart->StyleIndex())
            {
                continue;
            }
        }
        if (i == m_nClothingSetIndex)
        {
            return nUIIndex;
        }
        nUIIndex++;
    }
    delete pBodyPart;
    return 0;
}

#pragma pop

void SimBodyPartTorso::Validate()
{
    char szErr[512];
    if (IsValid(true, false))
    {
        unsigned char numStyles = GetNumPossibleStyles(0);
        if (m_nModelIndex >= numStyles)
        {
            Sprintf(szErr, "Torso Model Index %d is invalid.  Must be in the range [0,%d]", m_nModelIndex, numStyles);
            AssertWithInfo(szErr);
            SwitchToFirstAvailableDegradationStage();
        }
    }
}

unsigned char SimBodyPartTorso::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                                   unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartTorso::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex; }

void SimBodyPartTorso::UpdateRelatedData()
{
    if (m_pSimDesc)
    {
        SimBodyPartSleeves* pBodyPartSleeves =
            (SimBodyPartSleeves*)m_pSimDesc->GetBodyPart(Character::kSIM_SLEEVES_TSC6);
        pBodyPartSleeves->SwitchToMatchTorsoSettings();
    }
}

BitFlags<unsigned int> SimBodyPartTorso::Degrade()
{
    BitFlags<unsigned int> r = SimBodyPart::Degrade();
    UpdateRelatedData();
    return r;
}

BitFlags<unsigned int> SimBodyPartTorso::Repair()
{
    BitFlags<unsigned int> r = SimBodyPart::Repair();
    UpdateRelatedData();
    return r;
}

unsigned char SimBodyPartLowerBody::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                                       unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartLowerBody::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex; }

unsigned char SimBodyPartShoes::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char nModelCodeIndex,
                                                                                   unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartShoes::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex; }

void SimBodyPartHat::Validate()
{
    if (IsValid(true, false) && m_pSimDesc)
    {
        if (GetModelID())
        {
            if (!GetCharacterFlag(2))
            {
                char szErr[512];
                Sprintf(szErr, "Hat is being worn, but kHairBottomDisplayed is not set correctly");
                AssertWithInfo(szErr);
                SetCharacterFlag(2, true);
            }
        }
        else if (GetCharacterFlag(2))
        {
            char szErr[512];
            Sprintf(szErr, "Hat is not being worn, but kHairBottomDisplayed is set");
            AssertWithInfo(szErr);
            SetCharacterFlag(2, false);
        }
    }
}

unsigned char SimBodyPartHat::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                                 unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartHat::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const { return nModelIndex; }

void SimBodyPartHat::UpdateRelatedData()
{
    if (GetModelID())
    {
        SetCharacterFlag(2, true);
    }
    else
    {
        SetCharacterFlag(2, false);
    }
}

unsigned char SimBodyPartArmAccessory::CalculateModelIndexFromModelCodeIndexAndStyleIndex(
    unsigned char,
    unsigned char nStyleIndex) const
{ return nStyleIndex; }

unsigned char SimBodyPartArmAccessory::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return nModelIndex; }

unsigned int SimBodyPartBelt::GetModelID() const
{
    if (m_nClothingSetIndex >= m_pBodyPartData->size() ||
        m_nClothingSetIndex == GetNudeClothingSetIndex(m_pSimDesc->GetFlag(kCharacterFlagMale)))
    {
        return 0;
    }
    if (m_nModelIndex >= m_pClothingSetData->models.size())
    {
        return 0;
    }
    SimBodyPart* pBodyPartTorso = m_pSimDesc->GetBodyPart(Character::kSIM_TORSO_TSC6);
    if (pBodyPartTorso->StyleIndex() == 0 && (pBodyPartTorso->Flags() & Sim::kBodyPartFlagNoSleevesStyle0))
    {
        return 0;
    }
    if (pBodyPartTorso->StyleIndex() == 1 && (pBodyPartTorso->Flags() & Sim::kBodyPartFlagNoSleevesStyle1))
    {
        return 0;
    }
    return m_pClothingSetData->models[m_nModelIndex];
}

void SimBodyPartSleeves::Validate()
{
    if (m_pSimDesc)
    {
        SimBodyPart* pBodyPartTorso = m_pSimDesc->GetBodyPart(Character::kSIM_TORSO_TSC6);
        if (pBodyPartTorso->Flags() & Sim::kBodyPartFlagSleeveless)
        {
            if (m_nClothingSetIndex != GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)))
            {
                char szErr[512];
                Sprintf(
                    szErr,
                    "Torso is marked as sleeveless, but sleeves are not set to Nude Clothing Index.  Changing Sleeves to Nude.");
                AssertWithInfo(szErr);
                SwitchToMatchTorsoSettings();
            }
        }
        else if (m_nClothingSetIndex != pBodyPartTorso->GetClothingSetIndex() ||
                 m_nModelCodeIndex != pBodyPartTorso->ModelCodeIndex() ||
                 m_nStyleIndex != pBodyPartTorso->StyleIndex() || m_nTextureIndex != pBodyPartTorso->TextureIndex() ||
                 m_nDegradationState != pBodyPartTorso->DegradationState())
        {
            char szErr[512];
            Sprintf(szErr, "Sleeve settings do not match torso's settings.  Changing Sleeves to match.");
            AssertWithInfo(szErr);
            SwitchToMatchTorsoSettings();
        }
        unsigned char numStyles = GetNumPossibleStyles(0);
        if (m_nModelIndex < m_nModelIndexOffset || m_nModelIndex >= m_nModelIndexOffset + numStyles)
        {
            char szErr[512];
            Sprintf(szErr, "Sleeve Model Index %d is invalid.  Must be in the range [%d,%d].", m_nModelIndex,
                    m_nModelIndexOffset, m_nModelIndexOffset + numStyles - 1);
            AssertWithInfo(szErr);
            SwitchToMatchTorsoSettings();
        }
        IsValid(true, false);
    }
}

void SimBodyPartSleeves::CalculateModelOffset()
{
    const Sim::BodyPartTypeInfoTableTSC6* pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable();
    if (pBodyPartTypeInfoTable)
    {
        m_nModelIndexOffset = pBodyPartTypeInfoTable->bodyPartTypeInfo[4].models[0].styles.size();
    }
    else
    {
        m_nModelIndexOffset = 2;
    }
}

void SimBodyPartSleeves::SwitchToFirstAvailableDegradationStage() { SwitchToMatchTorsoSettings(); }

void SimBodyPartSleeves::SwitchToMatchTorsoSettings()
{
    if (m_pSimDesc)
    {
        SimBodyPart* pBodyPartTorso = m_pSimDesc->GetBodyPart(Character::kSIM_TORSO_TSC6);
        if (pBodyPartTorso->Flags() & Sim::kBodyPartFlagSleeveless)
        {
            SetClothingSetIndex(GetNudeClothingSetIndex(GetCharacterFlag(kCharacterFlagMale)));
            m_nStyleIndex = 0;
        }
        else
        {
            SetClothingSetIndex(pBodyPartTorso->GetClothingSetIndex());
            m_nStyleIndex = pBodyPartTorso->StyleIndex();
        }
        m_nModelCodeIndex = pBodyPartTorso->ModelCodeIndex();
        m_nModelIndex = CalculateModelIndexFromModelCodeIndexAndStyleIndex(m_nModelCodeIndex, m_nStyleIndex);
        m_nTextureIndex = pBodyPartTorso->TextureIndex();
        m_nDegradationState = pBodyPartTorso->DegradationState();
        m_nFlags = pBodyPartTorso->Flags();
        UpdateRelatedData();
    }
}

unsigned char SimBodyPartSleeves::CalculateModelIndexFromModelCodeIndexAndStyleIndex(unsigned char,
                                                                                     unsigned char nStyleIndex) const
{ return m_nModelIndexOffset + nStyleIndex; }

unsigned char SimBodyPartSleeves::CalculateStyleIndexFromModelIndex(unsigned char nModelIndex) const
{ return (nModelIndex - m_nModelIndexOffset) % GetNumPossibleStyles(0); }

const char* GetBodyPartResourceName(const EResource* pModel, const EResource* pTexture)
{
    if (pModel == NULL)
    {
        return "no model";
    }
    if (pTexture == NULL)
    {
        return "no texture";
    }
    return pTexture->GetResName();
}
