#include "target/game/fader.h"
#include "common/base/core/e_debug.h"
#include "target/game/global.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/statemachine/statemachineflow.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "target/game/level/e_iamblight.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/base/core/e_vec3.h"

#include "target/game/sequencemgr.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/base/e_standard_macros.h"
#include "target/game/assets/animations.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/models.h"
#include "target/game/assets/samples.h"

const float SequenceManager::kFadeOutTime = 3.0f;
const float SequenceManager::kFadeInTime = 0.75f;
const float SequenceManager::kDefaultStageDuration = 0.0f;
EVec3 SequenceManager::kDefaultStageCameraPos(-4.593f, -5.875f, 1.0f);
EVec3 SequenceManager::kDefaultStageCameraLookAt(0.0f, 0.0f, 0.0f);
EVec3 SequenceManager::kDebugOffset(15.0f, 50.0f, 0.0f);
EVec3 SequenceManager::kDefaultOffset(0.0f, 0.0f, 454.0f);
EVec3 SequenceManager::kCatamaranOffset(16.0f, 61.0f, 0.0f);

const float SequenceManager::kCatDuration[eSEQUENCE_CAT_COUNT] = { 2.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 7.0f };

EVec3 SequenceManager::kCatSequenceSimLocs[eSEQUENCE_CAT_COUNT][kMaxSimsPerFamily] = {
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(-4.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f),
      EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f) },
    { EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f),
      EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
};

char* SequenceManager::kCatSequenceSimAnimations[eSEQUENCE_CAT_COUNT][kMaxSimsPerFamily] = {
    { "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-EndGame-pushBoat", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-seeBoat-alt-sim0", "a-seeBoat-alt-sim1", "a-seeBoat-alt-sim2", "a-seeBoat-alt-sim3", "a-seeBoat-alt-sim4",
      "a-seeBoat-alt-sim5" },
    { "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-SeeBoat-sim0", "a-SeeBoat-sim1", "a-SeeBoat-sim2", "a-SeeBoat-sim3", "a-SeeBoat-sim4", "a-SeeBoat-sim5" },
    { "a-arriveHome", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-paybills-pose", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
};

EVec3 SequenceManager::kCatCameraPos[eSEQUENCE_CAT_COUNT] = {
    EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f), EVec3(-5.0f, -5.0f, 1.0f),
    EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f),
    EVec3(-0.138f, -3.293f, 2.0f),
};

EVec3 SequenceManager::kCatCameraLookAt[eSEQUENCE_CAT_COUNT] = {
    EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.957f), EVec3(0.0f, 0.0f, 1.0f),
    EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f),
    EVec3(-0.106f, -0.356f, 1.757f),
};

const unsigned int SequenceManager::kCatBackgroundOpening[eASSET_COUNT] = { 0 };
const unsigned int SequenceManager::kCatBackgroundPushing[eASSET_COUNT] = { kCharacter_endgame_scene4,
                                                                            kModel_endgame_scene4,
                                                                            kAnimation_o_endgame_scenepushboat_bg };
const unsigned int SequenceManager::kCatBackgroundBoat[eASSET_COUNT] = { 0 };
const unsigned int SequenceManager::kCatBackgroundBoat2[eASSET_COUNT] = { kCharacter_endgame_scene3,
                                                                          kModel_endgame_scene3,
                                                                          kAnimation_o_endgame_scene3_bg };
const unsigned int SequenceManager::kCatBackgroundBoat3[eASSET_COUNT] = { kCharacter_endgame_scene5,
                                                                          kModel_endgame_scene5,
                                                                          kAnimation_o_endgamescene5_bg };
const unsigned int SequenceManager::kCatBackgroundHome[eASSET_COUNT] = { kCharacter_endgame_scene6,
                                                                         kModel_endgame_scene6,
                                                                         kAnimation_o_endgamescene6_bg };
const unsigned int SequenceManager::kCatBackgroundBills[eASSET_COUNT] = { kCharacter_endgame_scene7,
                                                                          kModel_endgame_scene7,
                                                                          kAnimation_o_endgamescene7_bg };
const unsigned int SequenceManager::kCatSamples[eSEQUENCE_CAT_COUNT] = {
    kSample_snapshot_end_cat_scene1,   kSample_snapshot_end_cat_scene2,   kSample_snapshot_end_cat_scene3,
    kSample_snapshot_end_radio_scene3, kSample_snapshot_end_radio_scene5, kSample_snapshot_end_cat_scene4,
    kSample_snapshot_end_cat_scene5
};
const unsigned int SequenceManager::kCatamaranAltAnimation;

EVec3 SequenceManager::kCatamaranLocator(-3.0f, 0.0f, 0.0f);

const float SequenceManager::kRadioDuration[eSEQUENCE_RADIO_COUNT] = { 2.0f, 5.0f, 5.0f, 5.0f, 5.0f, 5.0f, 7.0f };

EVec3 SequenceManager::kRadioSequenceSimLocs[eSEQUENCE_RADIO_COUNT][kMaxSimsPerFamily] = {
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
    { EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f),
      EVec3(0.5f, -1.0f, 0.0f), EVec3(0.5f, -1.0f, 0.0f) },
    { EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f),
      EVec3(-2.0f, -3.0f, 0.0f), EVec3(-2.0f, -3.0f, 0.0f) },
    { EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f),
      EVec3(0.0f, 0.0f, 0.0f), EVec3(0.0f, 0.0f, 0.0f) },
};

char* SequenceManager::kRadioSequenceSimAnimations[eSEQUENCE_RADIO_COUNT][kMaxSimsPerFamily] = {
    { "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-Wave-sim1", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-SeeBoat-sim0", "a-SeeBoat-sim1", "a-SeeBoat-sim2", "a-SeeBoat-sim3", "a-SeeBoat-sim4", "a-SeeBoat-sim5" },
    { "a-arriveHome", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
    { "a-paybills-pose", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01", "adult-idle-01" },
};

EVec3 SequenceManager::kRadioCameraPos[eSEQUENCE_RADIO_COUNT] = {
    EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f),
    EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f), EVec3(-0.138f, -2.493f, 1.757f),
    EVec3(-0.138f, -3.293f, 2.0f),
};

EVec3 SequenceManager::kRadioCameraLookAt[eSEQUENCE_RADIO_COUNT] = {
    EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f),
    EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f), EVec3(-0.106f, -0.356f, 1.757f),
    EVec3(-0.106f, -0.356f, 1.757f),
};

