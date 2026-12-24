#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/cassimdescription_enums.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/simmodelpart_enums.h"
#include "target/game/cas/morphutilities.h"
#include "common/base/core/e_math.h"
#include "target/game/cas/casutils.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/resource/e_rmodel.h"

MorphTargetParam* MorphTargetParam::s_pInstance = NULL;
LatticeParam* LatticeParam::s_pInstance = NULL;

MorphTargetParam::MorphTargetParam() { m_pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable(); }

MorphTargetParam::~MorphTargetParam() {}

MorphTargetParam* MorphTargetParam::Instance()
{
    if (s_pInstance == NULL)
    {
        s_pInstance = new MorphTargetParam();
    }
    return s_pInstance;
}

unsigned int MorphTargetParam::GetNumTargetIndices(Character::eSpecies species, Sim::eMorphTargetRegion) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            return m_pBodyPartTypeInfoTable->morphTargetValues.size();
        default:
            return 0;
    }
}

float MorphTargetParam::GetMorphValStart(Character::eSpecies species, Sim::eMorphTargetRegion) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            return m_pBodyPartTypeInfoTable->morphTargetValues[0];
        default:
            return 0.0f;
    }
}

float MorphTargetParam::GetMorphValNormal(Character::eSpecies species, Sim::eMorphTargetRegion) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            return m_pBodyPartTypeInfoTable->morphTargetValueNormal;
        default:
            return 0.0f;
    }
}

float MorphTargetParam::GetMorphValEnd(Character::eSpecies species, Sim::eMorphTargetRegion) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            return m_pBodyPartTypeInfoTable->morphTargetValues[2];
        default:
            return 0.0f;
    }
}

float MorphTargetParam::GetMorphValRange(Character::eSpecies species, Sim::eMorphTargetRegion morphRegion) const
{ return GetMorphValEnd(species, morphRegion) - GetMorphValStart(species, morphRegion); }

float MorphTargetParam::ConvertScaleToMorphVal(float fScale,
                                               Character::eSpecies species,
                                               Sim::eMorphTargetRegion morphRegion) const
{
    float fMorphVal = fScale * GetMorphValRange(species, morphRegion) + GetMorphValStart(species, morphRegion);
    if (fMorphVal < GetMorphValStart(species, morphRegion))
    {
        fMorphVal = GetMorphValStart(species, morphRegion);
    }
    else if (fMorphVal > GetMorphValEnd(species, morphRegion))
    {
        fMorphVal = GetMorphValEnd(species, morphRegion);
    }
    return fMorphVal;
}

float MorphTargetParam::ConvertMorphValToScale(float fMorphVal,
                                               Character::eSpecies species,
                                               Sim::eMorphTargetRegion morphRegion) const
{
    float fScale = (fMorphVal - GetMorphValStart(species, morphRegion)) / GetMorphValRange(species, morphRegion);
    if (fScale < 0.0f)
    {
        fScale = 0.0f;
    }
    else if (fScale > 1.0f)
    {
        fScale = 1.0f;
    }
    return fScale;
}

Sim::eMorphTargetRegion MorphTargetParam::ConvertEventRegionToMorphTargetParamRegion(
    CasEventMorphCharacter::eMorphRegion region) const
{
    Sim::eMorphTargetRegion morphTargetRegion;
    switch (region)
    {
        case CasEventMorphCharacter::SIM_CHIN:
            morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_CHIN;
            break;
        case CasEventMorphCharacter::SIM_EYES:
            morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_EYES;
            break;
        case CasEventMorphCharacter::SIM_LIPS:
            morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_MOUTH;
            break;
        case CasEventMorphCharacter::SIM_NOSE:
            morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_NOSE;
            break;
        default:
            morphTargetRegion = Sim::kMORPH_TARGET_REGION_INVALID_REGION;
            break;
    }

    return morphTargetRegion;
}

LatticeParam::LatticeParam() { m_pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable(); }

LatticeParam::~LatticeParam() {}

LatticeParam* LatticeParam::Instance()
{
    if (s_pInstance == NULL)
    {
        s_pInstance = new LatticeParam();
    }
    return s_pInstance;
}

