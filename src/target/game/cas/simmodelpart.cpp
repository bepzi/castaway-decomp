#include "target/game/cas/simmodelpart.h"
#include "target/game/level/e_instance.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/casutils.h"
#include "common/base/core/e_vec2.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/base/core/e_vector.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

SimModelPart::SimModelPart() : m_pSimModel(NULL), m_nModelFlags(0), m_pModel(NULL), m_pBodyPart(NULL) {}

SimModelPart::~SimModelPart() { Reset(); }

void SimModelPart::Init(SimModelTSC6* pSimModel, bool bRegister)
{
    if (!pSimModel)
    {
        return;
    }

    m_pSimModel = pSimModel;
    if (bRegister)
    {
        m_pSimModel->SetSimModelPart(GetType(), this);
    }

    m_nModelFlags.setFlag(kModelFlagInitialized, true);
    Reset();
}

void SimModelPart::Reset() { DeallocateModel(); }

void SimModelPart::SetSimDescription(CasSimDescription& simDesc) { m_pBodyPart = simDesc.GetBodyPart(GetType()); }

EString SimModelPart::GetCurrentTextureName()
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return "no model";
    }

    ERTexture* pTexture = GetQuadrantTexture(GetLayoutMapNumber());
    if (!pTexture)
    {
        return "no texture";
    }

    return pTexture->GetResName();
}

unsigned int SimModelPart::GetCurrentModelID() const
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return 0;
    }
    return m_pModel->GetModel()->GetResId();
}

unsigned int SimModelPart::GetExpectedModelID() const { return m_pBodyPart->GetModelID(); }

bool SimModelPart::NeedsUpdate()
{
    if (GetCurrentModelID() != GetExpectedModelID())
    {
        return true;
    }
    return GetModelFlag(kModelFlagModified);
}

bool SimModelPart::Update(bool bUpdateModel, bool bUpdateTexture, bool bMorphAfterModelChange)
{
    if (bUpdateModel)
    {
        return ChangeModel(GetExpectedModelID(), bUpdateTexture, bMorphAfterModelChange, true);
    }
    if (bUpdateTexture)
    {
        m_pSimModel->CompositeSkinPart(GetLayoutMapNumber());
    }
    return false;
}

bool SimModelPart::ChangeModel(unsigned int nModelID, bool bUpdateTexture, bool bApplyMorph, bool)
{
    if (nModelID == 0)
    {
        if (m_pModel)
        {
            DeallocateModel();
            return true;
        }

        return false;
    }

    if (GetCurrentModelID() == nModelID)
    {
        return false;
    }

    DeallocateModel();
    SetModelFlag(kModelFlagModelAllocated, true);
    m_pModel = new EIStaticModel();
    if (m_pModel)
    {
        m_pModel->SetModel(nModelID, false, NULL, NULL);
        m_pModel->Init();

        if (m_pModel->GetModel() && m_pModel->GetModel()->IsManaged())
        {
            m_pModel->GetModel()->Detach();
        }

        if (GetModelFlag(kModelFlagMorphTargets) && ClothingSetHasMorphTargets() && m_pModel->GetModel())
        {
            m_pModel->GetModel()->AllocateMorphTargetArray(GetMaxNumMorphTargetsInAnyRegion(),
                                                           GetNumMorphTargetRegions());
        }

        SetModelFlag(kModelFlagModified, true);
    }

    if (bApplyMorph)
    {
        ApplyLatticeMorphing();
        if (GetModelFlag(kModelFlagMorphTargets))
        {
            ApplyMorphTargets(false);
        }
    }

    ApplySkin();
    if (bUpdateTexture)
    {
        m_pSimModel->CompositeSkinPart(GetLayoutMapNumber());
    }

    return true;
}

void SimModelPart::DeallocateModel()
{
    if (m_pModel)
    {
        if (m_pModel->GetModel() && GetModelFlag(kModelFlagMorphTargets) &&
            !GetModelFlag(kModelFlagMorphResourcesFreed))
        {
            m_pModel->GetModel()->CleanMorphTargets(false);
        }

        SAFE_DELETE(m_pModel);
    }

    SetModelFlag(kModelFlagModified, false);
    SetModelFlag(kModelFlagMorphResourcesFreed, false);
    SetModelFlag(kModelFlagSkinApplied, false);
    SetModelFlag(kModelFlagModelAllocated, false);
}

void SimModelPart::RebuildModified()
{
    if (m_pModel && m_pModel->GetModel() && GetModelFlag(kModelFlagModified) &&
        !GetModelFlag(kModelFlagMorphResourcesFreed))
    {
        m_pModel->GetModel()->RebuildAfterWelding();
    }
    SetModelFlag(kModelFlagModified, false);
}

