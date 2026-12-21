#include "target/game/cas/simmodel.h"
#include "target/game/cas/simmodelpart.h"
#include "target/game/global.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/casutils.h"

#include "target/game/cas/simtexturepart.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/manager/e_datasetman.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/morphutilities.h"
#include "common/engine/resource/e_rdataset.h"
#include "target/game/cas/skincompositor.h"
#include "common/base/e_standard_macros.h"

const Character::eBodyPart SimModelTSC6::s_simBodyPartRenderOrder[14] = { Character::kSIM_HEAD_TSC6,
                                                                          Character::kSIM_SLEEVES_TSC6,
                                                                          Character::kSIM_SHOES_TSC6,
                                                                          Character::kSIM_LOWERBODY_TSC6,
                                                                          Character::kSIM_TORSO_TSC6,
                                                                          Character::kSIM_ADDON_UPPER_BODY_TSC6,
                                                                          Character::kSIM_ADDON_LOWER_BODY_TSC6,
                                                                          Character::kSIM_FACIALFEATURE_TSC6,
                                                                          Character::kSIM_NECKLACE_EARRING_TSC6,
                                                                          Character::kSIM_ARM_ACCESSORY_TSC6,
                                                                          Character::kSIM_BELT_TSC6,
                                                                          Character::kSIM_GLASSES_TSC6,
                                                                          Character::kSIM_HAT_TSC6,
                                                                          Character::kSIM_HAIR_TSC6 };

SimModelTSC6::SimModelTSC6() : m_pModels(NULL), m_pSimDesc(NULL)
{
    m_ppChangingSimModelParts = NULL;
    m_pChangingTexturePart = NULL;
    m_bHighRes = true;
    gSimPartsMapSizeMultiplier_CAS = _globals.Cheats.m_display_game_assets_in_cas ? 1 : 2;
    m_simModelPartHead.Init(this, true);
    m_simModelPartFacialFeature.Init(this, true);
    m_simModelPartHair.Init(this, true);
    m_simModelPartGlasses.Init(this, true);
    m_simModelPartTorso.Init(this, true);
    m_simModelPartLowerBody.Init(this, true);
    m_simModelPartShoes.Init(this, true);
    m_simModelPartHat.Init(this, true);
    m_simModelPartNecklaceEarring.Init(this, true);
    m_simModelPartArmAccessory.Init(this, true);
    m_simModelPartBelt.Init(this, true);
    m_simModelPartAddonUpperBody.Init(this, true);
    m_simModelPartAddonLowerBody.Init(this, true);
    m_simModelPartSleeves.Init(this, true);
    m_simModelPartUnused.Init(this, true);
    for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
    {
        m_pSimModelPart[i]->SetSimModel(this);
    }
    m_simTexturePart[0].Init(this, Sim::kSIMPARTS_MAP_UL, CasSimDescription::s_SimPartsMapNames[0]);
    m_simTexturePart[1].Init(this, Sim::kSIMPARTS_MAP_UR, CasSimDescription::s_SimPartsMapNames[1]);
    m_simTexturePart[2].Init(this, Sim::kSIMPARTS_MAP_LL, CasSimDescription::s_SimPartsMapNames[2]);
    m_simTexturePart[3].Init(this, Sim::kSIMPARTS_MAP_LR, CasSimDescription::s_SimPartsMapNames[3]);
}

SimModelTSC6::~SimModelTSC6()
{
    Reset();
    if (m_ppChangingSimModelParts || m_pChangingTexturePart)
    {
        DeallocateChangingData();
    }
}

void SimModelTSC6::Init(CasSimDescription* pSimDesc, bool bHighRes)
{
    Reset();
    pSimDesc->Verify();
    SetHighResolution(bHighRes);
    SetSimDescription(pSimDesc);
}

void SimModelTSC6::Reset()
{
    DeallocateAllModels();
    DeallocateAllSkinTextures();
    m_bHighRes = true;
    m_pSimDesc = NULL;
}

void SimModelTSC6::DeallocateAllSkinTextures()
{
    for (unsigned int i = 0; i < kNumTextureParts; i++)
    {
        m_simTexturePart[i].Deallocate();
    }
}

void SimModelTSC6::DeallocateChangingData()
{
    if (m_ppChangingSimModelParts)
    {
        for (unsigned char nBodyPartIndex = 0; nBodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; nBodyPartIndex++)
        {
            SAFE_DELETE(m_ppChangingSimModelParts[nBodyPartIndex]);
        }
        SAFE_DELETE_ARR(m_ppChangingSimModelParts);
    }
    if (m_pChangingTexturePart)
    {
        SAFE_DELETE_ARR(m_pChangingTexturePart);
    }
}

CasSimDescription* SimModelTSC6::GetSimDescription() { return m_pSimDesc; }

void SimModelTSC6::SetHighResolution(bool highRes) { m_bHighRes = highRes; }

CasSimDescription& SimModelTSC6::GetSimDescriptionRef()
{
    if (!m_pSimDesc)
    {
        m_pSimDesc = new CasSimDescription(false);
    }
    return *m_pSimDesc;
}

