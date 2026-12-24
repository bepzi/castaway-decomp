#include "target/game/cas/cassimdescription.h"
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/qdata/createsimdata.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/cas/caseventchangecharacter.h"
#include "target/game/cas/morphutilities.h"
#include "target/game/simulator/core/recon.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/resource/e_rquickdata.h"
#include "target/game/global.h"
#include "common/base/core/wcharutil.h"
#include "target/game/cas/textureblendinfo.h"
#include "target/game/cas/casutils.h"
#include "common/engine/effects/effectsfunctions.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/quickdatas.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_math.h"

static const int kMaxAspirationValue = 11;

const char CasSimDescription::s_SimPartsMapNames[Sim::kSIMPARTS_NUM_MAPS][4] = { "ul", "ur", "ll", "lr" };
const unsigned char CasSimDescription::s_nudeTattooIndex[Sim::kNUM_TATTOO_LOCATIONS_TSC6][Character::kNumSimGenders] = {
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 }
};

CasSimDescription::CasSimDescription(bool bMale)
    : m_nThumbnailIndex(kINVALID_THUMBNAIL_INDEX)
    , m_nUniqueIdentifier(sCharDescDefaultUniqueIdentifier)
    , m_nVersion(kCharDescVersionCurrent)
    , m_nCharacterDescriptionFlags(0)
    , m_pBodyData(NULL)
    , m_pBodyPartTypeInfoTable(NULL)
{
    SetFlag(kCharacterFlagPrecompositedSkin, false);
    SetFlag(kCharacterFlagMale, bMale);

    ewcsncpy(m_firstName, _globals.GetNewUIString("default_player1_first_name", NULL), kMaxNameLength);
    m_firstName[kMaxNameLength - 1] = 0;
    ewcsncpy(m_lastName, _globals.GetNewUIString("default_player1_last_name", NULL), kMaxNameLength);
    m_lastName[kMaxNameLength - 1] = 0;

    Init();
    ClearSim(bMale, false, false);
}

CasSimDescription::CasSimDescription(const CasSimDescription& srcSimDesc)
    : m_pBodyData(NULL), m_pBodyPartTypeInfoTable(NULL)
{
    Init();
    CopyFrom(srcSimDesc);
}

void CasSimDescription::Init()
{
    m_pBodyData = NULL;
    m_pBodyPartTypeInfoTable = NULL;

    m_pBodyPart[m_bodyPartHead.GetBodyPartIndex()] = &m_bodyPartHead;
    m_pBodyPart[m_bodyPartFacialFeature.GetBodyPartIndex()] = &m_bodyPartFacialFeature;
    m_pBodyPart[m_bodyPartHair.GetBodyPartIndex()] = &m_bodyPartHair;
    m_pBodyPart[m_bodyPartGlasses.GetBodyPartIndex()] = &m_bodyPartGlasses;
    m_pBodyPart[m_bodyPartTorso.GetBodyPartIndex()] = &m_bodyPartTorso;
    m_pBodyPart[m_bodyPartLowerBody.GetBodyPartIndex()] = &m_bodyPartLowerBody;
    m_pBodyPart[m_bodyPartShoes.GetBodyPartIndex()] = &m_bodyPartShoes;
    m_pBodyPart[m_bodyPartHat.GetBodyPartIndex()] = &m_bodyPartHat;
    m_pBodyPart[m_bodyPartNecklaceEarring.GetBodyPartIndex()] = &m_bodyPartNecklaceEarring;
    m_pBodyPart[m_bodyPartArmAccessory.GetBodyPartIndex()] = &m_bodyPartArmAccessory;
    m_pBodyPart[m_bodyPartBelt.GetBodyPartIndex()] = &m_bodyPartBelt;
    m_pBodyPart[m_bodyPartAddonUpperBody.GetBodyPartIndex()] = &m_bodyPartAddonUpperBody;
    m_pBodyPart[m_bodyPartAddonLowerBody.GetBodyPartIndex()] = &m_bodyPartAddonLowerBody;
    m_pBodyPart[m_bodyPartSleeves.GetBodyPartIndex()] = &m_bodyPartSleeves;
    m_pBodyPart[m_bodyPartUnused.GetBodyPartIndex()] = &m_bodyPartUnused;

    for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
    {
        m_pBodyPart[i]->Init(this);
    }
}

void CasSimDescription::InitQuickdataPointers()
{
    ERQuickdata* pCASQuickdata = _globals.m_pCASQuickdata;
    const ERQTable<Sim::SimPartsTSC6>* pSimPartsTable;
    const ERQTable<Sim::BodyPartTypeInfoTableTSC6>* pBodyPartTypeInfoTable;
    if (!pCASQuickdata)
    {
        pCASQuickdata = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);
    }

    pCASQuickdata->GetTable<Sim::SimPartsTSC6>("Sim::SimPartsTSC6", &pSimPartsTable);
    pCASQuickdata->GetRow<Sim::SimPartsTSC6>(pSimPartsTable, GetFlag(kCharacterFlagMale) ? "male" : "female",
                                             &m_pBodyData);
    if (!m_pBodyData)
    {
        return;
    }

    pCASQuickdata->GetTable<Sim::BodyPartTypeInfoTableTSC6>("Sim::BodyPartTypeInfoTableTSC6", &pBodyPartTypeInfoTable);
    if (!pBodyPartTypeInfoTable || !pBodyPartTypeInfoTable->uNumRows)
    {
        return;
    }

    m_pBodyPartTypeInfoTable = pBodyPartTypeInfoTable->pData;
    if (m_pBodyPartTypeInfoTable)
    {
        m_bodyPartSleeves.CalculateModelOffset();
        InitBodyPartData();
    }
}

void CasSimDescription::InitBodyPartData()
{
    for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
    {
        m_pBodyPart[i]->Init(this);
    }
}

