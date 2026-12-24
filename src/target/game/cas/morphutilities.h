#ifndef MORPHUTILITIES_H
#define MORPHUTILITIES_H

#include "target/game/cas/cassimdescription_enums.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/simmodelpart_enums.h"

class CasSimDescription;
class EIStaticModel;
namespace Sim
{
    struct BodyPartTypeInfoTableTSC6;
}

namespace Sim
{
    enum eBodyType
    {
        kBODYTYPE_BEGIN = 0,
        kBODYTYPE_CHOOSEABLE_BEGIN = 0,
        kBODYTYPE_NORMAL = 0,
        kBODYTYPE_SKINNY = 1,
        kBODYTYPE_CHOOSEABLE_END = 2,
        kBODYTYPE_ULTRA_SKINNY = 2,
        kBODYTYPE_END = 3,
        kNUM_BODYTYPES = 3,
        kNUM_BODYTYPES_CHOOSEABLE = 2
    };
} // namespace Sim

class LatticeParam
{
public:
    enum eMorphLattice
    {
        kMORPH_LATTICE_0 = 0,
        kMORPH_LATTICE_1 = 1,
        kMORPH_LATTICE_2 = 2,
        kMORPH_LATTICE_3 = 3,
        kMORPH_LATTICE_4 = 4
    };

public:
    LatticeParam();
    ~LatticeParam();
    static LatticeParam* Instance();
    float GetMorphValStart(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    float GetMorphValNormal(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    float GetMorphValForBodyType(Character::eSpecies species,
                                 Sim::eLatticeMorphRegion region,
                                 Sim::eBodyType bodyType) const;
    float GetMorphValEnd(Character::eSpecies species, Sim::eLatticeMorphRegion region) const;
    float GetMorphValRange(Character::eSpecies species, Sim::eLatticeMorphRegion morphRegion) const;
    float ConvertScaleToMorphVal(float fScale, Character::eSpecies species, Sim::eLatticeMorphRegion morphRegion) const;
    float ConvertMorphValToScale(float fMorphVal,
                                 Character::eSpecies species,
                                 Sim::eLatticeMorphRegion morphRegion) const;
    Sim::eLatticeMorphRegion ConvertEventRegionToLatticeParamRegion(CasEventMorphCharacter::eMorphRegion region) const;

    static LatticeParam* s_pInstance;

private:
    const Sim::BodyPartTypeInfoTableTSC6* m_pBodyPartTypeInfoTable;
};

class MorphTargetParam
{
public:
    MorphTargetParam();
    ~MorphTargetParam();
    static MorphTargetParam* Instance();
    unsigned int GetNumTargetIndices(Character::eSpecies species, Sim::eMorphTargetRegion) const;
    float GetMorphValStart(Character::eSpecies species, Sim::eMorphTargetRegion) const;
    float GetMorphValNormal(Character::eSpecies species, Sim::eMorphTargetRegion) const;
    float GetMorphValEnd(Character::eSpecies species, Sim::eMorphTargetRegion) const;
    float GetMorphValRange(Character::eSpecies species, Sim::eMorphTargetRegion morphRegion) const;
    float ConvertScaleToMorphVal(float fScale, Character::eSpecies species, Sim::eMorphTargetRegion morphRegion) const;
    float ConvertMorphValToScale(float fMorphVal,
                                 Character::eSpecies species,
                                 Sim::eMorphTargetRegion morphRegion) const;
    Sim::eMorphTargetRegion ConvertEventRegionToMorphTargetParamRegion(
        CasEventMorphCharacter::eMorphRegion region) const;

    static MorphTargetParam* s_pInstance;

private:
    const Sim::BodyPartTypeInfoTableTSC6* m_pBodyPartTypeInfoTable;
};

class MorphUtilities
{
public:
    MorphUtilities(EIStaticModel** pModels, Character::eSpecies species);
    ~MorphUtilities();
    void ApplyAllLatticeMorphs(CasSimDescription* pSimDesc);
    unsigned int GetLatticeIndex(Character::eBodyPart bodyPart, LatticeParam::eMorphLattice lattice);
    void ApplyLattice(CasEventMorphCharacter::eMorphRegion region, float fMorphValue);
    void ApplySimHeadLatticeToBodyPart(Character::eBodyPart bodyPart,
                                       LatticeParam::eMorphLattice lattice,
                                       float morphValue);
    bool ApplySimBodyLatticeToBodyPart(Character::eBodyPart bodyPart,
                                       Sim::eLatticeMorphRegion morphRegion,
                                       LatticeParam::eMorphLattice lattice,
                                       float morphValue);
    void GetMorphTargetIndexAndWeight(float morphValue, float& morphTargetWeight, int& morphTargetIndex);
    void GetSimFacialMorphTargetIndicesAndWeights(float morphValue,
                                                  float& morphTargetWeightPrimary,
                                                  int& morphTargetIndexPrimary,
                                                  float& morphTargetWeightSecondary,
                                                  int& morphTargetIndexSecondary);
    void GetSimBodyLatticeKeyframeIndicesAndWeights(float morphValue,
                                                    Sim::eLatticeMorphRegion morphRegion,
                                                    float& latticeWeightPrimary,
                                                    int& latticeKeyframeIndexPrimary,
                                                    float& latticeWeightSecondary,
                                                    int& latticeKeyframeIndexSecondary);
    void GetSimHeadLatticeKeyframeIndicesAndWeights(float morphValue,
                                                    float& latticeWeightPrimary,
                                                    int& latticeKeyframeIndexPrimary,
                                                    float& latticeWeightSecondary,
                                                    int& latticeKeyframeIndexSecondary);

private:
    EIStaticModel** m_pModels;
    Character::eSpecies m_species;
    const Sim::BodyPartTypeInfoTableTSC6* m_pBodyPartTypeInfoTable;
};

#endif