float LatticeParam::GetMorphValStart(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            switch (region)
            {
                case Sim::kLATTICE_MORPH_REGION_SIM_HEAD:
                case Sim::kLATTICE_MORPH_REGION_SIM_TORSO:
                case Sim::kLATTICE_MORPH_REGION_SIM_ARMS:
                case Sim::kLATTICE_MORPH_REGION_SIM_LEGS:
                    return m_pBodyPartTypeInfoTable->latticeMorph[region].morphRangeBegin;
                default:
                    return 0.0f;
            }
        default:
            return 0.0f;
    }
}

float LatticeParam::GetMorphValNormal(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            switch (region)
            {
                case Sim::kLATTICE_MORPH_REGION_SIM_HEAD:
                case Sim::kLATTICE_MORPH_REGION_SIM_TORSO:
                case Sim::kLATTICE_MORPH_REGION_SIM_ARMS:
                case Sim::kLATTICE_MORPH_REGION_SIM_LEGS:
                    return m_pBodyPartTypeInfoTable->latticeMorph[region].morphValueForBodyType[Sim::kBODYTYPE_NORMAL];
                default:
                    return 0.0f;
            }
        default:
            return 0.0f;
    }
}

float LatticeParam::GetMorphValForBodyType(Character::eSpecies species,
                                           Sim::eLatticeMorphRegion region,
                                           Sim::eBodyType bodyType) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            switch (region)
            {
                case Sim::kLATTICE_MORPH_REGION_SIM_HEAD:
                case Sim::kLATTICE_MORPH_REGION_SIM_TORSO:
                case Sim::kLATTICE_MORPH_REGION_SIM_ARMS:
                case Sim::kLATTICE_MORPH_REGION_SIM_LEGS:
                    return m_pBodyPartTypeInfoTable->latticeMorph[region].morphValueForBodyType[bodyType];
                default:
                    return 0.0f;
            }
        default:
            return 0.0f;
    }
}

float LatticeParam::GetMorphValEnd(Character::eSpecies species, Sim::eLatticeMorphRegion region) const
{
    switch (species)
    {
        case Character::kSimMale:
        case Character::kSimFemale:
            switch (region)
            {
                case Sim::kLATTICE_MORPH_REGION_SIM_HEAD:
                case Sim::kLATTICE_MORPH_REGION_SIM_TORSO:
                case Sim::kLATTICE_MORPH_REGION_SIM_ARMS:
                case Sim::kLATTICE_MORPH_REGION_SIM_LEGS:
                    return m_pBodyPartTypeInfoTable->latticeMorph[region].morphRangeEnd;
                default:
                    return 0.0f;
            }
        default:
            return 0.0f;
    }
}

float LatticeParam::GetMorphValRange(Character::eSpecies species, Sim::eLatticeMorphRegion morphRegion) const
{ return GetMorphValEnd(species, morphRegion) - GetMorphValStart(species, morphRegion); }

float LatticeParam::ConvertScaleToMorphVal(float fScale,
                                           Character::eSpecies species,
                                           Sim::eLatticeMorphRegion morphRegion) const
{
    float fMorphVal = fScale * GetMorphValRange(species, morphRegion) + GetMorphValStart(species, morphRegion);
    if (fMorphVal < GetMorphValStart(species, morphRegion))
    {
        fMorphVal = GetMorphValStart(species, morphRegion);
    }
    else if (fMorphVal > GetMorphValEnd(species, morphRegion))
    {
        fMorphVal = GetMorphValEnd(species, morphRegion);
    }
    return fMorphVal;
}

float LatticeParam::ConvertMorphValToScale(float fMorphVal,
                                           Character::eSpecies species,
                                           Sim::eLatticeMorphRegion morphRegion) const
{
    float fScale = ECLAMP((fMorphVal - GetMorphValStart(species, morphRegion)) / GetMorphValRange(species, morphRegion),
                          0.0f, 1.0f);
    return fScale;
}

Sim::eLatticeMorphRegion LatticeParam::ConvertEventRegionToLatticeParamRegion(
    CasEventMorphCharacter::eMorphRegion region) const
{
    Sim::eLatticeMorphRegion latticeMorphRegion;
    switch (region)
    {
        case CasEventMorphCharacter::SIM_TORSO:
            latticeMorphRegion = Sim::kLATTICE_MORPH_REGION_SIM_TORSO;
            break;
        case CasEventMorphCharacter::SIM_ARMS:
            latticeMorphRegion = Sim::kLATTICE_MORPH_REGION_SIM_ARMS;
            break;
        case CasEventMorphCharacter::SIM_HEAD:
            latticeMorphRegion = Sim::kLATTICE_MORPH_REGION_SIM_HEAD;
            break;
        case CasEventMorphCharacter::SIM_LEGS:
            latticeMorphRegion = Sim::kLATTICE_MORPH_REGION_SIM_LEGS;
            break;
        default:
            latticeMorphRegion = Sim::kLATTICE_MORPH_REGION_INVALID_REGION;
            break;
    }

    return latticeMorphRegion;
}