void CasSimDescription::ClearSim(bool bMale, bool bClearClothingItemsOnly, bool bClearCharDesc)
{
    bool bWasMale = GetFlag(kCharacterFlagMale);
    if (bClearCharDesc && !bClearClothingItemsOnly)
    {
        SetFlag(kCharacterFlagPrecompositedSkin, false);
        SetFlag(kCharacterFlagMale, bMale);
        m_nThumbnailIndex = kINVALID_THUMBNAIL_INDEX;
        ewcsncpy(m_firstName, _globals.GetNewUIString("default_player1_first_name", NULL), kMaxNameLength);
        m_firstName[kMaxNameLength - 1] = 0;
        ewcsncpy(m_lastName, _globals.GetNewUIString("default_player1_last_name", NULL), kMaxNameLength);
        m_lastName[kMaxNameLength - 1] = 0;
    }

    if (!m_pBodyData || bWasMale != GetFlag(kCharacterFlagMale))
    {
        InitQuickdataPointers();
    }

    m_nUniqueIdentifier = sCharDescDefaultUniqueIdentifier;
    m_nVersion = kCharDescVersionCurrent;

    unsigned char beginIndex = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
    if (bClearClothingItemsOnly)
    {
        beginIndex = Character::kSIM_CLOTHING_BEGIN_TSC6;
    }

    for (unsigned char bodyPart = beginIndex; bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
    {
        m_pBodyPart[bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN]->SetToDefault(bMale);
    }

    if (bClearClothingItemsOnly)
    {
        return;
    }

    BodyType() = Sim::kBODYTYPE_NORMAL;
    SkinColor() = 0;
    int nGenderIndex = bMale ? Character::kSimMale : Character::kSimFemale;
    m_nSkinDegradationState = 0;
    m_nCurrentSkinHitPoints = m_pBodyPartTypeInfoTable->skinHitPoints;

    for (int i = 0; i < Sim::kNUM_TATTOO_LOCATIONS_TSC6; i++)
    {
        m_nTattooIndex[i] = s_nudeTattooIndex[i][nGenderIndex];
    }

    Character::eSpecies species = GetSpecies();
    const LatticeParam* pLatticeParam = LatticeParam::Instance();
    for (int i = Sim::kLATTICE_MORPH_REGION_SIM_BEGIN; i <= Sim::kLATTICE_MORPH_REGION_SIM_END; i++)
    {
        LatticeMorphValue((Sim::eLatticeMorphRegion)i) =
            pLatticeParam->GetMorphValNormal(species, (Sim::eLatticeMorphRegion)i);
    }

    const MorphTargetParam* pMorphTargetParam = MorphTargetParam::Instance();
    for (int i = Sim::kMORPH_TARGET_REGION_SIM_START; i <= Sim::kMORPH_TARGET_REGION_SIM_END; i++)
    {
        MorphTargetValue((Sim::eMorphTargetRegion)i) =
            pMorphTargetParam->GetMorphValNormal(species, (Sim::eMorphTargetRegion)i);
    }

    for (unsigned int i = 0; i < kNumPersonalityTraits; i++)
    {
        m_nPersonalityVal[i] = zodiacPersonalityValues[0][i];
    }

    m_nArchetype = 0;
}

void CasSimDescription::CopyFrom(const CasSimDescription& srcSimDesc)
{
    if (this == &srcSimDesc)
    {
        return;
    }

    m_nUniqueIdentifier = srcSimDesc.m_nUniqueIdentifier;
    m_nVersion = srcSimDesc.m_nVersion;
    m_nCharacterDescriptionFlags = srcSimDesc.m_nCharacterDescriptionFlags;
    m_nThumbnailIndex = srcSimDesc.m_nThumbnailIndex;
    ewcsncpy(m_firstName, srcSimDesc.m_firstName, kMaxNameLength);
    ewcsncpy(m_lastName, srcSimDesc.m_lastName, kMaxNameLength);

    BodyType() = srcSimDesc.GetBodyType();
    SkinColor() = srcSimDesc.GetSkinColor();
    m_pBodyData = srcSimDesc.GetBodyData();
    m_pBodyPartTypeInfoTable = srcSimDesc.GetBodyPartTypeInfoTable();
    InitBodyPartData();

    m_nSkinDegradationState = srcSimDesc.m_nSkinDegradationState;
    m_nCurrentSkinHitPoints = srcSimDesc.m_nCurrentSkinHitPoints;

    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
    {
        CopyBodyPart((Character::eBodyPart)bodyPart, srcSimDesc);
    }

    for (int i = 0; i < Sim::kTATTOO_END; i++)
    {
        m_nTattooIndex[i] = srcSimDesc.GetTattooIndex((Sim::eTattooLocation)i);
    }

    for (int i = Sim::kLATTICE_MORPH_REGION_SIM_BEGIN; i <= Sim::kLATTICE_MORPH_REGION_SIM_END; i++)
    {
        LatticeMorphValue((Sim::eLatticeMorphRegion)i) = srcSimDesc.GetLatticeMorphValue((Sim::eLatticeMorphRegion)i);
    }

    for (int i = Sim::kMORPH_TARGET_REGION_SIM_START; i <= Sim::kMORPH_TARGET_REGION_SIM_END; i++)
    {
        MorphTargetValue((Sim::eMorphTargetRegion)i) = srcSimDesc.GetMorphTargetValue((Sim::eMorphTargetRegion)i);
    }

    for (int i = 0; i < kNumPersonalityTraits; i++)
    {
        PersonalityValue((PersonalityEnum)i) = srcSimDesc.GetPersonalityValue((PersonalityEnum)i);
    }

    Archetype() = srcSimDesc.GetArchetype();
}

void CasSimDescription::CopyBodyPart(Character::eBodyPart bodyPart, const CasSimDescription& srcSimDesc)
{
    unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
    SimBodyPart* pBodyPart = srcSimDesc.GetBodyPartByIndex(bodyPartIndex);
    if (pBodyPart)
    {
        m_pBodyPart[bodyPartIndex]->CopyFrom(pBodyPart);
    }
    else
    {
        m_pBodyPart[bodyPartIndex]->SetClothingSetIndex(srcSimDesc.GetClothingSetIndex(bodyPart));
        m_pBodyPart[bodyPartIndex]->SwitchToFirstAvailableDegradationStage();
    }
}

void CasSimDescription::DoStream(ReconBuffer* r, int, bool bStreamUID)
{
    if (bStreamUID)
    {
        r->Recon16(&m_nUniqueIdentifier, 1);
    }
    else
    {
        m_nUniqueIdentifier = sCharDescDefaultUniqueIdentifier;
    }

    r->Recon8(&m_nVersion, 1);
    if (m_nVersion < kCharDescVersionCurrent)
    {
        if (m_nVersion < kCharDescVersionTSC6)
        {
            DoStreamTSC5(r);
            return;
        }
    }

    r->Recon16((short*)m_firstName, kMaxNameLength);
    r->Recon16((short*)m_lastName, kMaxNameLength);
    r->Recon32((int*)&m_nCharacterDescriptionFlags, 1);
    if (r->IsReading())
    {
        InitQuickdataPointers();
    }

    if (m_nVersion >= kCharDescVersionThumbnailIndex)
    {
        r->Recon32(&m_nThumbnailIndex, 1);
    }

    for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
    {
        m_pBodyPart[i]->DoStream(r, m_nVersion);
    }

    r->ReconFloat(m_fLatticeMorphValues, Sim::kNUM_LATTICE_MORPH_REGIONS);
    r->ReconFloat(m_fMorphTargetValues, Sim::kNUM_MORPH_TARGET_REGIONS_SIM);
    r->Recon8((signed char*)m_nTattooIndex, Sim::kTATTOO_END);
    r->Recon8((signed char*)m_nPersonalityVal, kNumPersonalityTraits);
    r->Recon8((signed char*)&m_nArchetype, 1);
    r->Recon8((signed char*)&m_nBodyType, 1);
    r->Recon8((signed char*)&m_nSkinColor, 1);
    r->Recon8((signed char*)&m_nSkinDegradationState, 1);

    if (m_nVersion >= kCharDescVersionSkinHitPoints)
    {
        r->Recon16(&m_nCurrentSkinHitPoints, 1);
    }

    if (r->IsReading())
    {
        m_nVersion = kCharDescVersionCurrent;
    }
}

signed short CasSimDescription::StreamReadUniqueIdentifier(ReconBuffer* r, int)
{
    signed short tempUID = 0;
    if (r->IsReading())
    {
        r->Recon16(&tempUID, 1);
    }
    return tempUID;
}

void CasSimDescription::DoStreamTSC5(ReconBuffer* r)
{
    signed char bogusInt8 = 0;
    float bogusFloat = 0.0f;
    bool bogusBool = false;

    r->Recon16((short*)m_firstName, kMaxNameLength);
    r->Recon16((short*)m_lastName, kMaxNameLength);

    r->ReconBool(&bogusBool);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconBool(&bogusBool);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconBool(&bogusBool);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconBool(&bogusBool);
    r->ReconBool(&bogusBool);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);

    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);

    for (int i = 0; i < 3; i++)
    {
        r->Recon8(&bogusInt8, 1);
    }

    r->ReconBool(&bogusBool);
    for (int i = 0; i < 5; i++)
    {
        r->Recon8(&bogusInt8, 1);
    }

    r->Recon8(&bogusInt8, 1);

    if (m_nVersion >= 2)
    {
        r->Recon8(&bogusInt8, 1);
    }

    if (r->IsReading())
    {
        m_nVersion = kCharDescVersionCurrent;
    }
}

void CasSimDescription::DoStreamTSC5Pet(ReconBuffer* r, int, bool bStreamUID)
{
    signed char nPetVersion = 0;
    signed char bogusInt8 = 0;
    signed short bogusInt16 = 0;
    float bogusFloat = 0.0f;
    bool bogusBool = false;

    if (bStreamUID)
    {
        r->Recon16(&m_nUniqueIdentifier, 1);
    }
    else
    {
        m_nUniqueIdentifier = sCharDescDefaultUniqueIdentifier;
    }

    r->ReconBool(&bogusBool);
    r->Recon8(&nPetVersion, 1);
    r->Recon16((short*)m_firstName, kMaxNameLength);
    r->Recon16((short*)m_lastName, kMaxNameLength);
    r->ReconBool(&bogusBool);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);

    if (nPetVersion >= 4)
    {
        r->Recon16(&bogusInt16, 1);
        r->Recon16(&bogusInt16, 1);
        r->Recon16(&bogusInt16, 1);
        r->Recon16(&bogusInt16, 1);
    }
    else
    {
        r->Recon8(&bogusInt8, 1);
        r->Recon8(&bogusInt8, 1);
        r->Recon8(&bogusInt8, 1);
        if (nPetVersion >= 2)
        {
            r->Recon8(&bogusInt8, 1);
        }
    }

    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->Recon8(&bogusInt8, 1);
    r->Recon8(&bogusInt8, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->ReconFloat(&bogusFloat, 1);
    r->Recon8(&bogusInt8, 1);

    if (nPetVersion >= 3)
    {
        for (int i = 0; i < 5; i++)
        {
            r->Recon8(&bogusInt8, 1);
        }
        r->Recon8(&bogusInt8, 1);
    }

    if (r->IsReading())
    {
        m_nVersion = kCharDescVersionCurrent;
    }
}

void CasSimDescription::Verify()
{
    char szErr[512];
    bool bNameContainsNullChar = false;
    unsigned int nameArrayIndex = 0;
    for (nameArrayIndex = 0; nameArrayIndex < kMaxNameLength; nameArrayIndex++)
    {
        if (m_firstName[nameArrayIndex] == 0)
        {
            bNameContainsNullChar = true;
            break;
        }
    }

    if (!bNameContainsNullChar)
    {
        AssertWithInfo("first name is not null-terminated");
        ewcsncpy(m_firstName, _globals.GetNewUIString("default_player1_first_name", NULL), kMaxNameLength);
        m_firstName[kMaxNameLength - 1] = 0;
    }

    bNameContainsNullChar = false;
    for (nameArrayIndex = 0; nameArrayIndex < kMaxNameLength; nameArrayIndex++)
    {
        if (m_lastName[nameArrayIndex] == 0)
        {
            bNameContainsNullChar = true;
            break;
        }
    }

    if (!bNameContainsNullChar)
    {
        AssertWithInfo("last name is not null-terminated");
        ewcsncpy(m_lastName, _globals.GetNewUIString("default_player1_last_name", NULL), kMaxNameLength);
        m_lastName[kMaxNameLength - 1] = 0;
    }

    if (m_nBodyType != Sim::kBODYTYPE_NORMAL && m_nBodyType != Sim::kBODYTYPE_SKINNY)
    {
        Sprintf(szErr, "Invalid Body Type: %d.  Must be %d or %d.  Resetting to %d", m_nBodyType, Sim::kBODYTYPE_NORMAL,
                Sim::kBODYTYPE_SKINNY, Sim::kBODYTYPE_NORMAL);
        AssertWithInfo(szErr);
        BodyType() = Sim::kBODYTYPE_NORMAL;
    }

    if (m_nSkinColor >= kNumSkinColors)
    {
        Sprintf(szErr, "Bad skin color: %d.  Resetting to %d", m_nSkinColor, 0);
        AssertWithInfo(szErr);
        SkinColor() = 0;
    }

    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
    {
        m_pBodyPart[(unsigned char)(bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN)]->Validate();
    }

    Character::eSpecies species = GetSpecies();
    const LatticeParam* pLatticeParam = LatticeParam::Instance();
    for (int i = Sim::kLATTICE_MORPH_REGION_SIM_BEGIN; i <= Sim::kLATTICE_MORPH_REGION_SIM_END; i++)
    {
        if (m_fLatticeMorphValues[i] < pLatticeParam->GetMorphValStart(species, (Sim::eLatticeMorphRegion)i) ||
            m_fLatticeMorphValues[i] > pLatticeParam->GetMorphValEnd(species, (Sim::eLatticeMorphRegion)i))
        {
            Sprintf(szErr, "bad lattice morph value %f for index %d.  Must be in range [%f,%f]",
                    m_fLatticeMorphValues[i], i, pLatticeParam->GetMorphValStart(species, (Sim::eLatticeMorphRegion)i),
                    pLatticeParam->GetMorphValEnd(species, (Sim::eLatticeMorphRegion)i));
            AssertWithInfo(szErr);
            m_fLatticeMorphValues[i] = pLatticeParam->GetMorphValNormal(species, (Sim::eLatticeMorphRegion)i);
        }
    }

    const MorphTargetParam* pMorphTargetParam = MorphTargetParam::Instance();
    for (int i = Sim::kMORPH_TARGET_REGION_SIM_START; i <= Sim::kMORPH_TARGET_REGION_SIM_END; i++)
    {
        if (m_fMorphTargetValues[i] < pMorphTargetParam->GetMorphValStart(species, (Sim::eMorphTargetRegion)i) ||
            m_fMorphTargetValues[i] > pMorphTargetParam->GetMorphValEnd(species, (Sim::eMorphTargetRegion)i))
        {
            Sprintf(szErr, "bad morph target value %f for index %d.  Must be in range [%f,%f]", m_fMorphTargetValues[i],
                    i, pMorphTargetParam->GetMorphValStart(species, (Sim::eMorphTargetRegion)i),
                    pMorphTargetParam->GetMorphValEnd(species, (Sim::eMorphTargetRegion)i));
            AssertWithInfo(szErr);
            m_fMorphTargetValues[i] = pMorphTargetParam->GetMorphValNormal(species, (Sim::eMorphTargetRegion)i);
        }
    }

    unsigned int personalityIndex;
    bool bPersonalityIsValid = true;
    for (personalityIndex = 0; personalityIndex < kNumPersonalityTraits; personalityIndex++)
    {
        if (m_nPersonalityVal[personalityIndex] > kMaxPersonalityValue)
        {
            Sprintf(szErr, "Bad Personality Value %d for index %i.  Must be in range [0,%d]",
                    m_nPersonalityVal[personalityIndex], personalityIndex, kMaxPersonalityValue);
            AssertWithInfo(szErr);
            bPersonalityIsValid = false;
            break;
        }
    }

    if (!bPersonalityIsValid)
    {
        for (personalityIndex = 0; personalityIndex < kNumPersonalityTraits; personalityIndex++)
        {
            m_nPersonalityVal[personalityIndex] = zodiacPersonalityValues[0][personalityIndex];
        }
    }

    if (m_nArchetype > kMaxAspirationValue)
    {
        Sprintf(szErr, "Bad aspiration value %d.  Must be in range [0,%d]", m_nArchetype, kMaxAspirationValue);
        AssertWithInfo(szErr);
        m_nArchetype = 0;
    }
}