const unsigned int SequenceManager::kRadioBackgroundOpening[eASSET_COUNT] = { 0 };
const unsigned int SequenceManager::kRadioBackgroundInterior[eASSET_COUNT] = { kCharacter_endgame_scene2,
                                                                               kModel_endgame_scene2,
                                                                               kAnimation_o_endgame_scene2_bg };
const unsigned int SequenceManager::kRadioBackgroundBoat[eASSET_COUNT] = { kCharacter_endgame_scene3,
                                                                           kModel_endgame_scene3,
                                                                           kAnimation_o_endgame_scene3_bg };
const unsigned int SequenceManager::kRadioBackgroundWaving[eASSET_COUNT] = { kCharacter_endgame_scene4,
                                                                             kModel_endgame_scene4,
                                                                             kAnimation_o_endgamescene4_bg };
const unsigned int SequenceManager::kRadioBackgroundCrew[eASSET_COUNT] = { kCharacter_endgame_scene5,
                                                                           kModel_endgame_scene5,
                                                                           kAnimation_o_endgamescene5_bg };
const unsigned int SequenceManager::kRadioBackgroundHome[eASSET_COUNT] = { kCharacter_endgame_scene6,
                                                                           kModel_endgame_scene6,
                                                                           kAnimation_o_endgamescene6_bg };
const unsigned int SequenceManager::kRadioBackgroundBills[eASSET_COUNT] = { kCharacter_endgame_scene7,
                                                                            kModel_endgame_scene7,
                                                                            kAnimation_o_endgamescene7_bg };
const unsigned int SequenceManager::kRadioSamples[eSEQUENCE_RADIO_COUNT] = {
    kSample_snapshot_end_radio_scene1, kSample_snapshot_end_radio_scene2, kSample_snapshot_end_radio_scene3,
    kSample_snapshot_end_radio_scene4, kSample_snapshot_end_radio_scene5, kSample_snapshot_end_radio_scene6,
    kSample_snapshot_end_radio_scene7
};

const unsigned int SequenceManager::kCommonModelTable[eASSET_COUNT] = { kCharacter_tabledeskantique,
                                                                        kModel_tabledeskantique,
                                                                        kAnimation_o_paybills_table_pose };
const unsigned int SequenceManager::kCommonModelChair[eASSET_COUNT] = { kCharacter_seatingchaircomfycheap,
                                                                        kModel_seatingchaircomfycheap,
                                                                        kAnimation_o_paybills_chair_pose };
const unsigned int SequenceManager::kCommonModelBillprop[eASSET_COUNT] = { kCharacter_ispropbills, kModel_ispropbills,
                                                                           kAnimation_o_paybills_bill_pose };
const unsigned int SequenceManager::kCommonModelBills1[eASSET_COUNT] = { kCharacter_ispropbills, kModel_ispropbills,
                                                                         kAnimation_o_paybills_bill_table_pose1 };
const unsigned int SequenceManager::kCommonModelBills2[eASSET_COUNT] = { kCharacter_ispropbills, kModel_ispropbills,
                                                                         kAnimation_o_paybills_bill_table_pose2 };
const unsigned int SequenceManager::kCommonModelBills3[eASSET_COUNT] = { kCharacter_ispropbills, kModel_ispropbills,
                                                                         kAnimation_o_paybills_bill_table_pose3 };
const unsigned int SequenceManager::kCommonModelBills4[eASSET_COUNT] = { kCharacter_ispropbills, kModel_ispropbills,
                                                                         kAnimation_o_paybills_bill_table_pose4 };
const int SequenceManager::kStaticSimRightPropBone;
const int SequenceManager::kStaticSimLeftPropBone;
const int SequenceManager::kStaticCatamaranPropBone;

SequenceManager* SequenceManager::s_pSequenceManager = NULL;

SequenceManager::SequenceManager()
    : m_eCurrentSequence(eSEQUENCE_NONE)
    , m_fCurrentStageDuration(0.0f)
    , m_iCurrentBackgroundIndex(0)
    , m_bBackgroundLoadNeeded(true)
    , m_pCatamaranModel(NULL)
    , m_pCatamaranCharacter(NULL)
    , m_pCatamaranAnimation(NULL)
    , m_pCatamaranInstance(NULL)
    , m_bIsCatamaranLoadNeeded(true)
    , m_bCatamaranLoadInProgress(false)
    , m_bCommonObjectLoadNeeded(true)
    , m_filterId(0)
    , m_bPauseSequence(false)
    , m_bCameraResetNeeded(false)
{
    for (unsigned int i = 0; i < kNumBackgroundObjects; i++)
    {
        m_pBackgroundModel[i] = NULL;
        m_pBackgroundCharacter[i] = NULL;
        m_pBackgroundAnimation[i] = NULL;
        m_pBackgroundInstance[i] = NULL;
        m_backgroundObjectData[i].animID = 0;
        m_backgroundObjectData[i].charID = 0;
        m_backgroundObjectData[i].modelID = 0;
        m_bLoadInProgress[i] = false;
    }

    m_catamaranObjectData.animID = 0;
    m_catamaranObjectData.charID = 0;
    m_catamaranObjectData.modelID = 0;

    for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
    {
        m_pCommonModels[i] = NULL;
        m_pCommonCharacters[i] = NULL;
        m_pCommonAnimations[i] = NULL;
        m_pCommonInstances[i] = NULL;
        m_commonObjectData[i].animID = 0;
        m_commonObjectData[i].charID = 0;
        m_commonObjectData[i].modelID = 0;
        m_bCommonObjectLoadInProgress[i] = false;
    }
}

SequenceManager* SequenceManager::GetSingleton()
{
    if (s_pSequenceManager == NULL)
    {
        s_pSequenceManager = new SequenceManager;
    }
    return s_pSequenceManager;
}

void SequenceManager::StartSequence(SequenceManager::eSequenceType sequenceType)
{
    if (m_eCurrentSequence != eSEQUENCE_NONE)
    {
        return;
    }

    if (m_filterId == 0)
    {
        UIScreenManager* pUISM = _globals.m_pUIScreenManager;
        if (pUISM)
        {
            pUISM->LoadUIScreen(UIScreenID_SimSwitcherHide);
        }
        m_filterId =
            _pCtrlMan->GetController(0)->AddFilter(E_BTN_ALL_MASK, "SequenceMgr", EController::kDefaultFilterPriority);
        if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
        {
            _gd.m_pH2DTarget->m_pActionMenu->CloseMenu(false);
        }
    }

    H2DTarget::IncPause(true);
    GetNeighborhood()->GetSimCache().ForceFillSimCache();
    ReleaseAllBackgroundModels();
    m_CachedSimRenderer.AddAllCachedSimsForRendering();

    m_eCurrentSequence = sequenceType;
    m_fCurrentStageDuration = 0.0f;
    m_eSequenceCatCurrent = eSEQUENCE_CAT_OPENING;
    m_eSequenceRadioCurrent = eSEQUENCE_RADIO_OPENING;

    LoadBackgroundModel(1);
    m_Fader.FadeActivate();
    if (m_eCurrentSequence == eSEQUENCE_CATAMARAN)
    {
        LoadCatamaranModel();
    }

    LoadAllCommonModels();
    m_CachedSimRenderer.TurnOffAllSims();
}

