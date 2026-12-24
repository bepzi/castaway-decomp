#include "target/game/esim.h"
#include "common/base/core/e_debug.h"
#include "common/engine/utility/qtimer.h"
#include "target/game/gamedata.h"
#include "common/base/core/e_sleep.h"
#include "common/engine/manager/e_animman.h"
#include "target/game/animation/adult_sim_animator.h"
#include "target/game/animation/boar_animator.h"
#include "target/game/animation/chimp_animator.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_modelman.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simcache.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/simhead.h"
#include "target/game/simulator/core/neighbor.h"
#include "common/engine/graphics/e_lights.h"
#include "target/game/e_simsdataman.h"
#include "common/base/core/e_vec3.h"
#include "simrenderer.h"
#include "espriterender.h"
#include "global.h"
#include "camera.h"
#include "plumbbob.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_rleveltuning.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/objselector.h"
#include "common/engine/core/e_app.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/animation/sanimator2.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_math.h"
#include "common/engine/core/e_engine.h"
#include "target/game/level/e_ilight.h"
#include "target/game/cas/simimagemaker.h"
#include "common/base/e_standard_macros.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/models.h"

static EVec3 _vGhostGreen(0.8f, 1.8f, 0.65f);
static ELights _ESim_GreenLight;
float SkillMeterParams::fBobDur = 0.5f;
EVec3 SkillMeterParams::vSkillMeterColor(0.12f, 0.12f, 1.0f);
EVec3 SkillMeterParams::vRepairMeterColor(0.25f, 0.6f, 0.25f);
float SkillMeterParams::OuterColorScaler = 1.2f;
float SkillMeterParams::fBobHeight = 0.0f;
float SkillMeterParams::fRotateZ = 0.0f;
float SkillMeterParams::fTranslateZ = 0.3f;
float SkillMeterParams::bobrange[2] = { -0.012f, 0.012f };
float SkillMeterParams::fpbobtime = 0.0f;
int SkillMeterParams::pbobS0 = 0;
int SkillMeterParams::pbobS1 = 1;
volatile ESim* ESim::s_changingSim = NULL;
static EVec3 bigPosVal(1e10f, 1e10f, 1e10f);
volatile int ESim::s_nNumInitializingSims;
const float ESim::PLUMBOB_TRANSITION_TIME = 0.3f;
const float ESim::PLUMBOB_POP_MAXSIZE = 1.5f;
E_IMPLEMENT_TYPE(ESim, 0);

E_IMPLEMENT_TYPE_STREAMING(ESim)

ESim::ESim(cXPerson* person)
{
    m_removeMorphResource = false;
    m_bUpdateSimModel = false;
#if defined(EA_PLATFORM_REVOLUTION)
    if (!person->GetServiceNPC())
    {
        m_nFramesToSyncEntityOnSimInitWiiHack = kNUM_FRAMES_TO_SYNC_ENTITY_ON_INITIAL_SIM_DRAW;
        s_nNumInitializingSims++;
        SyncPerEntity(true);
    }
#endif

    m_otd.SetDefaults();
    m_otd.pvPos = (EVec3*)&m_mOrient[3];
    m_otd.pInstance = this;
    m_otd.callbackParam1 = (unsigned int)this;
    m_otd.sortMode = E_SHADER_SORT_DEFAULT;
    m_otd.sortOffset = 0;
    m_otd.pmOrient = NULL;
    m_otd.pfnCallback = person->GetServiceNPC() ? ServiceNpcOrderTableCallback : SimOrderTableCallback;

    m_otdFurCards.SetDefaults();
    m_otdFurCards.pvPos = (EVec3*)&m_mOrient[3];
    m_otdFurCards.pInstance = this;
    m_otdFurCards.callbackParam1 = (unsigned int)this;
    m_otdFurCards.sortMode = E_SHADER_SORT_DEFAULT;
    m_otdFurCards.sortOffset = 0;
    m_otdFurCards.pmOrient = NULL;
    m_otdFurCards.m_flags |= E_OTD_FUR_CARDS;
    m_otdFurCards.pfnCallback = person->GetServiceNPC() ? ServiceNpcOrderTableCallback : SimOrderTableCallback;

    m_otdCensorRect.SetDefaults();
    m_otdCensorRect.pvPos = &bigPosVal;
    m_otdCensorRect.pInstance = this;
    m_otdCensorRect.callbackParam1 = (unsigned int)this;
    m_otdCensorRect.sortMode = E_SHADER_SORT_DEFAULT;
    m_otdCensorRect.sortOffset = -1;
    m_otdCensorRect.pmOrient = NULL;
    m_otdCensorRect.pfnCallback = CensorOrderTableCallback;

    m_otdProps.SetDefaults();
    m_otdProps.pvPos = (EVec3*)&m_mOrient[3];
    m_otdProps.pInstance = this;
    m_otdProps.callbackParam1 = (unsigned int)this;
    m_otdProps.sortMode = E_SHADER_SORT_DEFAULT;
    m_otdProps.sortOffset = 0;
    m_otdProps.pmOrient = NULL;
    m_otdProps.pfnCallback = PropOrderTableCallback;

    m_otdSkillMeter.SetDefaults();
    m_otdSkillMeter.pmOrient = NULL;
    m_otdSkillMeter.pLights = NULL;
    m_otdSkillMeter.pInstance = this;
    m_otdSkillMeter.pvPos = (EVec3*)&m_mOrient[3];
    m_pSimHead = NULL;
    m_pSimModel = NULL;
    m_otdSkillMeter.pfnCallback = SkillMeterOrderTableCallback;
    m_otdSkillMeter.sortMode = E_SHADER_SORT_DEFAULT;
    m_otdSkillMeter.sortOffset = 0;

    m_pPerson = person;
    m_pXOb = (cXObject*)person;
    m_pPlumbBob = NULL;
    m_pTrackBase = NULL;
    m_pShadow = NULL;
    m_scaletime = 0.0f;
    m_ring_S0 = 0;
    m_ring_S1 = 1;
    m_skillmeterValue = 0.0f;
    m_plumbBobState = kHeadMarkerPlumbBob;
    m_shouldFrontPlaneFade = eFrontPlaneFadeNone;
    m_shouldInterestFade = 0;
    m_iQueueCount = 0;
    m_queuedOperationInProgress = false;
    m_nTypeOfObject = 0;
    m_pSimModel = NULL;
    m_pSimHead = NULL;
    m_instanceFlags = (m_instanceFlags | E_INSTANCE_ALWAYSUPDATE) & ~E_INSTANCE_UNKNOWN9;
    m_AC.SetModelScaler(kModelFixedToFloat);
    m_curtainModel = NULL;
    m_curtainIsVisible = false;
    m_curtainShouldBeVisible = false;
    m_curtainCurrentHeight = 0.0f;
    m_bCurrentlyChangingOutfit = false;
    m_bDontDrawCurtainWhenChangingSkin = false;
    m_SkinChangeStage = kSIM_SKINCHANGE_STATE_NONE;
    m_queuedOperationInProgress = true;
    m_bIsModelLoaded = false;
    m_bCheckThumbnail = false;
    m_prevFrameCensorState = 0;

    m_pShadow = new ESimShadow(m_pPerson);
    _simsdataman.QueueCommand(this, kESimCommandInitModel);
    m_pSkillMeterRenderer = NULL;
}