void SimModelTSC6::SetSimDescription(CasSimDescription* pSimDesc)
{
    if (pSimDesc)
    {
        m_pSimDesc = pSimDesc;
        for (int i = 0; i < Character::kSIM_NUM_BODY_PARTS_TSC6; i++)
        {
            m_pSimModelPart[i]->SetSimDescription(*m_pSimDesc);
        }
    }
}

SimModelPart* SimModelTSC6::GetSimModelPart(Character::eBodyPart bodyPart)
{ return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]; }

void SimModelTSC6::SetSimModelPart(Character::eBodyPart bodyPart, SimModelPart* pSimModelPart)
{ m_pSimModelPart[CasUtils::GetBodyPartIndex(bodyPart)] = pSimModelPart; }

BitFlags<unsigned int>& SimModelTSC6::GetModelFlags(Character::eBodyPart bodyPart)
{ return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->GetModelFlags(); }

bool SimModelTSC6::GetModelFlag(Character::eBodyPart bodyPart, int flag)
{ return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->GetModelFlag(flag); }

void SimModelTSC6::SetModelFlag(Character::eBodyPart bodyPart, int flag, bool val)
{ m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->SetModelFlag(flag, val); }

void SimModelTSC6::ChangeClothing(bool bDeallocateCurrentModelsBeforeChange, bool bRemoveMorphResources)
{
    GetChangedModels(NULL);
    if (!m_simTexturePart[0].GetTexture())
    {
        CreateSkin(GetSimDescriptionRef().GetCompositeTextureBaseName().c_str());
    }
    if (bDeallocateCurrentModelsBeforeChange)
    {
        SetAllModels();
        VerifyRequiredModels();
        ApplyAllLatticeMorphs();
        ApplyAllMorphTargets(bRemoveMorphResources);
        UpdateReweld(bRemoveMorphResources);
        CompositeAllSkin();
    }
    else
    {
        bool bAnyModelsChanged = PrepareChangingModels();
        if (bAnyModelsChanged)
        {
            VerifyRequiredModels(m_ppChangingSimModelParts);
            ApplyAllLatticeMorphs(m_ppChangingSimModelParts);
            ApplyAllMorphTargets(bRemoveMorphResources, m_ppChangingSimModelParts);
            UpdateReweld(bRemoveMorphResources, m_ppChangingSimModelParts);
        }
        CompositeAllSkin(m_pChangingTexturePart);
    }
}

void SimModelTSC6::UseChangingModels()
{
    bool bModelChanged[Character::kSIM_NUM_BODY_PARTS_TSC6];
    if (m_ppChangingSimModelParts == NULL || m_pChangingTexturePart == NULL)
    {
        return;
    }
    {
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            bModelChanged[bodyPartIndex] = false;
            if (m_ppChangingSimModelParts[bodyPartIndex])
            {
                EIStaticModel* pOldStaticModel = m_pSimModelPart[bodyPartIndex]->GetModel();
                BitFlags<unsigned int> nOldModelFlags = m_pSimModelPart[bodyPartIndex]->GetModelFlags();
                m_pSimModelPart[bodyPartIndex]->SwapChangingData(
                    m_ppChangingSimModelParts[bodyPartIndex]->GetModel(),
                    m_ppChangingSimModelParts[bodyPartIndex]->GetModelFlags());
                m_ppChangingSimModelParts[bodyPartIndex]->SwapChangingData(pOldStaticModel, nOldModelFlags);
                bModelChanged[bodyPartIndex] = true;
            }
            m_pSimModelPart[bodyPartIndex]->SetModelFlag(SimModelPart::kModelFlagChanging, false);
        }
        for (unsigned char i = 0; i < kNumTextureParts; i++)
        {
            ERTexture* pOldTexture = m_simTexturePart[i].SwapChangingData(m_pChangingTexturePart[i].GetTexture());
            m_pChangingTexturePart[i].SwapChangingData(pOldTexture);
        }
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (!bModelChanged[bodyPartIndex])
            {
                m_pSimModelPart[bodyPartIndex]->ReapplySkin();
            }
        }
    }
}

void SimModelTSC6::SetAllModels()
{
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        m_pSimModelPart[bodyPartIndex]->Update(true, false, false);
    }
}