void SimModelPart::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                  unsigned int& nCount,
                                                  unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;
}

static const float kWeldDistance = 0.0001f;

void SimModelPart::WeldSharedVertices(Character::eBodyPart bodyPart, bool bRebuild)
{
    SimModelPart* pSimModelPart2 = GetSimModelPart(bodyPart);
    if (!m_pModel || !m_pModel->GetModel() || GetModelFlag(kModelFlagMorphResourcesFreed) || !pSimModelPart2 ||
        !pSimModelPart2->GetModel() || !pSimModelPart2->GetModel()->GetModel() ||
        pSimModelPart2->GetModelFlag(kModelFlagMorphResourcesFreed))
    {
        return;
    }

    m_pModel->GetModel()->WeldSharedVerts(pSimModelPart2->GetModel()->GetModel(), kWeldDistance);
    if (bRebuild)
    {
        m_pModel->GetModel()->RebuildAfterWelding();
        pSimModelPart2->GetModel()->GetModel()->RebuildAfterWelding();
    }
    else
    {
        SetModelFlag(kModelFlagModified, true);
        pSimModelPart2->SetModelFlag(kModelFlagModified, true);
    }
}

void SimModelPart::ApplySkin()
{
    if (!m_pModel || GetModelFlag(kModelFlagMorphResourcesFreed) || GetModelFlag(kModelFlagSkinApplied))
    {
        return;
    }

    unsigned int nAltShaderID = GetAltShaderID();
    ERTexture* pAltTexture = NULL;
    if (nAltShaderID)
    {
        pAltTexture = GetQuadrantTexture(m_pSimModel->GetSimModelPart(GetAltBodyPart())->GetLayoutMapNumber());
    }

    m_pModel->ReplaceBaseTexture(GetQuadrantTexture(GetLayoutMapNumber()), nAltShaderID, pAltTexture,
                                 EIStaticModel::kReplaceFirstPassTexture);
    TransformModelUV();
    SetModelFlag(kModelFlagSkinApplied, true);
}

void SimModelPart::ReapplySkin()
{
    if (!m_pModel)
    {
        return;
    }

    unsigned int nAltShaderID = GetAltShaderID();
    ERTexture* pAltTexture = NULL;
    if (nAltShaderID)
    {
        pAltTexture = GetQuadrantTexture(m_pSimModel->GetSimModelPart(GetAltBodyPart())->GetLayoutMapNumber());
    }

    m_pModel->ReplaceBaseTexture(GetQuadrantTexture(GetLayoutMapNumber()), nAltShaderID, pAltTexture,
                                 EIStaticModel::kReplaceFirstPassTexture);
    SetModelFlag(kModelFlagSkinApplied, true);
}

void SimModelPart::TransformModelUV()
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return;
    }

    EVec2 scale;
    EVec2 translate;
    EVec2 altScale;
    EVec2 altTranslate;
    unsigned int altShaderID = 0;
    GetModelUVTransformParameters(scale, translate, altShaderID, altScale, altTranslate);
    m_pModel->GetModel()->TransformModelUV(scale, translate, altShaderID, altScale, altTranslate, true);
}

void SimModelPart::GetModelUVTransformParameters(EVec2& scale,
                                                 EVec2& translate,
                                                 unsigned int& altShaderID,
                                                 EVec2& altScale,
                                                 EVec2& altTranslate)
{
    TRect<unsigned short> bodyPartRect = GetLayoutMapRect();
    scale.Set(bodyPartRect.Width() / (float)Sim::kLayoutMapSize, bodyPartRect.Height() / (float)Sim::kLayoutMapSize);
    translate.Set(bodyPartRect.left / (float)Sim::kLayoutMapSize, bodyPartRect.top / (float)Sim::kLayoutMapSize);

    altShaderID = GetAltShaderID();
    if (altShaderID == 0)
    {
        altScale.Set(0.0f, 0.0f);
        altTranslate.Set(0.0f, 0.0f);
    }
    else
    {
        TRect<unsigned short> altBodyPartRect = m_pSimModel->GetSimModelPart(GetAltBodyPart())->GetLayoutMapRect();
        altScale.Set(altBodyPartRect.Width() / (float)Sim::kLayoutMapSize,
                     altBodyPartRect.Height() / (float)Sim::kLayoutMapSize);
        altTranslate.Set(altBodyPartRect.left / (float)Sim::kLayoutMapSize,
                         altBodyPartRect.top / (float)Sim::kLayoutMapSize);
    }
}

