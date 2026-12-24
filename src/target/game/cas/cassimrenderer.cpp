#include "target/game/cas/cassimrenderer.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/simulator.h"
#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/level/e_midlotinstance.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "target/game/cas/simmodel.h"
#include "target/game/ui/targets/caftarget.h"
#include "target/game/cas/caseventresetcharacterdraw.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/caseventsetmorphregion.h"
#include "target/game/interactor/interactor.h"
#include "target/game/esim.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/e_simsdataman.h"
#include "target/game/simrenderer.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/cas/simimagemaker.h"
#include "common/engine/resource/e_ranim.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/cas/casscene.h"
#include "target/game/cas/casmediator.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/manager/e_animman.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/cas/caseventchangecharacter.h"
#include "target/game/cas/caseventchangefocus.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/ui/core/uidb.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_string.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/animation/adult_male_sim_animator.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"

enum CasSimAnim
{
    kCasSimAnimIdle = 0,
    kCasSimAnimIdleFidget01 = 1,
    kCasSimAnimIdleFidget02 = 2,
    kCasSimAnimIdleToFidgetA = 3,
    kCasSimAnimFidgetA = 4,
    kCasSimAnimFidgetAToIdle = 5,
    kCasSimAnimIdleToPantIdle = 6,
    kCasSimAnimPantIdle = 7,
    kCasSimAnimPantIdleToIdle = 8,
    kCasSimAnimIdleToShirtIdle = 9,
    kCasSimAnimShirtIdle = 10,
    kCasSimAnimShirtIdleFidget01 = 11,
    kCasSimAnimShirtIdleFidget02 = 12,
    kCasSimAnimShirtIdleToIdle = 13,
    kCasSimAnimIdleToShoeIdle = 14,
    kCasSimAnimShoeIdle = 15,
    kCasSimAnimShoeIdleToIdle = 16,
    kCasSimAnimSitIdleFidgetA = 17,
    kCasSimAnimSitIdleFidgetB = 18,
    kCasSimAnimPantIdleReactA = 19,
    kCasSimAnimPantIdleReactB = 20,
    kCasSimAnimShirtIdleReactA = 21,
    kCasSimAnimShoeIdleReactA = 22,
    kCasSimAnimPersonalitySloppy = 23,
    kCasSimAnimPersonalityNeat = 24,
    kCasSimAnimPersonalityShy = 25,
    kCasSimAnimPersonalityOutgoing = 26,
    kCasSimAnimPersonalityLazy = 27,
    kCasSimAnimPersonalityActive = 28,
    kCasSimAnimPersonalitySerious = 29,
    kCasSimAnimPersonalityPlayful = 30,
    kCasSimAnimPersonalityMean = 31,
    kCasSimAnimPersonalityNice = 32,
    kCasSimAnimSitFrontComfy = 33,
    kCasSimAnimSitLoop = 34,
    kCasSimAnimSitLoopShort = 35,
    kCasSimAnimIdleSit1 = 36,
    kCasSimAnimIdleSit3 = 37,
    kCasSimAnimStandFrontComfy = 38
};

static const int kNumCasSimAnims = 39;

volatile CasSimRenderer* CasSimRenderer::s_changingSim = NULL;
const unsigned int CasSimRenderer::s_nCasFemaleSimAnimations[kNumCasSimAnims] = {
    kAnimation_af_cas_idle,
    kAnimation_af_cas_idle_fidget01,
    kAnimation_af_cas_idle_fidget02,
    kAnimation_af_cas_idle_to_fidget_a,
    kAnimation_af_cas_fidget_a,
    kAnimation_af_cas_fidget_a_to_idle,
    kAnimation_af_cas_idle_to_pantidle,
    kAnimation_af_cas_pantidle,
    kAnimation_af_cas_pantidle_to_idle,
    kAnimation_af_cas_idle_to_shirtidle,
    kAnimation_af_cas_shirtidle,
    kAnimation_af_cas_shirtidle_fidget01,
    kAnimation_af_cas_shirtidle_fidget02,
    kAnimation_af_cas_shirtidle_to_idle,
    kAnimation_af_cas_idle_to_shoeidle,
    kAnimation_af_cas_shoeidle,
    kAnimation_af_cas_shoeidle_to_idle,
    kAnimation_af_cas_sit_idle_fidget_a,
    kAnimation_af_cas_sit_idle_fidget_b,
    kAnimation_af_cas_pantidle_react_a,
    kAnimation_af_cas_pantidle_react_b,
    kAnimation_af_cas_shirtidle_react_a,
    kAnimation_af_cas_shoeidle_react_a,
    kAnimation_af_cas_personality_04_sloppy,
    kAnimation_af_cas_personality_04_neat,
    kAnimation_af_cas_personality_02_shy,
    kAnimation_af_cas_personality_02_outgoing,
    kAnimation_af_cas_personality_03_lazy,
    kAnimation_af_cas_personality_03_active,
    kAnimation_af_cas_personality_05_serious,
    kAnimation_af_cas_personality_05_playful,
    kAnimation_af_cas_personality_01_mean,
    kAnimation_af_cas_personality_01_nice,
    kAnimation_a2o_sit_front_comfy,
    kAnimation_a2o_sit_loop,
    kAnimation_a2o_sit_loop_short,
    kAnimation_a2o_idle_sit_1,
    kAnimation_a2o_idle_sit_3,
    kAnimation_a2o_stand_front_comfy
};
const unsigned int CasSimRenderer::s_nCasMaleSimAnimations[kNumCasSimAnims] = {
    kAnimation_am_cas_idle,
    kAnimation_am_cas_idle_fidget01,
    kAnimation_am_cas_idle_fidget02,
    kAnimation_am_cas_idle_to_fidget_a,
    kAnimation_am_cas_fidget_a,
    kAnimation_am_cas_fidget_a_to_idle,
    kAnimation_am_cas_idle_to_pantidle,
    kAnimation_am_cas_pantidle,
    kAnimation_am_cas_pantidle_to_idle,
    kAnimation_am_cas_idle_to_shirtidle,
    kAnimation_am_cas_shirtidle,
    kAnimation_am_cas_shirtidle_fidget01,
    kAnimation_am_cas_shirtidle_fidget02,
    kAnimation_am_cas_shirtidle_to_idle,
    kAnimation_am_cas_idle_to_shoeidle,
    kAnimation_am_cas_shoeidle,
    kAnimation_am_cas_shoeidle_to_idle,
    kAnimation_am_cas_sit_idle_fidget_a,
    kAnimation_am_cas_sit_idle_fidget_b,
    kAnimation_am_cas_pantidle_react_a,
    kAnimation_am_cas_pantidle_react_b,
    kAnimation_am_cas_shirtidle_react_a,
    kAnimation_am_cas_shoeidle_react_a,
    kAnimation_am_cas_personality_04_sloppy,
    kAnimation_am_cas_personality_04_neat,
    kAnimation_am_cas_personality_02_shy,
    kAnimation_am_cas_personality_02_outgoing,
    kAnimation_am_cas_personality_03_lazy,
    kAnimation_am_cas_personality_03_active,
    kAnimation_am_cas_personality_05_serious,
    kAnimation_am_cas_personality_05_playful,
    kAnimation_am_cas_personality_01_mean,
    kAnimation_am_cas_personality_01_nice,
    kAnimation_a2o_sit_front_comfy,
    kAnimation_a2o_sit_loop,
    kAnimation_a2o_sit_loop_short,
    kAnimation_a2o_idle_sit_1,
    kAnimation_a2o_idle_sit_3,
    kAnimation_a2o_stand_front_comfy
};