bool SimModelTSC6::PrepareChangingModels()
{
    bool bAnyModelsChanged = false;
    if (m_ppChangingSimModelParts || m_pChangingTexturePart)
    {
        DeallocateChangingData();
    }
    m_ppChangingSimModelParts = new SimModelPart*[Character::kSIM_NUM_BODY_PARTS_TSC6];
    for (int bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN; bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END;
         bodyPart++)
    {
        unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
        m_ppChangingSimModelParts[bodyPartIndex] = NULL;
        unsigned int nCurrentModelID = m_pSimModelPart[bodyPartIndex]->GetCurrentModelID();
        unsigned int nNewModelID = m_pSimModelPart[bodyPartIndex]->GetExpectedModelID();
        if (nCurrentModelID != nNewModelID ||
            m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagModified))
        {
            bAnyModelsChanged = true;
            m_ppChangingSimModelParts[bodyPartIndex] = SimModelPart::CreateInstance((Character::eBodyPart)bodyPart);
            m_ppChangingSimModelParts[bodyPartIndex]->Init(this, false);
            m_ppChangingSimModelParts[bodyPartIndex]->SetSimDescription(GetSimDescriptionRef());
            m_ppChangingSimModelParts[bodyPartIndex]->SetModelFlag(SimModelPart::kModelFlagChanging, true);
        }
    }
    bool bAnyBodyPartsLoadedForMorphing;
    bool bChecked[Character::kSIM_NUM_BODY_PARTS_TSC6];
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        bChecked[bodyPartIndex] = false;
    }
    unsigned int connectionList[3];
    do
    {
        bAnyBodyPartsLoadedForMorphing = false;
        for (int bodyPart = Character::kSIM_BODY_PARTS_TSC6_BEGIN; bodyPart <= Character::kSIM_BODY_PARTS_TSC6_END;
             bodyPart++)
        {
            unsigned char bodyPartIndex = CasUtils::GetBodyPartIndex((Character::eBodyPart)bodyPart);
            if (m_ppChangingSimModelParts[bodyPartIndex] && !bChecked[bodyPartIndex])
            {
                unsigned int nConnectionListSize = 0;
                m_ppChangingSimModelParts[bodyPartIndex]->GetWeldableBodyPartConnections(connectionList,
                                                                                         nConnectionListSize, 3);
                for (unsigned int i = 0; i < nConnectionListSize; i++)
                {
                    if (connectionList[i] != Character::kINVALID_BODY_PART)
                    {
                        unsigned char bodyPartIndex2 =
                            CasUtils::GetBodyPartIndex((Character::eBodyPart)connectionList[i]);
                        if (!m_ppChangingSimModelParts[bodyPartIndex2])
                        {
                            bAnyModelsChanged = true;
                            bAnyBodyPartsLoadedForMorphing = true;
                            m_ppChangingSimModelParts[bodyPartIndex2] =
                                SimModelPart::CreateInstance((Character::eBodyPart)connectionList[i]);
                            m_ppChangingSimModelParts[bodyPartIndex2]->Init(this, false);
                            m_ppChangingSimModelParts[bodyPartIndex2]->SetSimDescription(GetSimDescriptionRef());
                            m_ppChangingSimModelParts[bodyPartIndex2]->SetModelFlag(SimModelPart::kModelFlagChanging,
                                                                                    true);
                        }
                    }
                }
                bChecked[bodyPartIndex] = true;
            }
        }
    } while (bAnyBodyPartsLoadedForMorphing);
    m_pChangingTexturePart = new SimTexturePart[kNumTextureParts];
    m_pChangingTexturePart[0].Init(this, Sim::kSIMPARTS_MAP_UL, CasSimDescription::s_SimPartsMapNames[0]);
    m_pChangingTexturePart[1].Init(this, Sim::kSIMPARTS_MAP_UR, CasSimDescription::s_SimPartsMapNames[1]);
    m_pChangingTexturePart[2].Init(this, Sim::kSIMPARTS_MAP_LL, CasSimDescription::s_SimPartsMapNames[2]);
    m_pChangingTexturePart[3].Init(this, Sim::kSIMPARTS_MAP_LR, CasSimDescription::s_SimPartsMapNames[3]);
    for (unsigned int i = 0; i < kNumTextureParts; i++)
    {
        m_pChangingTexturePart[i].Create(m_simTexturePart[i].GetBaseName(), (m_simTexturePart[i].IsHighRes()));
    }
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        if (m_ppChangingSimModelParts[bodyPartIndex])
        {
            m_ppChangingSimModelParts[bodyPartIndex]->ChangeModel(m_pSimModelPart[bodyPartIndex]->GetExpectedModelID(),
                                                                  false, false, false);
        }
    }
    return bAnyModelsChanged;
}

EIStaticModel* SimModelTSC6::GetModelPart(Character::eBodyPart bodyPart)
{ return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->GetModel(); }

unsigned char SimModelTSC6::GetChangedModels(int* modelIDList)
{
    bool bAnyChanged = false;
    if (modelIDList)
    {
        memset(modelIDList, -1, Character::kSIM_NUM_BODY_PARTS_TSC6 * sizeof(*modelIDList));
    }
    for (unsigned char nBodyPartIndex = 0; nBodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; nBodyPartIndex++)
    {
        unsigned int nCurrentModelID = m_pSimModelPart[nBodyPartIndex]->GetCurrentModelID();
        unsigned int nNewModelID = m_pSimModelPart[nBodyPartIndex]->GetExpectedModelID();
        if (nCurrentModelID != nNewModelID)
        {
            if (modelIDList)
            {
                modelIDList[nBodyPartIndex] = nNewModelID;
            }
            bAnyChanged = true;
        }
    }
    return bAnyChanged;
}

void SimModelTSC6::WeldChangedBodyParts() { WeldChangedBodyParts(m_pSimModelPart); }