void SimModelPart::ApplyLatticeMorphing()
{
    if (!m_pModel)
    {
        return;
    }

    EIStaticModel* bodyPartsToMorph[Character::kSIM_NUM_BODY_PARTS_TSC6];
    bool bMorphHead = false;
    bool bMorphTorso = false;
    bool bMorphArms = false;
    bool bMorphLegs = false;
    for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
    {
        bodyPartsToMorph[i] = NULL;
    }

    MorphUtilities morpher(bodyPartsToMorph, m_pSimModel->GetSimDescriptionRef().GetSpecies());

    switch (GetType())
    {
        case Character::kSIM_HEAD_TSC6:
        case Character::kSIM_FACIALFEATURE_TSC6:
        case Character::kSIM_HAIR_TSC6:
        case Character::kSIM_GLASSES_TSC6:
        case Character::kSIM_HAT_TSC6:
        case Character::kSIM_NECKLACE_EARRING_TSC6:
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HEAD_TSC6)] =
                GetModelPart(Character::kSIM_HEAD_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_GLASSES_TSC6)] =
                GetModelPart(Character::kSIM_GLASSES_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HAIR_TSC6)] =
                GetModelPart(Character::kSIM_HAIR_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_FACIALFEATURE_TSC6)] =
                GetModelPart(Character::kSIM_FACIALFEATURE_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HAT_TSC6)] =
                GetModelPart(Character::kSIM_HAT_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_NECKLACE_EARRING_TSC6)] =
                GetModelPart(Character::kSIM_NECKLACE_EARRING_TSC6);
            bMorphHead = true;
            break;

        case Character::kSIM_TORSO_TSC6:
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HEAD_TSC6)] =
                GetModelPart(Character::kSIM_HEAD_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_GLASSES_TSC6)] =
                GetModelPart(Character::kSIM_GLASSES_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HAIR_TSC6)] =
                GetModelPart(Character::kSIM_HAIR_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_FACIALFEATURE_TSC6)] =
                GetModelPart(Character::kSIM_FACIALFEATURE_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HAT_TSC6)] =
                GetModelPart(Character::kSIM_HAT_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_NECKLACE_EARRING_TSC6)] =
                GetModelPart(Character::kSIM_NECKLACE_EARRING_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_TORSO_TSC6)] =
                GetModelPart(Character::kSIM_TORSO_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_BELT_TSC6)] =
                GetModelPart(Character::kSIM_BELT_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_LOWERBODY_TSC6)] =
                GetModelPart(Character::kSIM_LOWERBODY_TSC6);
            bMorphHead = true;
            bMorphTorso = true;
            break;

        case Character::kSIM_BELT_TSC6:
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_TORSO_TSC6)] =
                GetModelPart(Character::kSIM_TORSO_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_BELT_TSC6)] =
                GetModelPart(Character::kSIM_BELT_TSC6);
            bMorphTorso = true;
            break;

        case Character::kSIM_ARM_ACCESSORY_TSC6:
        case Character::kSIM_SLEEVES_TSC6:
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_SLEEVES_TSC6)] =
                GetModelPart(Character::kSIM_SLEEVES_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_ARM_ACCESSORY_TSC6)] =
                GetModelPart(Character::kSIM_ARM_ACCESSORY_TSC6);
            bMorphArms = true;
            break;

        case Character::kSIM_LOWERBODY_TSC6:
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_LOWERBODY_TSC6)] =
                GetModelPart(Character::kSIM_LOWERBODY_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_HEAD_TSC6)] =
                GetModelPart(Character::kSIM_HEAD_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_TORSO_TSC6)] =
                GetModelPart(Character::kSIM_TORSO_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_NECKLACE_EARRING_TSC6)] =
                GetModelPart(Character::kSIM_NECKLACE_EARRING_TSC6);
            bodyPartsToMorph[CasUtils::GetBodyPartIndex(Character::kSIM_BELT_TSC6)] =
                GetModelPart(Character::kSIM_BELT_TSC6);
            bMorphTorso = true;
            bMorphLegs = true;
            break;
    }

    for (int bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN; bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END;
         bodyPart++)
    {
        unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
        if (!bodyPartsToMorph[bodyPartIndex])
        {
            continue;
        }

        SimModelPart* pSimModelPart = GetSimModelPart((Character::eBodyPart)bodyPart);
        if (!pSimModelPart->GetModelFlag(kModelFlagMorphResourcesFreed))
        {
            pSimModelPart->SetModelFlag(kModelFlagModified, true);
        }
        else
        {
            bodyPartsToMorph[bodyPartIndex] = NULL;
        }
    }

    if (bMorphHead)
    {
        morpher.ApplyLattice(CasEventMorphCharacter::SIM_HEAD, m_pSimModel->GetSimDescriptionRef().GetLatticeMorphValue(
                                                                   Sim::kLATTICE_MORPH_REGION_SIM_HEAD));
    }
    if (bMorphTorso)
    {
        morpher.ApplyLattice(
            CasEventMorphCharacter::SIM_TORSO,
            m_pSimModel->GetSimDescriptionRef().GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO));
    }
    if (bMorphArms)
    {
        morpher.ApplyLattice(CasEventMorphCharacter::SIM_ARMS, m_pSimModel->GetSimDescriptionRef().GetLatticeMorphValue(
                                                                   Sim::kLATTICE_MORPH_REGION_SIM_ARMS));
    }
    if (bMorphLegs)
    {
        morpher.ApplyLattice(CasEventMorphCharacter::SIM_LEGS, m_pSimModel->GetSimDescriptionRef().GetLatticeMorphValue(
                                                                   Sim::kLATTICE_MORPH_REGION_SIM_LEGS));
    }
}