CasSimRenderer::CasSimRenderer(int charId, bool bInCAFMode)
    : m_pBaseOrient(NULL)
    , m_fAnimInterval(0.0f)
    , m_iAnimDuration(0)
    , m_pSimModel(NULL)
    , m_pLowResShadowModel(NULL)
    , m_pCurrentProp(NULL)
    , m_iCurrentPropBone(0)
    , m_vPos(0.0f, 0.0f, 0.0f)
    , m_vScale(1.0f, 1.0f, 1.0f)
    , m_pendingAnimation(0)
    , m_fBaseRotation(0.0f)
    , m_fCharRotation(0.0f)
    , m_pFaceImage(NULL)
    , m_nPositionNum(0)
    , m_morphTargetRegion(Sim::kMORPH_TARGET_REGION_INVALID_REGION)
    , m_CharId(charId)
    , m_casSimAnimations(s_nCasFemaleSimAnimations)
    , m_nextIdleId(0)
    , m_personalityAnimId(0)
    , m_currentFocus(CasEventChangeFocus::SIM_UPPERBODY)
    , m_iQueueCount(0)
    , m_SkinChangeStage(kSKINCHANGE_STATE_NONE)
    , m_bFreezeAnimations(false)
{
    m_nFlags = 0;
    m_nFlags.setFlag(kFlagInCAFMode, bInCAFMode);
    m_nFlags.setFlag(kFlagUseFidgetAnimations, true);
    m_nFlags.setFlag(kFlagRenderCharacter, true);

    m_pBaseOrient = (EMat4*)MainHeap()->MallocAlignedWrapper(sizeof(*m_pBaseOrient), 16, 0, 0);
    m_pSimModel = new SimModelTSC6;
    m_pSimModel->Reset();

    if (m_nFlags[kFlagInCAFMode])
    {
        m_nextIdleId = m_casSimAnimations[kCasSimAnimSitLoop];
    }
    else
    {
        m_nextIdleId = m_casSimAnimations[kCasSimAnimIdle];
    }

    GetSimulator()->SetSpeedForCASandCAP();
}

CasSimRenderer::~CasSimRenderer()
{
    if (HasQueuedOperation())
    {
        _simsdataman.FlushCommands();
    }

    _pGfx->Flush();
    GetSimulator()->UpdateSpeed();
    MainHeap()->Free(m_pBaseOrient);

    if (m_pFaceImage)
    {
        GFX_SAFE_DESTROY(m_pFaceImage);
    }

    if (m_pLowResShadowModel)
    {
        SAFE_DEL_REF(m_pLowResShadowModel);
    }

    if (m_pendingAnimation)
    {
        _animman.DelRefAsync(m_pendingAnimation, EResourceManager::ENABLE_CACHING);
        m_pendingAnimation = 0;
    }

    if (m_pSimModel && !m_nFlags[kFlagCharacterModelCached])
    {
        SAFE_DELETE(m_pSimModel);
    }
}

void CasSimRenderer::CharacterModelCached() { m_nFlags.setFlag(kFlagCharacterModelCached, true); }

bool CasSimRenderer::AllMorphDataDeallocated()
{
    if (HasQueuedOperation())
    {
        return false;
    }
    if (m_pSimModel)
    {
        return m_pSimModel->AllMorphDataDeallocated();
    }
    return true;
}

void CasSimRenderer::Update(float fDeltaSeconds)
{
    if (GetMediator() == NULL || GetMediator()->GetScene() == NULL)
    {
        return;
    }
    if (GetMediator()->GetCAFTarget() == NULL &&
        (GetMediator()->GetNavTarget() == NULL || !GetMediator()->GetNavTarget()->HasCharacterInSlot(m_CharId)))
    {
        return;
    }

    UpdateQueuedOperation();
    UpdateClothingChange();
    DoSoundEvents(fDeltaSeconds);

    unsigned int nSimPosition;
    if (GetMediator()->GetCAFTarget() == NULL)
    {
        CASTargetTSC6* pCASTarget = GetMediator()->GetNavTarget()->GetCASTarget();
        if (pCASTarget)
        {
            if (pCASTarget->IsViewingMirror())
            {
                nSimPosition = 0;
            }
            else
            {
                nSimPosition = m_nPositionNum + 1;
                m_nFlags.setFlag(kFlagUsePositionNum, true);
            }
        }
        else
        {
            nSimPosition = 0;
        }
    }
    else
    {
        nSimPosition = m_nPositionNum + 1;
        m_nFlags.setFlag(kFlagUsePositionNum, true);
    }

    if (!m_nFlags[kFlagUsePositionNum])
    {
        CasScene* pScene = GetMediator()->GetScene();
        if (pScene)
        {
            pScene->GetObjectPosition(nSimPosition, m_vPos, m_fBaseRotation);
        }
    }

    if (!m_nFlags[kFlagRotationDisabled])
    {
        int playerNum = GetMediator()->GetPlayerNumber();
        int filterId = GetMediator()->GetControllerFilterId(playerNum);

#if defined(EA_PLATFORM_REVOLUTION)
        EController* pCtrl = NULL;
        if (_pCtrlMan->GetPlayerMapped())
        {
            pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        }
        else
        {
            int id = _pCtrlMan->FindActiveController();
            if (id != -1 && id != _pCtrlMan->GetPlayerControllerIndex())
            {
                pCtrl = _pCtrlMan->GetController(id);
            }
        }

        float joystickPos = 0.0f;
        if (pCtrl)
        {
            if (pCtrl->GetCmdDown(ECTRL_CMD_CAMERA_ROTATE_LEFT, filterId))
            {
                joystickPos = 1.0f;
            }
            else if (pCtrl->GetCmdDown(ECTRL_CMD_CAMERA_ROTATE_RIGHT, filterId))
            {
                joystickPos = -1.0f;
            }
        }
#else
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        float joystickPos = pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_X, filterId);
#endif

        if (joystickPos)
        {
            joystickPos = 45.0f * (2.0f * joystickPos) * _dt;
            joystickPos += ANGLE_RTOD(m_fCharRotation);

            if (joystickPos > 360.0f)
            {
                joystickPos -= 360.0f;
            }
            else if (joystickPos < 0.0f)
            {
                joystickPos += 360.0f;
            }

            m_fCharRotation = ANGLE_DTOR(joystickPos);
        }
    }

    if (CheckPending())
    {
        return;
    }

    if (m_nFlags[kFlagUseFidgetAnimations] && m_ac.IsTrackAnimComplete(E_AC_MAIN_TRACK))
    {
        SelectNextStandingAnimation();
    }

    if (!m_bFreezeAnimations)
    {
        m_ac.Update(NULL, NULL, EVec3(1.0f));
    }
}