bool SequenceManager::IsSequenceStarted(SequenceManager::eSequenceType sequenceType)
{ return m_eCurrentSequence == sequenceType; }

bool SequenceManager::IsSequenceComplete(SequenceManager::eSequenceType sequenceType)
{ return m_eCurrentSequence != sequenceType; }

void SequenceManager::PauseSequence() { m_bPauseSequence = true; }

void SequenceManager::UnpauseSequence() { m_bPauseSequence = false; }

void SequenceManager::UpdateSequenceManager(float fDeltaSeconds)
{
    if (m_eCurrentSequence == eSEQUENCE_NONE)
    {
        return;
    }
    if (m_bPauseSequence)
    {
        return;
    }

    cSimulator* pSimulator = GetSimulator();
    float fTimeMultiplier = 1.0f;
    if (pSimulator)
    {
        fTimeMultiplier = pSimulator->TranslateSpeedToFloat(pSimulator->GetSpeed());
    }

    UpdateSequence(m_eCurrentSequence, fDeltaSeconds * fTimeMultiplier);
    UpdateBackgroundObjectForCurrentSlide();
    m_CachedSimRenderer.Update();

    if (m_pBackgroundInstance[m_iCurrentBackgroundIndex])
    {
        m_pBackgroundInstance[m_iCurrentBackgroundIndex]->Update();
    }

    if (m_eCurrentSequence == eSEQUENCE_CATAMARAN)
    {
        LoadCatamaranModel();
        if (IsCatamaranModelLoaded())
        {
            m_pCatamaranInstance->Update();
        }
    }

    LoadAllCommonModels();
    UpdateCommonModels();

    if (!m_Fader.IsFadingIn() && !m_Fader.IsFadingOut())
    {
        CheckStartFade(fDeltaSeconds * fTimeMultiplier);
    }

    m_Fader.FadeUpdate(fDeltaSeconds * fTimeMultiplier);
    if (m_Fader.IsFadedIn())
    {
        m_Fader.FadeOut(kFadeOutTime);
    }
}

void SequenceManager::UpdateSequence(SequenceManager::eSequenceType sequenceType, float fDeltaSeconds)
{
    m_fCurrentStageDuration += fDeltaSeconds;
    if (m_fCurrentStageDuration >= GetCurrentSlideDuration())
    {
        AdvanceSequence(sequenceType);
    }

    if (m_fCurrentStageDuration >= GetCurrentSlideDuration() / 2.0f)
    {
        LoadBackgroundModel((m_iCurrentBackgroundIndex + 1) % kNumBackgroundObjects);
    }
}

void SequenceManager::AdvanceSequence(SequenceManager::eSequenceType sequenceType)
{
    m_fCurrentStageDuration = 0.0f;
    m_CachedSimRenderer.TurnOffAllSims();

    switch (sequenceType)
    {
        case eSEQUENCE_CATAMARAN:
            AdvanceCatamaranSequence();
            break;
        case eSEQUENCE_RADIORESCUE:
            AdvanceRadioRescueSequence();
            break;
        default:
            break;
    }

    SetUpCameraForCurrentStage();
    PositionsSimsForCurrent();
    AnimateSimsForCurrent();

    if (!m_bLoadInProgress[m_iCurrentBackgroundIndex])
    {
        ReleaseBackgroundModel(m_iCurrentBackgroundIndex);
    }

    SwapBackgroundCache();
    PositionBackgroundModel(m_iCurrentBackgroundIndex);
    UpdateBackgroundObjectForCurrentSlide();
    m_bBackgroundLoadNeeded = true;
}

void SequenceManager::AdvanceCatamaranSequence()
{
    switch (m_eSequenceCatCurrent)
    {
        case eSEQUENCE_CAT_OPENING:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_PUSHING;
            SetupInitialSequenceStage();
            if (m_pCatamaranInstance)
            {
                m_pCatamaranInstance->GetAnimController().SetTrackAnim(
                    E_AC_IDLE_TRACK, kAnimation_o_endgame_pushboat_boatpose, E_ANIMDEF_BLEND_NONE, 0.0f, NULL);
            }
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            PositionCatamaranForNewSlide();
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_PUSHING]);
            break;

        case eSEQUENCE_CAT_PUSHING:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_BOAT;
            PositionCatamaranForNewSlide();
            if (m_pCatamaranInstance)
            {
                m_pCatamaranInstance->GetAnimController().SetTrackAnim(E_AC_IDLE_TRACK, kCatamaranAltAnimation,
                                                                       E_ANIMDEF_BLEND_NONE, 0.0f, NULL);
            }
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            m_CachedSimRenderer.SetSimRenderToggle(1, true);
            m_CachedSimRenderer.SetSimRenderToggle(2, true);
            m_CachedSimRenderer.SetSimRenderToggle(3, true);
            m_CachedSimRenderer.SetSimRenderToggle(4, true);
            m_CachedSimRenderer.SetSimRenderToggle(5, true);
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_BOAT]);
            break;

        case eSEQUENCE_CAT_BOAT:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_BOAT2;
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_BOAT2]);
            break;

        case eSEQUENCE_CAT_BOAT2:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_BOAT3;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            m_CachedSimRenderer.SetSimRenderToggle(1, true);
            m_CachedSimRenderer.SetSimRenderToggle(2, true);
            m_CachedSimRenderer.SetSimRenderToggle(3, true);
            m_CachedSimRenderer.SetSimRenderToggle(4, true);
            m_CachedSimRenderer.SetSimRenderToggle(5, true);
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_BOAT3]);
            break;

        case eSEQUENCE_CAT_BOAT3:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_HOME;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_HOME]);
            break;
        case eSEQUENCE_CAT_HOME:
            m_eSequenceCatCurrent = eSEQUENCE_CAT_BILLS;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            PositionCommonModelsForNewSlide();
            UIAUDIO::Instance()->PlaySound(kCatSamples[eSEQUENCE_CAT_BILLS]);
            break;
        case eSEQUENCE_CAT_BILLS:
        default:
            m_eCurrentSequence = eSEQUENCE_NONE;
            SpawnYesNoDialog(DIALOG_NAV_RETURN_TO_ISLAND, _globals.GetNewUIString("the_end_boat", NULL),
                             (const unsigned short*)L"", UIDialog::kSelection1, NULL);
            break;
    }
}