void SimModelTSC6::WeldChangedBodyParts(SimModelPart** ppSimModelParts)
{
    unsigned int connectionList[3];
    bool bWelded[Character::kSIM_NUM_BODY_PARTS_TSC6][Character::kSIM_NUM_BODY_PARTS_TSC6];
    if (ppSimModelParts)
    {
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            for (unsigned char bodyPartIndex2 = 0; bodyPartIndex2 < Character::kSIM_NUM_BODY_PARTS_TSC6;
                 bodyPartIndex2++)
            {
                bWelded[bodyPartIndex][bodyPartIndex2] = 0;
            }
        }
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (ppSimModelParts[bodyPartIndex] &&
                ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagModified))
            {
                unsigned int nConnectionListSize = 0;
                ppSimModelParts[bodyPartIndex]->GetWeldableBodyPartConnections(connectionList, nConnectionListSize, 3);
                for (unsigned int i = 0; i < nConnectionListSize; i++)
                {
                    if (connectionList[i] != Character::kINVALID_BODY_PART)
                    {
                        unsigned char bodyPartIndex2 =
                            CasUtils::GetBodyPartIndex((Character::eBodyPart)connectionList[i]);
                        if (!bWelded[bodyPartIndex][bodyPartIndex2] && !bWelded[bodyPartIndex2][bodyPartIndex])
                        {
                            ppSimModelParts[bodyPartIndex]->WeldSharedVertices((Character::eBodyPart)connectionList[i],
                                                                               false);
                            bWelded[bodyPartIndex][bodyPartIndex2] = 1;
                            bWelded[bodyPartIndex2][bodyPartIndex] = 1;
                        }
                    }
                }
            }
        }
    }
}

void SimModelTSC6::UpdateReweld(bool bRemoveMorphResources) { UpdateReweld(bRemoveMorphResources, m_pSimModelPart); }

void SimModelTSC6::UpdateReweld(bool bRemoveMorphResources, SimModelPart** ppSimModelParts)
{
    if (ppSimModelParts)
    {
        WeldChangedBodyParts(ppSimModelParts);
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (ppSimModelParts[bodyPartIndex])
            {
                ppSimModelParts[bodyPartIndex]->RebuildModified();
            }
        }
        if (bRemoveMorphResources)
        {
            bool bNeedToMorph = false;
            for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
            {
                if (ppSimModelParts[bodyPartIndex] &&
                    ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphTargets) &&
                    !ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphResourcesFreed) &&
                    ppSimModelParts[bodyPartIndex]->GetModel() &&
                    ppSimModelParts[bodyPartIndex]->GetModel()->GetModel())
                {
                    ppSimModelParts[bodyPartIndex]->GetModel()->GetModel()->BuildDisplayListStripsMorph();
                    ppSimModelParts[bodyPartIndex]->SetModelFlag(SimModelPart::kModelFlagModified, true);
                    bNeedToMorph = true;
                }
            }
            if (bNeedToMorph)
            {
                for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6;
                     bodyPartIndex++)
                {
                    if (ppSimModelParts[bodyPartIndex] && ppSimModelParts[bodyPartIndex]->GetModel() &&
                        ppSimModelParts[bodyPartIndex]->GetModel()->GetModel())
                    {
                        ppSimModelParts[bodyPartIndex]->GetModel()->GetModel()->ResetStripsMorph();
                        ppSimModelParts[bodyPartIndex]->GetModel()->GetModel()->ApplyLatticesToStripsMorph();
                        ppSimModelParts[bodyPartIndex]->GetModel()->GetModel()->ApplyMorphTargetsToStripsMorph();
                        ppSimModelParts[bodyPartIndex]->GetModel()->GetModel()->BuildDisplayListStripsMorph();
                    }
                }
                DeallocateMorphResources(ppSimModelParts);
            }
        }
    }
}

bool SimModelTSC6::VerifyRequiredModels() { return VerifyRequiredModels(m_pSimModelPart); }

bool SimModelTSC6::VerifyRequiredModels(SimModelPart** ppSimModelParts)
{
    if (!ppSimModelParts)
    {
        return false;
    }
    bool bResult = true;
    for (unsigned char nBodyPartIndex = 0; nBodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; nBodyPartIndex++)
    {
        if (ppSimModelParts[nBodyPartIndex])
        {
            bResult &= ppSimModelParts[nBodyPartIndex]->VerifyRequiredModels();
        }
    }
    return bResult;
}

void SimModelTSC6::DeallocateAllModels()
{
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        m_pSimModelPart[bodyPartIndex]->DeallocateModel();
    }
}

bool SimModelTSC6::AllMorphDataDeallocated()
{
    for (unsigned int bodyPart = GetBodyPartStart(); bodyPart <= GetBodyPartEnd(); bodyPart++)
    {
        if (GetModelPart((Character::eBodyPart)bodyPart) && GetModelPart((Character::eBodyPart)bodyPart)->GetModel() &&
            (GetModelPart((Character::eBodyPart)bodyPart)->GetModel()->GetNumLattices() != 0 ||
             GetModelPart((Character::eBodyPart)bodyPart)->GetModel()->IsWeldable()))
        {
            if (!GetModelFlag((Character::eBodyPart)bodyPart, SimModelPart::kModelFlagMorphResourcesFreed))
            {
                return false;
            }
        }
    }
    return true;
}

