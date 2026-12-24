#ifndef TARGET_GAME_CAS_SIMMODELPART_H
#define TARGET_GAME_CAS_SIMMODELPART_H

#include "common/base/core/bitflags.h"
#include "common/base/core/e_rect.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/simmodelpart_enums.h"
#include "target/game/cas/simbodypart.h"

class CasEventMorphCharacter;
class CasSimDescription;
class EIStaticModel;
class ERTexture;
class EVec2;
class SimBodyPart;
class SimModelTSC6;

class SimModelPart
{
public:
    enum ModelFlag
    {
        kModelFlagModified = 1,
        kModelFlagMorphResourcesFreed = 2,
        kModelFlagSkinApplied = 3,
        kModelFlagModelAllocated = 4,
        kModelFlagSimHeadModel = 6,
        kModelFlagPortraitModel = 7,
        kModelFlagMorphTargets = 8,
        kModelFlagLatticeMorph = 9,
        kModelFlagInitialized = 10,
        kModelFlagChanging = 11
    };

public:
    SimModelPart();
    virtual ~SimModelPart();
    BitFlags<unsigned int>& GetModelFlags() { return m_nModelFlags; }
    bool GetModelFlag(int i) { return m_nModelFlags[i]; }
    void SetModelFlag(int i, bool b) { m_nModelFlags.setFlag(i, b); }
    void SetSimModel(SimModelTSC6* pSimModel) { m_pSimModel = pSimModel; }
    EIStaticModel* GetModel() { return m_pModel; }
    Sim::eSimPartsMapLocation GetLayoutMapNumber() const { return m_pBodyPart->GetLayoutMapNumber(); }
    TRect<unsigned short> GetLayoutMapRect() const { return m_pBodyPart->GetLayoutMapRect(); }
    virtual void Init(SimModelTSC6* pSimModel, bool bRegister);
    virtual void Reset();
    virtual Character::eBodyPart GetType() const = 0;
    virtual unsigned int GetAltShaderID() const { return 0; }
    virtual Character::eBodyPart GetAltBodyPart() const { return GetType(); }
    virtual bool VerifyRequiredModels() const { return true; }
    virtual bool Update(bool bUpdateModel, bool bUpdateTexture, bool bMorphAfterModelChange);
    virtual bool ChangeModel(unsigned int nModelID, bool bUpdateTexture, bool bApplyMorph, bool);
    virtual void DeallocateModel();
    virtual void RebuildModified();
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
    virtual void WeldSharedVertices(Character::eBodyPart bodyPart, bool bRebuild);
    virtual void ApplySkin();
    virtual void ReapplySkin();
    virtual void TransformModelUV();
    virtual void GetModelUVTransformParameters(EVec2& scale,
                                               EVec2& translate,
                                               unsigned int& altShaderID,
                                               EVec2& altScale,
                                               EVec2& altTranslate);
    virtual void ApplyLatticeMorphing();
    virtual bool ClothingSetHasMorphTargets() const { return false; }
    virtual unsigned int GetNumMorphTargetRegions() const { return 0; }
    virtual unsigned int GetMaxNumMorphTargetsInAnyRegion() const { return 0; }
    virtual unsigned int GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion) { return 0; }
    virtual void GetMorphTargetResID(Sim::eMorphTargetRegion, unsigned int*, unsigned int) {}
    virtual void LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion) {}
    virtual void ApplyMorphTargets(bool) {}
    virtual void ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion, float, bool) {}
    virtual void HandleMorphTargetEvent(const CasEventMorphCharacter&) {}
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion) {}
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion) {}
    virtual void DeallocateMorphResources();
    virtual EIStaticModel* GetModelPart(Character::eBodyPart bodyPart);
    virtual SimModelPart* GetSimModelPart(Character::eBodyPart bodyPart);
    virtual ERTexture* GetQuadrantTexture(Sim::eSimPartsMapLocation quadrantNumber);
    virtual void SwapChangingData(EIStaticModel* pModel, BitFlags<unsigned int> flags);
    void SetSimDescription(CasSimDescription& simDesc);
    EString GetCurrentTextureName();
    unsigned int GetCurrentModelID() const;
    unsigned int GetExpectedModelID() const;
    bool NeedsUpdate();
    static SimModelPart* CreateInstance(Character::eBodyPart bodyPart);

protected:
    SimModelTSC6* m_pSimModel;
    BitFlags<unsigned int> m_nModelFlags;
    EIStaticModel* m_pModel;
    SimBodyPart* m_pBodyPart;
};