ESim::~ESim()
{
    if (HasQueuedOperation())
    {
        _simsdataman.FlushCommands();
    }

    _pGfx->Flush();
    SAFE_DELETE(m_pSimHead);
    TryCacheModel(true);
    SAFE_DEL_REF(m_pPlumbBob);
    SAFE_DEL_REF(m_curtainModel);
    DestroyShadow();
    UnloadRequiredAnimations();
    SAFE_DEL_REF(m_pTrackBase);

    if (s_changingSim == this)
    {
        s_changingSim = NULL;
    }
}

void ESim::InitModel()
{
    while (!m_pPerson->GetMiscFlag(cXObject::kMF_Initialized))
    {
        ESleep sleeper;
        sleeper.Sleep(10);
    }

    InitShadow();
    InitAnimation();

    const Sim::NPC* pServiceNPC = m_pPerson->GetServiceNPC();
    if (pServiceNPC)
    {
        InitServiceNPC(pServiceNPC);
    }
    else
    {
        InitNormalSim();
        m_pPlumbBob = _modelman.AddRef(kModel_diamond, NULL, 0);
        TryCacheModel(false);
    }

    SAFE_DEL_REF(m_pTrackBase);
    m_pTrackBase = _modelman.AddRef(kModel_tracking_cursor, NULL, 0);
    m_curtainModel = _modelman.AddRef(kModel_shower_curtain, NULL, 0);

    m_bSimIsHidden = false;
    m_SkinChangeStage = ESim::kSIM_SKINCHANGE_STATE_NONE;
    m_bCurrentlyChangingOutfit = false;
    m_bSkipDrawNextFrame = true;

    if (_gd.IsAuthorMode())
    {
        DrawSim(true);
    }
    else
    {
        DrawSim(false);
    }

    m_bCheckThumbnail = true;
    m_bIsModelLoaded = true;
}

void ESim::InitShadow()
{
    if (!m_pShadow)
    {
        return;
    }
    if (m_pShadow->GetModel())
    {
        return;
    }

    EMat4 mShadow;
    GetOrient(mShadow);
    mShadow.PostTranslate(0.0f, 0.0f, 0.1f);

    unsigned int modelId = 0;
    if (m_pPerson->GetSimDescription())
    {
        modelId = kModel_shadow_adult;
    }
    else if (IsChimp())
    {
        modelId = kModel_mchimp;
    }
    else if (IsBoar())
    {
        modelId = kModel_hboar;
    }

    m_pShadow->SetModel(modelId, false, this, &m_AC);
    m_pShadow->SetOrient(mShadow);
    m_pShadow->SetShadowInterpolated(true);
    m_pShadow->Init();
}

void ESim::DestroyShadow()
{
    if (!m_pShadow)
    {
        return;
    }

    if (m_pShadow->GetLevel())
    {
        m_pShadow->GetLevel()->RemoveInstance(m_pShadow);
    }
    SAFE_DELETE(m_pShadow);
}

void ESim::InitAnimation()
{
    if (IsChimp())
    {
        m_AC.Init(kCharacter_mchimp, E_AC_SIM_TYPE, 0);
        m_AC.SetTrackAnim(E_AC_IDLE_TRACK, kAnimation_s_idle_loop1, E_AC_BLEND_DEFAULT, -1.0f, NULL);

        for (unsigned int i = 0; i < ChimpAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.AddRef(ChimpAnimator::s_lRequiredAnimations[i], NULL, 0);
        }
    }
    else if (IsBoar())
    {
        m_AC.Init(kCharacter_hboar, E_AC_SIM_TYPE, 0);
        m_AC.SetTrackAnim(E_AC_IDLE_TRACK, kAnimation_h_idle_loop1, E_AC_BLEND_DEFAULT, -1.0f, NULL);

        for (unsigned int i = 0; i < BoarAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.AddRef(BoarAnimator::s_lRequiredAnimations[i], NULL, 0);
        }
    }
    else
    {
        if (IsMale())
        {
            m_AC.Init(kCharacter_female_adult, E_AC_SIM_TYPE, 0);
        }
        else
        {
            m_AC.Init(kCharacter_female_adult, E_AC_SIM_TYPE, 0);
        }

        EACTrack* pTrack = m_AC.SetTrackAnim(E_AC_IDLE_TRACK, kAnimation_a_idle_wr, E_AC_BLEND_DEFAULT, -1.0f, NULL);
        m_AC.SetTrackPos(pTrack, 0.95f, true);

        for (unsigned int i = 0; i < AdultSimAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.AddRef(AdultSimAnimator::s_lRequiredAnimations[i], NULL, 0);
        }
    }

    m_AC.SetGlobalSpeed(1.0f);
}