void SimModelTSC6::GetImageModels(Sim::eImageModelSetType imageModelSetType,
                                  Character::eBodyPart* bodyParts,
                                  unsigned int nMaxBodyParts,
                                  unsigned int& nNumParts)
{
    nNumParts = 0;
    switch (imageModelSetType)
    {
        case Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT:
            GetPortraitModels(bodyParts, nMaxBodyParts, nNumParts);
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_SIMHEAD:
            GetSimHeadModels(bodyParts, nMaxBodyParts, nNumParts);
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_HEAD:
            if (nMaxBodyParts > 1)
            {
                bodyParts[0] = Character::kSIM_HEAD_TSC6;
                nNumParts = 1;
                bodyParts[1] = Character::kSIM_HAIR_TSC6;
                nNumParts = 2;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_FACIALFEATURE:
            if (nMaxBodyParts > 1)
            {
                bodyParts[0] = Character::kSIM_HEAD_TSC6;
                nNumParts = 1;
                bodyParts[1] = Character::kSIM_HAIR_TSC6;
                nNumParts = 2;
                bodyParts[2] = Character::kSIM_FACIALFEATURE_TSC6;
                nNumParts = 3;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_HAIR:
            if (nMaxBodyParts > 1)
            {
                bodyParts[0] = Character::kSIM_HEAD_TSC6;
                nNumParts = 1;
                bodyParts[1] = Character::kSIM_HAIR_TSC6;
                nNumParts = 2;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_GLASSES:
            if (nMaxBodyParts > 1)
            {
                bodyParts[0] = Character::kSIM_HEAD_TSC6;
                nNumParts = 1;
                bodyParts[1] = Character::kSIM_HAIR_TSC6;
                nNumParts = 2;
                bodyParts[2] = Character::kSIM_GLASSES_TSC6;
                nNumParts = 3;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_TORSO:
            if (nMaxBodyParts > 1)
            {
                bodyParts[0] = Character::kSIM_TORSO_TSC6;
                nNumParts = 1;
                bodyParts[1] = Character::kSIM_SLEEVES_TSC6;
                nNumParts = 2;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_LOWERBODY:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_LOWERBODY_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_SHOES:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_SHOES_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_HAT:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_HAT_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_NECKLACE_EARRING:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_NECKLACE_EARRING_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_ARM_ACCESSORY:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_ARM_ACCESSORY_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_BELT:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_BELT_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_ADDON_UPPER_BODY:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_ADDON_UPPER_BODY_TSC6;
                nNumParts = 1;
            }
            break;
        case Sim::kIMAGE_MODEL_SET_TYPE_ADDON_LOWER_BODY:
            if (nMaxBodyParts != 0)
            {
                bodyParts[0] = Character::kSIM_ADDON_LOWER_BODY_TSC6;
                nNumParts = 1;
            }
            break;
    }
}

void SimModelTSC6::GetPortraitModels(Character::eBodyPart* bodyParts,
                                     unsigned int nMaxBodyParts,
                                     unsigned int& nNumParts)
{
    nNumParts = 0;
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        if (m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagPortraitModel) &&
            nNumParts < nMaxBodyParts)
        {
            bodyParts[nNumParts++] = m_pSimModelPart[bodyPartIndex]->GetType();
        }
    }
}

void SimModelTSC6::GetSimHeadModels(Character::eBodyPart* bodyParts,
                                    unsigned int nMaxBodyParts,
                                    unsigned int& nNumParts)
{
    nNumParts = 0;
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        if (m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagSimHeadModel) &&
            nNumParts < nMaxBodyParts)
        {
            bodyParts[nNumParts++] = m_pSimModelPart[bodyPartIndex]->GetType();
        }
    }
}

void SimModelTSC6::ApplySkinToModels()
{
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        m_pSimModelPart[bodyPartIndex]->ApplySkin();
    }
}

void SimModelTSC6::ApplyAllLatticeMorphs() { ApplyAllLatticeMorphs(m_pSimModelPart); }

void SimModelTSC6::ApplyAllLatticeMorphs(SimModelPart** ppSimModelParts)
{
    EIStaticModel* bodyPartsToMorph[Character::kSIM_NUM_BODY_PARTS_TSC6];
    if (ppSimModelParts)
    {
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (ppSimModelParts[bodyPartIndex] &&
                ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagLatticeMorph) &&
                !ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphResourcesFreed))
            {
                bodyPartsToMorph[bodyPartIndex] = ppSimModelParts[bodyPartIndex]->GetModel();
                ppSimModelParts[bodyPartIndex]->SetModelFlag(SimModelPart::kModelFlagModified, true);
            }
            else
            {
                bodyPartsToMorph[bodyPartIndex] = NULL;
            }
        }
        MorphUtilities morpher(bodyPartsToMorph, GetSimDescriptionRef().GetSpecies());
        morpher.ApplyAllLatticeMorphs(m_pSimDesc);
    }
}