void SimModelPart::DeallocateMorphResources()
{
    if (m_pModel && m_pModel->GetModel() &&
        (m_pModel->GetModel()->GetNumLattices() || m_pModel->GetModel()->IsWeldable()))
    {
        SetModelFlag(kModelFlagMorphResourcesFreed, true);
        m_pModel->GetModel()->FreeAllMorphTargetAndLatticeResource(true);
#if defined(EA_PLATFORM_PS2)
        m_pModel->GetModel()->FreeStripResource();
        m_pModel->GetModel()->FreeMorphStripResource();
#endif
    }
}

SimModelPart* SimModelPart::GetSimModelPart(Character::eBodyPart bodyPart)
{
    if (!m_pSimModel)
    {
        return NULL;
    }
    if (GetModelFlag(kModelFlagChanging))
    {
        return m_pSimModel->GetChangingSimModelPart(bodyPart);
    }
    return m_pSimModel->GetSimModelPart(bodyPart);
}

EIStaticModel* SimModelPart::GetModelPart(Character::eBodyPart bodyPart)
{
    if (!m_pSimModel)
    {
        return NULL;
    }
    if (GetModelFlag(kModelFlagChanging))
    {
        return m_pSimModel->GetChangingModelPart(bodyPart);
    }
    return m_pSimModel->GetModelPart(bodyPart);
}

ERTexture* SimModelPart::GetQuadrantTexture(Sim::eSimPartsMapLocation quadrantNumber)
{
    if (!m_pSimModel)
    {
        return NULL;
    }

    if (GetModelFlag(kModelFlagChanging))
    {
        return m_pSimModel->GetChangingQuadrantTexture(quadrantNumber);
    }

    return m_pSimModel->GetQuadrantTexture(quadrantNumber);
}

void SimModelPart::SwapChangingData(EIStaticModel* pModel, BitFlags<unsigned int> flags)
{
    m_pModel = pModel;
    m_nModelFlags = flags;
}

SimModelPart* SimModelPart::CreateInstance(Character::eBodyPart bodyPart)
{
    switch (bodyPart)
    {
        case Character::kSIM_HEAD_TSC6:
            return new SimModelPartHead();
        case Character::kSIM_FACIALFEATURE_TSC6:
            return new SimModelPartFacialFeature();
        case Character::kSIM_HAIR_TSC6:
            return new SimModelPartHair();
        case Character::kSIM_GLASSES_TSC6:
            return new SimModelPartGlasses();
        case Character::kSIM_TORSO_TSC6:
            return new SimModelPartTorso();
        case Character::kSIM_LOWERBODY_TSC6:
            return new SimModelPartLowerBody();
        case Character::kSIM_SHOES_TSC6:
            return new SimModelPartShoes();
        case Character::kSIM_HAT_TSC6:
            return new SimModelPartHat();
        case Character::kSIM_NECKLACE_EARRING_TSC6:
            return new SimModelPartNecklaceEarring();
        case Character::kSIM_ARM_ACCESSORY_TSC6:
            return new SimModelPartArmAccessory();
        case Character::kSIM_BELT_TSC6:
            return new SimModelPartBelt();
        case Character::kSIM_ADDON_UPPER_BODY_TSC6:
            return new SimModelPartAddonUpperBody();
        case Character::kSIM_ADDON_LOWER_BODY_TSC6:
            return new SimModelPartAddonLowerBody();
        case Character::kSIM_SLEEVES_TSC6:
            return new SimModelPartSleeves();
        case Character::kSIM_UNUSED_BODY_PART_TSC6:
            return new SimModelPartUnused();
        default:
            return new SimModelPartUnused();
    }
}

bool SimModelPartHead::VerifyRequiredModels() const { return m_pModel != NULL; }