void ESim::UnloadRequiredAnimations()
{
    if (m_pPerson->IsPet())
    {
        switch (m_pPerson->GetSimDescription()->GetSimType()) {}
    }
    else if (IsChimp())
    {
        for (unsigned int i = 0; i < ChimpAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.DelRef(ChimpAnimator::s_lRequiredAnimations[i], EResourceManager::ENABLE_CACHING);
        }
    }
    else if (IsBoar())
    {
        for (unsigned int i = 0; i < BoarAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.DelRef(BoarAnimator::s_lRequiredAnimations[i], EResourceManager::ENABLE_CACHING);
        }
    }
    else
    {
        for (unsigned int i = 0; i < AdultSimAnimator::s_nNumRequiredAnimations; i++)
        {
            _animman.DelRef(AdultSimAnimator::s_lRequiredAnimations[i], EResourceManager::ENABLE_CACHING);
        }
    }
}

void ESim::InitServiceNPC(const Sim::NPC* pServiceNPC)
{
    if (!pServiceNPC->body)
    {
        return;
    }

    char guidStr[32];
    Sprintf(guidStr, "sim_%08X", GetPerson()->GetSelector()->GetGUID());
    unsigned int nPredefinedSimDatasetID = EResourceManager::CalcId(guidStr, true);
    if (_datasetman.IsValid(nPredefinedSimDatasetID))
    {
        ERDataset* pRes = _datasetman.AddRef(nPredefinedSimDatasetID, NULL, 0);
        if (pRes)
        {
            _datasetman.DelRef(pRes, EResourceManager::DISABLE_CACHING);
        }
    }

    SAFE_DEL_REF(m_instanceData.m_pModel);
    m_instanceData.m_pModel = _modelman.AddRef(pServiceNPC->body, NULL, 0);
}

void ESim::InitNormalSim()
{
    QTimer timer;
    timer.SetLastTime();
    timer.SetLastTime();

    m_removeMorphResource = true;
    m_bCurrentlyChangingOutfit = false;

    if (!ReadModelFromCache())
    {
        m_pSimModel = new SimModelTSC6;
        m_pSimModel->Init(m_pPerson->GetSimDescription(), false);

        EString strFullName;
        m_pPerson->GetSelector()->GetSkinName(strFullName, false);
        m_pSimModel->CreateSkin(strFullName.c_str());
        m_pSimModel->ChangeClothing(true, false);

        if (m_pPerson->GetSimDescription())
        {
            m_pPerson->GetSimDescription()->SetAllClothingItemsFromInventory(m_pPerson->GetNeighborID());
            m_pPerson->GetNeighbor()->SetNeighborPersonData(Neighbor::kNeighborDataSkinColor,
                                                            m_pPerson->GetSimDescription()->GetSkinColor());
        }
    }
    else
    {
        if (m_pPerson->GetSimDescription())
        {
            m_pPerson->GetSimDescription()->SetAllClothingItemsFromInventory(m_pPerson->GetNeighborID());
        }
        UpdateSimModel();
    }

    m_pSimHead = new ESims3DHead(this);
}

bool ESim::ReadModelFromCache()
{
    if (m_pPerson->GetServiceNPC())
    {
        return false;
    }
    if (m_pPerson && m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit) != SAnimator::kOutfitNormal)
    {
        return false;
    }

    unsigned int guid = GetPerson()->GetSelector()->GetGUID();
    SimModelTSC6* pSimModel = GetNeighborhood()->GetSimCache().GetModelFromCacheByGUID(guid);
    if (!pSimModel)
    {
        return false;
    }

    if (m_pSimModel != pSimModel)
    {
        delete m_pSimModel;
        m_pSimModel = pSimModel;
    }

    m_pSimModel->SetSimDescription(m_pPerson->GetSimDescription());
    return true;
}

bool ESim::TryCacheModel(bool bDeleteModel)
{
    if (m_pPerson->GetServiceNPC())
    {
        return false;
    }

    if ((m_pPerson && m_pPerson->GetPersonData(cXPerson::kPersonDataOutfit) != SAnimator::kOutfitNormal) ||
        m_bCurrentlyChangingOutfit || m_SkinChangeStage != kSIM_SKINCHANGE_STATE_NONE)
    {
        if (bDeleteModel && m_pSimModel)
        {
            SimModelTSC6* pCachedSimModel =
                GetNeighborhood()->GetSimCache().GetModelFromCacheByGUID(m_pPerson->GetSelector()->GetGUID());
            if (pCachedSimModel && pCachedSimModel == m_pSimModel)
            {
                GetNeighborhood()->GetSimCache().ClearOneSimFromCache(m_pPerson->GetSelector()->GetGUID());
                m_pSimModel = NULL;
            }

            SAFE_DELETE(m_pSimModel);
        }

        return false;
    }

    bool retval = false;
    if (m_pPerson)
    {
        GetNeighborhood()->GetSimCache().TransferModelToCache(m_pPerson->GetSelector()->GetGUID(), m_pSimModel);
        retval = true;
    }

    if (bDeleteModel && !retval)
    {
        SAFE_DELETE(m_pSimModel);
    }
    else if (bDeleteModel)
    {
        m_pSimModel = NULL;
    }

    return retval;
}

bool ESim::IsAdult() { return m_pPerson->IsAdult(); }

bool ESim::IsMale() { return m_pPerson->IsMale(); }

bool ESim::IsChild() { return m_pPerson->IsChild(); }