void SequenceManager::AdvanceRadioRescueSequence()
{
    switch (m_eSequenceRadioCurrent)
    {
        case eSEQUENCE_RADIO_OPENING:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_INTERIOR;
            SetupInitialSequenceStage();
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_INTERIOR]);
            break;
        case eSEQUENCE_RADIO_INTERIOR:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_BOAT;
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_BOAT]);
            break;
        case eSEQUENCE_RADIO_BOAT:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_WAVING;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_WAVING]);
            break;

        case eSEQUENCE_RADIO_WAVING:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_CREW;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            m_CachedSimRenderer.SetSimRenderToggle(1, true);
            m_CachedSimRenderer.SetSimRenderToggle(2, true);
            m_CachedSimRenderer.SetSimRenderToggle(3, true);
            m_CachedSimRenderer.SetSimRenderToggle(4, true);
            m_CachedSimRenderer.SetSimRenderToggle(5, true);
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_CREW]);
            break;

        case eSEQUENCE_RADIO_CREW:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_HOME;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_HOME]);
            break;
        case eSEQUENCE_RADIO_HOME:
            m_eSequenceRadioCurrent = eSEQUENCE_RADIO_BILLS;
            m_CachedSimRenderer.SetSimRenderToggle(0, true);
            PositionCommonModelsForNewSlide();
            UIAUDIO::Instance()->PlaySound(kRadioSamples[eSEQUENCE_RADIO_BILLS]);
            break;
        case eSEQUENCE_RADIO_BILLS:
        default:
            m_eCurrentSequence = eSEQUENCE_NONE;
            SpawnYesNoDialog(DIALOG_NAV_RETURN_TO_ISLAND, _globals.GetNewUIString("the_end_radio", NULL),
                             (const unsigned short*)L"", UIDialog::kSelection1, NULL);
            break;
    }
}

void SequenceManager::SetUpCameraForCurrentStage()
{
    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
    if (m_bCameraResetNeeded && m_eCurrentSequence == eSEQUENCE_NONE)
    {
        pCam->SetMode(ESimsCam::CAM_MODE_LASTMODE);
        m_bCameraResetNeeded = false;
    }
    else
    {
        if (pCam->GetMode() != ESimsCam::CAM_MODE_STATIC)
        {
            pCam->SetMode(ESimsCam::CAM_MODE_STATIC);
            m_bCameraResetNeeded = true;
        }
        pCam->UpdateStaticCamera(GetCurrentSlideCameraPos(), GetCurrentSlideCameraLookAt());
    }
}

EVec3& SequenceManager::GetCurrentOffset()
{
    if (m_eCurrentSequence == eSEQUENCE_CATAMARAN && m_eSequenceCatCurrent == eSEQUENCE_CAT_BOAT)
    {
        return kCatamaranOffset;
    }
    return kDefaultOffset;
}

float SequenceManager::GetCurrentSlideDuration()
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            return kCatDuration[m_eSequenceCatCurrent];
        case eSEQUENCE_RADIORESCUE:
            return kRadioDuration[m_eSequenceRadioCurrent];
        default:
            return 0.0f;
    }
}

EVec3 SequenceManager::GetCurrentSlideCameraPos()
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            return kCatCameraPos[m_eSequenceCatCurrent] + GetCurrentOffset();
        case eSEQUENCE_RADIORESCUE:
            return kRadioCameraPos[m_eSequenceRadioCurrent] + GetCurrentOffset();
        default:
            return kDefaultStageCameraPos;
    }
}

EVec3 SequenceManager::GetCurrentSlideCameraLookAt()
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            return kCatCameraLookAt[m_eSequenceCatCurrent] + GetCurrentOffset();
        case eSEQUENCE_RADIORESCUE:
            return kRadioCameraLookAt[m_eSequenceRadioCurrent] + GetCurrentOffset();
        default:
            return kDefaultStageCameraLookAt;
    }
}

unsigned int SequenceManager::GetCurrentSlideBackground(SequenceManager::eAssetIndex eAsset)
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            return GetCatBackgroundResourceID(m_eSequenceCatCurrent, eAsset);
        case eSEQUENCE_RADIORESCUE:
            return GetRadioBackgroundResourceID(m_eSequenceRadioCurrent, eAsset);
        default:
            return 0;
    }
}

unsigned int SequenceManager::GetNextSlideBackground(SequenceManager::eAssetIndex eAsset)
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
        {
            unsigned int iNextSlide = m_eSequenceCatCurrent + 1;
            if (iNextSlide > eSEQUENCE_CAT_COUNT)
            {
                return 0;
            }
            return GetCatBackgroundResourceID(iNextSlide, eAsset);
        }

        case eSEQUENCE_RADIORESCUE:
        {
            unsigned int iNextSlide = m_eSequenceRadioCurrent + 1;
            if (iNextSlide > eSEQUENCE_RADIO_COUNT)
            {
                return 0;
            }
            return GetRadioBackgroundResourceID(iNextSlide, eAsset);
        }

        default:
            return 0;
    }
}

void SequenceManager::RenderSequence(ERC* prc)
{
    if (m_eCurrentSequence != eSEQUENCE_NONE)
    {
        m_CachedSimRenderer.Render(prc);
    }

    if (m_pBackgroundInstance[m_iCurrentBackgroundIndex] && IsBackgroundModelLoaded(m_iCurrentBackgroundIndex))
    {
        m_pBackgroundInstance[m_iCurrentBackgroundIndex]->DoAnimation();
        m_pBackgroundInstance[m_iCurrentBackgroundIndex]->Draw(prc);
    }

    if (m_eCurrentSequence == eSEQUENCE_CATAMARAN && IsCatamaranModelLoaded() &&
        (m_eSequenceCatCurrent == eSEQUENCE_CAT_PUSHING || m_eSequenceCatCurrent == eSEQUENCE_CAT_BOAT))
    {
        m_pCatamaranInstance->DoAnimation();
        m_pCatamaranInstance->Draw(prc);
    }

    if ((m_eCurrentSequence == eSEQUENCE_CATAMARAN && m_eSequenceCatCurrent == eSEQUENCE_CAT_BILLS) ||
        (m_eCurrentSequence == eSEQUENCE_RADIORESCUE && m_eSequenceRadioCurrent == eSEQUENCE_RADIO_BILLS))
    {
        if (AreCommonModelsLoaded())
        {
            RenderCommonModels(prc);
        }
    }

    if (m_eCurrentSequence != eSEQUENCE_NONE)
    {
        if (_globals.m_pWhiteShader)
        {
            _globals.m_pWhiteShader->Select(prc, 0);
        }
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(0.0f, 0.0f, 0.0f, m_Fader.GetFadeOpacity()), 0.0f);
    }
}

