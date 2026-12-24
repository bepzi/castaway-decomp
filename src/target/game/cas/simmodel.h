#ifndef TARGET_GAME_CAS_SIMMODEL_H
#define TARGET_GAME_CAS_SIMMODEL_H

#include "common/base/core/bitflags.h"
#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/simmodelpart_enums.h"
#include "target/game/cas/simmodelpart.h"
#include "target/game/cas/simtexturepart.h"

class CasEventChangeCharacter;
class CasEventMorphCharacter;
class CasMediator;
class CasSimDescription;
class EIStaticModel;
class ERTexture;
class SimModelPart;
class SimTexturePart;

class SimModelTSC6
{
public:
    enum eGenderIndex
    {
        kGenderIndexFemale = 0,
        kGenderIndexMale = 1
    };

    static const size_t kNumTextureParts = 4;
    static const size_t kNumRenderableBodyParts = 14;
    static const Character::eBodyPart s_simBodyPartRenderOrder[kNumRenderableBodyParts];
    static const int kSimPartsMapSize;

public:
    virtual ~SimModelTSC6();
    virtual void Init(CasSimDescription* pSimDesc, bool bHighRes);
    virtual void Reset();
    virtual void SetSimDescription(CasSimDescription* pSimDesc);
    virtual void ChangeClothing(bool bDeallocateCurrentModelsBeforeChange, bool bRemoveMorphResources);
    virtual void DeallocateAllModels();
    virtual bool IsHighResolution() { return m_bHighRes; }
    virtual Character::eBodyPart GetBodyPartInRenderOrder(unsigned int i) { return s_simBodyPartRenderOrder[i]; }
    virtual bool BodyPartCanBeMorphedByMorphTargets(Character::eBodyPart bodyPart);
    virtual Character::eBodyPart GetAlwaysPresentBodyPart() const { return Character::kSIM_LOWERBODY_TSC6; }
    virtual void DeallocateMorphResources();
    virtual void CreateSkin(const char* szBaseName);
    virtual void ApplySkinToModels();
    virtual void CompositeAllSkin();
    virtual EIStaticModel* GetModelPart(Character::eBodyPart bodyPart);
    virtual Character::eBodyPart GetBodyPartStart() { return Character::kSIM_HEAD_TSC6; }
    virtual Character::eBodyPart GetBodyPartEnd() { return Character::kSIM_UNUSED_BODY_PART_TSC6; }
    virtual unsigned int GetNumBodyParts() { return Character::kSIM_NUM_BODY_PARTS_TSC6; }
    virtual unsigned int GetNumRenderableBodyParts() { return kNumRenderableBodyParts; }
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter& event, CasMediator* pMediator);
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter& event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion morphTargetRegion);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion morphTargetRegion);
    virtual void SetAllModels();
    virtual bool GetChangedModels(int* modelIDList);
    virtual bool VerifyRequiredModels();
    virtual void ApplyAllLatticeMorphs();
    virtual void ApplyAllMorphTargets(bool bUnregisterMorphTargets);
    virtual void LoadCurrentBrowseMorphTargets(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion);
    virtual void UpdateReweld(bool bRemoveMorphResources);
    virtual void CompositeSkinPart(unsigned char partIndex);
    virtual void SetHighResolution(bool highRes);
    virtual bool BodyPartContainsMorphTargets(Character::eBodyPart bodyPart);
    virtual BitFlags<unsigned int>& GetModelFlags(Character::eBodyPart bodyPart);
    virtual bool GetModelFlag(Character::eBodyPart bodyPart, int flag);
    virtual void SetModelFlag(Character::eBodyPart bodyPart, int flag, bool val);
    static unsigned int ConvertSpeciesToGenderIndex(Character::eSpecies species)
    {
        switch (species)
        {
            case Character::kSimFemale:
                return kGenderIndexFemale;
            case Character::kSimMale:
                return kGenderIndexMale;
            default:
                return kGenderIndexFemale;
        }
    }
    ERTexture* GetQuadrantTexture(Sim::eSimPartsMapLocation loc) const { return m_simTexturePart[loc].GetTexture(); }
    SimModelTSC6();
    void DeallocateAllSkinTextures();
    void DeallocateChangingData();
    bool HasChangingData() const;
    CasSimDescription* GetSimDescription();
    CasSimDescription& GetSimDescriptionRef();
    SimModelPart* FindSimModelPartByCurrentModelID(unsigned int nModelID);
    SimModelPart* FindSimModelPartByExpectedModelID(unsigned int nModelID);
    SimModelPart* GetSimModelPart(Character::eBodyPart bodyPart);
    void SetSimModelPart(Character::eBodyPart bodyPart, SimModelPart* pSimModelPart);
    SimModelPart* GetSimModelPartByIndex(unsigned char bodyPartIndex);
    void SetSimModelPartByIndex(unsigned char bodyPartIndex, SimModelPart* pSimModelPart);
    void UseChangingModels();
    bool PrepareChangingModels();
    void WeldChangedBodyParts();
    void WeldChangedBodyParts(SimModelPart** ppSimModelParts);
    void UpdateReweld(bool bRemoveMorphResources, SimModelPart** ppSimModelParts);
    bool VerifyRequiredModels(SimModelPart** ppSimModelParts);
    bool AllMorphDataDeallocated();
    void GetImageModels(Sim::eImageModelSetType imageModelSetType,
                        Character::eBodyPart* bodyParts,
                        unsigned int nMaxBodyParts,
                        unsigned int& nNumParts);
    void GetPortraitModels(Character::eBodyPart* bodyParts, unsigned int nMaxBodyParts, unsigned int& nNumParts);
    void GetSimHeadModels(Character::eBodyPart* bodyParts, unsigned int nMaxBodyParts, unsigned int& nNumParts);
    void ReapplySkinToModels();
    void ApplyAllLatticeMorphs(SimModelPart** ppSimModelParts);
    void DeallocateMorphResources(SimModelPart** ppSimModelParts);
    void ApplyAllMorphTargets(bool bUnregisterMorphTargets, SimModelPart** ppSimModelParts);
    Sim::eMorphTargetRegion GetMorphRegionStart(Character::eBodyPart bodyPart);
    void UnregisterUserSelectedMorphTargetsInRegion(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion);
    void PromoteCurrentBrowseMorphTargets(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion);
    void UnregisterCurrentBrowseMorphTargets(Character::eBodyPart bodyPart);
    void CopyWeightsFromUserSelectedToCurrentBrowse(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion);
    void CompositeAllSkin(SimTexturePart* pSimTextureParts);
    SimModelPart* GetChangingSimModelPart(Character::eBodyPart bodyPart);
    EIStaticModel* GetChangingModelPart(Character::eBodyPart bodyPart);
    ERTexture* GetChangingQuadrantTexture(Sim::eSimPartsMapLocation loc) const;