bool ESim::IsPet() { return m_pPerson->IsPet(); }

bool ESim::IsChimp() { return m_pPerson->IsChimp(); }

bool ESim::IsBoar() { return m_pPerson->IsBoar(); }

void ESim::DrawPlumbBob(ERC*)
{
    if (HasQueuedOperation())
    {
        return;
    }

    PlumbBob* pPlumbBob = GetPlumbBob();
    if (!pPlumbBob)
    {
        return;
    }

    float scaleFactor;
    switch (m_plumbBobState)
    {
        case kHeadMarkerPlumbBobOutToSkill:
            if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME)
            {
                scaleFactor = m_plumbBobTransitionTime / PLUMBOB_TRANSITION_TIME;
            }
            else
            {
                m_plumbBobState = kHeadMarkerSkillIn;
                m_plumbBobTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerPlumbBobIn:
            if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME * kPopGrowPortion)
            {
                scaleFactor = m_plumbBobTransitionTime / (PLUMBOB_TRANSITION_TIME * kPopGrowPortion);
            }
            else if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME)
            {
                scaleFactor = 1.0f;
            }
            else
            {
                m_plumbBobState = kHeadMarkerPlumbBob;
            }
            break;
    }
}

float ESim::UpdatePlumbBob(EVec3& vInnerColor, EVec3& vOuterColor)
{
    if (GetPlayerIndex() == 0)
    {
        SkillMeterParams::UpdateBobAndRotation();
    }

    float scaleFactor = 1.0f;
    switch (m_plumbBobState)
    {
        case kHeadMarkerSkillOut:
            if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME)
            {
                scaleFactor -= m_plumbBobTransitionTime / PLUMBOB_TRANSITION_TIME;
            }
            else
            {
                m_plumbBobTransitionTime = 0.0f;
                m_plumbBobState = kHeadMarkerPlumbBobIn;
                scaleFactor = m_plumbBobTransitionTime;
            }
            break;

        case kHeadMarkerSkillIn:
            if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME * kPopGrowPortion)
            {
                scaleFactor =
                    (PLUMBOB_POP_MAXSIZE * m_plumbBobTransitionTime) / (PLUMBOB_TRANSITION_TIME * kPopGrowPortion);
            }
            else if (m_plumbBobTransitionTime < PLUMBOB_TRANSITION_TIME)
            {
                scaleFactor = (m_plumbBobTransitionTime - PLUMBOB_TRANSITION_TIME * kPopGrowPortion) /
                              (PLUMBOB_TRANSITION_TIME * kPopSettlePortion);
                scaleFactor = 1.0f + (PLUMBOB_POP_MAXSIZE - 1.0f) * (1.0f - scaleFactor);
            }
            else
            {
                m_plumbBobState = kHeadMarkerSkill;
            }
            break;
    }

    if (m_plumbBobState == kHeadMarkerSkill || m_plumbBobState == kHeadMarkerSkillOut ||
        m_plumbBobState == kHeadMarkerSkillIn)
    {
        vInnerColor = SkillMeterParams::vSkillMeterColor;
    }
    else
    {
        vInnerColor = SkillMeterParams::vRepairMeterColor;
    }

    vOuterColor = vInnerColor * SkillMeterParams::OuterColorScaler;
    return scaleFactor;
}

void ESim::DrawSkillMeter(ERC* prc)
{
    EVec3 vColorInner;
    EVec3 vColorOuter;
    UpdatePlumbBob(vColorInner, vColorOuter);
    if (m_pSkillMeterRenderer)
    {
        m_pSkillMeterRenderer->DrawSkillMeter(prc);
    }
}

void ESim::SetPlumbBobState(unsigned int plumbBobState)
{
    E_ASSERT(GetPlumbBob());
    switch (plumbBobState)
    {
        case kHeadMarkerPlumbBob:
            if (m_plumbBobState == kHeadMarkerSkill)
            {
                m_plumbBobState = kHeadMarkerSkillOut;
                m_plumbBobTransitionTime = 0.0f;
            }
            else if (m_plumbBobState != kHeadMarkerPlumbBob && m_plumbBobState != kHeadMarkerSkillOut &&
                     m_plumbBobState != kHeadMarkerPlumbBobIn)
            {
                m_plumbBobState = kHeadMarkerPlumbBobIn;
                m_plumbBobTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerSkill:
            if (m_plumbBobState == kHeadMarkerPlumbBob)
            {
                m_plumbBobState = kHeadMarkerPlumbBobOutToSkill;
                m_plumbBobTransitionTime = 0.0f;
            }
            else if (m_plumbBobState != kHeadMarkerSkill && m_plumbBobState != kHeadMarkerPlumbBobOutToSkill &&
                     m_plumbBobState != kHeadMarkerSkillIn)
            {
                m_plumbBobState = kHeadMarkerSkillIn;
                m_plumbBobTransitionTime = 0.0f;
            }
            break;

        case kHeadMarkerIcon:
            m_plumbBobState = plumbBobState;
            break;
    }
}

void ESim::PropOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData)
{
    ESim* pThis = (ESim*)pData->pInstance;
    if (pThis->m_drawSimThisFrame)
    {
        int nNodes = pThis->m_AC.GetNodeCount();
        EMat4* pmNodes = pThis->m_AC.GetNodeMatrices();
        if (!pmNodes || !nNodes)
        {
            return;
        }

        ERC* prc = renderParam.prc;
        prc->ModelMatrixList(pmNodes, nNodes);
        pThis->m_pPerson->GetSAnimator()->DrawProps(prc, false, NULL);
    }

    renderParam.DirtyModelMatrix();
    renderParam.DirtyShader();
    renderParam.DirtyLights();
}