void SequenceManager::PositionsSimsForCurrent()
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            PositionsSimsForCatamaranSequence();
            break;
        case eSEQUENCE_RADIORESCUE:
            PositionsSimsForRadioSequence();
            break;
        default:
            break;
    }
}

void SequenceManager::GetSimOrientationForBoneRendering(unsigned int, EMat4& mOrient)
{
    mOrient.Id();
    if (IsCatamaranModelLoaded())
    {
        m_pCatamaranInstance->GetAnimController().CalcNodeOrient(kStaticCatamaranPropBone, mOrient);
    }
}

void SequenceManager::PositionsSimsForCatamaranSequence()
{
    if (m_eSequenceCatCurrent == eSEQUENCE_CAT_BOAT)
    {
        m_CachedSimRenderer.TurnOnBoneRendering();
    }
    else
    {
        m_CachedSimRenderer.TurnOffBoneRendering();
        for (unsigned int i = 0; i < kMaxSimsPerFamily; i++)
        {
            m_CachedSimRenderer.SetSimPosition(i, kCatSequenceSimLocs[m_eSequenceCatCurrent][i] + GetCurrentOffset());
        }
    }
}

void SequenceManager::PositionsSimsForRadioSequence()
{
    m_CachedSimRenderer.TurnOffBoneRendering();
    for (unsigned int i = 0; i < kMaxSimsPerFamily; i++)
    {
        m_CachedSimRenderer.SetSimPosition(i, kRadioSequenceSimLocs[m_eSequenceRadioCurrent][i] + GetCurrentOffset());
    }
}

void SequenceManager::AnimateSimsForCurrent()
{
    switch (m_eCurrentSequence)
    {
        case eSEQUENCE_CATAMARAN:
            AnimateSimsForCatamaranSequence();
            break;
        case eSEQUENCE_RADIORESCUE:
            AnimateSimsForRadioSequence();
            break;
        default:
            break;
    }
}

void SequenceManager::AnimateSimsForCatamaranSequence()
{
    for (unsigned int i = 0; i < kMaxSimsPerFamily; i++)
    {
        m_CachedSimRenderer.SetSimAnimation(i, kCatSequenceSimAnimations[m_eSequenceCatCurrent][i]);
    }
}

void SequenceManager::AnimateSimsForRadioSequence()
{
    for (unsigned int i = 0; i < kMaxSimsPerFamily; i++)
    {
        m_CachedSimRenderer.SetSimAnimation(i, kRadioSequenceSimAnimations[m_eSequenceRadioCurrent][i]);
    }
}

void SequenceManager::SpawnYesNoDialog(SequenceManager::eDialogNavOptions navOption,
                                       const unsigned short* msg,
                                       const unsigned short* title,
                                       int preselected,
                                       CBFunctor1<int>* pCallback)
{
    m_UIDialog.continueType = 0;
    m_UIDialog.number_of_selections = 2;
    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_UIDialog.preselected = preselected;

    m_UIDialog.body = msg;
    m_UIDialog.title = title;
    m_UIDialog.closeCallbackEnabled = 0;
    m_UIDialog.timeoutEnabled = 0;

    if (pCallback)
    {
        m_UIDialog.m_cbFtor = *pCallback;
    }
    else
    {
        m_UIDialog.m_cbFtor =
            makeFunctor((CBFunctor1<int>*)NULL, *this, &SequenceManager::DialogYesNoSelectionCallback);
    }

    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::ZeroInputCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);

    m_DialogNavOption = navOption;
    m_UIDialog.SpawnDialog();
}

void SequenceManager::DialogYesNoSelectionCallback(int sel)
{
    if (sel == UIDialog::kSelection0)
    {
        switch (m_DialogNavOption)
        {
            case DIALOG_NAV_RETURN_TO_ISLAND:
                GetWeatherManager()->SetSunMoonAdditionalOffset(EVec3(0.0f, 0.0f, 0.0f));
                H2DTarget::ReleasePause(true);
                if (m_filterId != 0)
                {
                    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
                    if (pUISM)
                    {
                        pUISM->UnloadUIScreen(UIScreenID_SimSwitcherHide);
                    }
                    _pCtrlMan->GetController(0)->RemoveFilter(m_filterId);
                    m_filterId = 0;
                }
                cXObject::SetOverrideDialogReturnCode(kTrueComplete);
                break;

            default:
                break;
        }
    }
    else
    {
        switch (m_DialogNavOption)
        {
            case DIALOG_NAV_RETURN_TO_ISLAND:
                m_CreditsManager.StartCredits();
                break;
            default:
                break;
        }
    }
}

void SequenceManager::EndCredits()
{
    H2DTarget::ReleasePause(true);
    if (m_filterId != 0)
    {
        UIScreenManager* pUISM = _globals.m_pUIScreenManager;
        if (pUISM)
        {
            pUISM->UnloadUIScreen(UIScreenID_SimSwitcherHide);
        }
        _pCtrlMan->GetController(0)->RemoveFilter(m_filterId);
        m_filterId = 0;
    }

    cXObject::SetOverrideDialogReturnCode(kTrueComplete);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
}

bool SequenceManager::IsBackgroundModelLoaded(unsigned int iModelIndex)
{
    if (m_pBackgroundInstance[iModelIndex] != NULL)
    {
        return true;
    }

    int iCharID = m_backgroundObjectData[iModelIndex].charID;
    int iAnimID = m_backgroundObjectData[iModelIndex].animID;
    int iModelID = m_backgroundObjectData[iModelIndex].modelID;
    if (iCharID == 0 || iAnimID == 0 || iModelID == 0)
    {
        return false;
    }

    m_pBackgroundCharacter[iModelIndex] = (ERCharacter*)_characterman.GetRef(iCharID);
    if (m_pBackgroundCharacter[iModelIndex] == NULL)
    {
        return false;
    }

    m_pBackgroundModel[iModelIndex] = (ERModel*)_modelman.GetRef(iModelID);
    if (m_pBackgroundModel[iModelIndex] == NULL)
    {
        return false;
    }

    if (m_backgroundObjectData[iModelIndex].animID != 0)
    {
        m_pBackgroundAnimation[iModelIndex] = (ERAnim*)_animman.GetRef(iAnimID);
        if (m_pBackgroundAnimation[iModelIndex] == NULL)
        {
            return false;
        }
    }

    m_pBackgroundInstance[iModelIndex] = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(
        EMidLotInstance::kBackgroundType, &m_backgroundObjectData[iModelIndex]);
    if (m_pBackgroundInstance[iModelIndex] == NULL)
    {
        return false;
    }

    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (pLevel == NULL)
    {
        return false;
    }

    m_pBackgroundInstance[iModelIndex]->SetLevel(pLevel);
    SetBackgroundShaderState(iModelIndex);
    m_bLoadInProgress[iModelIndex] = false;
    PositionBackgroundModel(iModelIndex);
    return true;
}