void CasSimDescription::AssertWithInfo(const char* error) const
{
    char fullMsg[1024];
    strncpy(fullMsg, error, sizeof(fullMsg));
    fullMsg[sizeof(fullMsg) - 1] = 0;

    char* strOffset = fullMsg + strlen(error);
    *strOffset++ = ' ';
    unsigned int i;
    // POTENTIAL RETAIL BUG: reads before the bounds check
    for (i = 0; m_firstName[i] != 0 && i < kMaxNameLength; i++)
    {
        *strOffset++ = m_firstName[i];
    }

    *strOffset++ = ' ';
    for (i = 0; m_lastName[i] != 0 && i < kMaxNameLength; i++)
    {
        *strOffset++ = m_lastName[i];
    }

    *strOffset++ = '\n';
    *strOffset = 0;
}

unsigned char CasSimDescription::GetClothingSetIndex(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->GetClothingSetIndex(); }

void CasSimDescription::SetClothingSetIndex(Character::eBodyPart part, unsigned char newIndex)
{ m_pBodyPart[GetBodyPartIndex(part)]->SetClothingSetIndex(newIndex); }

unsigned char CasSimDescription::GetModelCodeIndex(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->ModelCodeIndex(); }

void CasSimDescription::SetModelCodeIndex(Character::eBodyPart part, unsigned char newIndex)
{ m_pBodyPart[GetBodyPartIndex(part)]->ModelCodeIndex() = newIndex; }

unsigned char& CasSimDescription::ModelCodeIndex(Character::eBodyPart part)
{ return m_pBodyPart[GetBodyPartIndex(part)]->ModelCodeIndex(); }

unsigned char CasSimDescription::GetModelIndex(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->ModelIndex(); }

void CasSimDescription::SetModelIndex(Character::eBodyPart part, unsigned char newIndex)
{ m_pBodyPart[GetBodyPartIndex(part)]->ModelIndex() = newIndex; }

unsigned char& CasSimDescription::ModelIndex(Character::eBodyPart part)
{ return m_pBodyPart[GetBodyPartIndex(part)]->ModelIndex(); }

unsigned char CasSimDescription::GetStyleIndex(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->StyleIndex(); }

void CasSimDescription::SetStyleIndex(Character::eBodyPart part, unsigned char newIndex)
{ m_pBodyPart[GetBodyPartIndex(part)]->StyleIndex() = newIndex; }

unsigned char& CasSimDescription::StyleIndex(Character::eBodyPart part)
{ return m_pBodyPart[GetBodyPartIndex(part)]->StyleIndex(); }

unsigned char CasSimDescription::GetTextureIndex(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->TextureIndex(); }

void CasSimDescription::SetTextureIndex(Character::eBodyPart part, unsigned char newIndex)
{ m_pBodyPart[GetBodyPartIndex(part)]->TextureIndex() = newIndex; }

unsigned char& CasSimDescription::TextureIndex(Character::eBodyPart part)
{ return m_pBodyPart[GetBodyPartIndex(part)]->TextureIndex(); }

unsigned char CasSimDescription::GetDegradationState(Character::eBodyPart part) const
{ return m_pBodyPart[GetBodyPartIndex(part)]->DegradationState(); }

void CasSimDescription::SetDegradationState(Character::eBodyPart part, unsigned char newState)
{ m_pBodyPart[GetBodyPartIndex(part)]->DegradationState() = newState; }

unsigned char& CasSimDescription::DegradationState(Character::eBodyPart part)
{ return m_pBodyPart[GetBodyPartIndex(part)]->DegradationState(); }

float CasSimDescription::GetMorphTargetValue(Sim::eMorphTargetRegion region) const
{ return m_fMorphTargetValues[region]; }

float& CasSimDescription::MorphTargetValue(Sim::eMorphTargetRegion region) { return m_fMorphTargetValues[region]; }

void CasSimDescription::SetMorphTargetValue(Sim::eMorphTargetRegion region, float f)
{ m_fMorphTargetValues[region] = f; }

EString CasSimDescription::GetFullName() const
{
    EString strFullName;
    strFullName.Format("%S %S", m_firstName, m_lastName);
    return strFullName;
}

char* CasSimDescription::GetTypeCode() const
{
    if (GetFlag(kCharacterFlagMale))
    {
        return m_pBodyPartTypeInfoTable->typeCode[Character::kSimMale];
    }
    return m_pBodyPartTypeInfoTable->typeCode[Character::kSimFemale];
}

const char* CasSimDescription::GetBodyTypeName() const
{
    if (m_nBodyType < Sim::kNUM_BODYTYPES)
    {
        return m_pBodyPartTypeInfoTable->bodyTypes[m_nBodyType];
    }
    return "unknown";
}

const char* CasSimDescription::GetSkinColorName() const
{
    if (m_nSkinColor < kNumSkinColors)
    {
        return m_pBodyPartTypeInfoTable->skinColors[m_nSkinColor];
    }
    return "";
}

const char* CasSimDescription::GetClothingSetName(Character::eBodyPart bodyPart) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]->GetClothingSetName(); }

SimBodyPart* CasSimDescription::GetBodyPart(Character::eBodyPart bodyPart) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]; }

SimBodyPart* CasSimDescription::GetBodyPartByIndex(unsigned char i) const
{
    if (i < Character::kSIM_NUM_BODY_PARTS_TSC6)
    {
        return m_pBodyPart[i];
    }
    return NULL;
}

unsigned int CasSimDescription::GetSkinTextureID(Sim::eSimPartsMapLocation nQuadrantNumber, bool bInGame) const
{
    if (m_nSkinColor >= m_pBodyData->skin.size())
    {
        return 0;
    }

    unsigned char nTextureIndex =
        m_nSkinDegradationState + (unsigned char)nQuadrantNumber * m_pBodyPartTypeInfoTable->skinNumDegradationStates;
    const Sim::BodyPartSkinTSC6* pSkinData = &m_pBodyData->skin[m_nSkinColor];
    if (!pSkinData || pSkinData->textures.size() <= nTextureIndex)
    {
        return 0;
    }

    return CasUtils::GetGameStateTextureID(pSkinData->textures[nTextureIndex], bInGame);
}

EString CasSimDescription::GetSkinTextureName(Sim::eSimPartsMapLocation nQuadrantNumber, bool bInGame) const
{
    EString strName;
    if (m_nSkinColor >= m_pBodyData->skin.size())
    {
        return EString(0);
    }

    unsigned char nTextureIndex =
        m_nSkinDegradationState + (unsigned char)nQuadrantNumber * m_pBodyPartTypeInfoTable->skinNumDegradationStates;
    const Sim::BodyPartSkinTSC6* pSkinData = &m_pBodyData->skin[m_nSkinColor];
    if (!pSkinData || pSkinData->textures.size() <= nTextureIndex)
    {
        return EString(0);
    }

    strName.Format("%s_%u%s", pSkinData->setName, m_nSkinDegradationState, bInGame ? "_GAME" : "");
    return strName;
}

unsigned int CasSimDescription::GetTattooTextureID(Sim::eTattooLocation tattooLocation, bool bInGame) const
{
    if (m_nTattooIndex[tattooLocation] >= (unsigned char)m_pBodyData->tattoos[(unsigned char)tattooLocation].size())
    {
        return 0;
    }
    return CasUtils::GetGameStateTextureID(
        m_pBodyData->tattoos[(unsigned char)tattooLocation][m_nTattooIndex[tattooLocation]].texture, bInGame);
}

EString CasSimDescription::GetTattooClothingSetName(Sim::eTattooLocation tattooLocation) const
{
    EString strName;
    if (m_nTattooIndex[tattooLocation] < (unsigned char)m_pBodyData->tattoos[(unsigned char)tattooLocation].size())
    {
        strName.Format("%s",
                       m_pBodyData->tattoos[(unsigned char)tattooLocation][m_nTattooIndex[tattooLocation]].setName);
    }
    return strName;
}

void CasSimDescription::FillInTextureBlendInfo(Character::eBodyPart bodyPart,
                                               bool bInGame,
                                               TextureBlendInfo* pTextureInfo) const
{
    unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
    pTextureInfo->bodyPart = bodyPart;
    pTextureInfo->destRect = m_pBodyPart[bodyPartIndex]->GetLayoutMapRect();
    pTextureInfo->nQuadrantNumber = m_pBodyPart[bodyPartIndex]->GetLayoutMapNumber();
    pTextureInfo->nTextureID = m_pBodyPart[bodyPartIndex]->GetTextureID(bInGame);
    pTextureInfo->nReflectionMaskID = m_pBodyPart[bodyPartIndex]->GetReflectionMaskID(bInGame);
    pTextureInfo->bIsLayered = m_pBodyPart[bodyPartIndex]->IsLayered();
}