void ESim::SimOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData)
{
    ERC* prc = renderParam.prc;
    ESim* pThis = (ESim*)pData->pInstance;
    EVec3 pos;
    pThis->GetPos(pos);
    if (pThis->m_drawSimThisFrame)
    {
        int nNodes = pThis->m_AC.GetNodeCount();
        EMat4* pmNodes = pThis->m_AC.GetNodeMatrices();

        float scale = 1.0f;
        if (scale != 1.0f)
        {
            for (int c = 0; c < nNodes; c++)
            {
                float pos_scale = scale;
                EVec3 scaled_pos = pos_scale * pos;
                EVec3 delta_pos = pos - scaled_pos;
                float final_scale = delta_pos.x / scaled_pos.x;
                pmNodes[c].d[3][0] += final_scale * pos.x;
                pmNodes[c].d[3][1] += final_scale * pos.y;
                pmNodes[c].PostScale(scale);
            }
        }

        if (!pmNodes || !nNodes)
        {
            return;
        }

        if (!pThis->m_bSimIsHidden)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            cXPerson* plumbbobPerson = _globals._pSelectedSim;
            prc->SetVertexMorphingOnOrOff(pThis->GetPerson() == plumbbobPerson);
#endif
            if (pThis->m_pSimModel)
            {
                SimRenderer::Render(prc, pThis->m_pSimModel, pThis->m_AC, NULL, pmNodes, nNodes, false, true, true);
            }
#if defined(EA_PLATFORM_REVOLUTION)
            prc->SetVertexMorphingOnOrOff(true);
#endif
        }

        if (pThis->m_removeMorphResource)
        {
            pThis->m_removeMorphResource = false;
            pThis->m_pSimModel->DeallocateMorphResources();
        }
    }

    pThis->DrawSimAndNpcCommonItems(prc);
    renderParam.DirtyModelMatrix();
    renderParam.DirtyShader();
    renderParam.DirtyLights();
}

void ESim::CensorOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData)
{
    ERC* prc = renderParam.prc;
    ESim* pThis = (ESim*)pData->pInstance;
    if (pThis->m_drawSimThisFrame)
    {
        prc->SetAlpha(1.0f);
        pThis->m_pPerson->GetSAnimator()->DrawCensor(prc);
        prc->SetAlpha(pThis->GetInstAlpha());
    }

    renderParam.DirtyModelMatrix();
    renderParam.DirtyShader();
}

void ESim::DrawCharacterModel(ERC* prc, EMat4* pmNodes, unsigned int nNodes)
{ SimRenderer::Render(prc, m_pSimModel, m_AC, NULL, pmNodes, nNodes, false, true, true); }

void ESim::ServiceNpcOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData)
{
    if (pData->m_flags & E_OTD_FUR_CARDS)
    {
        return;
    }

    ESim* pThis = (ESim*)pData->pInstance;
    ERC* prc = renderParam.prc;
    if (pThis->m_drawSimThisFrame)
    {
        EMat4 mOrient;
        pThis->GetOrient(mOrient);
        pThis->m_AC.Draw(prc, pThis->m_instanceData.m_pModel, mOrient);
        pThis->m_pPerson->GetSAnimator()->DrawProps(prc, false, NULL);
    }

    pThis->DrawSimAndNpcCommonItems(prc);
    renderParam.DirtyModelMatrix();
    renderParam.DirtyShader();
}

static const float kCurtainHeight = 2.0f;

void ESim::DrawSimAndNpcCommonItems(ERC* prc)
{
    if (m_curtainModel && m_curtainIsVisible)
    {
        EMat4 mat;
        GetOrient(mat);
        mat.PreScale(m_curtainModel->m_scaler);
        float Height = HermiteBlend(m_curtainCurrentHeight, 0.0f, 0.0f);
        mat.d[3][2] += kCurtainHeight * Height - kCurtainHeight;

        prc->ModelMatrix(&mat);
        m_curtainModel->Draw(prc);
    }

    if (_globals.m_renderPass)
    {
        return;
    }
    if (_globals.m_pCameraDirector->IsInSocialModePlayerControlledCameraMode())
    {
        return;
    }

    bool bDoAnimate = false;
    if (m_cursFlags & (kCursFlagHighlightPlayer1 | kCursFlagHighlightPlayer2))
    {
        if (m_cursFlags & kCursFlagHighlightPlayer1)
        {
            bDoAnimate = true;
        }
        DrawCursorHighLight(prc, bDoAnimate);
    }
}

void ESim::SkillMeterOrderTableCallback(ELevelDrawData& renderParam, EOrderTableData* pData)
{
    ESim* pThis = (ESim*)pData->pInstance;
    switch (pThis->m_plumbBobState)
    {
        case kHeadMarkerPlumbBob:
        case kHeadMarkerPlumbBobOutToSkill:
        case kHeadMarkerPlumbBobIn:
            pThis->DrawPlumbBob(renderParam.prc);
            break;
        case kHeadMarkerSkill:
        case kHeadMarkerSkillOut:
        case kHeadMarkerSkillIn:
            pThis->DrawSkillMeter(renderParam.prc);
            break;
    }

    renderParam.DirtyShader();
    renderParam.DirtyModelMatrix();
    renderParam.DirtyViewMatrix();
    renderParam.DirtyLights();
}

static const float kTrackCursorPulseTime = 0.4f;