void SimModelTSC6::DeallocateMorphResources() { DeallocateMorphResources(m_pSimModelPart); }

void SimModelTSC6::DeallocateMorphResources(SimModelPart** ppSimModelParts)
{
    if (ppSimModelParts)
    {
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (ppSimModelParts[bodyPartIndex])
            {
                ppSimModelParts[bodyPartIndex]->DeallocateMorphResources();
            }
        }
    }
}

bool SimModelTSC6::BodyPartCanBeMorphedByMorphTargets(Character::eBodyPart bodyPart)
{
    return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->GetModelFlag(
        SimModelPart::kModelFlagMorphTargets);
}

bool SimModelTSC6::BodyPartContainsMorphTargets(Character::eBodyPart bodyPart)
{ return m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->ClothingSetHasMorphTargets(); }

void SimModelTSC6::ApplyAllMorphTargets(bool bUnregisterMorphTargets)
{ ApplyAllMorphTargets(bUnregisterMorphTargets, m_pSimModelPart); }

void SimModelTSC6::ApplyAllMorphTargets(bool bUnregisterMorphTargets, SimModelPart** ppSimModelParts)
{
    if (ppSimModelParts)
    {
        for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
        {
            if (ppSimModelParts[bodyPartIndex] &&
                ppSimModelParts[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphTargets))
            {
                ppSimModelParts[bodyPartIndex]->ApplyMorphTargets(bUnregisterMorphTargets);
            }
        }
    }
}

void SimModelTSC6::LoadCurrentBrowseMorphTargets(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion)
{ m_pSimModelPart[GetSimDescriptionRef().GetBodyPartIndex(bodyPart)]->LoadCurrentBrowseMorphTargets(morphRegion); }

Sim::eMorphTargetRegion SimModelTSC6::GetMorphRegionStart(Character::eBodyPart bodyPart)
{
    Sim::eMorphTargetRegion morphRegionStart;
    switch (bodyPart)
    {
        case Character::kSIM_HEAD_S2C:
        case Character::kSIM_HEAD_TSC6:
            morphRegionStart = Sim::kMORPH_TARGET_REGION_SIM_EYES;
            break;
        case Character::kPET_HEAD:
            morphRegionStart = Sim::kMORPH_TARGET_REGION_PET_FACIAL_EYES;
            break;
        case Character::kPET_EYES_REGION_BEARD:
            morphRegionStart = Sim::kMORPH_TARGET_REGION_PET_EYES_BEARD_EYES;
            break;
        case Character::kPET_SNOUT_REGION_BEARD:
            morphRegionStart = Sim::kMORPH_TARGET_REGION_PET_SNOUT_BEARD_SNOUT;
            break;
        default:
            morphRegionStart = Sim::kMORPH_TARGET_REGION_INVALID_REGION;
            break;
    }
    return morphRegionStart;
}