void CasSimRenderer::Draw(ERC* prc)
{
    if (GetMediator() == NULL || GetMediator()->GetScene() == NULL)
    {
        return;
    }
    if (GetMediator()->GetCAFTarget() == NULL &&
        (GetMediator()->GetNavTarget() == NULL || !GetMediator()->GetNavTarget()->HasCharacterInSlot(m_CharId)))
    {
        return;
    }

    if (m_nFlags[kFlagUsePositionNum])
    {
        m_ac.Compute(*m_pBaseOrient);
    }
    else
    {
        float totalRotation = m_fBaseRotation + m_fCharRotation;
        EVec3 mRot(0.0f, 0.0f, totalRotation);
        EMat4 mSimOrient;
        EAnimController::CalcOrientMatrix(m_vPos, mRot, m_vScale, mSimOrient);
        m_ac.Compute(mSimOrient);
    }

    int nNodes = m_ac.GetNodeCount();
    EMat4* pmNodes = m_ac.GetNodeMatrices();
    if (pmNodes == NULL || nNodes == 0)
    {
        return;
    }

    prc->ModelMatrixList(pmNodes, nNodes);
    if (!m_nFlags[kFlagRenderCharacter])
    {
        return;
    }

    CasScene* pScene = GetMediator()->GetScene();
    if (pScene)
    {
        pScene->ApplyLighting(prc, m_vPos, true);
    }

    SimRenderer::Render(prc, m_pSimModel, m_ac, NULL, pmNodes, nNodes, true, true, true);

    if (m_pCurrentProp)
    {
        EMat4 mOrient;
        mOrient.Id();
        m_ac.CalcNodeOrient(m_iCurrentPropBone, mOrient);
        m_pCurrentProp->SetDrawMatrix(mOrient);
        m_pCurrentProp->Draw(prc);
    }
}

static const int kNumDebugPages = 2;
static const float kDebugMessageSize = 0.2f;
static const float kDebugLineSize = 0.05f;

void CasSimRenderer::DrawDebugInfo(void (*pPrint)(float, const char*, ...))
{
    static int s_nPage = 0;
    const char* szNextScreenButton = "L1";

    CasSimDescription* pSimDesc = m_pSimModel->GetSimDescription();
    if (!pSimDesc)
    {
        pPrint(kDebugMessageSize, "No Sim description");
        return;
    }

    if (_pCtrlMan->GetController(0)->GetBtnPressed(E_BTN_L, 0))
    {
        s_nPage = (s_nPage + 1) % kNumDebugPages;
    }

    pPrint(kDebugLineSize, "Page %d/%d (%s: next screen)", s_nPage + 1, kNumDebugPages, szNextScreenButton);
    if (s_nPage == 0)
    {
        pPrint(kDebugLineSize, "body type: %s [%d]", pSimDesc->GetBodyTypeName(), pSimDesc->GetBodyType());
        pPrint(kDebugLineSize, "makeup: %s [%d : %08X]", pSimDesc->GetTattooClothingSetName(Sim::kTATTOO_FACE).c_str(),
               pSimDesc->GetTattooIndex(Sim::kTATTOO_FACE), pSimDesc->GetTattooTextureID(Sim::kTATTOO_FACE, false));
        for (unsigned int bodyPart = m_pSimModel->GetBodyPartStart(); bodyPart <= m_pSimModel->GetBodyPartEnd();
             bodyPart++)
        {
            pPrint(kDebugLineSize, pSimDesc->GetBodyPartInfo((Character::eBodyPart)bodyPart).c_str());
        }
    }
    else
    {
        bool bInGame = !m_pSimModel->IsHighResolution();
        pPrint(kDebugLineSize, "Skin UL: %s", pSimDesc->GetSkinTextureName(Sim::kSIMPARTS_MAP_UL, bInGame).c_str());
        pPrint(kDebugLineSize, "Skin UR: %s", pSimDesc->GetSkinTextureName(Sim::kSIMPARTS_MAP_UR, bInGame).c_str());
        pPrint(kDebugLineSize, "Skin LR: %s", pSimDesc->GetSkinTextureName(Sim::kSIMPARTS_MAP_LR, bInGame).c_str());

        pPrint(kDebugLineSize, "torso morph: %1.3f",
               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO));
        pPrint(kDebugLineSize, "arms morph: %1.3f",
               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS));
        pPrint(kDebugLineSize, "legs morph: %1.3f",
               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS));
        pPrint(kDebugLineSize, "head morph: %1.3f",
               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_HEAD));
        pPrint(kDebugLineSize, "eyes morph: %1.3f", pSimDesc->GetMorphTargetValue(Sim::kMORPH_TARGET_REGION_SIM_EYES));
        pPrint(kDebugLineSize, "nose morph: %1.3f", pSimDesc->GetMorphTargetValue(Sim::kMORPH_TARGET_REGION_SIM_NOSE));
        pPrint(kDebugLineSize, "lips morph: %1.3f", pSimDesc->GetMorphTargetValue(Sim::kMORPH_TARGET_REGION_SIM_MOUTH));
        pPrint(kDebugLineSize, "chin morph: %1.3f", pSimDesc->GetMorphTargetValue(Sim::kMORPH_TARGET_REGION_SIM_CHIN));
    }
}