void ESim::DrawCursorHighLight(ERC* prc, bool bDoAnimation)
{
    if (_globals.Cheats.m_debugDisableObjectHighlighting)
    {
        return;
    }
    if (_globals._pSelectedSim == m_pPerson)
    {
        return;
    }
    if (HasQueuedOperation())
    {
        return;
    }

    EVec3 playerColor = PlumbBob::s_plumbBobParms.m_playerColor;
    EMat4 mOrient;
    GetOrient(mOrient);
    EVec3& m_vPos = mOrient[3];

    m_scaletime += _dt;
    if (!bDoAnimation)
    {
        m_scaletime = 0.0f;
        playerColor = EVec3(0.0f, 1.0f, 1.0f);
    }

    float _range[2] = { 1.1f, 1.6f };
    if (m_scaletime > kTrackCursorPulseTime)
    {
        m_scaletime = 0.0f;
        int tmp = m_ring_S0;
        m_ring_S0 = m_ring_S1;
        m_ring_S1 = tmp;
    }

    float mu = HermiteBlend(m_scaletime / kTrackCursorPulseTime, 0.0f, 0.0f);
    float wmu = BlendFloat(mu, _range[m_ring_S0], _range[m_ring_S1]);

    float xyscale = wmu;
    float zscale = 1.0f;
    if (m_pTrackBase->IsIntVerts())
    {
        xyscale *= m_pTrackBase->m_scaler;
        zscale *= m_pTrackBase->m_scaler;
    }

    EMat4 mStatic;
    mStatic.Id();
    mStatic.Scale(xyscale, xyscale, zscale);
    mStatic.PostTranslate(m_vPos.x, m_vPos.y, 0.1f + m_vPos.z);
    prc->ModelMatrix(&mStatic);

    ELights _deflight;
    _deflight.numDir = 0;
    _deflight.numPoint = 0;
    _deflight.amb.vColor = playerColor;
    prc->Lights(&_deflight);
    m_pTrackBase->Draw(prc);
}

void ESim::DoAnimation()
{
    if (!m_bIsModelLoaded || !m_pPerson->IsInWorld())
    {
        return;
    }

    const EMat4& mOrient = GetOrient();
    m_AC.Compute(mOrient);
}

void ESim::DoLightingCalculation() {}