void SequenceManager::LoadBackgroundModel(unsigned int iModelIndex)
{
    if (!m_bBackgroundLoadNeeded)
    {
        return;
    }
    if (m_bLoadInProgress[iModelIndex])
    {
        return;
    }

    unsigned int iCharID = GetNextSlideBackground(eASSET_CHARACTER);
    unsigned int iModelID = GetNextSlideBackground(eASSET_MODEL);
    unsigned int iAnimationID = GetNextSlideBackground(eASSET_ANIMATION);
    if (iCharID != 0 && iModelID != 0 && iAnimationID != 0)
    {
        ReleaseBackgroundModel(iModelIndex);
        m_backgroundObjectData[iModelIndex].fScale = EVec3(1.0f);
        m_backgroundObjectData[iModelIndex].fRotation = EVec3(0.0f);
        m_backgroundObjectData[iModelIndex].fTransform = EVec3(0.0f);
        m_backgroundObjectData[iModelIndex].charID = iCharID;
        m_backgroundObjectData[iModelIndex].modelID = iModelID;
        m_backgroundObjectData[iModelIndex].animID = iAnimationID;

        if (m_backgroundObjectData[iModelIndex].charID != 0)
        {
            _characterman.AddRefAsync(m_backgroundObjectData[iModelIndex].charID);
        }
        _modelman.AddRefAsync(m_backgroundObjectData[iModelIndex].modelID);
        if (m_backgroundObjectData[iModelIndex].animID != 0)
        {
            _animman.AddRefAsync(m_backgroundObjectData[iModelIndex].animID);
        }

        m_bLoadInProgress[iModelIndex] = true;
        m_bBackgroundLoadNeeded = false;
    }
}

void SequenceManager::ReleaseBackgroundModel(unsigned int iModelIndex)
{
    SAFE_DEL_REF(m_pBackgroundAnimation[iModelIndex]);
    SAFE_DEL_REF(m_pBackgroundModel[iModelIndex]);
    SAFE_DEL_REF(m_pBackgroundCharacter[iModelIndex]);

    if (m_pBackgroundInstance[iModelIndex])
    {
        m_pBackgroundInstance[iModelIndex]->SafeDelete();
        m_pBackgroundInstance[iModelIndex] = NULL;
    }

    m_backgroundObjectData[iModelIndex].animID = 0;
    m_backgroundObjectData[iModelIndex].charID = 0;
    m_backgroundObjectData[iModelIndex].modelID = 0;
    m_bLoadInProgress[iModelIndex] = false;
}

void SequenceManager::ReleaseAllBackgroundModels()
{
    for (unsigned int i = 0; i < kNumBackgroundObjects; i++)
    {
        ReleaseBackgroundModel(i);
    }
    m_iCurrentBackgroundIndex = 0;
    m_bBackgroundLoadNeeded = true;
}

void SequenceManager::SetBackgroundShaderState(unsigned int iModelIndex)
{
    if (m_pBackgroundInstance[iModelIndex])
    {
        E_ASSERT(m_pBackgroundInstance[iModelIndex]->GetInstanceData());
    }
}

void SequenceManager::UpdateBackgroundObjectForCurrentSlide()
{
    if (m_backgroundObjectData[m_iCurrentBackgroundIndex].charID != 0 &&
        IsBackgroundModelLoaded(m_iCurrentBackgroundIndex))
    {
        IsBackgroundModelLoaded((m_iCurrentBackgroundIndex + 1) % kNumBackgroundObjects);
    }
}

void SequenceManager::PositionBackgroundModel(unsigned int iModelIndex)
{
    if (!IsBackgroundModelLoaded(iModelIndex))
    {
        return;
    }

    EMat4* mOrient = m_pBackgroundInstance[m_iCurrentBackgroundIndex]->GetDrawMatrix();
    mOrient->Id();
    mOrient->PostTranslate(GetCurrentOffset());
    m_pBackgroundInstance[m_iCurrentBackgroundIndex]->SetDrawMatrix(*mOrient);
}

unsigned int SequenceManager::GetCatBackgroundResourceID(unsigned int iSlide, SequenceManager::eAssetIndex eAsset)
{
    // POTENTIAL RETAIL BUG: should be < eASSET_COUNT
    if (eAsset >= eASSET_CHARACTER && eAsset <= eASSET_COUNT)
    {
        switch (iSlide)
        {
            case eSEQUENCE_CAT_OPENING:
                return kCatBackgroundOpening[eAsset];
            case eSEQUENCE_CAT_PUSHING:
                return kCatBackgroundPushing[eAsset];
            case eSEQUENCE_CAT_BOAT:
                return kCatBackgroundBoat[eAsset];
            case eSEQUENCE_CAT_BOAT2:
                return kCatBackgroundBoat2[eAsset];
            case eSEQUENCE_CAT_BOAT3:
                return kCatBackgroundBoat3[eAsset];
            case eSEQUENCE_CAT_HOME:
                return kCatBackgroundHome[eAsset];
            case eSEQUENCE_CAT_BILLS:
                return kCatBackgroundBills[eAsset];
            default:
                return 0;
        }
    }
    return 0;
}

unsigned int SequenceManager::GetRadioBackgroundResourceID(unsigned int iSlide, SequenceManager::eAssetIndex eAsset)
{
    // POTENTIAL RETAIL BUG: should be < eASSET_COUNT
    if (eAsset >= eASSET_CHARACTER && eAsset <= eASSET_COUNT)
    {
        switch (iSlide)
        {
            case eSEQUENCE_RADIO_OPENING:
                return kRadioBackgroundOpening[eAsset];
            case eSEQUENCE_RADIO_INTERIOR:
                return kRadioBackgroundInterior[eAsset];
            case eSEQUENCE_RADIO_BOAT:
                return kRadioBackgroundBoat[eAsset];
            case eSEQUENCE_RADIO_WAVING:
                return kRadioBackgroundWaving[eAsset];
            case eSEQUENCE_RADIO_CREW:
                return kRadioBackgroundCrew[eAsset];
            case eSEQUENCE_RADIO_HOME:
                return kRadioBackgroundHome[eAsset];
            case eSEQUENCE_RADIO_BILLS:
                return kRadioBackgroundBills[eAsset];
            default:
                return 0;
        }
    }
    return 0;
}