void CasSimRenderer::processEvents(int animId, int iStartTime, int interval)
{
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(animId);
    int size = 0;
    int delay = 0;
    const TArray<EAnimNote, TArrayERAnimAllocator>* notes = NULL;
    int modTime = 0;

    E_ASSERT(pAnim);
    if (pAnim)
    {
        size = pAnim->m_notes.GetSize();
        notes = &pAnim->m_notes;
    }

    for (int i = 0; i < size; i++)
    {
        delay = 0;
        if ((*notes)[i].m_kind == anim::kSound)
        {
            delay = cSoundPlayer::kPreLoadTimeMS;
        }

        modTime = (*notes)[i].m_time - delay;
        int negTime = 0;
        if (modTime < 0)
        {
            negTime = modTime;
            modTime = 0;
        }

        if (modTime >= iStartTime && (interval < 0 || modTime < iStartTime + interval))
        {
            if ((*notes)[i].m_kind == anim::kSound)
            {
                GetSoundPlayer()->PlayBySource((*notes)[i].m_value, 0, negTime, false);
            }
            break;
        }
    }
}

void CasSimRenderer::DoSoundEvents(float fDeltaSeconds)
{
    int animId = m_ac.GetTrackAnimId(E_AC_IDLE_TRACK);
    ERAnim* pAnim = (ERAnim*)_animman.GetRef(animId);
    int duration = 0;
    if (pAnim)
    {
        duration = pAnim->m_duration;
    }

    m_fAnimInterval += 1000.0f * fDeltaSeconds;
    int interval = m_fAnimInterval;
    m_fAnimInterval -= interval;

    if (interval)
    {
        processEvents(animId, m_iAnimDuration, interval);
        m_iAnimDuration += interval;
    }

    if (m_ac.ExecutingTrackIsLooping() && m_iAnimDuration > duration)
    {
        interval = m_iAnimDuration + interval - duration;
        m_iAnimDuration = 0;
        m_fAnimInterval = interval;
        processEvents(animId, 0, interval);
    }
}

ETexture* CasSimRenderer::CreateImage(Sim::eImageModelSetType imageModelSetType,
                                      unsigned int nWidth,
                                      unsigned int nHeight,
                                      unsigned int nDepth,
                                      unsigned int nBackgroundTextureID)
{
    if (m_pSimModel == NULL)
    {
        return NULL;
    }

    Character::eSpecies species = m_pSimModel->GetSimDescription()->GetSpecies();
    SimImageMaker simImageMaker(m_pSimModel);
    simImageMaker.SetSpecies(species);
    simImageMaker.SetImageModels(imageModelSetType);
    simImageMaker.OverrideImageSize(nWidth, nHeight, nDepth);
    if (nBackgroundTextureID)
    {
        simImageMaker.OverrideBackground(nBackgroundTextureID);
    }

    return simImageMaker.CreateImage(false);
}

void CasSimRenderer::SetBaseOrient(const EMat4& m) { *m_pBaseOrient = m; }

void CasSimRenderer::SetProp(EMidLotInstance* pInstance, unsigned int bone)
{
    if (m_pCurrentProp)
    {
        m_pCurrentProp->SetVisible(false);
    }

    m_pCurrentProp = pInstance;
    m_iCurrentPropBone = bone;
    if (pInstance)
    {
        pInstance->SetVisible(true);
    }
}

void CasSimRenderer::SetFaceImage(ETexture* pFaceImage)
{
    if (pFaceImage != m_pFaceImage)
    {
        GFX_SAFE_DESTROY(m_pFaceImage);
        m_pFaceImage = pFaceImage;
    }
}

void CasSimRenderer::DrawFaceImage(ERC* prc)
{
    if (!m_pFaceImage)
    {
        return;
    }

    const CasSimDescription* pSimDesc = m_pSimModel->GetSimDescription();
    if (pSimDesc)
    {
        prc->Texture(m_pFaceImage, 0);
        prc->Rect(EVec2(0.8f, 0.0f), EVec2(1.0f, 0.2f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        prc->Texture(NULL, 0);
    }
}

void CasSimRenderer::GetBonePos(unsigned int nBoneNumber, EVec3& vPos)
{
    EMat4 mTempMat;
    m_ac.CalcNodeOrient(nBoneNumber, mTempMat);
    vPos = mTempMat[3];
}

void CasSimRenderer::SetPositionNum(unsigned int positionNum) { m_nPositionNum = positionNum; }

unsigned int CasSimRenderer::SetNextAnimation(unsigned int animID)
{
    if (!_animman.IsLoaded(animID))
    {
        m_pendingAnimation = animID;
        _animman.AddRefAsync(animID);
    }
    else
    {
        m_ac.RestartTrack(E_AC_IDLE_TRACK);
        m_iAnimDuration = 0;
    }

    return animID;
}

bool CasSimRenderer::CheckPending()
{
    if (m_pendingAnimation)
    {
        if (!_animman.GetRef(m_pendingAnimation))
        {
            return true;
        }

        m_ac.RestartTrack(E_AC_IDLE_TRACK);
        m_iAnimDuration = 0;
        _animman.DelRef(m_pendingAnimation, EResourceManager::ENABLE_CACHING);
        m_pendingAnimation = 0;
    }

    return false;
}

void CasSimRenderer::PlayPersonalityAnim(short personalityVal)
{
    m_nFlags.setFlag(kFlagPersonalityAnimPending, true);
    switch (personalityVal)
    {
        case kPersonalityAnimSloppy:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalitySloppy];
            break;
        case kPersonalityAnimNeat:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityNeat];
            break;
        case kPersonalityAnimShy:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityShy];
            break;
        case kPersonalityAnimOutgoing:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityOutgoing];
            break;
        case kPersonalityAnimLazy:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityLazy];
            break;
        case kPersonalityAnimActive:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityActive];
            break;
        case kPersonalityAnimSerious:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalitySerious];
            break;
        case kPersonalityAnimPlayful:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityPlayful];
            break;
        case kPersonalityAnimGrouchy:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityMean];
            break;
        case kPersonalityAnimNice:
            m_personalityAnimId = m_casSimAnimations[kCasSimAnimPersonalityNice];
            break;
        default:
            m_nFlags.setFlag(kFlagPersonalityAnimPending, false);
            break;
    }
}

void CasSimRenderer::PlaySitIdleFidget()
{
    if (rand() % 2 == 0)
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimSitIdleFidgetA]);
    }
    else
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimSitIdleFidgetB]);
    }
}