MorphUtilities::MorphUtilities(EIStaticModel** pModels, Character::eSpecies species)
{
    m_pModels = pModels;
    m_species = species;
    m_pBodyPartTypeInfoTable = NULL;
    m_pBodyPartTypeInfoTable = CasUtils::GetBodyPartTypeInfoTable();
}

MorphUtilities::~MorphUtilities() { m_pModels = NULL; }

void MorphUtilities::ApplyAllLatticeMorphs(CasSimDescription* pSimDesc)
{
    if (!pSimDesc)
    {
        return;
    }
    ApplyLattice(CasEventMorphCharacter::SIM_TORSO,
                 pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO));
    ApplyLattice(CasEventMorphCharacter::SIM_ARMS, pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS));
    ApplyLattice(CasEventMorphCharacter::SIM_LEGS, pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS));
    ApplyLattice(CasEventMorphCharacter::SIM_HEAD, pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_HEAD));
}

unsigned int MorphUtilities::GetLatticeIndex(Character::eBodyPart bodyPart, LatticeParam::eMorphLattice lattice)
{
    switch (lattice)
    {
        case LatticeParam::kMORPH_LATTICE_0:
            switch (bodyPart)
            {
                case Character::kSIM_HEAD_TSC6:
                case Character::kSIM_FACIALFEATURE_TSC6:
                case Character::kSIM_HAIR_TSC6:
                case Character::kSIM_GLASSES_TSC6:
                case Character::kSIM_TORSO_TSC6:
                case Character::kSIM_HAT_TSC6:
                case Character::kSIM_NECKLACE_EARRING_TSC6:
                    return 0;
                default:
                    break;
            }
            break;

        case LatticeParam::kMORPH_LATTICE_1:
            switch (bodyPart)
            {
                case Character::kSIM_ARM_ACCESSORY_TSC6:
                case Character::kSIM_SLEEVES_TSC6:
                    return 1;
                default:
                    break;
            }
            break;

        case LatticeParam::kMORPH_LATTICE_2:
            switch (bodyPart)
            {
                case Character::kSIM_ARM_ACCESSORY_TSC6:
                case Character::kSIM_SLEEVES_TSC6:
                    return 0;
                default:
                    break;
            }
            break;

        case LatticeParam::kMORPH_LATTICE_3:
            switch (bodyPart)
            {
                case Character::kSIM_HEAD_TSC6:
                case Character::kSIM_FACIALFEATURE_TSC6:
                case Character::kSIM_HAIR_TSC6:
                case Character::kSIM_TORSO_TSC6:
                case Character::kSIM_NECKLACE_EARRING_TSC6:
                    return 1;
                case Character::kSIM_LOWERBODY_TSC6:
                case Character::kSIM_BELT_TSC6:
                    return 0;
                default:
                    break;
            }
            break;

        case LatticeParam::kMORPH_LATTICE_4:
            switch (bodyPart)
            {
                case Character::kSIM_LOWERBODY_TSC6:
                    return 1;
                default:
                    break;
            }
            break;
    }

    return 0;
}