void ESim::Draw(ELevelDrawData& renderParam)
{
    ELights* pLights;
    if (!m_bIsModelLoaded || !m_pPerson->IsInWorld())
    {
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (m_nFramesToSyncEntityOnSimInitWiiHack > 0)
    {
        m_nFramesToSyncEntityOnSimInitWiiHack--;
        if (m_nFramesToSyncEntityOnSimInitWiiHack == 0)
        {
            s_nNumInitializingSims = EMAX(0, s_nNumInitializingSims - 1);
            if (s_nNumInitializingSims == 0)
            {
                SyncPerEntity(false);
            }
        }
    }
#endif

    if (m_pPerson->GetData(cXObject::kObjDataHidden) != 0)
    {
        return;
    }

    if (m_pPerson->IsGreen())
    {
        _ESim_GreenLight.amb.vColor = _vGhostGreen;
        _ESim_GreenLight.numDir = 0;
        _ESim_GreenLight.numPoint = 0;
        pLights = &_ESim_GreenLight;
        m_propLights = *pLights;
    }
    else
    {
        pLights = &m_instanceData.m_lights;
        CalcLights(m_instanceData.m_boundSphere.vCenter, *pLights, false, false);
        m_propLights = *pLights;

        EVec3 ambColor = pLights->amb.vColor;
        ambColor *= g_simLightingTuning.m_simBrightness;
        float ambMinimum = g_simLightingTuning.m_simAmbientMinimum;
        float brightness = CalcColorIntensity(ambColor);
        if (brightness < ambMinimum)
        {
            if (brightness < 0.000001f)
            {
                ambColor = EVec3(ambMinimum);
            }
            else
            {
                float x = ambMinimum / brightness;
                ambColor *= x;
            }
        }

        pLights->amb.vColor = ambColor;

        float contrast = g_simLightingTuning.m_simContrast;
        for (int i = 0; i < pLights->numDir; i++)
        {
            pLights->dir[i].vColor *= contrast;
        }

        for (int i = 0; i < pLights->numPoint; i++)
        {
            pLights->point[i].vColor *= contrast;
        }

        EVec3 fillDir(0.0f, 0.0f, -1.0f);
        EMat4 fillOrientation;
        fillOrientation.RotateY(-HALF_PI);
        fillDir = fillDir * fillOrientation;
        EVec3 vDir = renderParam.pWin->m_mLookAtPos.VectorRotate(fillDir);

        if (pLights->numDir == ELights::kMaxDirLights)
        {
            pLights->numDir--;
        }

        pLights->dir[pLights->numDir].vDir = vDir;
        pLights->dir[pLights->numDir].vColor = EVec3(g_simLightingTuning.m_simEdgeLightIntensity);
        pLights->numDir++;
    }

    m_drawSimThisFrame = true;
    if (m_bSkipDrawNextFrame == true || !m_bDrawSim || (HasQueuedOperation() && !m_bCurrentlyChangingOutfit))
    {
        m_bSkipDrawNextFrame = false;
        m_drawSimThisFrame = false;
    }

    EVec3 vEye;
    EVec3 vPos;
    vEye = _globals._pCurCam->GetEye();
    m_pPerson->GetSAnimator()->GetBonePos(SAnimator::kPelvisBoneID, vPos);
    vPos.z = 2.0f;

    if (m_pPerson->GetPersonData(cXPerson::kPersonDataCensorship))
    {
        float curAlpha = GetInstAlpha();
        if (curAlpha && curAlpha < 1.0f)
        {
            SetInstAlpha(0.0f);
        }
    }

    m_otd.pLights = pLights;
    m_otdFurCards.pLights = pLights;
    m_otdCensorRect.pLights = pLights;
    m_otdProps.pLights = &m_propLights;

    float fAlpha = GetInstAlpha();
    if (fAlpha == 0.0f)
    {
        return;
    }

    if (fAlpha < 1.0f)
    {
        InsertInOrderTable(m_otd);
        InsertInOrderTable(m_otdProps);
    }
    else
    {
        renderParam.Lights(m_otd.pLights);
        m_otd.pfnCallback(renderParam, &m_otd);
        renderParam.DirtyViewMatrix();

        if (!m_pPerson->GetSAnimator()->PropsHaveAlpha())
        {
            renderParam.Lights(m_otdProps.pLights);
            m_otdProps.pfnCallback(renderParam, &m_otdProps);
            renderParam.DirtyViewMatrix();
        }
        else
        {
            InsertInOrderTable(m_otdProps);
        }

        InsertInOrderTable(m_otdCensorRect);
    }

    InsertInOrderTable(m_otdSkillMeter);
}

void ESim::Update()
{
    if (!m_bIsModelLoaded)
    {
        return;
    }
    if (!_pApp->IsCallingThread())
    {
        return;
    }

    UpdateQueuedOperation();
    UpdateSkinChange();
    UpdateShowerCurtain();

    if (HasQueuedOperation() || !m_pPerson->IsInWorld())
    {
        return;
    }

    m_pPerson->GetSAnimator()->Update();
    int currCensorState = m_pPerson->GetPersonData(cXPerson::kPersonDataCensorship);
    if (currCensorState == 0 && m_prevFrameCensorState)
    {
        m_instanceAlpha = 1.0f;
    }

    m_prevFrameCensorState = currCensorState;

    UpdatePlumbBob();
    UpdateShadow();

    if (m_drawSimThisFrame == true && m_bCheckThumbnail == true && m_pPerson && !m_pPerson->GetServiceNPC())
    {
        ERShader* pShader = NULL;
        GetPerson()->GetSelector()->GetThumbnail(&pShader);
        if (pShader)
        {
            pShader->DelRef();
        }

        m_bCheckThumbnail = false;
    }
}

unsigned int ESim::VisibilityTest(E3DWindow& win)
{
    if (HasQueuedOperation())
    {
        return 0;
    }

    if (m_AC.GetNodeMatrices())
    {
        EMat4 mOrient;
        GetOrient(mOrient);
        EBound3 box;
        m_AC.CalcTightBoundBox(mOrient, box, NULL);
        return win.Test(box);
    }

    return win.Test(m_instanceData.m_boundSphere);
}

void ESim::LoadShowerCurtain()
{
    if (!m_curtainModel)
    {
        m_curtainModel = _modelman.AddRef(kModel_shower_curtain, NULL, 0);
    }
}

static const float kCurtainSpeed = 2.0f;

void ESim::UpdateShowerCurtain()
{
    m_curtainShouldBeVisible = false;
    int censorship = m_pPerson->GetPersonData(cXPerson::kPersonDataCensorship);
    if (censorship & cXPerson::kCensorFlagCurtain)
    {
        m_curtainShouldBeVisible = true;
    }
    if (_globals.Cheats.m_disableShowerCurtain)
    {
        m_curtainShouldBeVisible = false;
    }

    if (m_curtainShouldBeVisible)
    {
        if (!m_curtainIsVisible)
        {
            m_curtainIsVisible = true;
            m_curtainCurrentHeight = 0.0f;
        }
        else
        {
            m_curtainCurrentHeight += kCurtainSpeed * (_dt * GetSimulator()->GetSpeedMultiplier());
            if (m_curtainCurrentHeight >= 1.0f)
            {
                m_curtainCurrentHeight = 1.0f;
            }
        }
    }
    else if (m_curtainIsVisible &&
             (m_SkinChangeStage == kSIM_SKINCHANGE_STATE_END || m_SkinChangeStage == kSIM_SKINCHANGE_STATE_NONE))
    {
        m_curtainCurrentHeight -= kCurtainSpeed * (_dt * GetSimulator()->GetSpeedMultiplier());
        if (m_curtainCurrentHeight <= 0.0f)
        {
            m_curtainCurrentHeight = 0.0f;
            m_curtainIsVisible = false;
        }
    }
}

void ESim::UpdateSkinChange()
{
    if (m_bUpdateSimModel && !m_bCurrentlyChangingOutfit && CreateSkinAsync())
    {
        m_bUpdateSimModel = false;
    }

    if (m_SkinChangeStage == kSIM_SKINCHANGE_STATE_NONE)
    {
        return;
    }

    if (m_SkinChangeStage == kSIM_SKINCHANGE_STATE_BEGIN)
    {
        if (s_changingSim != NULL)
        {
            return;
        }

        const Sim::NPC* pServiceNPC = m_pPerson->GetServiceNPC();
        if (pServiceNPC)
        {
            m_SkinChangeStage = kSIM_SKINCHANGE_STATE_NONE;
            m_bDontDrawCurtainWhenChangingSkin = false;
            m_bCurrentlyChangingOutfit = false;
        }
        else if ((m_curtainIsVisible && m_curtainCurrentHeight >= 1.0f) || m_bDontDrawCurtainWhenChangingSkin ||
                 !m_curtainShouldBeVisible)
        {
            _pGfx->Flush();
            s_changingSim = this;
            m_SkinChangeStage = kSIM_SKINCHANGE_STATE_WAIT;

            if (HasQueuedOperation())
            {
                _simsdataman.FlushCommands();
            }

            m_queuedOperationInProgress = true;
            _simsdataman.QueueCommand(this, kESimCommandChangeClothing);
        }
    }
    else if (m_SkinChangeStage == kSIM_SKINCHANGE_STATE_WAIT)
    {
        if (!HasQueuedOperation())
        {
            m_pSimModel->UseChangingModels();
#if defined(EA_PLATFORM_REVOLUTION)
            m_nFramesToSyncEntityOnSimInitWiiHack = kNUM_FRAMES_TO_SYNC_ENTITY_ON_INITIAL_SIM_DRAW;
            s_nNumInitializingSims++;
            SyncPerEntity(true);
#endif
            m_removeMorphResource = true;
            s_changingSim = NULL;
            m_SkinChangeStage = kSIM_SKINCHANGE_STATE_END;
        }
    }
    else if (m_SkinChangeStage == kSIM_SKINCHANGE_STATE_END)
    {
        m_pSimModel->DeallocateChangingData();
        if (!m_curtainIsVisible || m_bDontDrawCurtainWhenChangingSkin || m_curtainShouldBeVisible)
        {
            m_SkinChangeStage = kSIM_SKINCHANGE_STATE_NONE;
            m_bDontDrawCurtainWhenChangingSkin = false;
            m_bCurrentlyChangingOutfit = false;
        }
    }
}

bool ESim::CreateSkinAsync()
{
    if (HasQueuedOperation())
    {
        return false;
    }
    if (m_SkinChangeStage != kSIM_SKINCHANGE_STATE_NONE)
    {
        return false;
    }

    m_SkinChangeStage = kSIM_SKINCHANGE_STATE_BEGIN;
    m_bCurrentlyChangingOutfit = true;
    return true;
}

void ESim::CreateThumbnail()
{
    QTimer timer;
    timer.SetLastTime();

    if (m_bIsModelLoaded && m_pSimModel)
    {
        SimImageMaker sim(m_pSimModel);
        sim.SetSpecies(m_pSimModel->GetSimDescription()->GetSpecies());
        sim.SetImageModels(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT);
        ETexture* pFaceImage = sim.CreateImage(false);
        GetPerson()->GetSelector()->SetThumbnail(pFaceImage);
    }
}

void ESim::tProcessCommand(unsigned int command)
{
    ESimCommands cmd = (ESimCommands)command;
    switch (cmd)
    {
        case kESimCommandInitModel:
            InitModel();
            break;
        case kESimCommandChangeClothing:
            ChangeClothing();
            break;
    }
}

bool ESim::HasQueuedOperation() const
{
    if (m_iQueueCount > 0)
    {
        return true;
    }
    return m_queuedOperationInProgress;
}

void ESim::UpdateQueuedOperation()
{
    E_ASSERT(_pApp->IsCallingThread());
    if (m_queuedOperationInProgress && m_iQueueCount <= 0)
    {
        m_queuedOperationInProgress = false;
    }
}

void ESim::QueueOperation(unsigned int command)
{
    if (HasQueuedOperation())
    {
        _simsdataman.FlushCommands();
        UpdateQueuedOperation();
    }

    m_queuedOperationInProgress = true;
    _simsdataman.QueueCommand(this, command);
}

void ESim::DrawSim(bool bDrawOn) { m_bDrawSim = !m_pPerson->IsInvisible() ? bDrawOn : false; }

EVec3 ESim::GetObCenter()
{
    EVec3 vPelvis;
    m_pPerson->GetSAnimator()->GetBonePos(SAnimator::kPelvisBoneID, vPelvis);
    EBound3 mBound;
    mBound.vMax.Set(vPelvis.x + 0.5f, vPelvis.y + 0.5f, 1.8f);
    mBound.vMin.Set(vPelvis.x - 0.5f, vPelvis.y - 0.5f, 0.0f);

    EBoundSphere sphere;
    mBound.CalcBoundSphere(sphere);
    return sphere.vCenter;
}

int ESim::GetPlayerIndex()
{
    int playerIndex = -1;
    if (GetPerson() == _globals._pSelectedSim)
    {
        playerIndex = 0;
    }
    return playerIndex;
}

void ESim::UpdatePlumbBob()
{
    if (m_plumbBobState == kHeadMarkerPlumbBobOutToSkill || m_plumbBobState == kHeadMarkerSkillOut ||
        m_plumbBobState == kHeadMarkerPlumbBobIn || m_plumbBobState == kHeadMarkerSkillIn)
    {
        m_plumbBobTransitionTime += _dt;
    }
}

void ESim::UpdateShadow()
{
    if (!m_pShadow)
    {
        return;
    }

    bool drawShadow = true;
    if (m_pPerson->GetData(cXObject::kObjDataHidden))
    {
        drawShadow = false;
    }
    else if (m_bSkipDrawNextFrame == true || !m_bDrawSim || HasQueuedOperation())
    {
        drawShadow = false;
    }

    if (drawShadow)
    {
        m_pShadow->m_instanceFlags &= ~E_INSTANCE_SHADOWHIDDEN;
    }
    else
    {
        m_pShadow->m_instanceFlags |= E_INSTANCE_SHADOWHIDDEN;
    }
}

void ESim::ChangeClothing()
{
    m_pSimModel->ChangeClothing(false, false);
    if (m_pPerson->GetSimDescription())
    {
        m_pPerson->GetNeighbor()->SetNeighborPersonData(Neighbor::kNeighborDataSkinColor,
                                                        m_pPerson->GetSimDescription()->GetSkinColor());
    }
}

void ESimShadow::DrawShadow(ELevelDrawData& renderParam)
{
    EIStaticModel::DrawShadow(renderParam);
    m_pPerson->GetSAnimator()->DrawPropsShadow(renderParam.prc);
}

void ESimShadow::GetShadowCenter(EVec3& pos) const
{ m_pPerson->GetSAnimator()->GetBonePos(SAnimator::kPelvisBoneID, pos); }

static const float kRotationSpeed = 3.0f;

void SkillMeterParams::UpdateBobAndRotation()
{
    fpbobtime += _gamedt;
    if (fpbobtime > 2.0f * fBobDur)
    {
        fpbobtime = 0.0f;
        int tmp = pbobS0;
        pbobS0 = pbobS1;
        pbobS1 = tmp;
    }

    float mu = 0.5f * fpbobtime / fBobDur;
    fBobHeight = BlendFloat(mu, bobrange[pbobS0], bobrange[pbobS1]);

    fRotateZ += kRotationSpeed * _gamedt;
    fRotateZ = fRotateZ < 0.0f ? TWO_PI : (fRotateZ > TWO_PI ? 0.0f : fRotateZ);
}