void CasSimRenderer::SetBoneTranslationOffsets(bool b) { AdultMaleSimAnimator::UpdateTranslationBones(m_ac, b); }

void CasSimRenderer::SetupSimCommon(bool bResetAll)
{
    CasSimDescription* pOldSimDesc = m_pSimModel->GetSimDescription();
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (!pSimDesc)
    {
        return;
    }

    unsigned int nGender = SimModelTSC6::ConvertSpeciesToGenderIndex(pSimDesc->GetSpecies());
    if (!bResetAll && pOldSimDesc)
    {
        unsigned int nOldGender = SimModelTSC6::ConvertSpeciesToGenderIndex(pOldSimDesc->GetSpecies());
        if (nGender != nOldGender)
        {
            bResetAll = true;
        }
    }
    else
    {
        bResetAll = true;
    }

    UIDB::UIDBSetInt("CAS_gender", nGender);
    if (!bResetAll)
    {
        return;
    }

    char firstName[CasSimDescription::kMaxNameLength];
    char lastName[CasSimDescription::kMaxNameLength];
    pSimDesc->GetFlag(kCharacterFlagMale);

    m_ac.Shutdown();
    m_ac.Init(kCharacter_female_adult, E_AC_CAS_TYPE, 0);
    m_ac.SetModelScaler(kModelFixedToFloat);
    m_ac.SetGlobalSpeed(1.18f);
    SetBoneTranslationOffsets(pSimDesc->GetFlag(kCharacterFlagMale));

    pSimDesc->SetFlag(kCharacterFlagPrecompositedSkin, false);
    m_pSimModel->Init(pSimDesc, !m_nFlags[kFlagInCAFMode]);
    SetupSim();

    EString strFullName;
    CopyWStringToCharStr(pSimDesc->m_firstName, firstName, CasSimDescription::kMaxNameLength);
    CopyWStringToCharStr(pSimDesc->m_lastName, lastName, CasSimDescription::kMaxNameLength);
    strFullName.Format("%s_%s", firstName, lastName);
    strFullName.MakeLegalSymbolName();
    m_pSimModel->CreateSkin(strFullName.c_str());
}

void CasSimRenderer::SetupSim()
{
    EString sGender;
    if (m_pSimModel->GetSimDescription()->GetFlag(kCharacterFlagMale))
    {
        sGender = "male";
        m_casSimAnimations = s_nCasMaleSimAnimations;
    }
    else
    {
        sGender = "female";
        m_casSimAnimations = s_nCasFemaleSimAnimations;
    }

    if (m_nFlags[kFlagInCAFMode])
    {
        m_ac.SetTrackAnim(E_AC_IDLE_TRACK, m_casSimAnimations[kCasSimAnimSitLoop], E_AC_BLEND_DEFAULT, -1.0f, NULL);
    }
    else
    {
        m_ac.SetTrackAnim(E_AC_IDLE_TRACK, m_casSimAnimations[kCasSimAnimIdle], E_AC_BLEND_DEFAULT, -1.0f, NULL);
    }

    m_ac.RestartTrack(E_AC_IDLE_TRACK);
    m_iAnimDuration = 0;
}

void CasSimRenderer::HandleEventInitCharacter(const CasEventInitCharacter& event)
{
    if (m_CharId != event.getId())
    {
        return;
    }

    m_nFlags.setFlag(kFlagRenderCharacter, event.GetRenderCharacter());
    m_nFlags.setFlag(kFlagClothingChangePending, true);
    m_nFlags.setFlag(kFlagBlockOnLoad, event.GetBlockOnLoad());
    if (!event.GetRenderCharacter())
    {
        m_nFlags.setFlag(kFlagResetAll, true);
    }
}

void CasSimRenderer::HandleEventResetCharacterDraw(const CasEventResetCharacterDraw& event)
{
    if (m_CharId != event.GetCharID())
    {
        return;
    }

    m_nFlags.setFlag(kFlagRenderCharacter, event.GetRenderCharacter());
    m_nFlags.setFlag(kFlagClothingChangePending, true);
    m_nFlags.setFlag(kFlagBlockOnLoad, event.GetBlockOnLoad());
    if (event.DidSpeciesChange())
    {
        m_nFlags.setFlag(kFlagResetAll, true);
    }
}

void CasSimRenderer::HandleEventChangeCharacter(const CasEventChangeCharacter& event)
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
            m_nFlags.setFlag(kFlagRenderCharacter, true);
            m_nFlags.setFlag(kFlagClothingChangePending, true);
            m_nFlags.setFlag(kFlagBlockOnLoad, event.GetBlockOnLoad());

            switch (event.GetPart())
            {
                case CasEventChangeCharacter::INNER_LAYER_TORSO:
                case CasEventChangeCharacter::INNER_LAYER_TORSO_DEGRADATION:
                    m_nFlags.setFlag(kFlagTorsoChanged, true);
                    break;
                case CasEventChangeCharacter::LOWERBODY:
                case CasEventChangeCharacter::LOWERBODY_DEGRADATION:
                    m_nFlags.setFlag(kFlagLowerBodyChanged, true);
                    break;
                case CasEventChangeCharacter::SHOES:
                case CasEventChangeCharacter::SHOES_DEGRADATION:
                    m_nFlags.setFlag(kFlagShoesChanged, true);
                    break;

                case CasEventChangeCharacter::BODY_TYPE:
                {
                    CasMediator* pMediator = GetMediator();
                    if (!pMediator)
                    {
                        break;
                    }

                    CasSimDescription* pSimDesc = pMediator->GetEditSimDescription();
                    if (!pSimDesc)
                    {
                        break;
                    }

                    m_nFlags.setFlag(kFlagClothingChangePending, false);
                    pSimDesc->SetBodyTypeMorphValues();
                    pMediator->PostEvent(
                        CasEventMorphCharacter(CasEventMorphCharacter::SIM_TORSO,
                                               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_TORSO)));
                    pMediator->PostEvent(
                        CasEventMorphCharacter(CasEventMorphCharacter::SIM_ARMS,
                                               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_ARMS)));
                    pMediator->PostEvent(
                        CasEventMorphCharacter(CasEventMorphCharacter::SIM_LEGS,
                                               pSimDesc->GetLatticeMorphValue(Sim::kLATTICE_MORPH_REGION_SIM_LEGS)));
                    break;
                }

                default:
                    break;
            }
            break;
    }
}