void SimModelPartHead::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                      unsigned int& nCount,
                                                      unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 3)
    {
        pBodyParts[0] = Character::kSIM_HAIR_TSC6;
        nCount = 1;
        pBodyParts[1] = Character::kSIM_TORSO_TSC6;
        nCount = 2;
        pBodyParts[2] = Character::kSIM_HAT_TSC6;
        nCount = 3;
    }
}

bool SimModelPartHead::ClothingSetHasMorphTargets() const
{
    const Sim::BodyPartGeometryTSC6* pBodyPartClothingSetData = m_pBodyPart->GetClothingSetData();
    if (!pBodyPartClothingSetData || pBodyPartClothingSetData->models.size() == 0)
    {
        return false;
    }
    return true;
}

unsigned int SimModelPartHead::GetMaxNumMorphTargetsInAnyRegion() const
{ return Sim::kNUM_MORPH_TARGET_INDICES_MAX_IN_REGION_SIM; }

unsigned int SimModelPartHead::GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion)
{ return Sim::kNUM_MORPH_TARGET_INDICES_MAX_IN_REGION_SIM; }

unsigned int SimModelPartHead::GetNumMorphTargetRegions() const { return Sim::kNUM_MORPH_TARGET_REGIONS_SIM; }

enum HeadModelCode
{
    kHeadModelCodeFace = 0,
    kHeadModelCodeChin = 1,
    kHeadModelCodeEyes = 2,
    kHeadModelCodeLips = 3,
    kHeadModelCodeNose = 4
};

void SimModelPartHead::GetMorphTargetResID(Sim::eMorphTargetRegion morphRegion,
                                           unsigned int* pMorphTargetResID,
                                           unsigned int morphTargetResIDSize)
{
    // POTENTIAL RETAIL BUG: clears only the first ID
    memset(pMorphTargetResID, 0, sizeof(*pMorphTargetResID));

    unsigned int nBeginIndex = 0;
    switch (morphRegion)
    {
        case Sim::kMORPH_TARGET_REGION_SIM_CHIN:
            nBeginIndex = m_pBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(kHeadModelCodeChin, 0);
            break;
        case Sim::kMORPH_TARGET_REGION_SIM_EYES:
            nBeginIndex = m_pBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(kHeadModelCodeEyes, 0);
            break;
        case Sim::kMORPH_TARGET_REGION_SIM_MOUTH:
            nBeginIndex = m_pBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(kHeadModelCodeLips, 0);
            break;
        case Sim::kMORPH_TARGET_REGION_SIM_NOSE:
            nBeginIndex = m_pBodyPart->CalculateModelIndexFromModelCodeIndexAndStyleIndex(kHeadModelCodeNose, 0);
            break;
    }

    if (!nBeginIndex)
    {
        return;
    }

    const Sim::BodyPartGeometryTSC6* pBodyPartClothingSetData = m_pBodyPart->GetClothingSetData();
    // POTENTIAL RETAIL BUG: off by one
    if (!pBodyPartClothingSetData ||
        pBodyPartClothingSetData->models.size() < (int)(nBeginIndex + (morphTargetResIDSize - 1)))
    {
        return;
    }

    for (unsigned int i = 0; i < morphTargetResIDSize; i++)
    {
        pMorphTargetResID[i] = pBodyPartClothingSetData->models[nBeginIndex + i];
    }
}

void SimModelPartHead::LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion morphRegion)
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return;
    }
    if (morphRegion == Sim::kMORPH_TARGET_REGION_INVALID_REGION)
    {
        return;
    }

    ERModel* pModel = m_pModel->GetModel();
    unsigned int numMorphTargets = GetNumMorphTargetsInRegion(morphRegion);
    unsigned int nMorphTargetResID[Sim::kNUM_MORPH_TARGET_INDICES_MAX_IN_REGION_SIM];
    GetMorphTargetResID(morphRegion, nMorphTargetResID, numMorphTargets);

    for (unsigned int i = 0; i < numMorphTargets; i++)
    {
        if (nMorphTargetResID[i])
        {
            pModel->RegisterCurrentBrowseMorphTarget(nMorphTargetResID[i], i);
        }
    }
}