void SequenceManager::SwapBackgroundCache()
{ m_iCurrentBackgroundIndex = (m_iCurrentBackgroundIndex + 1) % kNumBackgroundObjects; }

void SequenceManager::CheckStartFade(float fDeltaSeconds)
{
    if (m_fCurrentStageDuration >= GetCurrentSlideDuration() - kFadeInTime - fDeltaSeconds)
    {
        m_Fader.FadeIn(kFadeInTime);
    }
}

bool SequenceManager::IsCatamaranModelLoaded()
{
    if (m_bIsCatamaranLoadNeeded)
    {
        return false;
    }
    if (m_pCatamaranInstance != NULL)
    {
        return true;
    }

    int iCharID = m_catamaranObjectData.charID;
    int iAnimID = m_catamaranObjectData.animID;
    int iModelID = m_catamaranObjectData.modelID;
    if (iCharID == 0 || iAnimID == 0 || iModelID == 0)
    {
        return false;
    }

    m_pCatamaranCharacter = (ERCharacter*)_characterman.GetRef(iCharID);
    if (m_pCatamaranCharacter == NULL)
    {
        return false;
    }

    m_pCatamaranModel = (ERModel*)_modelman.GetRef(iModelID);
    if (m_pCatamaranModel == NULL)
    {
        return false;
    }

    m_pCatamaranAnimation = (ERAnim*)_animman.GetRef(iAnimID);
    if (m_pCatamaranAnimation == NULL)
    {
        return false;
    }

    m_pCatamaranInstance = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(EMidLotInstance::kGenericObject,
                                                                                       &m_catamaranObjectData);
    if (m_pCatamaranInstance == NULL)
    {
        return false;
    }

    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (pLevel == NULL)
    {
        return false;
    }

    m_pCatamaranInstance->SetLevel(pLevel);
    SetCatmaranShaderState();
    m_bCatamaranLoadInProgress = false;
    PositionCatamaranForNewSlide();
    return true;
}

void SequenceManager::LoadCatamaranModel()
{
    if (!m_bIsCatamaranLoadNeeded)
    {
        return;
    }
    if (m_bCatamaranLoadInProgress)
    {
        return;
    }

    unsigned int iCharID = kCharacter_isportalcatamaran;
    unsigned int iModelID = kModel_isportalcatamaran;
    unsigned int iAnimID = kAnimation_o_endgame_pushboat_boatpose;
    ReleaseCatamaranModel();
    m_catamaranObjectData.fScale = EVec3(1.0f);
    m_catamaranObjectData.fRotation = EVec3(0.0f);
    m_catamaranObjectData.fTransform = EVec3(0.0f);
    m_catamaranObjectData.charID = iCharID;
    m_catamaranObjectData.modelID = iModelID;
    m_catamaranObjectData.animID = iAnimID;

    if (m_catamaranObjectData.charID != 0)
    {
        _characterman.AddRefAsync(m_catamaranObjectData.charID);
    }
    _modelman.AddRefAsync(m_catamaranObjectData.modelID);
    if (m_catamaranObjectData.animID != 0)
    {
        _animman.AddRefAsync(m_catamaranObjectData.animID);
    }

    m_bCatamaranLoadInProgress = true;
    m_bIsCatamaranLoadNeeded = false;
}

void SequenceManager::ReleaseCatamaranModel()
{
    SAFE_DEL_REF(m_pCatamaranAnimation);
    SAFE_DEL_REF(m_pCatamaranModel);
    SAFE_DEL_REF(m_pCatamaranCharacter);

    if (m_pCatamaranInstance)
    {
        m_pCatamaranInstance->SafeDelete();
        m_pCatamaranInstance = NULL;
    }

    m_catamaranObjectData.animID = 0;
    m_catamaranObjectData.charID = 0;
    m_catamaranObjectData.modelID = 0;
    m_bCatamaranLoadInProgress = false;
}

void SequenceManager::SetCatmaranShaderState()
{
    if (m_pCatamaranInstance)
    {
        E_ASSERT(m_pCatamaranInstance->GetInstanceData());
    }
}

void SequenceManager::PositionCatamaranForNewSlide()
{
    if (!IsCatamaranModelLoaded())
    {
        return;
    }

    EMat4* mOrient = m_pCatamaranInstance->GetDrawMatrix();
    mOrient->Id();
    if (!mOrient)
    {
        return;
    }

    if (m_eSequenceCatCurrent == eSEQUENCE_CAT_BOAT)
    {
        mOrient->PostRotateZ(PI);
    }

    mOrient->PostTranslate(GetCurrentOffset());
    if (m_eSequenceCatCurrent == eSEQUENCE_CAT_PUSHING)
    {
        mOrient->PostTranslate(kCatamaranLocator);
    }

    m_pCatamaranInstance->SetDrawMatrix(*mOrient);
}

bool SequenceManager::IsCommonModelLoaded(SequenceManager::eCommonModels eType)
{
    if (m_pCommonInstances[eType] != NULL)
    {
        return true;
    }

    int iCharID = m_commonObjectData[eType].charID;
    int iAnimID = m_commonObjectData[eType].animID;
    int iModelID = m_commonObjectData[eType].modelID;
    if (iCharID == 0 || iAnimID == 0 || iModelID == 0)
    {
        return false;
    }

    m_pCommonCharacters[eType] = (ERCharacter*)_characterman.GetRef(iCharID);
    if (m_pCommonCharacters[eType] == NULL)
    {
        return false;
    }

    m_pCommonModels[eType] = (ERModel*)_modelman.GetRef(iModelID);
    if (m_pCommonModels[eType] == NULL)
    {
        return false;
    }

    m_pCommonAnimations[eType] = (ERAnim*)_animman.GetRef(iAnimID);
    if (m_pCommonAnimations[eType] == NULL)
    {
        return false;
    }

    m_pCommonInstances[eType] = MidLotInstanceFactory::GetSingleton()->CreateMidLotInstance(
        EMidLotInstance::kGenericObject, &m_commonObjectData[eType]);
    if (m_pCommonInstances[eType] == NULL)
    {
        return false;
    }

    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (pLevel == NULL)
    {
        return false;
    }

    m_pCommonInstances[eType]->SetLevel(pLevel);
    SetCommonModelShaderState(eType);
    m_bCommonObjectLoadInProgress[eType] = false;
    return true;
}