unsigned int CasSimDescription::GetClothingTextureInfo(Sim::eSimPartsMapLocation loc,
                                                       TextureBlendInfo* textureInfo,
                                                       bool bInGame) const
{
    unsigned int nNumParts = 0;
    switch (loc)
    {
        case Sim::kSIMPARTS_MAP_UL:
            FillInTextureBlendInfo(Character::kSIM_SLEEVES_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_SHOES_TSC6, bInGame, &textureInfo[nNumParts++]);
            break;
        case Sim::kSIMPARTS_MAP_UR:
            FillInTextureBlendInfo(Character::kSIM_TORSO_TSC6, bInGame, &textureInfo[nNumParts++]);
            break;
        case Sim::kSIMPARTS_MAP_LL:
            FillInTextureBlendInfo(Character::kSIM_HAIR_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_HAT_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_ADDON_UPPER_BODY_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_FACIALFEATURE_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_GLASSES_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_NECKLACE_EARRING_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_ARM_ACCESSORY_TSC6, bInGame, &textureInfo[nNumParts++]);
            FillInTextureBlendInfo(Character::kSIM_BELT_TSC6, bInGame, &textureInfo[nNumParts++]);
            break;
        case Sim::kSIMPARTS_MAP_LR:
            FillInTextureBlendInfo(Character::kSIM_LOWERBODY_TSC6, bInGame, &textureInfo[nNumParts++]);
            break;
    }

    return nNumParts;
}

unsigned int CasSimDescription::GetTattooTextureInfo(Sim::eSimPartsMapLocation loc,
                                                     TextureBlendInfo* textureInfo,
                                                     bool bInGame) const
{
    switch (loc)
    {
        case Sim::kSIMPARTS_MAP_UL:
            textureInfo->bodyPart = m_bodyPartSleeves.GetType();
            textureInfo->destRect = m_bodyPartSleeves.GetLayoutMapRect();
            textureInfo->nQuadrantNumber = m_bodyPartSleeves.GetLayoutMapNumber();
            textureInfo->nTextureID = CasUtils::GetGameStateTextureID(
                m_pBodyData->tattoos[Sim::kTATTOO_ARM][m_nTattooIndex[Sim::kTATTOO_ARM]].texture, bInGame);
            textureInfo->nReflectionMaskID = 0;

            textureInfo[1].bodyPart = m_bodyPartHead.GetType();
            textureInfo[1].destRect = m_bodyPartHead.GetLayoutMapRect();
            textureInfo[1].nQuadrantNumber = m_bodyPartHead.GetLayoutMapNumber();
            textureInfo[1].nTextureID = CasUtils::GetGameStateTextureID(
                m_pBodyData->tattoos[Sim::kTATTOO_FACE][m_nTattooIndex[Sim::kTATTOO_FACE]].texture, bInGame);
            textureInfo[1].nReflectionMaskID = 0;
            return 2;

        case Sim::kSIMPARTS_MAP_UR:
            textureInfo->bodyPart = m_bodyPartTorso.GetType();
            textureInfo->destRect = m_bodyPartTorso.GetLayoutMapRect();
            textureInfo->nQuadrantNumber = m_bodyPartTorso.GetLayoutMapNumber();
            textureInfo->nTextureID = CasUtils::GetGameStateTextureID(
                m_pBodyData->tattoos[Sim::kTATTOO_TORSO][m_nTattooIndex[Sim::kTATTOO_TORSO]].texture, bInGame);
            textureInfo->nReflectionMaskID = 0;
            return 1;

        case Sim::kSIMPARTS_MAP_LL:
            break;

        case Sim::kSIMPARTS_MAP_LR:
            textureInfo->bodyPart = m_bodyPartLowerBody.GetType();
            textureInfo->destRect = m_bodyPartLowerBody.GetLayoutMapRect();
            textureInfo->nQuadrantNumber = m_bodyPartLowerBody.GetLayoutMapNumber();
            textureInfo->nTextureID = CasUtils::GetGameStateTextureID(
                m_pBodyData->tattoos[Sim::kTATTOO_LOWER_BODY][m_nTattooIndex[Sim::kTATTOO_LOWER_BODY]].texture,
                bInGame);
            textureInfo->nReflectionMaskID = 0;
            return 1;
    }

    return 0;
}

EString CasSimDescription::GetCompositeTextureBaseName() const
{
    EString strBaseName;
    strBaseName.Format("%S_%S", m_firstName, m_lastName);
    strBaseName.MakeLegalSymbolName();
    return strBaseName;
}

EString CasSimDescription::GetCompositeTextureName(const char* szBaseName, Sim::eSimPartsMapLocation quadrant) const
{
    EString strName;
    switch (quadrant)
    {
        case Sim::kSIMPARTS_MAP_UR:
            strName.Format("%s_cur_%s", GetTypeCode(), szBaseName);
            break;
        case Sim::kSIMPARTS_MAP_LL:
            strName.Format("%s_cll_%s", GetTypeCode(), szBaseName);
            break;
        case Sim::kSIMPARTS_MAP_LR:
            strName.Format("%s_clr_%s", GetTypeCode(), szBaseName);
            break;
        case Sim::kSIMPARTS_MAP_UL:
        default:
            strName.Format("%s_cul_%s", GetTypeCode(), szBaseName);
            break;
    }

    return strName;
}

unsigned int CasSimDescription::GetCompositeTextureID(const char* szBaseName, Sim::eSimPartsMapLocation quadrant) const
{
    EString strName = GetCompositeTextureName(szBaseName, quadrant);
    return EResourceManager::CalcId(strName.c_str(), true);
}

unsigned int CasSimDescription::GetModelID(Character::eBodyPart bodyPart) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]->GetModelID(); }

unsigned int CasSimDescription::GetTextureID(Character::eBodyPart bodyPart, bool bLowRes) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]->GetTextureID(bLowRes); }

unsigned int CasSimDescription::GetSkinTexturesDatasetID(bool bLowRes) const
{
    if (m_nSkinColor < kNumSkinColors)
    {
        char szSkinName[256];
        Sprintf(szSkinName, "%s_sk_%s", GetTypeCode(), GetSkinColorName());
        return CasUtils::GetGameStateTextureID(szSkinName, bLowRes);
    }
    return 0;
}

unsigned char CasSimDescription::GetNumPossibleModelCodes(Character::eBodyPart bodyPart) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]->GetNumPossibleModelCodes(); }

unsigned char CasSimDescription::GetNumPossibleStyles(Character::eBodyPart bodyPart,
                                                      unsigned char nModelCodeIndex) const
{ return m_pBodyPart[GetBodyPartIndex(bodyPart)]->GetNumPossibleStyles(nModelCodeIndex); }

unsigned int CasSimDescription::GetValidClothingSetIndexes(
    Character::eBodyPart bodyPart,
    eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l)
{
    l.clear();
    unsigned char bodyPartIndex = CasUtils::GetBodyPartDBIndex(bodyPart);
    if (bodyPartIndex == Character::kINVALID_BODY_PART)
    {
        return 0;
    }
    return m_pBodyPart[bodyPartIndex]->GetValidClothingSetIndexes(l);
}

unsigned int CasSimDescription::GetValidTattooIndexes(Sim::eTattooLocation tattooTextureIndex,
                                                      eastl::vector<Sim::ClothingSetIndexInfo, eastl::allocator>& l)
{
    unsigned int numParts = 0;
    bool bIsMale = GetFlag(kCharacterFlagMale);
    unsigned char numOptions = m_pBodyData->tattoos[tattooTextureIndex].size();
    bool bUseArchetype = CasUtils::UseArchetype();
    unsigned char nNudeIndex =
        s_nudeTattooIndex[tattooTextureIndex][bIsMale ? Character::kSimMale : Character::kSimFemale];

    if (nNudeIndex < numOptions)
    {
        Sim::ClothingSetIndexInfo info;
        info.m_nClothingSetIndex = nNudeIndex;
        info.m_nClothingItemInstanceID = 0;
        info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
        info.m_nIconTextureID = CasUtils::GetNoneIconTextureID();
        l.push_back(info);
        numParts = 1;
    }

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

    for (unsigned char i = 0; i < numOptions; i++)
    {
        const Sim::BodyPartTextureTSC6* pTattooSetData = &m_pBodyData->tattoos[tattooTextureIndex][i];
        if (i == nNudeIndex)
        {
            continue;
        }

        if ((!bUseArchetype || _globals.Cheats.m_cheatEnableClothingCatalog ||
             (pTattooSetData->flags & Sim::kBodyPartFlagInCatalog)) &&
            (bUseArchetype || (short)(((pTattooSetData->flags & Sim::kBodyPartFlagRequirementMask) >>
                                       Sim::kBodyPartFlagRequirementShift) *
                                      Neighbor::kSkillPointsPerLevel) <= nCurrentCreativitySkill))
        {
            Sim::ClothingSetIndexInfo info;
            info.m_nClothingSetIndex = i;
            info.m_nClothingItemInstanceID = 0;
            info.m_nFlags = Sim::ClothingSetIndexInfo::kFlagUndeletable;
            info.m_nIconTextureID = pTattooSetData->textureIcon;
            l.push_back(info);
            numParts++;
        }
    }

    return numParts;
}