void CasSimRenderer::HandleEventChangeFocus(const CasEventChangeFocus& event)
{
    if ((event.GetNewFocus() == CasEventChangeFocus::SIM_TATTOO_BACK_UPPER ||
         event.GetNewFocus() == CasEventChangeFocus::SIM_TATTOO_BACK_LOWER) &&
        !(m_currentFocus == CasEventChangeFocus::SIM_TATTOO_BACK_UPPER ||
          m_currentFocus == CasEventChangeFocus::SIM_TATTOO_BACK_LOWER))
    {
        m_fCharRotation = 3.141592f;
    }

    if ((event.GetNewFocus() == CasEventChangeFocus::SIM_TATTOO_CHEST_UPPER ||
         event.GetNewFocus() == CasEventChangeFocus::SIM_TATTOO_CHEST_LOWER) &&
        (m_currentFocus == CasEventChangeFocus::SIM_TATTOO_BACK_UPPER ||
         m_currentFocus == CasEventChangeFocus::SIM_TATTOO_BACK_LOWER))
    {
        m_fCharRotation = 0.0f;
    }

    m_currentFocus = event.GetNewFocus();
    switch (event.GetNewFocus())
    {
        case CasEventChangeFocus::SIM_UPPERBODY:
        case CasEventChangeFocus::SIM_UPPERBODY_DECAL:
            m_nextIdleId = m_casSimAnimations[kCasSimAnimShirtIdle];
            break;
        case CasEventChangeFocus::SIM_LOWERBODY:
            m_nextIdleId = m_casSimAnimations[kCasSimAnimPantIdle];
            break;
        case CasEventChangeFocus::SIM_SHOES:
            m_nextIdleId = m_casSimAnimations[kCasSimAnimShoeIdle];
            break;
        case CasEventChangeFocus::CAR_ADDSIM:
            m_nextIdleId = m_casSimAnimations[kCasSimAnimSitLoop];
            break;
        default:
            m_nextIdleId = m_casSimAnimations[kCasSimAnimIdle];
            break;
    }

    switch (event.GetNewFocus())
    {
        case CasEventChangeFocus::CAR_ADDSIM:
        case CasEventChangeFocus::CAR_EDITSIM:
        case CasEventChangeFocus::CAR_DELETESIM:
        case CasEventChangeFocus::CAR_DONE:
            m_nFlags.setFlag(kFlagRotationDisabled, true);
            break;
        default:
            m_nFlags.setFlag(kFlagRotationDisabled, false);
            break;
    }

    switch (event.GetNewFocus())
    {
        case CasEventChangeFocus::SIM_LIPRING:
        case CasEventChangeFocus::SIM_TATTOO:
        case CasEventChangeFocus::SIM_TATTOO_LEFT_THIGH:
        case CasEventChangeFocus::SIM_TATTOO_RIGHT_THIGH:
        case CasEventChangeFocus::SIM_TATTOO_LEFT_CALF:
        case CasEventChangeFocus::SIM_TATTOO_RIGHT_CALF:
        case CasEventChangeFocus::SIM_TATTOO_LEFT_UPPER_ARM:
        case CasEventChangeFocus::SIM_TATTOO_RIGHT_UPPER_ARM:
        case CasEventChangeFocus::SIM_TATTOO_LEFT_LOWER_ARM:
        case CasEventChangeFocus::SIM_TATTOO_RIGHT_LOWER_ARM:
        case CasEventChangeFocus::SIM_TATTOO_CHEST_UPPER:
        case CasEventChangeFocus::SIM_TATTOO_CHEST_LOWER:
        case CasEventChangeFocus::SIM_TATTOO_BACK_UPPER:
        case CasEventChangeFocus::SIM_TATTOO_BACK_LOWER:
        case CasEventChangeFocus::SIM_EARRING_LEFT:
        case CasEventChangeFocus::SIM_EARRING_RIGHT:
        case CasEventChangeFocus::SIM_EYEBROWRING_LEFT:
        case CasEventChangeFocus::SIM_EYEBROWRING_RIGHT:
        case CasEventChangeFocus::SIM_NOSERING:
        case CasEventChangeFocus::SIM_NIPPLERING_LEFT:
        case CasEventChangeFocus::SIM_NIPPLERING_RIGHT:
        case CasEventChangeFocus::SIM_NAVELRING:
        case CasEventChangeFocus::SIM_NECKLACE:
        case CasEventChangeFocus::SIM_WRIST_LEFT:
        case CasEventChangeFocus::SIM_WRIST_RIGHT:
            m_nFlags.setFlag(kFlagAllowRandomIdle, false);
            break;
        default:
            m_nFlags.setFlag(kFlagAllowRandomIdle, true);
            break;
    }
}

void CasSimRenderer::HandleEventMorphCharacter(const CasEventMorphCharacter& event)
{
#if defined(EA_PLATFORM_REVOLUTION)
    _pGfx->Flush();
#endif
    m_pSimModel->HandleEventMorphCharacter(event);
}

void CasSimRenderer::HandleEventSetMorphRegion(const CasEventSetMorphRegion& event)
{
    switch (event.GetMorphRegion())
    {
        case CasEventMorphCharacter::SIM_EYES:
        case CasEventMorphCharacter::SIM_NOSE:
        case CasEventMorphCharacter::SIM_LIPS:
        case CasEventMorphCharacter::SIM_CHIN:
        case CasEventMorphCharacter::SIM_NONE:
            m_pSimModel->SetupPreMorphRegion(m_morphTargetRegion);

            switch (event.GetMorphRegion())
            {
                case CasEventMorphCharacter::SIM_EYES:
                    m_morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_EYES;
                    break;
                case CasEventMorphCharacter::SIM_NOSE:
                    m_morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_NOSE;
                    break;
                case CasEventMorphCharacter::SIM_LIPS:
                    m_morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_MOUTH;
                    break;
                case CasEventMorphCharacter::SIM_CHIN:
                    m_morphTargetRegion = Sim::kMORPH_TARGET_REGION_SIM_CHIN;
                    break;
                case CasEventMorphCharacter::SIM_NONE:
                    m_morphTargetRegion = Sim::kMORPH_TARGET_REGION_INVALID_REGION;
                    return;
                default:
                    break;
            }

            m_pSimModel->SetupPostMorphRegion(m_morphTargetRegion);
            break;

        default:
            break;
    }
}

bool CasSimRenderer::IsRegularIdleAnim(unsigned int id) const
{
    return id == m_casSimAnimations[kCasSimAnimIdle] || id == m_casSimAnimations[kCasSimAnimIdleFidget01] ||
           id == m_casSimAnimations[kCasSimAnimIdleFidget02];
}