bool SequenceManager::AreCommonModelsLoaded()
{
    if (m_bCommonObjectLoadNeeded)
    {
        return false;
    }

    bool retval = true;
    for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
    {
        retval &= IsCommonModelLoaded((eCommonModels)i);
    }
    return retval;
}

void SequenceManager::LoadCommonModel(SequenceManager::eCommonModels eType)
{
    if (m_bCommonObjectLoadInProgress[eType])
    {
        return;
    }

    unsigned int iCharID = GetCommonModelResourceID(eType, eASSET_CHARACTER);
    unsigned int iModelID = GetCommonModelResourceID(eType, eASSET_MODEL);
    unsigned int iAnimID = GetCommonModelResourceID(eType, eASSET_ANIMATION);
    if (iCharID != 0 && iModelID != 0 && iAnimID != 0)
    {
        ReleaseCommonModel(eType);
        m_commonObjectData[eType].fScale = EVec3(1.0f);
        m_commonObjectData[eType].fRotation = EVec3(0.0f);
        m_commonObjectData[eType].fTransform = EVec3(0.0f);
        m_commonObjectData[eType].charID = iCharID;
        m_commonObjectData[eType].modelID = iModelID;
        m_commonObjectData[eType].animID = iAnimID;

        if (m_commonObjectData[eType].charID != 0)
        {
            _characterman.AddRefAsync(m_commonObjectData[eType].charID);
        }
        _modelman.AddRefAsync(m_commonObjectData[eType].modelID);
        if (m_commonObjectData[eType].animID != 0)
        {
            _animman.AddRefAsync(m_commonObjectData[eType].animID);
        }

        m_bCommonObjectLoadInProgress[eType] = true;
    }
}

void SequenceManager::LoadAllCommonModels()
{
    if (m_bCommonObjectLoadNeeded)
    {
        for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
        {
            LoadCommonModel((eCommonModels)i);
        }
        m_bCommonObjectLoadNeeded = false;
    }
}

void SequenceManager::ReleaseCommonModel(SequenceManager::eCommonModels eType)
{
    SAFE_DEL_REF(m_pCommonAnimations[eType]);
    SAFE_DEL_REF(m_pCommonModels[eType]);
    SAFE_DEL_REF(m_pCommonCharacters[eType]);

    if (m_pCommonInstances[eType])
    {
        m_pCommonInstances[eType]->SafeDelete();
        m_pCommonInstances[eType] = NULL;
    }

    m_commonObjectData[eType].animID = 0;
    m_commonObjectData[eType].charID = 0;
    m_commonObjectData[eType].modelID = 0;
    m_bCommonObjectLoadInProgress[eType] = false;
}

void SequenceManager::ReleaseAllCommonModels()
{
    for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
    {
        ReleaseCommonModel((eCommonModels)i);
    }
    m_bCommonObjectLoadNeeded = true;
}

void SequenceManager::SetCommonModelShaderState(SequenceManager::eCommonModels eType)
{
    if (m_pCommonInstances[eType])
    {
        E_ASSERT(m_pCommonInstances[eType]->GetInstanceData());
    }
}

void SequenceManager::PositionCommonModelsForNewSlide()
{
    for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
    {
        if (!IsCommonModelLoaded((eCommonModels)i) || i == eCOMMON_BILLPROP)
        {
            continue;
        }

        EMat4* mOrient = m_pCommonInstances[i]->GetDrawMatrix();
        mOrient->Id();
        if (mOrient)
        {
            mOrient->PostTranslate(GetCurrentOffset());
            m_pCommonInstances[i]->SetDrawMatrix(*mOrient);
        }
    }
}

void SequenceManager::UpdateCommonModels()
{
    if ((m_eCurrentSequence == eSEQUENCE_CATAMARAN && m_eSequenceCatCurrent == eSEQUENCE_CAT_BILLS) ||
        (m_eCurrentSequence == eSEQUENCE_RADIORESCUE && m_eSequenceRadioCurrent == eSEQUENCE_RADIO_BILLS))
    {
        for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
        {
            if (IsCommonModelLoaded((eCommonModels)i))
            {
                m_pCommonInstances[i]->Update();
            }
        }

        if (m_pCommonInstances[eCOMMON_BILLPROP])
        {
            EMat4 mOrient;
            m_CachedSimRenderer.GetSimBoneOrientation(0, kStaticSimRightPropBone, mOrient);
            m_pCommonInstances[eCOMMON_BILLPROP]->SetDrawMatrix(mOrient);
        }
    }
}

void SequenceManager::RenderCommonModels(ERC* prc)
{
    for (unsigned int i = 0; i < eCOMMON_COUNT; i++)
    {
        if (IsCommonModelLoaded((eCommonModels)i))
        {
            m_pCommonInstances[i]->DoAnimation();
            m_pCommonInstances[i]->Draw(prc);
        }
    }
}

unsigned int SequenceManager::GetCommonModelResourceID(SequenceManager::eCommonModels eType,
                                                       SequenceManager::eAssetIndex eAsset)
{
    // POTENTIAL RETAIL BUG: should be < eASSET_COUNT
    if (eAsset >= eASSET_CHARACTER && eAsset <= eASSET_COUNT)
    {
        switch (eType)
        {
            case eCOMMON_TABLE:
                return kCommonModelTable[eAsset];
            case eCOMMON_CHAIR:
                return kCommonModelChair[eAsset];
            case eCOMMON_BILLPROP:
                return kCommonModelBillprop[eAsset];
            case eCOMMON_BILLS1:
                return kCommonModelBills1[eAsset];
            case eCOMMON_BILLS2:
                return kCommonModelBills2[eAsset];
            case eCOMMON_BILLS3:
                return kCommonModelBills3[eAsset];
            case eCOMMON_BILLS4:
                return kCommonModelBills4[eAsset];
            default:
                return 0;
        }
    }
    return 0;
}

void SequenceManager::SetupInitialSequenceStage()
{
    GameTime nGameTime(GetSimulator()->GetCurrentGameTime());
    short nCurrentYear, nCurrentMonth, nCurrentDay, nCurrentHour, nCurrentMinute, nCurrentSecond;
    nGameTime.GetTimeParts(nCurrentYear, nCurrentMonth, nCurrentDay, nCurrentHour, nCurrentMinute, nCurrentSecond);
    nGameTime.SetTime(nCurrentYear, nCurrentMonth, nCurrentDay, 12, 0, 0);
    GetSimulator()->SetGameTime(nGameTime);

    GetWeatherManager()->SetSunMoonAdditionalOffset(GetCurrentOffset());
    GetWeatherManager()->SetWeatherState("clear", 0, true);
}