void CasSimDescription::Randomize(Character::eSpecies species, bool bPreserveName, bool bRandomizeClothing)
{
    bool bMale = false;
    unsigned short savedFirstName[kMaxNameLength];
    unsigned short savedLastName[kMaxNameLength];
    switch (species)
    {
        case Character::kSimMale:
            bMale = true;
            break;
        case Character::kSimFemale:
            bMale = false;
            break;
        default:
            bMale = (rand() % 2) == 0;
            break;
    }

    if (bPreserveName)
    {
        ewcsncpy(savedFirstName, m_firstName, kMaxNameLength);
        ewcsncpy(savedLastName, m_lastName, kMaxNameLength);
        ClearSim(bMale, false, true);
        ewcsncpy(m_firstName, savedFirstName, kMaxNameLength);
        ewcsncpy(m_lastName, savedLastName, kMaxNameLength);
    }
    else
    {
        ClearSim(bMale, false, true);
    }

    int nNumSkinColors = kNumSkinColors;
    SkinColor() = rand() % nNumSkinColors;
    m_bodyPartHair.SetToRandom(100);
    m_bodyPartFacialFeature.SetToRandom(50);

    if (bRandomizeClothing)
    {
        m_bodyPartTorso.SetToRandom(100);
        m_bodyPartSleeves.SwitchToMatchTorsoSettings();
        m_bodyPartLowerBody.SetToRandom(100);
        m_bodyPartShoes.SetToRandom(100);
        m_bodyPartHat.SetToRandom(25);
        m_bodyPartGlasses.SetToRandom(25);
        m_bodyPartNecklaceEarring.SetToRandom(25);
        m_bodyPartArmAccessory.SetToRandom(10);
        m_bodyPartBelt.SetToRandom(25);
        m_bodyPartAddonUpperBody.SetToRandom(10);
        m_bodyPartAddonLowerBody.SetToRandom(10);
    }

    BodyType() = Sim::kBODYTYPE_NORMAL;
    if (rand() % 100 < 25)
    {
        BodyType() = Sim::kBODYTYPE_SKINNY;
    }

    SetBodyTypeMorphValues();

    for (unsigned int i = Sim::kMORPH_TARGET_REGION_SIM_START; i <= Sim::kMORPH_TARGET_REGION_SIM_END; i++)
    {
        Sim::eMorphTargetRegion morphRegion = (Sim::eMorphTargetRegion)i;
        float fBlendedMorphVal =
            MorphTargetParam::Instance()->GetMorphValRange(GetSpecies(), morphRegion) * Effects::Rand2f() +
            MorphTargetParam::Instance()->GetMorphValStart(GetSpecies(), morphRegion);
        SetMorphTargetValue(morphRegion, fBlendedMorphVal);
    }

    ChoosePersonalityTraits();
    Verify();
}

void CasSimDescription::ChoosePersonalityTraits()
{
    unsigned char randomSign = rand() % kNumZodiacSigns;
    for (unsigned char i = 0; i < kNumPersonalityTraits; i++)
    {
        m_nPersonalityVal[i] = zodiacPersonalityValues[randomSign][i];
    }
}

void CasSimDescription::SwitchToFirstAvailableStyle(Character::eBodyPart bodyPart)
{ m_pBodyPart[GetBodyPartIndex(bodyPart)]->SwitchToFirstAvailableStyle(); }

void CasSimDescription::AdjustToLegalStyle(Character::eBodyPart bodyPart)
{ m_pBodyPart[GetBodyPartIndex(bodyPart)]->AdjustToLegalStyle(); }

void CasSimDescription::SetBodyTypeMorphValues()
{
    if (GetBodyType() >= Sim::kBODYTYPE_END)
    {
        AssertWithInfo("Invalid body type");
        return;
    }

    LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), Sim::kLATTICE_MORPH_REGION_SIM_TORSO, (Sim::eBodyType)m_nBodyType);
    LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), Sim::kLATTICE_MORPH_REGION_SIM_ARMS, (Sim::eBodyType)m_nBodyType);
    LatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS) = LatticeParam::Instance()->GetMorphValForBodyType(
        GetSpecies(), Sim::kLATTICE_MORPH_REGION_SIM_LEGS, (Sim::eBodyType)m_nBodyType);
}

void CasSimDescription::InitializeToDefaultCostume(bool bMale)
{
    ClearSim(bMale, false, true);
    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
    {
        m_pBodyPart[(unsigned char)(bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN)]->SetToDefault(bMale);
    }
}

void CasSimDescription::RemoveClothesForTattoo()
{
    for (unsigned char bodyPart = Character::kSIM_CLOTHING_BEGIN_TSC6; bodyPart < Character::kSIM_CLOTHING_END;
         bodyPart++)
    {
        m_pBodyPart[(unsigned char)(bodyPart - Character::kSIM_BODY_PARTS_TSC6_BEGIN)]->SetToNude(
            GetFlag(kCharacterFlagMale));
    }
}

BitFlags<unsigned int> CasSimDescription::Degrade(Character::eBodyPart bodyPart)
{
    SimBodyPart* pSimBodyPart = m_pBodyPart[GetBodyPartIndex(bodyPart)];
    BitFlags<unsigned int> nDegRepResult = pSimBodyPart->Degrade();
    if (nDegRepResult)
    {
        ClothingItem* pClothingItem = pSimBodyPart->GetClothingItem();
        if (pClothingItem)
        {
            pClothingItem->CopyFromSimBodyPart(pSimBodyPart);
        }

        pSimBodyPart->SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
        pSimBodyPart->SetIsDamaged(true);
    }

    return nDegRepResult;
}

BitFlags<unsigned int> CasSimDescription::Repair(Character::eBodyPart bodyPart)
{
    SimBodyPart* pSimBodyPart = m_pBodyPart[GetBodyPartIndex(bodyPart)];
    BitFlags<unsigned int> nDegRepResult = pSimBodyPart->Repair();
    pSimBodyPart->SetIsDamaged(false);

    ClothingItem* pClothingItem = pSimBodyPart->GetClothingItem();
    if (pClothingItem)
    {
        pClothingItem->CopyFromSimBodyPart(pSimBodyPart);
        pClothingItem->SetCurrentHitPoints(pSimBodyPart->GetHitPointsPerDegradationState());
        pClothingItem->SetIsDamaged(false);
    }

    return nDegRepResult;
}

BitFlags<unsigned int> CasSimDescription::DegradeSkin()
{
    BitFlags<unsigned int> nDegRepResult(0);
    if (m_nSkinDegradationState + 1 < m_pBodyPartTypeInfoTable->skinNumDegradationStates)
    {
        m_nSkinDegradationState = m_nSkinDegradationState + 1;
        nDegRepResult.setFlag(Sim::kDegRepResultDegradationStateChanged, true);
    }
    return nDegRepResult;
}

BitFlags<unsigned int> CasSimDescription::RepairSkin()
{
    BitFlags<unsigned int> nDegRepResult(0);
    if (m_nSkinDegradationState > 0)
    {
        m_nSkinDegradationState = m_nSkinDegradationState - 1;
        nDegRepResult.setFlag(Sim::kDegRepResultDegradationStateChanged, true);
    }
    return nDegRepResult;
}

bool CasSimDescription::UseDyesForTextureVariation(Character::eBodyPart bodyPart)
{
    if (PlanManager::cheatIgnoreRequirements)
    {
        return false;
    }

    unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
    if (!(m_pBodyPart[bodyPartIndex]->Flags() & Sim::kBodyPartFlagDyeable))
    {
        return false;
    }

    bool bUsingArchetype = CasUtils::UseArchetype();
    return !bUsingArchetype;
}

char* CasSimDescription::GetBodyPartName(Character::eBodyPart bodyPart) const
{ return m_pBodyPartTypeInfoTable->bodyPartTypeInfo[GetBodyPartIndex(bodyPart)].name; }

unsigned char CasSimDescription::GetBodyPartIndex(Character::eBodyPart bodyPart) const
{ return CasUtils::GetBodyPartIndex(bodyPart); }

unsigned char CasSimDescription::GetAdjacentIndex(const CasEventChangeCharacter& event, bool bNext)
{
    signed char modifier = 1;
    if (!bNext)
    {
        modifier = -1;
    }

    unsigned char minIndex = 0;
    unsigned char maxIndex = 0;
    unsigned char curIndex = 0;

    switch (event.GetPart())
    {
        case CasEventChangeCharacter::INNER_LAYER_TORSO:
        case CasEventChangeCharacter::LOWERBODY:
        case CasEventChangeCharacter::SHOES:
        case CasEventChangeCharacter::HAIR:
        case CasEventChangeCharacter::HEAD:
        case CasEventChangeCharacter::FACIAL_FEATURE:
        case CasEventChangeCharacter::HAT:
        case CasEventChangeCharacter::GLASSES:
        case CasEventChangeCharacter::ARM_ACCESSORY:
        case CasEventChangeCharacter::NECKLACE_EARRING:
        case CasEventChangeCharacter::BELT:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleClothingSets() - 1;
            curIndex = m_pBodyPart[bodyPartIndex]->GetClothingSetIndex();
            break;
        }

        case CasEventChangeCharacter::HAIR_MODEL_CODE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            curIndex = m_pBodyPart[bodyPartIndex]->ModelCodeIndex();
            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleModelCodes() - 1;

            unsigned char curTempIndex = EWRAP(curIndex + modifier, 0, maxIndex);
            const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
            while (pClothingSetData && curTempIndex != curIndex &&
                   curIndex != SimBodyPartHair::kHairBottomModelCodeIndex)
            {
                if (curTempIndex == SimBodyPartHair::kHairBottomModelCodeIndex)
                {
                    curTempIndex = EWRAP(curTempIndex + modifier, 0, maxIndex);
                    continue;
                }

                unsigned char curModelIndex =
                    m_pBodyPart[bodyPartIndex]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                        curTempIndex, m_pBodyPart[bodyPartIndex]->StyleIndex());
                if (pClothingSetData->models[curModelIndex] != 0)
                {
                    return curTempIndex;
                }

                curTempIndex = EWRAP(curTempIndex + modifier, 0, maxIndex);
            }

            return curIndex;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_TEXTURE:
        case CasEventChangeCharacter::LOWERBODY_TEXTURE:
        case CasEventChangeCharacter::SHOES_TEXTURE:
        case CasEventChangeCharacter::HAIR_TEXTURE:
        case CasEventChangeCharacter::FACIAL_FEATURE_TEXTURE:
        case CasEventChangeCharacter::HAT_TEXTURE:
        case CasEventChangeCharacter::GLASSES_TEXTURE:
        case CasEventChangeCharacter::ARM_ACCESSORY_TEXTURE:
        case CasEventChangeCharacter::NECKLACE_EARRING_TEXTURE:
        case CasEventChangeCharacter::BELT_TEXTURE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            curIndex = m_pBodyPart[bodyPartIndex]->TextureIndex();
            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleTextureVariations() - 1;

            if (!UseDyesForTextureVariation(bodyPart))
            {
                break;
            }

            InventoryItems* pInventory = CasUtils::GetCASInventory();
            if (!pInventory)
            {
                break;
            }

            signed short nDyesInInventory[Sim::kDYE_COLOR_COUNT];
            pInventory->GetDyesInInventory(nDyesInInventory);

            unsigned char curTempIndex = EWRAP(curIndex + modifier, 0, maxIndex);
            while (curTempIndex != curIndex)
            {
                signed short nDyesRequired[Sim::kDYE_COLOR_COUNT];
                m_pBodyPart[bodyPartIndex]->GetRequiredDyesForTextureVariation(curTempIndex, nDyesRequired);

                bool bHasDyes = true;
                for (signed short color = 1; bHasDyes && color < Sim::kDYE_COLOR_COUNT; color++)
                {
                    if (nDyesRequired[color] > nDyesInInventory[color])
                    {
                        bHasDyes = false;
                    }
                }

                if (bHasDyes)
                {
                    return curTempIndex;
                }

                curTempIndex = EWRAP(curTempIndex + modifier, 0, maxIndex);
            }

            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_SLEEVE_STYLE:
        case CasEventChangeCharacter::LOWERBODY_LEG_STYLE:
        case CasEventChangeCharacter::HAIR_STYLE:
        case CasEventChangeCharacter::FACIAL_FEATURE_STYLE:
        case CasEventChangeCharacter::HAT_STYLE:
        case CasEventChangeCharacter::ARM_ACCESSORY_STYLE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            curIndex = m_pBodyPart[bodyPartIndex]->StyleIndex();
            maxIndex =
                m_pBodyPart[bodyPartIndex]->GetNumPossibleStyles(m_pBodyPart[bodyPartIndex]->ModelCodeIndex()) - 1;

            const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
            unsigned char curTempIndex = EWRAP(curIndex + modifier, 0, maxIndex);
            while (pClothingSetData && curTempIndex != curIndex)
            {
                if (pClothingSetData->models[curTempIndex] != 0)
                {
                    return curTempIndex;
                }

                curTempIndex = EWRAP(curTempIndex + modifier, 0, maxIndex);
            }

            return curIndex;
        }

        case CasEventChangeCharacter::TATTOO_ARM:
        case CasEventChangeCharacter::TATTOO_TORSO:
        case CasEventChangeCharacter::TATTOO_LOWER_BODY:
        case CasEventChangeCharacter::TATTOO_FACE:
        {
            Sim::eTattooLocation tattooLocation = CasEventChangeCharacter::GetTattooLocation(event.GetPart());
            maxIndex = CasUtils::GetNumTattooTextures(GetFlag(kCharacterFlagMale), tattooLocation) - 1;
            curIndex = m_nTattooIndex[tattooLocation];
            break;
        }

        case CasEventChangeCharacter::BODY_TYPE:
            return m_nBodyType == Sim::kBODYTYPE_NORMAL;
        case CasEventChangeCharacter::SKIN_COLOR:
            curIndex = m_nSkinColor;
            minIndex = 0;
            maxIndex = kNumSkinColors - 1;
            break;
        default:
            break;
    }

    return EWRAP(curIndex + modifier, minIndex, maxIndex);
}