void SimModelPartHead::ApplyMorphTargets(bool bUnregisterMorphTargets)
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return;
    }
    if (GetModelFlag(kModelFlagMorphResourcesFreed))
    {
        return;
    }

    ERModel* pHeadModel = m_pModel->GetModel();
    SetModelFlag(kModelFlagModified, true);
    pHeadModel->SetMorphDirtyFlag(true);
    pHeadModel->ResetStripsMorph();

    if (!ClothingSetHasMorphTargets())
    {
        pHeadModel->ApplyLatticesToStripsMorph();
        pHeadModel->ApplyMorphTargetsToStripsMorph();
        pHeadModel->BuildDisplayListStripsMorph();
        return;
    }

    CasSimDescription& simDesc = m_pSimModel->GetSimDescriptionRef();
    Character::eSpecies species = simDesc.GetSpecies();
    for (unsigned int i = Sim::kMORPH_TARGET_REGION_SIM_START; i <= Sim::kMORPH_TARGET_REGION_SIM_END; i++)
    {
        Sim::eMorphTargetRegion morphRegion = (Sim::eMorphTargetRegion)i;
        if (simDesc.GetMorphTargetValue(morphRegion) !=
            MorphTargetParam::Instance()->GetMorphValNormal(species, morphRegion))
        {
            ApplyMorphTargetsToRegion(morphRegion, simDesc.GetMorphTargetValue(morphRegion), bUnregisterMorphTargets);
        }
    }

    pHeadModel->ApplyLatticesToStripsMorph();
}

void SimModelPartHead::ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion morphRegion,
                                                 float fMorphValue,
                                                 bool bUnregisterMorphTargets)
{
    ERModel* pStaticModel = m_pModel->GetModel();
    CasSimDescription& simDesc = m_pSimModel->GetSimDescriptionRef();
    Character::eSpecies species = simDesc.GetSpecies();

    EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
    for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
         bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
    {
        unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
        ppModelList[bodyPartIndex] = GetModelPart((Character::eBodyPart)bodyPart);
    }

    MorphUtilities morpher(ppModelList, species);

    int morphTargetIndexPrimary = -1;
    int morphTargetIndexSecondary = -1;
    float morphTargetWeightPrimary = 0.0f;
    float morphTargetWeightSecondary = 0.0f;
    morpher.GetSimFacialMorphTargetIndicesAndWeights(fMorphValue, morphTargetWeightPrimary, morphTargetIndexPrimary,
                                                     morphTargetWeightSecondary, morphTargetIndexSecondary);

    if (morphTargetWeightPrimary == 0.0f)
    {
        morphTargetIndexPrimary = -1;
    }

    if (morphTargetWeightSecondary == 0.0f)
    {
        morphTargetIndexSecondary = -1;
    }

    int numMorphTargets = MorphTargetParam::Instance()->GetNumTargetIndices(species, morphRegion);
    ERModel** pMorphTargets = (ERModel**)MainHeap()->MallocWrapper(numMorphTargets * sizeof(*pMorphTargets), 0);
    unsigned int* pMorphTargetResID = new unsigned int[numMorphTargets];
    GetMorphTargetResID(morphRegion, pMorphTargetResID, numMorphTargets);

    int i;
    for (i = 0; i < numMorphTargets; i++)
    {
        pMorphTargets[i] = NULL;
    }

    for (i = 0; i < numMorphTargets; i++)
    {
        if (pMorphTargetResID[i] && (i == morphTargetIndexPrimary || i == morphTargetIndexSecondary))
        {
            pMorphTargets[i] = pStaticModel->RegisterCurrentBrowseMorphTarget(pMorphTargetResID[i], i);
        }
    }

    float fMorphTargetWeightScaleFactor = simDesc.GetMorphTargetWeightScaleFactor();
    pStaticModel->ClearCurrentBrowseMorphTargetWeights();
    if (morphTargetIndexPrimary != -1)
    {
        pStaticModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexPrimary, morphTargetWeightPrimary,
                                                        fMorphTargetWeightScaleFactor);
    }

    if (morphTargetIndexSecondary != -1)
    {
        pStaticModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexSecondary, morphTargetWeightSecondary,
                                                        fMorphTargetWeightScaleFactor);
    }

    if (bUnregisterMorphTargets)
    {
        pStaticModel->ApplyMorphTargetsToStripsMorph();
        pStaticModel->UnregisterAllMorphTargets();
    }
    else
    {
        int nMorphRegionIndex = morphRegion;
        pStaticModel->UnregisterUserSelectedMorphTargetInRegion(nMorphRegionIndex);
        pStaticModel->PromoteCurrentBrowseMorphTarget(nMorphRegionIndex);
        pStaticModel->UnregisterCurrentBrowseMorphTargets();
    }

    MainHeap()->Free(pMorphTargets);
    delete[] pMorphTargetResID;
}