void MorphUtilities::ApplyLattice(CasEventMorphCharacter::eMorphRegion region, float fMorphValue)
{
    switch (region)
    {
        case CasEventMorphCharacter::SIM_HEAD:
            ApplySimHeadLatticeToBodyPart(Character::kSIM_GLASSES_TSC6, LatticeParam::kMORPH_LATTICE_0, fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_HAIR_TSC6, LatticeParam::kMORPH_LATTICE_0, fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_FACIALFEATURE_TSC6, LatticeParam::kMORPH_LATTICE_0,
                                          fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_HAT_TSC6, LatticeParam::kMORPH_LATTICE_0, fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_HEAD_TSC6, LatticeParam::kMORPH_LATTICE_0, fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_TORSO_TSC6, LatticeParam::kMORPH_LATTICE_0, fMorphValue);
            ApplySimHeadLatticeToBodyPart(Character::kSIM_NECKLACE_EARRING_TSC6, LatticeParam::kMORPH_LATTICE_0,
                                          fMorphValue);
            break;

        case CasEventMorphCharacter::SIM_TORSO:
            ApplySimBodyLatticeToBodyPart(Character::kSIM_HEAD_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_TORSO_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_NECKLACE_EARRING_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_BELT_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_LOWERBODY_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_HAIR_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_FACIALFEATURE_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_TORSO,
                                          LatticeParam::kMORPH_LATTICE_3, fMorphValue);
            break;

        case CasEventMorphCharacter::SIM_ARMS:
            ApplySimBodyLatticeToBodyPart(Character::kSIM_SLEEVES_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_ARMS,
                                          LatticeParam::kMORPH_LATTICE_2, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_ARM_ACCESSORY_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_ARMS,
                                          LatticeParam::kMORPH_LATTICE_2, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_SLEEVES_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_ARMS,
                                          LatticeParam::kMORPH_LATTICE_1, fMorphValue);
            ApplySimBodyLatticeToBodyPart(Character::kSIM_ARM_ACCESSORY_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_ARMS,
                                          LatticeParam::kMORPH_LATTICE_1, fMorphValue);
            break;

        case CasEventMorphCharacter::SIM_LEGS:
            ApplySimBodyLatticeToBodyPart(Character::kSIM_LOWERBODY_TSC6, Sim::kLATTICE_MORPH_REGION_SIM_LEGS,
                                          LatticeParam::kMORPH_LATTICE_4, fMorphValue);
            break;
        default:
            break;
    }
}

void MorphUtilities::ApplySimHeadLatticeToBodyPart(Character::eBodyPart bodyPart,
                                                   LatticeParam::eMorphLattice lattice,
                                                   float morphValue)
{
    unsigned int latticeIndex = GetLatticeIndex(bodyPart, lattice);
    switch (bodyPart)
    {
        case Character::kSIM_HEAD_TSC6:
        case Character::kSIM_FACIALFEATURE_TSC6:
        case Character::kSIM_HAIR_TSC6:
        case Character::kSIM_GLASSES_TSC6:
        case Character::kSIM_TORSO_TSC6:
        case Character::kSIM_HAT_TSC6:
        case Character::kSIM_NECKLACE_EARRING_TSC6:
            break;
        default:
            return;
    }

    unsigned int bodyPartIndex = CasUtils::GetBodyPartIndex(bodyPart);
    if (m_pModels[bodyPartIndex] == NULL || m_pModels[bodyPartIndex]->GetModel() == NULL)
    {
        return;
    }

    ERModel* pModel = m_pModels[bodyPartIndex]->GetModel();
    if (pModel->GetNumLattices() < 1)
    {
        return;
    }

    if (pModel->GetNumLatticeKeyframes(latticeIndex) <
        m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].numKeyframes)
    {
        return;
    }

    if (morphValue < m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeBegin)
    {
        morphValue = m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeBegin;
    }
    if (morphValue > m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeEnd)
    {
        morphValue = m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeEnd;
    }

    int latticeKeyframeIndexPrimary = 0;
    int latticeKeyframeIndexSecondary = -1;
    float latticeWeightPrimary = 0.0f;
    float latticeWeightSecondary = 0.0f;
    GetSimHeadLatticeKeyframeIndicesAndWeights(morphValue, latticeWeightPrimary, latticeKeyframeIndexPrimary,
                                               latticeWeightSecondary, latticeKeyframeIndexSecondary);

    if (latticeKeyframeIndexPrimary >= 0 && pModel->GetNumLattices() > latticeIndex &&
        latticeKeyframeIndexPrimary < pModel->GetNumLatticeKeyframes(latticeIndex))
    {
        pModel->SetLatticeWeight(latticeIndex, latticeKeyframeIndexPrimary, latticeWeightPrimary);
    }

    if (latticeKeyframeIndexSecondary >= 0 && pModel->GetNumLattices() > latticeIndex &&
        latticeKeyframeIndexSecondary < pModel->GetNumLatticeKeyframes(latticeIndex))
    {
        pModel->SetLatticeWeight(latticeIndex, latticeKeyframeIndexSecondary, latticeWeightSecondary);
    }

    for (int latticeKeyframeIndex = 0; latticeKeyframeIndex < pModel->GetNumLatticeKeyframes(latticeIndex);
         latticeKeyframeIndex++)
    {
        if (latticeKeyframeIndex != latticeKeyframeIndexPrimary &&
            latticeKeyframeIndex != latticeKeyframeIndexSecondary && pModel->GetNumLattices() > latticeIndex &&
            latticeKeyframeIndex < pModel->GetNumLatticeKeyframes(latticeIndex))
        {
            pModel->SetLatticeWeight(latticeIndex, latticeKeyframeIndex, 0.0f);
        }
    }
}