void CasSimDescription::HandleEventChangeCharacter(const CasEventChangeCharacter& event,
                                                   unsigned char& oldIndex,
                                                   unsigned char& newIndex)
{
    static unsigned char snInitialTextureIndex = 0;
    oldIndex = 0;
    newIndex = 0;
    signed short nClothingItemInstanceID = 0;

    switch (event.GetChangeType())
    {
        case CasEventChangeCharacter::SET:
            newIndex = event.GetNewIndex();
            break;
        case CasEventChangeCharacter::WEAR_CLOTHING_INSTANCE:
            nClothingItemInstanceID = event.GetNewIndex();
            break;
        case CasEventChangeCharacter::NEXT:
            newIndex = GetAdjacentIndex(event, true);
            break;
        case CasEventChangeCharacter::PREVIOUS:
            newIndex = GetAdjacentIndex(event, false);
            break;
        default:
            return;
    }

    switch (event.GetPart())
    {
        case CasEventChangeCharacter::INNER_LAYER_TORSO:
        case CasEventChangeCharacter::LOWERBODY:
        case CasEventChangeCharacter::SHOES:
        case CasEventChangeCharacter::HEAD:
        case CasEventChangeCharacter::HAT:
        case CasEventChangeCharacter::GLASSES:
        case CasEventChangeCharacter::ARM_ACCESSORY:
        case CasEventChangeCharacter::NECKLACE_EARRING:
        case CasEventChangeCharacter::BELT:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            oldIndex = m_pBodyPart[bodyPartIndex]->GetClothingSetIndex();

            bool bWoreClothingItem = false;
            if (event.GetChangeType() == CasEventChangeCharacter::WEAR_CLOTHING_INSTANCE)
            {
                snInitialTextureIndex = m_pBodyPart[bodyPartIndex]->TextureIndex();
                bWoreClothingItem =
                    WearClothingItem(bodyPartIndex, CasUtils::GetCASNeighborID(), nClothingItemInstanceID);
            }

            if (!bWoreClothingItem)
            {
                ClothingItem* pClothingItem = m_pBodyPart[bodyPartIndex]->GetClothingItem();
                if (pClothingItem)
                {
                    pClothingItem->SetNeighborID(0);
                    m_pBodyPart[bodyPartIndex]->SetClothingItem(NULL);
                }

                m_pBodyPart[bodyPartIndex]->SetClothingSetIndex(newIndex);
                snInitialTextureIndex = 0;
                m_pBodyPart[bodyPartIndex]->TextureIndex() = 0;
                m_pBodyPart[bodyPartIndex]->SwitchToFirstAvailableDegradationStage();
            }
            break;
        }

        case CasEventChangeCharacter::HAIR:
        case CasEventChangeCharacter::FACIAL_FEATURE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            oldIndex = m_pBodyPart[bodyPartIndex]->GetClothingSetIndex();
            snInitialTextureIndex = m_pBodyPart[bodyPartIndex]->TextureIndex();
            m_pBodyPart[bodyPartIndex]->SetClothingSetIndex(newIndex);
            m_pBodyPart[bodyPartIndex]->SwitchToFirstAvailableStyle();
            break;
        }

        case CasEventChangeCharacter::HAIR_MODEL_CODE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            oldIndex = m_pBodyPart[bodyPartIndex]->ModelCodeIndex();
            if (event.GetChangeType() == CasEventChangeCharacter::SET)
            {
                m_pBodyPart[bodyPartIndex]->ModelCodeIndex() = newIndex;
                m_pBodyPart[bodyPartIndex]->ModelIndex() =
                    m_pBodyPart[bodyPartIndex]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                        m_pBodyPart[bodyPartIndex]->ModelCodeIndex(), m_pBodyPart[bodyPartIndex]->StyleIndex());
            }
            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_TEXTURE:
        case CasEventChangeCharacter::LOWERBODY_TEXTURE:
        case CasEventChangeCharacter::SHOES_TEXTURE:
        case CasEventChangeCharacter::HAIR_TEXTURE:
        case CasEventChangeCharacter::FACIAL_FEATURE_TEXTURE:
        case CasEventChangeCharacter::HAT_TEXTURE:
        case CasEventChangeCharacter::GLASSES_TEXTURE:
        case CasEventChangeCharacter::ARM_ACCESSORY_TEXTURE:
        case CasEventChangeCharacter::NECKLACE_EARRING_TEXTURE:
        case CasEventChangeCharacter::BELT_TEXTURE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            oldIndex = m_pBodyPart[bodyPartIndex]->TextureIndex();
            if (event.GetChangeType() != CasEventChangeCharacter::SET)
            {
                break;
            }

            m_pBodyPart[bodyPartIndex]->TextureIndex() = newIndex;
            if (oldIndex == newIndex || !UseDyesForTextureVariation(bodyPart))
            {
                break;
            }

            InventoryItems* pInventory = CasUtils::GetCASInventory();
            if (!pInventory)
            {
                break;
            }

            signed short nOldDyesRequired[Sim::kDYE_COLOR_COUNT];
            m_pBodyPart[bodyPartIndex]->GetRequiredDyesForTextureVariation(oldIndex, nOldDyesRequired);
            for (signed short color = 1; color < Sim::kDYE_COLOR_COUNT; color++)
            {
                if (nOldDyesRequired[color] > 0 && oldIndex != snInitialTextureIndex)
                {
                    pInventory->AddTokenItem(pInventory->GetDyeTokenID((Sim::eDyeColor)color), nOldDyesRequired[color]);
                }
            }

            signed short nDyesRequired[Sim::kDYE_COLOR_COUNT];
            m_pBodyPart[bodyPartIndex]->GetRequiredDyesForTextureVariation(newIndex, nDyesRequired);
            for (signed short color = 1; color < Sim::kDYE_COLOR_COUNT; color++)
            {
                if (nDyesRequired[color] > 0 && newIndex != snInitialTextureIndex)
                {
                    pInventory->RemoveTokenItem(pInventory->GetDyeTokenID((Sim::eDyeColor)color), nDyesRequired[color]);
                }
            }

            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_DEGRADATION:
        case CasEventChangeCharacter::LOWERBODY_DEGRADATION:
        case CasEventChangeCharacter::SHOES_DEGRADATION:
        case CasEventChangeCharacter::HAIR_DEGRADATION:
        case CasEventChangeCharacter::FACIAL_FEATURE_DEGRADATION:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            switch (event.GetChangeType())
            {
                case CasEventChangeCharacter::NEXT:
                    m_pBodyPart[bodyPartIndex]->Degrade();
                    break;
                case CasEventChangeCharacter::PREVIOUS:
                    m_pBodyPart[bodyPartIndex]->Repair();
                    break;
            }
            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_SLEEVE_STYLE:
        case CasEventChangeCharacter::LOWERBODY_LEG_STYLE:
        case CasEventChangeCharacter::HAIR_STYLE:
        case CasEventChangeCharacter::FACIAL_FEATURE_STYLE:
        case CasEventChangeCharacter::HAT_STYLE:
        case CasEventChangeCharacter::ARM_ACCESSORY_STYLE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(event.GetPart());
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            oldIndex = m_pBodyPart[bodyPartIndex]->StyleIndex();
            if (event.GetChangeType() == CasEventChangeCharacter::SET && oldIndex != newIndex)
            {
                m_pBodyPart[bodyPartIndex]->StyleIndex() = newIndex;
                m_pBodyPart[bodyPartIndex]->ModelIndex() =
                    m_pBodyPart[bodyPartIndex]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                        m_pBodyPart[bodyPartIndex]->ModelCodeIndex(), m_pBodyPart[bodyPartIndex]->StyleIndex());
                m_pBodyPart[bodyPartIndex]->ModelCodeIndex() =
                    m_pBodyPart[bodyPartIndex]->CalculateModelCodeIndexFromModelIndex(
                        m_pBodyPart[bodyPartIndex]->ModelIndex());
            }
            break;
        }

        case CasEventChangeCharacter::TATTOO_ARM:
        case CasEventChangeCharacter::TATTOO_TORSO:
        case CasEventChangeCharacter::TATTOO_LOWER_BODY:
        case CasEventChangeCharacter::TATTOO_FACE:
        {
            Sim::eTattooLocation tattooLocation = CasEventChangeCharacter::GetTattooLocation(event.GetPart());
            oldIndex = m_nTattooIndex[tattooLocation];
            if (event.GetChangeType() == CasEventChangeCharacter::SET)
            {
                m_nTattooIndex[tattooLocation] = newIndex;
            }
            break;
        }

        case CasEventChangeCharacter::BODY_TYPE:
            oldIndex = m_nBodyType;
            if (event.GetChangeType() == CasEventChangeCharacter::SET)
            {
                m_nBodyType = newIndex;
            }
            break;
        case CasEventChangeCharacter::SKIN_COLOR:
            oldIndex = m_nSkinColor;
            if (event.GetChangeType() == CasEventChangeCharacter::SET)
            {
                m_nSkinColor = newIndex;
            }
            break;
        default:
            return;
    }

    Verify();
}