void SimModelPartHead::HandleMorphTargetEvent(const CasEventMorphCharacter& event)
{
    if (!m_pModel || !m_pModel->GetModel())
    {
        return;
    }

    int morphTargetIndexPrimary = -1;
    int morphTargetIndexSecondary = -1;
    float morphTargetWeightPrimary = 0.0f;
    float morphTargetWeightSecondary = 0.0f;

    switch (event.GetMorphRegion())
    {
        case CasEventMorphCharacter::SIM_CHIN:
        {
            EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
            for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
                 bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
            {
                unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
                ppModelList[bodyPartIndex] = GetModelPart((Character::eBodyPart)bodyPart);
            }

            MorphUtilities morpher(ppModelList, m_pSimModel->GetSimDescriptionRef().GetSpecies());
            float fMorphTargetWeightScaleFactor = m_pSimModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();

            ERModel* pHeadModel = m_pModel->GetModel();
            pHeadModel->ClearCurrentBrowseMorphTargetWeights();

            morpher.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), morphTargetWeightPrimary,
                                                             morphTargetIndexPrimary, morphTargetWeightSecondary,
                                                             morphTargetIndexSecondary);
            if (morphTargetIndexPrimary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexPrimary, morphTargetWeightPrimary,
                                                              fMorphTargetWeightScaleFactor);
            }

            if (morphTargetIndexSecondary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexSecondary, morphTargetWeightSecondary,
                                                              fMorphTargetWeightScaleFactor);
            }
            break;
        }

        case CasEventMorphCharacter::SIM_EYES:
        {
            EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
            for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
                 bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
            {
                unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
                ppModelList[bodyPartIndex] = GetModelPart((Character::eBodyPart)bodyPart);
            }

            MorphUtilities morpher(ppModelList, m_pSimModel->GetSimDescriptionRef().GetSpecies());
            float fMorphTargetWeightScaleFactor = m_pSimModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();

            ERModel* pHeadModel = m_pModel->GetModel();
            pHeadModel->ClearCurrentBrowseMorphTargetWeights();

            morpher.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), morphTargetWeightPrimary,
                                                             morphTargetIndexPrimary, morphTargetWeightSecondary,
                                                             morphTargetIndexSecondary);
            if (morphTargetIndexPrimary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexPrimary, morphTargetWeightPrimary,
                                                              fMorphTargetWeightScaleFactor);
            }

            if (morphTargetIndexSecondary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexSecondary, morphTargetWeightSecondary,
                                                              fMorphTargetWeightScaleFactor);
            }
            break;
        }

        case CasEventMorphCharacter::SIM_LIPS:
        {
            EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
            for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
                 bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
            {
                unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
                ppModelList[bodyPartIndex] = GetModelPart((Character::eBodyPart)bodyPart);
            }

            MorphUtilities morpher(ppModelList, m_pSimModel->GetSimDescriptionRef().GetSpecies());
            float fMorphTargetWeightScaleFactor = m_pSimModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();

            ERModel* pHeadModel = m_pModel->GetModel();
            pHeadModel->ClearCurrentBrowseMorphTargetWeights();

            morpher.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), morphTargetWeightPrimary,
                                                             morphTargetIndexPrimary, morphTargetWeightSecondary,
                                                             morphTargetIndexSecondary);
            if (morphTargetIndexPrimary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexPrimary, morphTargetWeightPrimary,
                                                              fMorphTargetWeightScaleFactor);
            }

            if (morphTargetIndexSecondary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexSecondary, morphTargetWeightSecondary,
                                                              fMorphTargetWeightScaleFactor);
            }
            break;
        }

        case CasEventMorphCharacter::SIM_NOSE:
        {
            EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
            for (unsigned char bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN;
                 bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END; bodyPart++)
            {
                unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
                ppModelList[bodyPartIndex] = GetModelPart((Character::eBodyPart)bodyPart);
            }

            MorphUtilities morpher(ppModelList, m_pSimModel->GetSimDescriptionRef().GetSpecies());
            float fMorphTargetWeightScaleFactor = m_pSimModel->GetSimDescriptionRef().GetMorphTargetWeightScaleFactor();

            ERModel* pHeadModel = m_pModel->GetModel();
            pHeadModel->ClearCurrentBrowseMorphTargetWeights();

            morpher.GetSimFacialMorphTargetIndicesAndWeights(event.GetMorphValue(), morphTargetWeightPrimary,
                                                             morphTargetIndexPrimary, morphTargetWeightSecondary,
                                                             morphTargetIndexSecondary);
            if (morphTargetIndexPrimary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexPrimary, morphTargetWeightPrimary,
                                                              fMorphTargetWeightScaleFactor);
            }

            if (morphTargetIndexSecondary != -1)
            {
                pHeadModel->SetCurrentBrowseMorphTargetWeight(morphTargetIndexSecondary, morphTargetWeightSecondary,
                                                              fMorphTargetWeightScaleFactor);
            }
            break;
        }
    }
}