bool CasSimRenderer::IsShirtIdleAnim(unsigned int id) const
{
    return id == m_casSimAnimations[kCasSimAnimShirtIdle] || id == m_casSimAnimations[kCasSimAnimShirtIdleReactA] ||
           id == m_casSimAnimations[kCasSimAnimShirtIdleFidget01] ||
           id == m_casSimAnimations[kCasSimAnimShirtIdleFidget02];
}

bool CasSimRenderer::IsShoeIdleAnim(unsigned int id) const
{ return id == m_casSimAnimations[kCasSimAnimShoeIdle] || id == m_casSimAnimations[kCasSimAnimShoeIdleReactA]; }

bool CasSimRenderer::IsPantIdleAnim(unsigned int id) const
{
    return id == m_casSimAnimations[kCasSimAnimPantIdle] || id == m_casSimAnimations[kCasSimAnimPantIdleReactA] ||
           id == m_casSimAnimations[kCasSimAnimPantIdleReactB];
}

bool CasSimRenderer::IsSittingIdleAnim(unsigned int id) const
{
    return id == m_casSimAnimations[kCasSimAnimSitLoop] || id == m_casSimAnimations[kCasSimAnimSitLoopShort] ||
           id == m_casSimAnimations[kCasSimAnimIdleSit1] || id == m_casSimAnimations[kCasSimAnimIdleSit3];
}

unsigned int CasSimRenderer::SetNextRandomRegularIdle()
{
    int randIdle = RangedRandInt(CAS_IDLE_FIDGET_MAX);
    unsigned int newIdleID;
    if (randIdle < CAS_IDLE_FIDGET_MAX_A)
    {
        newIdleID = m_casSimAnimations[kCasSimAnimIdleFidget01];
    }
    else if (randIdle >= CAS_IDLE_FIDGET_MAX_A && randIdle < CAS_IDLE_FIDGET_MAX_B)
    {
        newIdleID = m_casSimAnimations[kCasSimAnimIdleFidget02];
    }
    else
    {
        newIdleID = m_casSimAnimations[kCasSimAnimIdle];
    }

    SetNextAnimation(newIdleID);
    return newIdleID;
}

unsigned int CasSimRenderer::SetNextRandomShirtIdle()
{
    int randIdle = RangedRandInt(CAS_IDLE_FIDGET_MAX);
    unsigned int newIdleID;
    if (randIdle < CAS_IDLE_FIDGET_MAX_A)
    {
        newIdleID = m_casSimAnimations[kCasSimAnimShirtIdleFidget01];
    }
    else if (randIdle >= CAS_IDLE_FIDGET_MAX_A && randIdle < CAS_IDLE_FIDGET_MAX_B)
    {
        newIdleID = m_casSimAnimations[kCasSimAnimShirtIdleFidget02];
    }
    else
    {
        newIdleID = m_casSimAnimations[kCasSimAnimShirtIdle];
    }

    SetNextAnimation(newIdleID);
    return newIdleID;
}

unsigned int CasSimRenderer::SetNextRandomSittingIdle()
{
    unsigned int animID;
    unsigned int nRand = rand() % 30;
    switch (nRand)
    {
        case 0:
            animID = SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleSit1]);
            break;
        case 1:
            animID = SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleSit3]);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
            animID = SetNextAnimation(m_casSimAnimations[kCasSimAnimSitLoopShort]);
            break;
        default:
            animID = SetNextAnimation(m_casSimAnimations[kCasSimAnimSitLoop]);
            break;
    }

    return animID;
}

void CasSimRenderer::SelectNextStandingAnimation()
{
    unsigned int prev = m_ac.GetTrackAnimId(E_AC_IDLE_TRACK);
    unsigned int next = m_nextIdleId;

    if (IsShirtIdleAnim(prev))
    {
        if (IsShirtIdleAnim(next))
        {
            if (m_nFlags[kFlagTorsoChanged] && rand() % 2 == 0)
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimShirtIdleReactA]);
            }
            else
            {
                SetNextRandomShirtIdle();
            }
        }
        else
        {
            SetNextAnimation(m_casSimAnimations[kCasSimAnimShirtIdleToIdle]);
        }
    }
    else if (IsPantIdleAnim(prev))
    {
        if (IsPantIdleAnim(next))
        {
            if (m_nFlags[kFlagLowerBodyChanged] && rand() % 2 == 0)
            {
                SetNextAnimation(rand() % 2 == 0 ? m_casSimAnimations[kCasSimAnimPantIdleReactA] :
                                                   m_casSimAnimations[kCasSimAnimPantIdleReactB]);
            }
            else
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimPantIdle]);
            }
        }
        else
        {
            SetNextAnimation(m_casSimAnimations[kCasSimAnimPantIdleToIdle]);
        }
    }
    else if (IsShoeIdleAnim(prev))
    {
        if (IsShoeIdleAnim(next))
        {
            if (m_nFlags[kFlagShoesChanged] && rand() % 2 == 0)
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimShoeIdleReactA]);
            }
            else
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimShoeIdle]);
            }
        }
        else
        {
            SetNextAnimation(m_casSimAnimations[kCasSimAnimShoeIdleToIdle]);
        }
    }
    else if (IsSittingIdleAnim(prev))
    {
        if (IsSittingIdleAnim(next))
        {
            SetNextRandomSittingIdle();
        }
        else
        {
            SetNextAnimation(m_casSimAnimations[kCasSimAnimStandFrontComfy]);
        }
    }
    else if (prev == m_casSimAnimations[kCasSimAnimShirtIdleToIdle] ||
             prev == m_casSimAnimations[kCasSimAnimPantIdleToIdle] ||
             prev == m_casSimAnimations[kCasSimAnimShoeIdleToIdle] ||
             prev == m_casSimAnimations[kCasSimAnimFidgetAToIdle] ||
             prev == m_casSimAnimations[kCasSimAnimStandFrontComfy] || IsRegularIdleAnim(prev))
    {
        if (!IsRegularIdleAnim(next))
        {
            if (IsShirtIdleAnim(next))
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleToShirtIdle]);
            }
            else if (IsSittingIdleAnim(next))
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimSitFrontComfy]);
            }
            else if (next == m_casSimAnimations[kCasSimAnimPantIdle])
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleToPantIdle]);
            }
            else if (next == m_casSimAnimations[kCasSimAnimShoeIdle])
            {
                SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleToShoeIdle]);
            }
        }
        else if (m_nFlags[kFlagPersonalityAnimPending])
        {
            SetNextAnimation(m_personalityAnimId);
            m_nextIdleId = m_personalityAnimId;
            m_nFlags.setFlag(kFlagPersonalityAnimPending, false);
        }
        else if (m_nFlags[kFlagAllowRandomIdle] && (rand() % 20) == 0)
        {
            SetNextAnimation(m_casSimAnimations[kCasSimAnimIdleToFidgetA]);
        }
        else
        {
            m_nextIdleId = SetNextRandomRegularIdle();
        }
    }
    else if (prev == m_casSimAnimations[kCasSimAnimIdleToFidgetA])
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimFidgetA]);
    }
    else if (prev == m_casSimAnimations[kCasSimAnimIdleToShirtIdle])
    {
        SetNextRandomShirtIdle();
    }
    else if (prev == m_casSimAnimations[kCasSimAnimIdleToPantIdle])
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimPantIdle]);
    }
    else if (prev == m_casSimAnimations[kCasSimAnimIdleToShoeIdle])
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimShoeIdle]);
    }
    else if (prev == m_casSimAnimations[kCasSimAnimFidgetA])
    {
        SetNextAnimation(m_casSimAnimations[kCasSimAnimFidgetAToIdle]);
    }
    else
    {
        m_nextIdleId = SetNextRandomRegularIdle();
    }

    m_nFlags.setFlag(kFlagTorsoChanged, false);
    m_nFlags.setFlag(kFlagLowerBodyChanged, false);
    m_nFlags.setFlag(kFlagShoesChanged, false);
    m_nFlags.setFlag(kFlagPersonalityAnimPending, false);
}