class SimModelPartHead : public SimModelPart
{
public:
    SimModelPartHead()
    {
        SetModelFlag(kModelFlagMorphTargets, true);
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartHead() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HEAD_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
    virtual bool ClothingSetHasMorphTargets() const;
    virtual unsigned int GetNumMorphTargetRegions() const;
    virtual unsigned int GetMaxNumMorphTargetsInAnyRegion() const;
    virtual unsigned int GetNumMorphTargetsInRegion(Sim::eMorphTargetRegion);
    virtual void GetMorphTargetResID(Sim::eMorphTargetRegion morphRegion,
                                     unsigned int* pMorphTargetResID,
                                     unsigned int morphTargetResIDSize);
    virtual void LoadCurrentBrowseMorphTargets(Sim::eMorphTargetRegion morphRegion);
    virtual void ApplyMorphTargets(bool bUnregisterMorphTargets);
    virtual void ApplyMorphTargetsToRegion(Sim::eMorphTargetRegion morphRegion,
                                           float fMorphValue,
                                           bool bUnregisterMorphTargets);
    virtual void HandleMorphTargetEvent(const CasEventMorphCharacter& event);
    virtual void SetupPreMorphRegion(Sim::eMorphTargetRegion morphTargetRegion);
    virtual void SetupPostMorphRegion(Sim::eMorphTargetRegion morphTargetRegion);
};

class SimModelPartFacialFeature : public SimModelPart
{
public:
    SimModelPartFacialFeature()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartFacialFeature() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_FACIALFEATURE_TSC6; }
    virtual unsigned int GetAltShaderID() const;
};

class SimModelPartHair : public SimModelPart
{
public:
    SimModelPartHair()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartHair() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HAIR_TSC6; }
    virtual unsigned int GetAltShaderID() const;
    virtual Character::eBodyPart GetAltBodyPart() const { return Character::kSIM_HEAD_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartGlasses : public SimModelPart
{
public:
    SimModelPartGlasses()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
    }
    virtual ~SimModelPartGlasses() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_GLASSES_TSC6; }
};

class SimModelPartTorso : public SimModelPart
{
public:
    SimModelPartTorso()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartTorso() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_TORSO_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartLowerBody : public SimModelPart
{
public:
    SimModelPartLowerBody() { SetModelFlag(kModelFlagLatticeMorph, true); }
    virtual ~SimModelPartLowerBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_LOWERBODY_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartShoes : public SimModelPart
{
public:
    SimModelPartShoes() {}
    virtual ~SimModelPartShoes() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_SHOES_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartHat : public SimModelPart
{
public:
    SimModelPartHat()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartHat() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_HAT_TSC6; }
    virtual unsigned int GetAltShaderID() const;
    virtual Character::eBodyPart GetAltBodyPart() const { return Character::kSIM_HAIR_TSC6; }
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartNecklaceEarring : public SimModelPart
{
public:
    SimModelPartNecklaceEarring()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartNecklaceEarring() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_NECKLACE_EARRING_TSC6; }
};

class SimModelPartArmAccessory : public SimModelPart
{
public:
    SimModelPartArmAccessory() { SetModelFlag(kModelFlagLatticeMorph, true); }
    virtual ~SimModelPartArmAccessory() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ARM_ACCESSORY_TSC6; }
};

class SimModelPartBelt : public SimModelPart
{
public:
    SimModelPartBelt() { SetModelFlag(kModelFlagLatticeMorph, true); }
    virtual ~SimModelPartBelt() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_BELT_TSC6; }
};

class SimModelPartAddonUpperBody : public SimModelPart
{
public:
    SimModelPartAddonUpperBody()
    {
        SetModelFlag(kModelFlagPortraitModel, true);
        SetModelFlag(kModelFlagSimHeadModel, true);
    }
    virtual ~SimModelPartAddonUpperBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ADDON_UPPER_BODY_TSC6; }
};

class SimModelPartAddonLowerBody : public SimModelPart
{
public:
    SimModelPartAddonLowerBody() {}
    virtual ~SimModelPartAddonLowerBody() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_ADDON_LOWER_BODY_TSC6; }
};

class SimModelPartSleeves : public SimModelPart
{
public:
    SimModelPartSleeves()
    {
        SetModelFlag(kModelFlagLatticeMorph, true);
        SetModelFlag(kModelFlagPortraitModel, true);
    }
    virtual ~SimModelPartSleeves() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_SLEEVES_TSC6; }
    virtual bool VerifyRequiredModels() const;
    virtual void GetWeldableBodyPartConnections(unsigned int* pBodyParts,
                                                unsigned int& nCount,
                                                unsigned int nMax) const;
};

class SimModelPartUnused : public SimModelPart
{
public:
    SimModelPartUnused() {}
    virtual ~SimModelPartUnused() {}
    virtual Character::eBodyPart GetType() const { return Character::kSIM_UNUSED_BODY_PART_TSC6; }
};

#endif