void SimModelPartHead::SetupPreMorphRegion(Sim::eMorphTargetRegion morphTargetRegion)
{
    m_pSimModel->UnregisterUserSelectedMorphTargetsInRegion(GetType(), morphTargetRegion);
    m_pSimModel->PromoteCurrentBrowseMorphTargets(GetType(), morphTargetRegion);
    m_pSimModel->UnregisterCurrentBrowseMorphTargets(GetType());
}

void SimModelPartHead::SetupPostMorphRegion(Sim::eMorphTargetRegion morphTargetRegion)
{
    m_pSimModel->LoadCurrentBrowseMorphTargets(GetType(), morphTargetRegion);
    m_pSimModel->CopyWeightsFromUserSelectedToCurrentBrowse(GetType(), morphTargetRegion);
    m_pSimModel->UnregisterUserSelectedMorphTargetsInRegion(GetType(), morphTargetRegion);
}

unsigned int SimModelPartFacialFeature::GetAltShaderID() const
{
    if (m_pSimModel->GetSimDescriptionRef().GetFlag(kCharacterFlagMale))
    {
        return kShader_am_hh_dummy;
    }
    return kShader_af_hh_dummy;
}

unsigned int SimModelPartHair::GetAltShaderID() const
{
    if (m_pSimModel->GetSimDescriptionRef().GetFlag(kCharacterFlagMale))
    {
        return kShader_am_base_face;
    }
    return kShader_af_base_face;
}

bool SimModelPartHair::VerifyRequiredModels() const { return m_pModel != NULL; }

void SimModelPartHair::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                      unsigned int& nCount,
                                                      unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 2)
    {
        pBodyParts[0] = Character::kSIM_HEAD_TSC6;
        nCount = 1;
        pBodyParts[1] = Character::kSIM_HAT_TSC6;
        nCount = 2;
    }
}

bool SimModelPartTorso::VerifyRequiredModels() const { return m_pModel != NULL; }

void SimModelPartTorso::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                       unsigned int& nCount,
                                                       unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 3)
    {
        pBodyParts[0] = Character::kSIM_LOWERBODY_TSC6;
        nCount = 1;
        pBodyParts[1] = Character::kSIM_HEAD_TSC6;
        nCount = 2;
        pBodyParts[2] = Character::kSIM_SLEEVES_TSC6;
        nCount = 3;
    }
}

bool SimModelPartLowerBody::VerifyRequiredModels() const { return m_pModel != NULL; }

void SimModelPartLowerBody::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                           unsigned int& nCount,
                                                           unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 2)
    {
        pBodyParts[0] = Character::kSIM_TORSO_TSC6;
        nCount = 1;
        pBodyParts[1] = Character::kSIM_SHOES_TSC6;
        nCount = 2;
    }
}

bool SimModelPartShoes::VerifyRequiredModels() const { return m_pModel != NULL; }

void SimModelPartShoes::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                       unsigned int& nCount,
                                                       unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 1)
    {
        pBodyParts[0] = Character::kSIM_LOWERBODY_TSC6;
        nCount = 1;
    }
}

unsigned int SimModelPartHat::GetAltShaderID() const
{
    if (m_pSimModel->GetSimDescriptionRef().GetFlag(kCharacterFlagMale))
    {
        return kShader_am_hh_dummy;
    }
    return kShader_af_hh_dummy;
}

void SimModelPartHat::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                     unsigned int& nCount,
                                                     unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 2)
    {
        pBodyParts[0] = Character::kSIM_HAIR_TSC6;
        nCount = 1;
        pBodyParts[1] = Character::kSIM_HEAD_TSC6;
        nCount = 2;
    }
}

bool SimModelPartSleeves::VerifyRequiredModels() const
{
    const Sim::BodyPartGeometryTSC6* pClothingSetData = m_pBodyPart->GetClothingSetData();
    if (pClothingSetData->flags & Sim::kBodyPartFlagSleeveless)
    {
        if (m_pModel)
        {
            return false;
        }
    }
    else if (!m_pModel)
    {
        return false;
    }

    return true;
}

void SimModelPartSleeves::GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                         unsigned int& nCount,
                                                         unsigned int nMax) const
{
    if (nMax == 0 || !pBodyParts)
    {
        return;
    }

    for (unsigned int index = 0; index < nMax; index++)
    {
        pBodyParts[index] = Character::kINVALID_BODY_PART;
    }
    nCount = 0;

    if (nMax >= 1)
    {
        pBodyParts[0] = Character::kSIM_TORSO_TSC6;
        nCount = 1;
    }
}