private:
    EIStaticModel** m_pModels;
    CasSimDescription* m_pSimDesc;
    SimModelPart* m_pSimModelPart[Character::kSIM_NUM_BODY_PARTS_TSC6];
    SimTexturePart m_simTexturePart[kNumTextureParts];
    SimModelPartHead m_simModelPartHead;
    SimModelPartFacialFeature m_simModelPartFacialFeature;
    SimModelPartHair m_simModelPartHair;
    SimModelPartGlasses m_simModelPartGlasses;
    SimModelPartTorso m_simModelPartTorso;
    SimModelPartLowerBody m_simModelPartLowerBody;
    SimModelPartShoes m_simModelPartShoes;
    SimModelPartHat m_simModelPartHat;
    SimModelPartNecklaceEarring m_simModelPartNecklaceEarring;
    SimModelPartArmAccessory m_simModelPartArmAccessory;
    SimModelPartBelt m_simModelPartBelt;
    SimModelPartAddonUpperBody m_simModelPartAddonUpperBody;
    SimModelPartAddonLowerBody m_simModelPartAddonLowerBody;
    SimModelPartSleeves m_simModelPartSleeves;
    SimModelPartUnused m_simModelPartUnused;
    SimModelPart** m_ppChangingSimModelParts;
    SimTexturePart* m_pChangingTexturePart;
    bool m_bHighRes;
};

#endif