bool CasSimDescription::ChangeEventTypeHasMoreThanOneOption(CasEventChangeCharacter::CharacterPart nSimPart)
{
    unsigned char maxIndex = 0;
    switch (nSimPart)
    {
        case CasEventChangeCharacter::INNER_LAYER_TORSO:
        case CasEventChangeCharacter::LOWERBODY:
        case CasEventChangeCharacter::SHOES:
        case CasEventChangeCharacter::HAIR:
        case CasEventChangeCharacter::HEAD:
        case CasEventChangeCharacter::FACIAL_FEATURE:
        case CasEventChangeCharacter::HAT:
        case CasEventChangeCharacter::GLASSES:
        case CasEventChangeCharacter::ARM_ACCESSORY:
        case CasEventChangeCharacter::NECKLACE_EARRING:
        case CasEventChangeCharacter::BELT:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(nSimPart);
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleClothingSets();
            break;
        }

        case CasEventChangeCharacter::HAIR_MODEL_CODE:
        {
            if (GetFlag(kCharacterFlagMale))
            {
                maxIndex = 1;
                break;
            }

            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(nSimPart);
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            unsigned char curIndex = m_pBodyPart[bodyPartIndex]->ModelCodeIndex();

            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleModelCodes() - 1;
            unsigned char maxTempIndex = maxIndex - 1;
            unsigned char curTempIndex = EWRAP(curIndex + 1, 0, maxIndex);
            const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
            while (pClothingSetData && curTempIndex != curIndex &&
                   curIndex != SimBodyPartHair::kHairBottomModelCodeIndex)
            {
                if (curTempIndex == SimBodyPartHair::kHairBottomModelCodeIndex)
                {
                    curTempIndex = EWRAP(curTempIndex + 1, 0, maxIndex);
                    continue;
                }

                unsigned char curModelIndex =
                    m_pBodyPart[bodyPartIndex]->CalculateModelIndexFromModelCodeIndexAndStyleIndex(
                        curTempIndex, m_pBodyPart[bodyPartIndex]->StyleIndex());
                if (pClothingSetData->models[curModelIndex] == 0)
                {
                    maxTempIndex--;
                }

                curTempIndex = EWRAP(curTempIndex + 1, 0, maxIndex);
            }

            maxIndex = maxTempIndex + 1;
            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_TEXTURE:
        case CasEventChangeCharacter::LOWERBODY_TEXTURE:
        case CasEventChangeCharacter::SHOES_TEXTURE:
        case CasEventChangeCharacter::HAIR_TEXTURE:
        case CasEventChangeCharacter::FACIAL_FEATURE_TEXTURE:
        case CasEventChangeCharacter::HAT_TEXTURE:
        case CasEventChangeCharacter::GLASSES_TEXTURE:
        case CasEventChangeCharacter::ARM_ACCESSORY_TEXTURE:
        case CasEventChangeCharacter::NECKLACE_EARRING_TEXTURE:
        case CasEventChangeCharacter::BELT_TEXTURE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(nSimPart);
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            maxIndex = m_pBodyPart[bodyPartIndex]->GetNumPossibleTextureVariations() - 1;
            unsigned char maxTempIndex = maxIndex;

            if (UseDyesForTextureVariation(bodyPart))
            {
                InventoryItems* pInventory = CasUtils::GetCASInventory();
                if (!pInventory)
                {
                    break;
                }

                signed short nDyesInInventory[Sim::kDYE_COLOR_COUNT];
                pInventory->GetDyesInInventory(nDyesInInventory);

                unsigned char curIndex = m_pBodyPart[bodyPartIndex]->TextureIndex();
                unsigned char curTempIndex = EWRAP(curIndex + 1, 0, maxIndex);
                const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
                while (pClothingSetData && curTempIndex != curIndex)
                {
                    signed short nDyesRequired[Sim::kDYE_COLOR_COUNT];
                    m_pBodyPart[bodyPartIndex]->GetRequiredDyesForTextureVariation(curTempIndex, nDyesRequired);

                    bool bHasDyes = true;
                    for (signed short color = 1; bHasDyes && color < Sim::kDYE_COLOR_COUNT; color++)
                    {
                        if (nDyesRequired[color] > nDyesInInventory[color])
                        {
                            bHasDyes = false;
                        }
                    }

                    if (!bHasDyes)
                    {
                        maxTempIndex--;
                    }

                    curTempIndex = EWRAP(curTempIndex + 1, 0, maxIndex);
                }
            }

            maxIndex = maxTempIndex + 1;
            break;
        }

        case CasEventChangeCharacter::INNER_LAYER_TORSO_TORSO_STYLE:
        case CasEventChangeCharacter::INNER_LAYER_TORSO_SLEEVE_STYLE:
        case CasEventChangeCharacter::LOWERBODY_LEG_STYLE:
            return false;

        case CasEventChangeCharacter::FACIAL_FEATURE_STYLE:
        case CasEventChangeCharacter::HAT_STYLE:
        case CasEventChangeCharacter::ARM_ACCESSORY_STYLE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(nSimPart);
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            unsigned char curIndex = m_pBodyPart[bodyPartIndex]->StyleIndex();

            maxIndex =
                m_pBodyPart[bodyPartIndex]->GetNumPossibleStyles(m_pBodyPart[bodyPartIndex]->ModelCodeIndex()) - 1;
            const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
            if (pClothingSetData->models.size() == 0)
            {
                maxIndex = 1;
                break;
            }

            unsigned char maxTempIndex = maxIndex;
            unsigned char curTempIndex = EWRAP(curIndex + 1, 0, maxIndex);
            while (pClothingSetData && curTempIndex != curIndex)
            {
                if (pClothingSetData->models[curTempIndex] == 0)
                {
                    maxTempIndex--;
                }

                curTempIndex = EWRAP(curTempIndex + 1, 0, maxIndex);
            }

            maxIndex = maxTempIndex + 1;
            break;
        }

        case CasEventChangeCharacter::HAIR_STYLE:
        {
            Character::eBodyPart bodyPart = CasEventChangeCharacter::GetBodyPart(nSimPart);
            unsigned char bodyPartIndex = GetBodyPartIndex(bodyPart);
            unsigned char curIndex = m_pBodyPart[bodyPartIndex]->StyleIndex();

            maxIndex =
                m_pBodyPart[bodyPartIndex]->GetNumPossibleStyles(m_pBodyPart[bodyPartIndex]->ModelCodeIndex()) - 1;
            const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart[bodyPartIndex]->GetClothingSetData();
            unsigned char maxTempIndex = maxIndex;
            unsigned char curTempIndex = EWRAP(curIndex + 1, 0, maxIndex);
            while (pClothingSetData && curTempIndex != curIndex)
            {
                if (pClothingSetData->models[curTempIndex] == 0)
                {
                    maxTempIndex--;
                }

                curTempIndex = EWRAP(curTempIndex + 1, 0, maxIndex);
            }

            maxIndex = maxTempIndex + 1;
            // POTENTIAL RETAIL BUG: missing break
        }

        case CasEventChangeCharacter::TATTOO_ARM:
        case CasEventChangeCharacter::TATTOO_TORSO:
        case CasEventChangeCharacter::TATTOO_LOWER_BODY:
        case CasEventChangeCharacter::TATTOO_FACE:
        {
            Sim::eTattooLocation tattooLocation = CasEventChangeCharacter::GetTattooLocation(nSimPart);
            maxIndex = CasUtils::GetNumTattooTextures(GetFlag(kCharacterFlagMale), tattooLocation);
            break;
        }

        case CasEventChangeCharacter::BODY_TYPE:
            return true;
        case CasEventChangeCharacter::SKIN_COLOR:
            maxIndex = kNumSkinColors;
            break;
        default:
            break;
    }

    return maxIndex > 1;
}

bool CasSimDescription::ChangeToCostume(const char* szCostumeName)
{
    const Sim::CostumesTSC6* pCostumeData = CasUtils::GetCostumeData(szCostumeName);
    if (!pCostumeData)
    {
        return false;
    }

    const VECTOR<char*>* pNames =
        GetFlag(kCharacterFlagMale) ? &pCostumeData->maleClothingSets : &pCostumeData->femaleClothingSets;

    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END_DB; bodyPart++)
    {
        unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
        if (strlen((*pNames)[bodyPartIndex]) == 0)
        {
            continue;
        }

        unsigned char nClothingSetIndex = CasUtils::GetClothingSetIndexByName(
            GetFlag(kCharacterFlagMale), (Character::eBodyPart)bodyPart, (*pNames)[bodyPartIndex]);
        m_pBodyPart[bodyPartIndex]->SetClothingSetIndex(nClothingSetIndex);
        m_pBodyPart[bodyPartIndex]->SwitchToFirstAvailableDegradationStage();
    }

    Verify();
    return true;
}