bool MorphUtilities::ApplySimBodyLatticeToBodyPart(Character::eBodyPart bodyPart,
                                                   Sim::eLatticeMorphRegion morphRegion,
                                                   LatticeParam::eMorphLattice lattice,
                                                   float morphValue)
{
    unsigned int latticeIndex = GetLatticeIndex(bodyPart, lattice);
    int latticeKeyframeIndexPrimary = 0;
    int latticeKeyframeIndexSecondary = -1;
    float latticeWeightPrimary = 0.0f;
    float latticeWeightSecondary = 0.0f;
    bool morphed = false;

    unsigned int bodyPartIndex = CasUtils::GetBodyPartIndex(bodyPart);
    if (m_pModels[bodyPartIndex] == NULL || m_pModels[bodyPartIndex]->GetModel() == NULL)
    {
        return false;
    }

    ERModel* pModel = m_pModels[bodyPartIndex]->GetModel();
    GetSimBodyLatticeKeyframeIndicesAndWeights(morphValue, morphRegion, latticeWeightPrimary,
                                               latticeKeyframeIndexPrimary, latticeWeightSecondary,
                                               latticeKeyframeIndexSecondary);

    if (pModel->GetNumLattices() > latticeIndex &&
        latticeKeyframeIndexPrimary < pModel->GetNumLatticeKeyframes(latticeIndex))
    {
        pModel->SetLatticeWeight(latticeIndex, latticeKeyframeIndexPrimary, latticeWeightPrimary);
        morphed = true;
    }

    if (latticeKeyframeIndexSecondary >= 0 && pModel->GetNumLattices() > latticeIndex &&
        latticeKeyframeIndexSecondary < pModel->GetNumLatticeKeyframes(latticeIndex))
    {
        pModel->SetLatticeWeight(latticeIndex, latticeKeyframeIndexSecondary, latticeWeightSecondary);
        morphed = true;
    }

    for (int subIndex = 0; subIndex < m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].numKeyframes; subIndex++)
    {
        if (subIndex != latticeKeyframeIndexPrimary && subIndex != latticeKeyframeIndexSecondary &&
            pModel->GetNumLattices() > latticeIndex && subIndex < pModel->GetNumLatticeKeyframes(latticeIndex))
        {
            pModel->SetLatticeWeight(latticeIndex, subIndex, 0.0f);
        }
    }

    return morphed;
}

void MorphUtilities::GetMorphTargetIndexAndWeight(float morphValue, float& morphTargetWeight, int& morphTargetIndex)
{
    if (morphValue >= m_pBodyPartTypeInfoTable->morphTargetValues[0] &&
        morphValue < m_pBodyPartTypeInfoTable->morphTargetValueNormal)
    {
        morphTargetIndex = 0;
        morphTargetWeight = m_pBodyPartTypeInfoTable->morphTargetValueNormal - morphValue;
    }
    else if (morphValue > m_pBodyPartTypeInfoTable->morphTargetValueNormal &&
             morphValue <= m_pBodyPartTypeInfoTable->morphTargetValues[1])
    {
        morphTargetIndex = 1;
        morphTargetWeight = morphValue - m_pBodyPartTypeInfoTable->morphTargetValueNormal;
    }
    else
    {
        morphTargetIndex = -1;
        morphTargetWeight = 0.0f;
    }
}