void CasSimRenderer::UpdateClothingChange()
{
    if (m_nFlags[kFlagClothingChangePending] && !m_nFlags[kFlagChangingClothes] && StartClothingChange())
    {
        m_nFlags.setFlag(kFlagClothingChangePending, false);
        if (!m_nFlags[kFlagBlockOnLoad] && GetMediator()->GetCAFTarget() == NULL &&
            GetMediator()->GetNavTarget() != NULL && GetMediator()->GetNavTarget()->HasCharacterInSlot(m_CharId))
        {
            GetMediator()->GetNavTarget()->SetHandleInput(false);
            UIObjectBase::AptViewer_CallFunction("showAnimatedLoadingClock", NULL, NULL, 0, NULL);
        }
    }

    if (m_SkinChangeStage == kSKINCHANGE_STATE_NONE)
    {
        return;
    }

    if (m_SkinChangeStage == kSKINCHANGE_STATE_BEGIN)
    {
        if (s_changingSim != NULL)
        {
            return;
        }

        _pGfx->Flush();
        s_changingSim = this;
        m_SkinChangeStage = kSKINCHANGE_STATE_WAIT;
        SetupSimCommon(m_nFlags[kFlagResetAll]);
        m_nFlags.setFlag(kFlagResetAll, false);

        unsigned int numAnimations = GetNumAnimationsPerGender();
        for (unsigned int i = 0; i < numAnimations; i++)
        {
            if (s_nCasFemaleSimAnimations[i] == m_nextIdleId || s_nCasMaleSimAnimations[i] == m_nextIdleId)
            {
                m_nextIdleId = m_casSimAnimations[i];
                break;
            }
        }

        if (m_nFlags[kFlagBlockOnLoad])
        {
            m_pSimModel->ChangeClothing(true, false);
        }
        else
        {
            if (HasQueuedOperation())
            {
                _simsdataman.FlushCommands();
            }

            m_nFlags.setFlag(kFlagQueuedOperation, true);
            _simsdataman.QueueCASCommand(this, kCASCommandChangeClothing);
            return;
        }
    }

    if (m_SkinChangeStage == kSKINCHANGE_STATE_WAIT)
    {
        if (!m_nFlags[kFlagBlockOnLoad])
        {
            if (HasQueuedOperation())
            {
                return;
            }

            m_pSimModel->UseChangingModels();
        }

        s_changingSim = NULL;
        m_SkinChangeStage = kSKINCHANGE_STATE_END;
        if (!m_nFlags[kFlagBlockOnLoad])
        {
            return;
        }
    }

    if (m_SkinChangeStage == kSKINCHANGE_STATE_END)
    {
        if (!m_nFlags[kFlagBlockOnLoad])
        {
            m_pSimModel->DeallocateChangingData();
        }

        m_SkinChangeStage = kSKINCHANGE_STATE_NONE;
        m_nFlags.setFlag(kFlagChangingClothes, false);
        m_nFlags.setFlag(kFlagRenderCharacter, true);
        m_nFlags.setFlag(kFlagBlockOnLoad, false);

        // POTENTIAL RETAIL BUG: flag check always true
        if (!m_nFlags[kFlagBlockOnLoad] && GetMediator()->GetCAFTarget() == NULL &&
            GetMediator()->GetNavTarget() != NULL && GetMediator()->GetNavTarget()->HasCharacterInSlot(m_CharId))
        {
            GetMediator()->GetNavTarget()->SetHandleInput(true);
            UIObjectBase::AptViewer_CallFunction("hideAnimatedLoadingClock", NULL, NULL, 0, NULL);
        }
    }
}

bool CasSimRenderer::HasQueuedOperation() const
{
    if (m_iQueueCount > 0)
    {
        return true;
    }
    return m_nFlags[kFlagQueuedOperation];
}

void CasSimRenderer::UpdateQueuedOperation()
{
    E_ASSERT(_pApp->IsCallingThread());
    if (m_nFlags[kFlagQueuedOperation] && m_iQueueCount <= 0)
    {
        m_nFlags.setFlag(kFlagQueuedOperation, false);
    }
}

bool CasSimRenderer::StartClothingChange()
{
    if (HasQueuedOperation())
    {
        return false;
    }
    if (m_SkinChangeStage != kSKINCHANGE_STATE_NONE)
    {
        return false;
    }

    m_SkinChangeStage = kSKINCHANGE_STATE_BEGIN;
    m_nFlags.setFlag(kFlagChangingClothes, true);
    return true;
}

void CasSimRenderer::ProcessDataManagerCommand(unsigned int command)
{
    ESimCommands cmd = (ESimCommands)command;
    switch (cmd)
    {
        case kCASCommandChangeClothing:
            ChangeClothingOnOtherThread();
            break;
    }
}

void CasSimRenderer::ChangeClothingOnOtherThread() { m_pSimModel->ChangeClothing(false, false); }

void CasSimRenderer::FreezeSimAnimations() { m_bFreezeAnimations = true; }

unsigned int CasSimRenderer::GetNumAnimationsPerGender() { return kNumCasSimAnims; }