void CasSimDescription::CreateWornClothingItemsInInventory(InventoryItems* pInventory,
                                                           short nNeighborID,
                                                           int nNumDegradations)
{
    if (!pInventory)
    {
        return;
    }

    bool bIsMale = GetFlag(kCharacterFlagMale);
    for (unsigned char bodyPart = Character::kSIM_CLOTHING_BEGIN_TSC6;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END_DB; bodyPart++)
    {
        unsigned char bodyPartIndex = GetBodyPartIndex((Character::eBodyPart)bodyPart);
        SimBodyPart* pSimBodyPart = m_pBodyPart[bodyPartIndex];
        if (pSimBodyPart->GetClothingSetIndex() == pSimBodyPart->GetNudeClothingSetIndex(bIsMale))
        {
            continue;
        }

        const char* szBodyPartName = CasUtils::GetBodyPartName((Character::eBodyPart)bodyPart);
        const char* szClothingSetName = pSimBodyPart->GetClothingSetData()->setName;
        signed short nClothingItemID = ClothingItem::FindClothingItemID(szBodyPartName, szClothingSetName);
        if (nClothingItemID <= 0)
        {
            continue;
        }

        for (int i = 0; i < nNumDegradations; i++)
        {
            pSimBodyPart->Degrade();
        }

        ClothingItem* pClothingItem = new ClothingItem(nClothingItemID, bIsMale);
        pInventory->AddItem(pClothingItem);
        pSimBodyPart->SetClothingItem(pClothingItem);
        pClothingItem->SetNeighborID(nNeighborID);
        pClothingItem->CopyFromSimBodyPart(pSimBodyPart);
    }
}

void CasSimDescription::SetAllClothingItemsFromInventory(short nNeighborID)
{
    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return;
    }

    Family* pFamily = pNeighbor->GetFamily();
    if (!pFamily)
    {
        return;
    }

    InventoryItems* pInventory = pFamily->GetInventory();
    if (!pInventory)
    {
        return;
    }

    bool bIsMale = GetFlag(kCharacterFlagMale);
    for (unsigned char bodyPart = Character::kSIM_CLOTHING_BEGIN_TSC6;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END_DB; bodyPart++)
    {
        unsigned char bodyPartIndex = GetBodyPartIndex((Character::eBodyPart)bodyPart);
        SimBodyPart* pSimBodyPart = m_pBodyPart[bodyPartIndex];
        if (pSimBodyPart->GetClothingSetIndex() == pSimBodyPart->GetNudeClothingSetIndex(bIsMale))
        {
            continue;
        }

        ClothingItem* pClothingItem = pInventory->GetClothingItem(nNeighborID, (Character::eBodyPart)bodyPart);
        if (pClothingItem && pClothingItem->IsMale() == bIsMale &&
            bodyPart == (unsigned char)pClothingItem->GetBodyPart() &&
            pClothingItem->GetClothingSetIndex() == pSimBodyPart->GetClothingSetIndex())
        {
            pClothingItem->CopyFromSimBodyPart(pSimBodyPart);
            pSimBodyPart->SetClothingItem(pClothingItem);
        }
    }
}

unsigned char CasSimDescription::GetClothingSetUIIndex(Character::eBodyPart bodyPart) const
{
    unsigned char bodyPartIndex = CasUtils::GetBodyPartDBIndex(bodyPart);
    if (bodyPartIndex == Character::kINVALID_BODY_PART)
    {
        return 0;
    }

    return m_pBodyPart[bodyPartIndex]->GetClothingSetUIIndex();
}

bool CasSimDescription::WearClothingItem(unsigned char bodyPartIndex, short nNeighborID, short nClothingItemInstanceID)
{
    if (nNeighborID <= 0)
    {
        return false;
    }
    if (bodyPartIndex < Character::kSIM_CLOTHING_BEGIN_TSC6 - Character::kSIM_BODY_PARTS_TSC6_BEGIN ||
        bodyPartIndex > Character::kSIM_BODY_PARTS_TSC6_END_DB - Character::kSIM_BODY_PARTS_TSC6_BEGIN)
    {
        return false;
    }
    if (CasUtils::UseArchetype())
    {
        return false;
    }

    InventoryItems* pInventory = CasUtils::GetCASInventory();
    if (!pInventory)
    {
        return false;
    }

    InventoryItem* pItem = pInventory->GetItemByInstanceID(nClothingItemInstanceID);
    if (!pItem)
    {
        return false;
    }

    ClothingItem* pClothingItem = NULL;
    if (pItem->IsClothing())
    {
        pClothingItem = (ClothingItem*)pItem;
    }

    if (!pClothingItem)
    {
        return false;
    }

    if (pClothingItem->IsMale() != GetFlag(kCharacterFlagMale))
    {
        return false;
    }
    if (m_pBodyPart[bodyPartIndex]->GetBodyPartIndex() != bodyPartIndex)
    {
        return false;
    }
    if (m_pBodyPart[bodyPartIndex]->GetBodyPartIndex() != bodyPartIndex)
    {
        return false;
    }

    ClothingItem* pCurrentClothingItem = m_pBodyPart[bodyPartIndex]->GetClothingItem();
    if (pCurrentClothingItem == pClothingItem)
    {
        return true;
    }

    if (pCurrentClothingItem)
    {
        pCurrentClothingItem->SetNeighborID(0);
    }

    m_pBodyPart[bodyPartIndex]->CopyFromClothingItem(pClothingItem);
    m_pBodyPart[bodyPartIndex]->SetClothingItem(pClothingItem);
    pClothingItem->SetNeighborID(nNeighborID);
    return true;
}

BitFlags<unsigned int> CasSimDescription::ApplyDamage(short nNeighborID,
                                                      const Weather::DamageEvent& damage,
                                                      short nArmorMultiplier)
{
    BitFlags<unsigned int> simDamageResult(0);
    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(nNeighborID);
    if (!pNeighbor)
    {
        return simDamageResult;
    }

    Family* pFamily = pNeighbor->GetFamily();
    if (!pFamily)
    {
        return simDamageResult;
    }

    InventoryItems* pInventory = pFamily->GetInventory();
    if (!pInventory)
    {
        return simDamageResult;
    }

    unsigned int nTotalClothingHitPoints = 0;
    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN_DB;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END_DB; bodyPart++)
    {
        unsigned char bodyPartIndex = GetBodyPartIndex((Character::eBodyPart)bodyPart);
        if (bodyPart >= Character::kSIM_CLOTHING_BEGIN_TSC6 && damage.nAmount[Weather::kDAMAGE_TYPE_SUN] > 0)
        {
            unsigned char nNumStates = m_pBodyPart[bodyPartIndex]->GetNumPossibleDegradationStates();
            unsigned char nNumStyles =
                m_pBodyPart[bodyPartIndex]->GetNumValidStyles(m_pBodyPart[bodyPartIndex]->ModelCodeIndex());
            int nCurrentTotalState = nNumStyles * nNumStates -
                                     (m_pBodyPart[bodyPartIndex]->StyleIndex() * nNumStates +
                                      m_pBodyPart[bodyPartIndex]->DegradationState()) -
                                     1;
            int nClampedState = EMAX(nCurrentTotalState, 0);
            int nHitPointsPerDegradationState = m_pBodyPart[bodyPartIndex]->GetHitPointsPerDegradationState();
            nTotalClothingHitPoints +=
                nHitPointsPerDegradationState * nClampedState + m_pBodyPart[bodyPartIndex]->GetCurrentHitPoints();
        }

        simDamageResult.setMask(m_pBodyPart[bodyPartIndex]->ApplyDamage(damage, nArmorMultiplier));
    }

    if (damage.nAmount[Weather::kDAMAGE_TYPE_SUN] > 0)
    {
        signed short nDamageReduction = 0;
        if (nTotalClothingHitPoints > m_pBodyPartTypeInfoTable->skinDamageReductionClothingHitPointThreshold)
        {
            nDamageReduction = nArmorMultiplier * 2;
        }

        signed short nActualSkinDamage = EMAX(damage.nAmount[Weather::kDAMAGE_TYPE_SUN] - nDamageReduction, 0);
        while (nActualSkinDamage > 0)
        {
            if (m_nCurrentSkinHitPoints - nActualSkinDamage <= 0)
            {
                signed short nMaxHitPoints = m_pBodyPartTypeInfoTable->skinHitPoints;
                nActualSkinDamage = nActualSkinDamage - m_nCurrentSkinHitPoints;
                BitFlags<unsigned int> nSkinDegradeResult = DegradeSkin();
                if (nSkinDegradeResult[Sim::kDegRepResultDegradationStateChanged])
                {
                    simDamageResult.setFlag(Sim::kDegRepResultDegradationStateChanged, true);
                    if (nMaxHitPoints - nActualSkinDamage > 0)
                    {
                        m_nCurrentSkinHitPoints = nMaxHitPoints - nActualSkinDamage;
                        nActualSkinDamage = 0;
                    }
                    else
                    {
                        nActualSkinDamage = nActualSkinDamage - nMaxHitPoints;
                    }
                }
                else
                {
                    nActualSkinDamage = 0;
                }
            }
            else
            {
                m_nCurrentSkinHitPoints = EMAX(m_nCurrentSkinHitPoints - nActualSkinDamage, 0);
                nActualSkinDamage = 0;
            }
        }
    }

    return simDamageResult;
}

EString CasSimDescription::GetBodyPartInfo(Character::eBodyPart bodyPart) const
{
    EString strInfo;
    SimBodyPart* pBodyPart = m_pBodyPart[GetBodyPartIndex(bodyPart)];
    strInfo.Format("%4s: C%02u/MC%02u/M%02u/S%02u/T%02u/D%02u :: (%s)/(%s)", GetBodyPartName(bodyPart),
                   pBodyPart->GetClothingSetIndex(), pBodyPart->ModelCodeIndex(), pBodyPart->ModelIndex(),
                   pBodyPart->StyleIndex(), pBodyPart->TextureIndex(), pBodyPart->DegradationState(),
                   pBodyPart->GetModelName().c_str(), pBodyPart->GetTextureName(false).c_str());
    return strInfo;
}