void SimModelTSC6::UnregisterUserSelectedMorphTargetsInRegion(Character::eBodyPart bodyPart,
                                                              Sim::eMorphTargetRegion morphRegion)
{
    if (!GetModelPart(bodyPart) || !GetModelPart(bodyPart)->GetModel())
    {
        return;
    }
    if (morphRegion != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
    {
        ERModel* pModel = GetModelPart(bodyPart)->GetModel();
        Sim::eMorphTargetRegion morphRegionStart = GetMorphRegionStart(bodyPart);
        if (morphRegionStart != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
        {
            pModel->UnregisterUserSelectedMorphTargetInRegion(morphRegion - morphRegionStart);
        }
    }
}

void SimModelTSC6::PromoteCurrentBrowseMorphTargets(Character::eBodyPart bodyPart, Sim::eMorphTargetRegion morphRegion)
{
    if (!GetModelPart(bodyPart) || !GetModelPart(bodyPart)->GetModel())
    {
        return;
    }
    if (morphRegion != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
    {
        ERModel* pModel = GetModelPart(bodyPart)->GetModel();
        Sim::eMorphTargetRegion morphRegionStart = GetMorphRegionStart(bodyPart);
        if (morphRegionStart != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
        {
            pModel->PromoteCurrentBrowseMorphTarget(morphRegion - morphRegionStart);
        }
    }
}

void SimModelTSC6::UnregisterCurrentBrowseMorphTargets(Character::eBodyPart bodyPart)
{
    if (!GetModelPart(bodyPart) || !GetModelPart(bodyPart)->GetModel())
    {
        return;
    }
    ERModel* pModel = GetModelPart(bodyPart)->GetModel();
    pModel->UnregisterCurrentBrowseMorphTargets();
}

void SimModelTSC6::CopyWeightsFromUserSelectedToCurrentBrowse(Character::eBodyPart bodyPart,
                                                              Sim::eMorphTargetRegion morphRegion)
{
    if (!GetModelPart(bodyPart) || !GetModelPart(bodyPart)->GetModel())
    {
        return;
    }
    if (morphRegion != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
    {
        ERModel* pModel = GetModelPart(bodyPart)->GetModel();
        Sim::eMorphTargetRegion morphRegionStart = GetMorphRegionStart(bodyPart);
        if (morphRegionStart != Sim::kMORPH_TARGET_REGION_INVALID_REGION)
        {
            pModel->CopyWeightsFromUserSelectedToCurrentBrowse(morphRegion - morphRegionStart);
        }
    }
}

void SimModelTSC6::CreateSkin(const char* szBaseName)
{
    for (unsigned int i = 0; i < kNumTextureParts; i++)
    {
        m_simTexturePart[i].Create(szBaseName, m_bHighRes);
    }
}

void SimModelTSC6::CompositeAllSkin() { CompositeAllSkin(m_simTexturePart); }

void SimModelTSC6::CompositeAllSkin(SimTexturePart* pSimTextureParts)
{
    if (pSimTextureParts && m_pSimDesc)
    {
        ERDataset* pSkinDataset = NULL;
        if (!GetSimDescriptionRef().GetFlag(kCharacterFlagPrecompositedSkin))
        {
            unsigned int nSkinTextureDatasetID = GetSimDescriptionRef().GetSkinTexturesDatasetID(!m_bHighRes);
            if (_datasetman.IsValid(nSkinTextureDatasetID))
            {
                pSkinDataset = _datasetman.AddRef(nSkinTextureDatasetID, NULL, 0);
            }
        }
        for (unsigned char i = 0; i < kNumTextureParts; i++)
        {
            pSimTextureParts[i].Composite();
        }
        if (pSkinDataset)
        {
            _datasetman.DelRef(pSkinDataset, EResourceManager::DISABLE_CACHING);
        }
    }
}

void SimModelTSC6::CompositeSkinPart(unsigned char partIndex)
{
    if (partIndex < kNumTextureParts)
    {
        m_simTexturePart[partIndex].Composite();
    }
}

void SimModelTSC6::HandleEventChangeCharacter(const CasEventChangeCharacter& event, CasMediator* pMediator)
{
    switch (event.GetChangeType())
    {
        case CasEventChangeCharacter::NEXT:
        case CasEventChangeCharacter::PREVIOUS:
            return;
        default:
            return;
        case CasEventChangeCharacter::SET:
        case CasEventChangeCharacter::WEAR_CLOTHING_INSTANCE:
            CasEventChangeCharacter::CharacterPart eventCharacterPart = event.GetPart();
            switch (eventCharacterPart)
            {
                case CasEventChangeCharacter::INNER_LAYER_TORSO:
                case CasEventChangeCharacter::INNER_LAYER_TORSO_TORSO_STYLE:
                case CasEventChangeCharacter::INNER_LAYER_TORSO_DEGRADATION:
                    m_simModelPartTorso.Update(true, true, true);
                    m_simModelPartSleeves.Update(true, true, true);
                    m_simModelPartBelt.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::INNER_LAYER_TORSO_TEXTURE:
                    m_simModelPartTorso.Update(false, true, false);
                    m_simModelPartSleeves.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::LOWERBODY:
                case CasEventChangeCharacter::LOWERBODY_LEG_STYLE:
                case CasEventChangeCharacter::LOWERBODY_DEGRADATION:
                    m_simModelPartLowerBody.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::LOWERBODY_TEXTURE:
                    m_simModelPartLowerBody.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::SHOES:
                case CasEventChangeCharacter::SHOES_DEGRADATION:
                    m_simModelPartShoes.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::SHOES_TEXTURE:
                    m_simModelPartShoes.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::HAIR:
                case CasEventChangeCharacter::HAIR_MODEL_CODE:
                case CasEventChangeCharacter::HAIR_DEGRADATION:
                    m_simModelPartHair.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::HAIR_STYLE:
                    m_simModelPartHair.Update(true, false, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::HAIR_TEXTURE:
                    m_simModelPartHair.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::HEAD:
                    m_simModelPartHead.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::FACIAL_FEATURE_TEXTURE:
                    m_simModelPartFacialFeature.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::FACIAL_FEATURE:
                case CasEventChangeCharacter::FACIAL_FEATURE_STYLE:
                case CasEventChangeCharacter::FACIAL_FEATURE_DEGRADATION:
                    m_simModelPartFacialFeature.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::TATTOO_ARM:
                case CasEventChangeCharacter::TATTOO_TORSO:
                case CasEventChangeCharacter::TATTOO_LOWER_BODY:
                case CasEventChangeCharacter::TATTOO_FACE:
                    CompositeAllSkin();
                    break;
                case CasEventChangeCharacter::HAT:
                    m_simModelPartHat.Update(true, true, true);
                    m_simModelPartHair.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::HAT_STYLE:
                    m_simModelPartHat.Update(true, false, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::HAT_TEXTURE:
                    m_simModelPartHat.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::GLASSES:
                    m_simModelPartGlasses.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::GLASSES_TEXTURE:
                    m_simModelPartGlasses.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::ARM_ACCESSORY:
                    m_simModelPartArmAccessory.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::ARM_ACCESSORY_STYLE:
                    m_simModelPartArmAccessory.Update(true, false, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::ARM_ACCESSORY_TEXTURE:
                    m_simModelPartArmAccessory.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::NECKLACE_EARRING:
                    m_simModelPartNecklaceEarring.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::NECKLACE_EARRING_TEXTURE:
                    m_simModelPartNecklaceEarring.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::BELT:
                    m_simModelPartBelt.Update(true, true, true);
                    WeldChangedBodyParts();
                    break;
                case CasEventChangeCharacter::BELT_TEXTURE:
                    m_simModelPartBelt.Update(false, true, false);
                    break;
                case CasEventChangeCharacter::BODY_TYPE:
                {
                    CasSimDescription& simDesc = GetSimDescriptionRef();
                    simDesc.SetBodyTypeMorphValues();
                    if (pMediator != NULL)
                    {
                        pMediator->PostEvent(
                            CasEventMorphCharacter(CasEventMorphCharacter::SIM_TORSO,
                                                   simDesc.GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO)));
                        pMediator->PostEvent(
                            CasEventMorphCharacter(CasEventMorphCharacter::SIM_ARMS,
                                                   simDesc.GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS)));
                        pMediator->PostEvent(
                            CasEventMorphCharacter(CasEventMorphCharacter::SIM_LEGS,
                                                   simDesc.GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS)));
                    }
                    break;
                }
                case CasEventChangeCharacter::SKIN_COLOR:
                    CompositeAllSkin();
                    break;
                default:
                    break;
            }
            break;
    }
}

void SimModelTSC6::HandleEventMorphCharacter(const CasEventMorphCharacter& event)
{
    switch (event.GetMorphRegion())
    {
        case CasEventMorphCharacter::SIM_TORSO:
        case CasEventMorphCharacter::SIM_ARMS:
        case CasEventMorphCharacter::SIM_HEAD:
        case CasEventMorphCharacter::SIM_LEGS:
        {
            EIStaticModel* ppModelList[Character::kSIM_NUM_BODY_PARTS_TSC6];
            for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
            {
                ppModelList[bodyPartIndex] = m_pSimModelPart[bodyPartIndex]->GetModel();
            }
            MorphUtilities morpher(ppModelList, GetSimDescription()->GetSpecies());
            morpher.ApplyLattice(event.GetMorphRegion(), event.GetMorphValue());
        }
        break;
        default:
            return;
        case CasEventMorphCharacter::SIM_EYES:
        case CasEventMorphCharacter::SIM_NOSE:
        case CasEventMorphCharacter::SIM_LIPS:
        case CasEventMorphCharacter::SIM_CHIN:
            for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
            {
                if (m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphTargets))
                {
                    m_pSimModelPart[bodyPartIndex]->HandleMorphTargetEvent(event);
                }
            }
            break;
    }
}

void SimModelTSC6::SetupPreMorphRegion(Sim::eMorphTargetRegion morphTargetRegion)
{
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        if (m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphTargets))
        {
            m_pSimModelPart[bodyPartIndex]->SetupPreMorphRegion(morphTargetRegion);
        }
    }
}

void SimModelTSC6::SetupPostMorphRegion(Sim::eMorphTargetRegion morphTargetRegion)
{
    for (unsigned char bodyPartIndex = 0; bodyPartIndex < Character::kSIM_NUM_BODY_PARTS_TSC6; bodyPartIndex++)
    {
        if (m_pSimModelPart[bodyPartIndex]->GetModelFlag(SimModelPart::kModelFlagMorphTargets))
        {
            m_pSimModelPart[bodyPartIndex]->SetupPostMorphRegion(morphTargetRegion);
        }
    }
}

SimModelPart* SimModelTSC6::GetChangingSimModelPart(Character::eBodyPart bodyPart)
{
    if (m_ppChangingSimModelParts == NULL)
    {
        return NULL;
    }
    unsigned char bodyPartDBIndex = CasUtils::GetBodyPartDBIndex(bodyPart);
    if (bodyPartDBIndex != Character::kINVALID_BODY_PART && m_ppChangingSimModelParts[bodyPartDBIndex] != NULL)
    {
        return m_ppChangingSimModelParts[bodyPartDBIndex];
    }
    return NULL;
}

EIStaticModel* SimModelTSC6::GetChangingModelPart(Character::eBodyPart bodyPart)
{
    if (m_ppChangingSimModelParts == NULL)
    {
        return NULL;
    }
    unsigned char bodyPartDBIndex = CasUtils::GetBodyPartDBIndex(bodyPart);
    if (bodyPartDBIndex != Character::kINVALID_BODY_PART && m_ppChangingSimModelParts[bodyPartDBIndex] != NULL)
    {
        return m_ppChangingSimModelParts[bodyPartDBIndex]->GetModel();
    }
    return NULL;
}

ERTexture* SimModelTSC6::GetChangingQuadrantTexture(Sim::eSimPartsMapLocation loc) const
{
    if (m_pChangingTexturePart != NULL)
    {
        return m_pChangingTexturePart[loc].GetTexture();
    }
    return NULL;
}