void MorphUtilities::GetSimFacialMorphTargetIndicesAndWeights(float morphValue,
                                                              float& morphTargetWeightPrimary,
                                                              int& morphTargetIndexPrimary,
                                                              float& morphTargetWeightSecondary,
                                                              int& morphTargetIndexSecondary)
{
    morphTargetIndexPrimary = -1;
    morphTargetWeightPrimary = 0.0f;
    morphTargetIndexSecondary = -1;
    morphTargetWeightSecondary = 0.0f;

    if (morphValue >= m_pBodyPartTypeInfoTable->morphTargetValues[0] &&
        morphValue < m_pBodyPartTypeInfoTable->morphTargetValueNormal)
    {
        morphTargetIndexPrimary = 0;
        morphTargetWeightPrimary = m_pBodyPartTypeInfoTable->morphTargetValueNormal - morphValue;
    }
    else if (morphValue >= m_pBodyPartTypeInfoTable->morphTargetValueNormal &&
             morphValue < m_pBodyPartTypeInfoTable->morphTargetValues[1])
    {
        morphTargetIndexPrimary = 1;
        morphTargetWeightPrimary = morphValue - m_pBodyPartTypeInfoTable->morphTargetValueNormal;
    }
    else if (morphValue >= m_pBodyPartTypeInfoTable->morphTargetValues[1] &&
             morphValue <= m_pBodyPartTypeInfoTable->morphTargetValues[2])
    {
        morphTargetIndexPrimary = 1;
        morphTargetWeightPrimary = m_pBodyPartTypeInfoTable->morphTargetValues[2] - morphValue;
        morphTargetIndexSecondary = 2;
        morphTargetWeightSecondary = morphValue - m_pBodyPartTypeInfoTable->morphTargetValues[1];
    }
}

void MorphUtilities::GetSimBodyLatticeKeyframeIndicesAndWeights(float morphValue,
                                                                Sim::eLatticeMorphRegion morphRegion,
                                                                float& latticeWeightPrimary,
                                                                int& latticeKeyframeIndexPrimary,
                                                                float& latticeWeightSecondary,
                                                                int& latticeKeyframeIndexSecondary)
{
    latticeKeyframeIndexPrimary = 0;
    latticeKeyframeIndexSecondary = -1;
    latticeWeightPrimary = 0.0f;
    latticeWeightSecondary = 0.0f;

    if (morphValue >= m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphRangeBegin &&
        morphValue < m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphValueForBodyType[Sim::kBODYTYPE_NORMAL])
    {
        latticeKeyframeIndexPrimary = 1;
        latticeWeightPrimary =
            m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphValueForBodyType[Sim::kBODYTYPE_NORMAL] -
            morphValue;
    }
    else if (morphValue >=
                 m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphValueForBodyType[Sim::kBODYTYPE_NORMAL] &&
             morphValue <= m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphRangeEnd)
    {
        latticeKeyframeIndexPrimary = 0;
        latticeWeightPrimary =
            morphValue -
            m_pBodyPartTypeInfoTable->latticeMorph[morphRegion].morphValueForBodyType[Sim::kBODYTYPE_NORMAL];
    }
}

void MorphUtilities::GetSimHeadLatticeKeyframeIndicesAndWeights(float morphValue,
                                                                float& latticeWeightPrimary,
                                                                int& latticeKeyframeIndexPrimary,
                                                                float& latticeWeightSecondary,
                                                                int& latticeKeyframeIndexSecondary)
{
    latticeKeyframeIndexPrimary = -1;
    latticeKeyframeIndexSecondary = -1;
    latticeWeightPrimary = 0.0f;
    latticeWeightSecondary = 0.0f;

    if (morphValue < m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeBegin ||
        morphValue > m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].morphRangeEnd)
    {
        return;
    }

    latticeKeyframeIndexPrimary = floorf(morphValue);
    latticeWeightPrimary = 1.0f - (morphValue - floorf(morphValue));

    if (latticeKeyframeIndexPrimary <
        m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD].keyframeIndexEnd)
    {
        latticeKeyframeIndexSecondary = latticeKeyframeIndexPrimary + 1;
        latticeWeightSecondary = 1.0f - latticeWeightPrimary;
    }

    if (latticeKeyframeIndexPrimary == m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD]
                                           .keyframeForBodyType[Sim::kBODYTYPE_NORMAL])
    {
        latticeKeyframeIndexPrimary = -1;
    }
    else if (latticeKeyframeIndexPrimary > m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD]
                                               .keyframeForBodyType[Sim::kBODYTYPE_NORMAL])
    {
        latticeKeyframeIndexPrimary -= 1;
    }

    if (latticeKeyframeIndexSecondary == m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD]
                                             .keyframeForBodyType[Sim::kBODYTYPE_NORMAL])
    {
        latticeKeyframeIndexSecondary = -1;
    }
    else if (latticeKeyframeIndexSecondary > m_pBodyPartTypeInfoTable->latticeMorph[Sim::kLATTICE_MORPH_REGION_SIM_HEAD]
                                                 .keyframeForBodyType[Sim::kBODYTYPE_NORMAL])
    {
        latticeKeyframeIndexSecondary -= 1;
    }
}
