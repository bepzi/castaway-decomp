#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/ui/targets/caftarget.h"
#include "target/game/assets/skeleton_enums.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/cas/caseventchangefocus.h"
#include "target/game/cas/caseventresetcharacterdraw.h"
#include "target/game/ui/targets/cas_personal_target.h"
#include "target/game/ui/targets/cas_archetype_target.h"
#include "target/game/ui/targets/cas_grid_target.h"
#include "target/game/cas/caseventsetmorphregion.h"
#include "target/game/cas/caseventresetcharacter.h"
#include "target/game/cas/caseventstorecharacter.h"
#include "common/base/core/bitflags.h"
#include <EASTL/vector.h>
#include "target/game/ui/core/uibase.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/simulator/utility/stringbuffer2.h"
#include <EASTL/stack.h>
#include "target/game/simulator/core/neighbor.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/cas/caseventchangefocus.h"
#include "target/game/cas/casmediator.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "common/base/core/e_vec3.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simcache.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/plumbbobmodel.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/core/e_engine.h"
#include "target/game/hoodmanager.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/scenes/casscenedefault.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/cas/cassimstate.h"
#include "target/game/plumbbob.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/cas/caseventinitcharacter.h"
#include "target/game/cas/cassimdescription.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/e_mat4.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/statemachine/trcstate.h"
#include "common/engine/resource/e_rdataset.h"
#include "common/engine/manager/e_datasetman.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/cas/caseventresetcharacterdraw.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/clothingitem.h"
#include "target/game/cas/simbodypart.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/inventoryitem.h"
#include "common/base/stdio/ea_printf.h"
#include <stdlib.h>
#include "target/game/assets/models.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/graphics/e_graphics.h"


namespace CAFTargetPlumbBob
{
    static EVec3 kCARPlumbBobLightDir(0.5773f, 0.5773f, -0.5773f);
}

CAFTarget::CAFTarget(bool bSkipUI)
    : m_pCharState(NULL)
    , m_pSimRenderer(NULL)
    , m_currentCharSlot(0)
    , m_prevUIFocus(0)
    , m_curPartUIFocus(0)
    , m_lastUnloadedScreen(UIScreenID_None)
    , m_shutdownStage(0)
    , m_nFlags(0)
    , m_CAFMode(CAF_MAIN_MODE)
    , m_DialogNavOption(CAF_NAV_NONE)
    , m_pCharacterTarget(NULL)
    , m_pK2YTarget(NULL)
    , m_pScene(NULL)
    , m_filterId(0)
    , m_pSelector(NULL)
    , m_CAFUIState(CAF_INVALID_MSG)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(4, "cafSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CAFTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CAFTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &CAFTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &CAFTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &CAFTarget::Draw);
    m_className = "CAFTarget";
    UIObjectBaseInit();
    m_pCharState = new CasSimState*[NghResFile::GetNumSimsPerFamily()];
    memset(m_pCharState, 0, sizeof(*m_pCharState));
    m_pSimRenderer = new CasSimRenderer*[NghResFile::GetNumSimsPerFamily()];
    memset(m_pSimRenderer, 0, sizeof(*m_pSimRenderer));
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand("CAF_exists");
    InstallGetVariableCommand("CAF_FamState");
    InstallGetVariableCommand("CAF_ToHighlight");
    InstallGetVariableCommand("CAF_AllowInput");
    InstallSetVariableCommand("CAF_SQUARE_BUTTON");
    InstallSetVariableCommand("CAF_Cancel");
    InstallSetVariableCommand("CAF_Highlight");
    InstallSetVariableCommand("CAF_Accept");
    InstallSetVariableCommand("CAF_HideCallout");
    InstallSetVariableCommand("CAF_RefreshCallout");
    InstallSetVariableCommand("CAF_ShowCallout");
    InstallSetVariableCommand("CAF_rgKey");
    InstallSetVariableCommand("CAF_rgOffSetX");
    InstallSetVariableCommand("CAF_rgOffSetY");
    InstallSetVariableCommand("CAF_rgSizeX");
    InstallSetVariableCommand("CAF_rgSizeY");
    InstallSetVariableCommand("CAF_Rollover");
    InstallSetVariableCommand("KPK_CAF_done");
    InstallSetVariableCommand("CAF_SelectorModeLoaded");
    InstallGetLocalizableCommand("CAF_Selection");
    InstallAudio("CAF_SndCancel", kSample_ui_cancel);
    InstallAudio("CAF_SndTabChanged", kSample_ui_cas_open);
    InstallAudio("CAF_SndBrowse", kSample_ui_cas_browse);
    InstallAudio("CAF_SndError", kSample_ui_out_of_bounds);
    InstallAudio("CAF_SndHit", kSample_ui_cas_select);
    m_currentScreenState.screenName = CAF_MAIN_MENU;
    m_currentScreenState.numButtons = 4;
    m_currentScreenState.highlightedButton = 0;
    m_currentScreenState.parentButtonPressed = CAF_BUTTON_NONE;
    m_pSelector = new PlumbBobModel();
    if (m_pSelector)
    {
        m_pSelector->SetModel(kModel_diamond);
        m_pSelector->m_bBob = true;
        m_pSelector->m_bRotate = true;
        m_pSelector->m_position = EVec3(0.0f);
        m_pSelector->m_baseHeightOffset = PlumbBob::s_plumbBobParms.m_height;

        memset(&m_plumbBobLight, 0, sizeof(m_plumbBobLight));
    }
    Init(bSkipUI);
    unsigned int nClockCycleCount = GetClockCycleCount();
    srand(nClockCycleCount);
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", NULL));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", NULL));
    UIDB::UIDBSetString("FamilyName", _globals.GetNewUIString("default_player1_last_name", NULL));
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CAFTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
}

CAFTarget::~CAFTarget()
{
    GetSoundPlayer()->SetGameMode(snd::kFrontEnd);
    ShutdownMediator();
    if (m_nFlags[kFlagFamilySaved])
    {
        GetNeighborhood()->GetSimCache().ClearSimCache();
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pSimRenderer[i])
            {
                SimModelTSC6* pSimModel = m_pSimRenderer[i]->GetSimModel();
                int iGuid = _gd.m_pFamilyConstructData->m_simCustomData[i].GetGUID();
                pSimModel->SetSimDescription(
                    GetNeighborhood()->FindNeighborByGUID(iGuid)->GetSelector()->GetSimDescription());
                GetNeighborhood()->GetSimCache().TransferModelToCache(iGuid, pSimModel);
                m_pSimRenderer[i]->CharacterModelCached();
            }
        }
    }
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        SAFE_DELETE(m_pCharState[i]);
        SAFE_DELETE(m_pSimRenderer[i]);
        SetHasCharacterInSlot(i, false);
    }
    delete[] m_pSimRenderer;
    delete[] m_pCharState;
    SAFE_DELETE(m_pSelector);
    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeCreateAFamily);
    UIObjectBaseClean();
    GetSoundPlayer()->PauseMusic();
    UnLoadCAFUIScreen();
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "CAFTarget::~CAFTarget");
    }
    CASTargetTSC6::UnloadGridIconShaders();
    CASTargetTSC6::UnloadIdleAnimations();
}

void CAFTarget::Init(bool)
{
    CASTargetTSC6::PreloadGridIconShaders();
    CASTargetTSC6::PreloadIdleAnimations();
    GetSoundPlayer()->SetGameMode(snd::kCAS);
    StartupMediator();
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        m_pCharState[i] = NULL;
        m_pSimRenderer[i] = NULL;
        SetHasCharacterInSlot(i, false);
    }
    for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
    {
        SetHasCharacterInSlot(i, false);
        if (_gd.m_pFamilyConstructData->m_simCustomData[i].IsSimInSlot())
        {
            AddFamilyMember(i);
        }
    }
    if (_gd.m_pFamilyConstructData->m_pFamilyName && _gd.m_pFamilyConstructData->m_pFamilyName->length() > 0)
    {
        m_strFamilyName = *_gd.m_pFamilyConstructData->m_pFamilyName;
    }
    m_mediator.PostEvent(CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 0, m_prevUIFocus, m_curPartUIFocus));
    SetHandleInput(true);
}

void CAFTarget::StartupMediator()
{
    if (!m_nFlags[kFlagMediatorStarted])
    {
        m_pScene = new CasSceneDefault();
        m_pScene->AddRef();
        m_pScene->Init();
        if (m_pScene)
        {
            m_mediator.SetScene(m_pScene);
            m_mediator.AddListener(m_pScene);
        }
        m_mediator.SetCAFTarget(this);
        m_mediator.AddListener(this);
        _globals.m_casIntroCamType = m_mediator.GetCasMode();
        m_filterId = UIObjectBase::pushAptButtonFilterALL(m_className);
        m_mediator.SetControllerFilterId(m_filterId, 0);
        m_nFlags.setFlag(kFlagMediatorStarted);
    }
}

void CAFTarget::AddFamilyMember(int nCharNum)
{
    if (m_nFlags[kFlagMediatorStarted])
    {
        CasSimDescription& simDesc = _gd.m_pFamilyConstructData->m_simCustomData[nCharNum].GetCustomSimDescription();
        if (!m_pCharState[nCharNum] && !m_pSimRenderer[nCharNum])
        {
            SaveNewCharacter(simDesc, nCharNum, false);
        }
    }
}

void CAFTarget::ShutdownMediator()
{
    if (m_nFlags[kFlagMediatorStarted])
    {
        SetHandleInput(false);
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pSimRenderer[i])
            {
                m_mediator.RemoveListener(m_pSimRenderer[i]);
            }
            if (m_pCharState[i])
            {
                m_mediator.RemoveListener(m_pCharState[i]);
            }
        }
        m_nFlags.clearFlag(kFlagCharacterListening);
        m_nFlags.clearFlag(kFlagMediatorStarted);
    }
}

bool CAFTarget::IsShutdown()
{
    bool rc = false;
    if (LoadingScreenStateMachine::IsFadedIn())
    {
        if (m_shutdownStage == 0)
        {
            if (m_pCharacterTarget)
            {
                if (!m_pCharacterTarget->IsShutdown())
                {
                    return false;
                }
                SAFE_DELETE(m_pCharacterTarget);
            }
            m_shutdownStage++;
            if (m_pScene)
            {
                m_mediator.RemoveListener(m_pScene);
                m_mediator.SetScene(NULL);
            }
            if (m_pScene)
            {
                m_pScene->Release();
                m_pScene = NULL;
            }
            m_mediator.RemoveListener(this);
            m_mediator.SetCAFTarget(NULL);
            UnLoadCAFUIScreen();
        }
        else
        {
            UIScreenManager* pUISM = _globals.m_pUIScreenManager;
            if (!m_lastUnloadedScreen || !pUISM->IsScreenManaged(m_lastUnloadedScreen))
            {
                m_lastUnloadedScreen = UIScreenID_None;
                rc = true;
            }
        }
    }
    return rc;
}

void CAFTarget::Shutdown()
{
    if (m_nFlags[kFlagUILoaded])
    {
        if (!m_nFlags[kFlagShuttingDown])
        {
            if (m_pCharacterTarget)
            {
                m_pCharacterTarget->Shutdown();
            }
            m_nFlags.setFlag(kFlagShuttingDown, true);
            m_shutdownStage = 0;
            if (m_filterId)
            {
                UIObjectBase::popAptButtonFilter(m_filterId);
                m_filterId = 0;
            }
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_from_cas);
        }
    }
}

void CAFTarget::PlayClosingSequence()
{
    if (m_pScene)
    {
        m_pScene->PlayClosingSequence();
    }
}

bool CAFTarget::IsClosingSequenceComplete()
{
    if (m_pScene)
    {
        return m_pScene->IsClosingSequenceComplete();
    }
    return true;
}

void CAFTarget::PauseClosingSequence()
{
    if (m_pScene)
    {
        m_pScene->PauseSequence();
    }
}

void CAFTarget::UnpauseClosingSequence()
{
    if (m_pScene)
    {
        m_pScene->UnpauseSequence();
    }
}

void CAFTarget::UpdateSimAnimationTracksForNewSlide(CasSceneDefault::eSlideShowSequence slide)
{
    if (m_pScene)
    {
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pSimRenderer[i])
            {
                unsigned int index = m_pScene->MapSimIndexToCrewPosition(i);
                EACTrack* pTrack = m_pSimRenderer[i]->GetAnimController().SetTrackAnim(
                    E_AC_IDLE_TRACK, CasSceneDefault::kSnapshotSimAnimations[slide][index], 0, 0.0f, NULL);
                if (pTrack)
                {
                    pTrack->animDef.endAction = 1;
                }
                m_pSimRenderer[i]->GetAnimController().Update(NULL, NULL, EVec3(1.0f));
            }
        }
    }
}

void CAFTarget::UpdateSimAnimations()
{
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (m_pSimRenderer[i])
        {
            m_pSimRenderer[i]->Update(_dt);
        }
    }
}

void CAFTarget::FreezeSimAnimations()
{
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (m_pSimRenderer[i])
        {
            m_pSimRenderer[i]->FreezeSimAnimations();
        }
    }
}

void CAFTarget::SetupSimsForCAF()
{
    if (m_pScene)
    {
        if (!m_pScene->IsClosingSequenceStarted())
        {
            for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
            {
                if (m_pSimRenderer[i])
                {
                    unsigned int index = m_pScene->MapSimIndexToCrewPosition(i);
                    EACTrack* pTrack = m_pSimRenderer[i]->GetAnimController().SetTrackAnim(
                        E_AC_IDLE_TRACK,
                        CasSceneDefault::kSnapshotSimAnimations[CasSceneDefault::CAS_SCENE_SLIDE_OPENING][index], -1,
                        -1.0f, NULL);
                    if (pTrack)
                    {
                        pTrack->animDef.endAction = 0;
                    }
                    m_pSimRenderer[i]->SetProp(m_pScene->GetPropForSim(i), m_pScene->GetPropBoneForSim(i));
                }
            }
        }
    }
}

void CAFTarget::SetVariable(const char* szVar, const char* szValue)
{
    if (strcmp("CAF_RefreshCallout", szVar) == 0)
    {
        if (m_CAFMode != CAF_CAS_MODE)
        {
            SetCAFMode(CAF_MAIN_MODE);
            SetupSimsForCAF();
        }
        if (m_CAFMode == CAF_MAIN_MODE)
        {
            m_nFlags.setFlag(kFlagFlashUIScreenShown, true);
        }
    }
    else if (strcmp("CAF_SelectorModeLoaded", szVar) == 0)
    {
        SetHandleInput(true);
    }
    else if (m_CAFMode == CAF_MAIN_MODE)
    {
        if (strcmp("CAF_Cancel", szVar) == 0)
        {
            SpawnYesNoDialog(CAF_NAV_EXIT, _globals.GetNewUIString("car_exit_prompt", NULL), (const unsigned short*)L"",
                             1);
        }
        else if (strcmp("CAF_Highlight", szVar) == 0)
        {
            if (strcmp("Add", szValue) == 0)
            {
                m_CAFUIState = CAF_ADD_FAMILY_MEMBER;
            }
            else if (strcmp("Edit", szValue) == 0)
            {
                m_CAFUIState = CAF_EDIT_FAMILY_MEMBER;
            }
            else if (strcmp("Delete", szValue) == 0)
            {
                m_CAFUIState = CAF_REMOVE_FAMILY_MEMBER;
            }
            else if (strcmp("Sim", szValue) == 0)
            {
                m_CAFUIState = CAF_ADD_SIM;
            }
            else if (strcmp("Done", szValue) == 0)
            {
                m_CAFUIState = CAF_DONE;
                DeleteAllClothingItemsInInventoryForAllSims();
            }
            else if (strcmp("Cancel", szValue) == 0)
            {
                m_CAFUIState = CAF_CANCEL;
            }
            else
            {
                m_CAFUIState = CAF_INVALID_MSG;
            }
        }
        else if (strcmp("CAF_Accept", szVar) == 0)
        {
            onButtonSelect();
        }
        else if (strcmp("CAF_HideCallout", szVar) == 0)
        {
            if (m_CAFUIState != CAF_KEYBOARD)
            {
                SetCAFMode(CAF_SELECTOR_MODE);
            }
        }
        else if (strcmp("CAF_RefreshCallout", szVar) == 0) {}
        else if (strcmp("CAF_ShowCallout", szVar) == 0) {}
#if defined(EA_PLATFORM_REVOLUTION)
        else if (strcmp("CAF_rgKey", szVar) == 0)
        {
            m_WiiMoteToGridInteractor.AddKey(szValue);
        }
        else if (strcmp("CAF_rgOffSetX", szVar) == 0)
        {
            m_WiiMoteToGridInteractor.SetXOffset(AtoI(szValue));
        }
        else if (strcmp("CAF_rgOffSetY", szVar) == 0)
        {
            m_WiiMoteToGridInteractor.SetYOffset(AtoI(szValue));
        }
        else if (strcmp("CAF_rgSizeX", szVar) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeX(AtoI(szValue));
        }
        else if (strcmp("CAF_rgSizeY", szVar) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeY(AtoI(szValue));
        }
#endif
        else if (strcmp("CAF_Rollover", szVar) == 0)
        {
            if (_globals.m_pOptionsRecon->m_bRumble)
            {
                _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
            }
        }
    }
}

void CAFTarget::SaveNewCharacter(CasSimDescription& simDesc, int charSlot, bool newSimInSlot)
{
    m_pCharState[charSlot] = new CasSimState(simDesc, charSlot);
    m_pCharState[charSlot]->SetMediator(&m_mediator);
    m_mediator.SetSimState(m_pCharState[charSlot]);
    m_mediator.AddListener(m_pCharState[charSlot]);
    m_pSimRenderer[charSlot] = new CasSimRenderer(charSlot, true);
    m_pSimRenderer[charSlot]->SetPositionNum(PickFreeSimPositionNum(m_pSimRenderer[charSlot]));
    m_pSimRenderer[charSlot]->SetMediator(&m_mediator);
    m_mediator.SetSimRenderer(m_pSimRenderer[charSlot]);
    m_mediator.AddListener(m_pSimRenderer[charSlot]);
    SetHasCharacterInSlot(charSlot, true);
    _gd.m_pFamilyConstructData->m_simCustomData[charSlot].SetNewSimInSlot(newSimInSlot);
    m_mediator.PostEvent(CasEventInitCharacter(*m_pCharState[charSlot]->GetSimDescription(), true, charSlot, false));
}

char* CAFTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (strcmp("CAF_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
        m_nFlags.setFlag(kFlagUILoaded, true);
        m_nFlags.setFlag(kFlagFlashUIScreenShown, true);
    }
    else if (strcmp("CAF_AllowInput", szVar) == 0)
    {
        strcpy(retStr, (m_nFlags[kFlagUILoaded] && m_nFlags[kFlagHandleInput]) ? "1" : "0");
    }
    else if (strcmp("CAF_FamState", szVar) == 0)
    {
        if (FamilyHasOneSim() && !FamilyMembersMax())
        {
            strcpy(retStr, "hasSim");
        }
        else if (FamilyMembersMax())
        {
            strcpy(retStr, "max");
        }
    }
    else if (strcmp("CAF_ToHighlight", szVar) == 0)
    {
        switch (m_CAFUIState)
        {
            case CAF_ADD_FAMILY_MEMBER:
                strcpy(retStr, "Add");
                break;
            case CAF_EDIT_FAMILY_MEMBER:
                strcpy(retStr, "Edit");
                break;
            case CAF_REMOVE_FAMILY_MEMBER:
                strcpy(retStr, "Delete");
                break;
            case CAF_ADD_SIM:
                strcpy(retStr, "Sim");
                break;
            case CAF_CANCEL:
                strcpy(retStr, "Cancel");
                break;
            case CAF_DONE:
            case CAF_CHOOSE_INITIAL_SIM:
                strcpy(retStr, "Done");
                break;
            default:
                break;
        }
    }
    strlen(retStr);
    return retStr;
}

unsigned short* CAFTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    unsigned short* outString;
    wideStr[0] = 0;
    if (strcmp("CAF_Selection", szVar) == 0)
    {
        switch (m_CAFUIState)
        {
            case CAF_ADD_FAMILY_MEMBER:
            case CAF_ADD_SIM:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_family_add_sim", NULL));
                break;
            case CAF_EDIT_FAMILY_MEMBER:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_family_edit", NULL));
                break;
            case CAF_REMOVE_FAMILY_MEMBER:
                ewcscpy(wideStr, _globals.GetNewUIString("cas_family_delete", NULL));
                break;
            case CAF_CANCEL:
                ewcscpy(wideStr, _globals.GetNewUIString("cancel", NULL));
                break;
            case CAF_DONE:
            case CAF_CHOOSE_INITIAL_SIM:
                ewcscpy(wideStr, _globals.GetNewUIString("done", NULL));
                break;
            default:
                break;
        }
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void CAFTarget::ResetToCAFMainMode() { SetCAFMode(CAF_MAIN_MODE); }

void CAFTarget::LoadInitialScreen() { LoadCAFUIScreen(); }

void CAFTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (m_CAFMode == CAF_SELECTOR_MODE)
    {
        CURTarget::Instance()->SetCursorAlpha(0);
    }
    else
    {
        CURTarget::Instance()->SetCursorAlpha_Max();
    }
#endif
    switch (m_CAFMode)
    {
        case CAF_MAIN_MODE:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
#if defined(EA_PLATFORM_REVOLUTION)
            if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
            {
                EVec2 dummy(0.0f);
                m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
                m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
            }
#endif
            UpdateRenderer();
            break;
        case CAF_SELECTOR_MODE:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            UpdateSelectorMode();
            UpdateRenderer();
            m_pSelector->Update();
            break;
        case CAF_CAS_MODE:
            HandleCAS();
            m_pSelector->Update();
            break;
        case CAF_DIALOG_MODE:
        case CAF_OFF_MODE:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            break;
    }
}

void CAFTarget::UpdateRenderer()
{
    if (m_pScene)
    {
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pSimRenderer[i])
            {
                m_pSimRenderer[i]->Update(_dt);
            }
        }
    }
}

void CAFTarget::UpdateSelectorMode()
{
    if (m_nFlags[kFlagHandleInput])
    {
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        if (pCtrl)
        {
            int lastMember = LastFilledFamilyMemberSlot();
            int origCharSlot = m_currentCharSlot;
            if (pCtrl->GetBtnPressed(E_BTN_DPAD_RIGHT, 0) || pCtrl->GetBtnPressed(E_BTN_LSTICK_RIGHT, 0))
            {
                do
                {
                    m_currentCharSlot++;
                    if (m_currentCharSlot > lastMember)
                    {
                        m_currentCharSlot = 0;
                    }
                } while (m_currentCharSlot != origCharSlot && !HasCharacterInSlot(m_currentCharSlot));
            }
            else if (pCtrl->GetBtnPressed(E_BTN_DPAD_LEFT, 0) || pCtrl->GetBtnPressed(E_BTN_LSTICK_LEFT, 0))
            {
                do
                {
                    m_currentCharSlot--;
                    if (m_currentCharSlot < 0)
                    {
                        m_currentCharSlot = lastMember;
                    }
                } while (m_currentCharSlot != origCharSlot && !HasCharacterInSlot(m_currentCharSlot));
            }
            else if (pCtrl->GetBtnPressed(E_BTN_Y, 0))
            {
                if (m_CAFUIState == CAF_CHOOSE_INITIAL_SIM)
                {
                    m_CAFUIState = CAF_DONE;
                }
                ExitSimSelectorMode();
            }
            else if (pCtrl->GetBtnPressed(E_BTN_X, 0))
            {
                switch (m_CAFUIState)
                {
                    case CAF_EDIT_FAMILY_MEMBER:
                        if (m_pCharState[m_currentCharSlot])
                        {
                            Character::eSpecies species =
                                m_pCharState[m_currentCharSlot]->GetSimDescription()->GetSpecies();
                            SetTargetState(species, ENTER_TARGET_EDIT_CHARACTER, CAF_START_TRANSITION,
                                           m_currentCharSlot);
                            m_mediator.SetSimState(m_pCharState[m_currentCharSlot]);
                            m_mediator.SetSimRenderer(m_pSimRenderer[m_currentCharSlot]);
                            SetCAFMode(CAF_CAS_MODE);
                        }
                        break;
                    case CAF_REMOVE_FAMILY_MEMBER:
                        SpawnYesNoDialog(CAF_NAV_DELETE_CHARACTER,
                                         _globals.GetNewUIString("car_delete_sim_prompt", NULL),
                                         (const unsigned short*)L"", 1);
                        break;
                    case CAF_CHOOSE_INITIAL_SIM:
                        SpawnYesNoDialog(CAF_NAV_CHOOSE_INITIAL_SIM,
                                         _globals.GetNewUIString("car_choose_initial_sim_prompt", NULL),
                                         (const unsigned short*)L"", 1);
                        break;
                    default:
                        break;
                }
            }
        }
    }
}

void CAFTarget::Draw(ERC* prc)
{
    switch (m_CAFMode)
    {
        case CAF_MAIN_MODE:
        case CAF_DIALOG_MODE:
        case CAF_OFF_MODE:
            DrawRenderer(prc);
            break;
        case CAF_SELECTOR_MODE:
            DrawRenderer(prc);
            DrawPlumbBob(prc);
            break;
        case CAF_CAS_MODE:
            DrawTarget(prc);
            break;
    }
}

void CAFTarget::DrawRenderer(ERC* prc)
{
    if (m_pScene)
    {
        m_pScene->Draw(prc);
        for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (m_pSimRenderer[i])
            {
                EMat4 orient;
                unsigned int nIndex = m_pScene->MapSimIndexToCrewPosition(m_pSimRenderer[i]->GetPositionNum());
                m_pScene->GetSimOrient(nIndex, orient);
                m_pSimRenderer[i]->SetBaseOrient(orient);
                m_pSimRenderer[i]->Draw(prc);
                if (!m_pSimRenderer[i]->AllMorphDataDeallocated())
                {
                    DeallocateMorphResources(i);
                }
            }
        }
        _globals.m_pWhiteShader->Select(prc, 0);
        if (m_pScene && m_pScene->IsClosingSequenceStarted())
        {
            prc->Rect(EVec2(0, 0), EVec2(1, 1), EVec2(0, 1), EVec2(1, 0),
                      EVec4(0.0f, 0.0f, 0.0f, m_pScene->GetSceneFade()), 0.0f);
        }
    }
}

void CAFTarget::DrawTarget(ERC* prc)
{
    switch (m_TargetState.transState)
    {
        case CAF_START_TRANSITION:
        case CAF_TRANSITION_TO:
        case CAF_TARGET_SHUTDOWN:
        case CAF_FINISHED_TARGET:
        case CAF_TRANSITION_OUT:
        case CAF_TARGET_WAIT_FOR_SIM_CREATION:
        case CAF_TARGET_CLEANUP:
            if (m_pScene)
            {
                m_pScene->Draw(prc);
                for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
                {
                    if (m_pSimRenderer[i])
                    {
                        if (m_TargetState.targetMode == ENTER_TARGET_EDIT_CHARACTER)
                        {
                            if (m_TargetState.charSlot != i)
                            {
                                m_pSimRenderer[i]->Draw(prc);
                            }
                        }
                        else
                        {
                            m_pSimRenderer[i]->Draw(prc);
                        }
                    }
                }
                DrawPlumbBob(prc);
            }
            break;
        case CAF_IN_TARGET_STATE:
            if (m_pCharacterTarget)
            {
                if (m_pCharacterTarget->isTargetReady())
                {
                    m_pCharacterTarget->Draw(prc);
                }
            }
            break;
        default:
            break;
    }
}

void CAFTarget::DrawPlumbBob(ERC* prc)
{
    if (m_pSelector)
    {
        if (m_plumbBobLight.numDir == 0)
        {
            m_plumbBobLight.numPoint = 0;
            m_plumbBobLight.numDir = 1;
            m_plumbBobLight.dir[0].vColor = PlumbBob::s_plumbBobParms.m_playerColor;
            m_plumbBobLight.dir[0].vDir = CAFTargetPlumbBob::kCARPlumbBobLightDir;
            m_plumbBobLight.amb.vColor = m_plumbBobLight.dir[0].vColor * PlumbBob::s_plumbBobParms.m_ambScale;
        }
        CasSimRenderer* pSimRenderer = m_pSimRenderer[m_currentCharSlot];
        if (pSimRenderer)
        {
            EVec3 vHead(0.0f);
            unsigned int nBoneNumber = 0;
            if (pSimRenderer && pSimRenderer->GetSimModel() && pSimRenderer->GetSimModel()->GetSimDescription())
            {
                switch (pSimRenderer->GetSimModel()->GetSimDescription()->GetSpecies())
                {
                    case Character::kSimMale:
                    case Character::kSimFemale:
                        nBoneNumber = kAdultNode_Bip01_Head;
                        break;
                }
            }
            pSimRenderer->GetBonePos(nBoneNumber, vHead);
            m_pSelector->m_position = vHead;
            prc->Lights(&m_plumbBobLight);
            m_pSelector->Draw(prc);
        }
    }
}

void CAFTarget::onButtonSelect()
{
    if (m_nFlags[kFlagHandleInput])
    {
        switch (m_CAFUIState)
        {
            case CAF_INVALID_MSG:
            case CAF_ADD_FAMILY_MEMBER:
            case CAF_KEYBOARD:
            case CAF_CHOOSE_INITIAL_SIM:
                break;
            case CAF_EDIT_FAMILY_MEMBER:
            case CAF_REMOVE_FAMILY_MEMBER:
                if (CountFamilyMembers() > 0)
                {
                    SetHandleInput(false);
                    EnterSimSelectorMode();
                }
                break;
            case CAF_ADD_SIM:
                AptViewer_CallFunction("showAnimatedLoadingClock", NULL, NULL, 0, NULL);
                SetTargetState(Character::kSimFemale, ENTER_TARGET_NEW_CHARACTER, CAF_START_TRANSITION, 0);
                SetCAFMode(CAF_CAS_MODE);
                break;
            case CAF_CANCEL:
            case CAF_DONE:
                if (FamilyHasOneSim())
                {
                    if (CountFamilyMembers() > 1)
                    {
                        m_CAFUIState = CAF_CHOOSE_INITIAL_SIM;
                        SetHandleInput(false);
                        EnterSimSelectorMode();
                    }
                    else
                    {
                        GotoGame();
                    }
                }
                else
                {
                    SpawnOKDialog(_globals.GetNewUIString("cap_msg_minimum_sims", NULL), (const unsigned short*)L"");
                }
                break;
            default:
                break;
        }
    }
}

bool CAFTarget::IsFreeFamilySlot()
{
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (!HasCharacterInSlot(i))
        {
            return true;
        }
    }
    return false;
}

int CAFTarget::GetFirstFreeFamilySlot()
{
    int returnVal = 0;
    bool bDone = false;
    int i = 0;
    while (i < (int)NghResFile::GetNumSimsPerFamily() && !bDone)
    {
        if (!HasCharacterInSlot(i))
        {
            returnVal = i;
            bDone = true;
        }
        i++;
    }
    return returnVal;
}

int CAFTarget::CountFamilyMembers()
{
    int cnt = 0;
    for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (HasCharacterInSlot(i))
        {
            cnt++;
        }
    }
    return cnt;
}

bool CAFTarget::FamilyMembersMax()
{
    int count = CountFamilyMembers();
    return count == NghResFile::GetNumSimsPerFamily();
}

int CAFTarget::LastFilledFamilyMemberSlot()
{
    for (int i = NghResFile::GetNumSimsPerFamily() - 1; i >= 0; i--)
    {
        if (HasCharacterInSlot(i))
        {
            return i;
        }
    }
    return 0;
}

void CAFTarget::HandleCAS()
{
    switch (m_TargetState.transState)
    {
        case CAF_START_TRANSITION:
            SetHandleInput(false);
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            TRCStateMachine::Monitor(false, 0);
            if (m_TargetState.targetMode == ENTER_TARGET_NEW_CHARACTER)
            {
                ERDataset* pRes = _datasetman.AddRef("af_ranger", NULL, 0);
                if (pRes)
                {
                    _datasetman.DelRef(pRes, EResourceManager::DISABLE_CACHING);
                }
                m_mediator.PostEvent(
                    CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 1, m_prevUIFocus, m_curPartUIFocus));
            }
            else if (m_TargetState.targetMode == ENTER_TARGET_EDIT_CHARACTER)
            {
                m_mediator.PostEvent(
                    CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 2, m_prevUIFocus, m_curPartUIFocus));
            }
            HideFlashUIScreen();
            m_TargetState.transState = CAF_TRANSITION_TO;
            break;
        case CAF_TRANSITION_TO:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            if (!m_pScene->IsCameraMoving())
            {
                m_TargetState.transState = CAF_IN_TARGET_STATE;
                if (m_TargetState.targetMode == ENTER_TARGET_NEW_CHARACTER)
                {
                    m_CAFUIState = CAF_ADD_FAMILY_MEMBER;
                    EnterCAS();
                }
                else if (m_TargetState.targetMode == ENTER_TARGET_EDIT_CHARACTER)
                {
                    m_CAFUIState = CAF_EDIT_FAMILY_MEMBER;
                    EnterCASForEdit();
                }
            }
            break;
        case CAF_IN_TARGET_STATE:
            TRCStateMachine::Monitor(true, 0);
            if (m_pCharacterTarget)
            {
                if (m_pCharacterTarget->isTargetDone())
                {
                    if (!m_pCharacterTarget->IsShuttingdown())
                    {
                        UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeCreateAFamily);
                        m_TargetState.transState = CAF_FINISHED_TARGET;
                        m_pCharacterTarget->Shutdown();
                    }
                }
            }
            break;
        case CAF_FINISHED_TARGET:
        {
            TRCStateMachine::Monitor(false, 0);
            m_mediator.PostEvent(CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 0, 1, m_curPartUIFocus));
            m_TargetState.transState = CAF_TRANSITION_OUT;
            break;
        }
        case CAF_TRANSITION_OUT:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            if (!m_pScene->IsCameraMoving())
            {
                m_TargetState.transState = CAF_TARGET_SHUTDOWN;
            }
            break;
        case CAF_TARGET_SHUTDOWN:
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            TRCStateMachine::Monitor(true, 0);
            if (m_pCharacterTarget->IsShutdown())
            {
                if (m_pCharacterTarget->ShouldSaveCharacter())
                {
                    CasSimDescription* pTempDesc = m_pCharacterTarget->GetCharacterSlot(0)->GetSimDescription();
                    if (!pTempDesc)
                    {
                        break;
                    }
                    int currCharSlot = m_TargetState.charSlot;
                    if (m_TargetState.targetMode == ENTER_TARGET_NEW_CHARACTER)
                    {
                        SaveNewCharacter(*pTempDesc, currCharSlot, true);
                        m_mediator.PostEvent(
                            CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 0, m_prevUIFocus, m_curPartUIFocus));
                    }
                    else if (m_TargetState.targetMode == ENTER_TARGET_EDIT_CHARACTER)
                    {
                        CasSimDescription* pSimDesc = m_pCharState[currCharSlot]->GetSimDescription();
                        if (pSimDesc)
                        {
                            pSimDesc->CopyFrom(*pTempDesc);
                        }
                        m_mediator.PostEvent(CasEventResetCharacterDraw(false, true, currCharSlot, false));
                        m_mediator.PostEvent(
                            CasEventChangeFocus(CasEventChangeFocus::CAR_ADDSIM, 0, m_prevUIFocus, m_curPartUIFocus));
                    }
                }
                SAFE_DELETE(m_pCharacterTarget);
                ResetCharacterRotations();
                UpdateRenderer();
                m_TargetState.transState = CAF_TARGET_WAIT_FOR_SIM_CREATION;
            }
            break;
        case CAF_TARGET_WAIT_FOR_SIM_CREATION:
        {
            if (m_pScene)
            {
                m_pScene->Update(_dt);
            }
            TRCStateMachine::Monitor(true, 0);
            UpdateRenderer();
            bool bSimsCreated = true;
            if (m_pScene)
            {
                for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
                {
                    if (m_pSimRenderer[i] && m_pSimRenderer[i]->IsChangingClothes())
                    {
                        bSimsCreated = false;
                    }
                }
            }
            if (bSimsCreated)
            {
                m_TargetState.transState = CAF_TARGET_CLEANUP;
            }
            break;
        }
        case CAF_TARGET_CLEANUP:
            SetCAFMode(CAF_MAIN_MODE);
            SetupSimsForCAF();
            RefreshFlashUIScreen();
            SetHandleInput(true);
            break;
    }
}

void CAFTarget::EnterCAS()
{
    if (IsFreeFamilySlot())
    {
        m_TargetState.charSlot = GetFirstFreeFamilySlot();
        if (m_pCharacterTarget)
        {
            if (!m_pCharacterTarget->GetCASTarget())
            {
                SAFE_DELETE(m_pCharacterTarget);
            }
        }
        UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeCAFNewSim);
        m_pCharacterTarget = new CASTargetTSC6(false);
        m_pCharacterTarget->GotoInitialScreen();
        SetCAFMode(CAF_CAS_MODE);
    }
}

void CAFTarget::EnterCASForEdit()
{
    if (m_pCharacterTarget)
    {
        if (!m_pCharacterTarget->GetCASTarget())
        {
            SAFE_DELETE(m_pCharacterTarget);
        }
    }
    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeCAFEditSim);
    m_pCharacterTarget = new CASTargetTSC6(false);
    m_pCharacterTarget->GetCASTarget()->EnterCASEditMode(m_pCharState[m_TargetState.charSlot]);
    m_pCharacterTarget->GotoInitialScreen();
    SetCAFMode(CAF_CAS_MODE);
}

bool CAFTarget::FamilyHasOneSim()
{
    bool bGotoGame = false;
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily() && !bGotoGame; i++)
    {
        if (m_pCharState[i] && m_pCharState[i]->GetSimDescription())
        {
            bGotoGame = true;
        }
    }
    return bGotoGame;
}

void CAFTarget::ResetCharacterRotations()
{
    for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (HasCharacterInSlot(i))
        {
            m_pSimRenderer[i]->SetCharacterRotation(0.0f);
        }
    }
}

void CAFTarget::LoadCAFUIScreen()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (!pUISM->IsScreenManaged(UIScreenID_CAF))
    {
        pUISM->LoadUIScreen(UIScreenID_CAF);
    }
}

void CAFTarget::UnLoadCAFUIScreen()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (pUISM->IsScreenManaged(UIScreenID_CAF) && !pUISM->IsUIScreenMarkedForUnloading(UIScreenID_CAF))
    {
        pUISM->UnloadUIScreen(UIScreenID_CAF);
    }
}

bool CAFTarget::SaveCASDataToNeighborhood()
{
    bool bResult = true;
    int source = UIDB::UIDBGetInt("MEM_source");
    if (source != M2MTarget::kMemSourceSkipFamilySave)
    {
        int nFirstSim = NghResFile::GetNumSimsPerFamily();
        for (int i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
        {
            if (HasCharacterInSlot(i))
            {
                if (i < nFirstSim)
                {
                    nFirstSim = i;
                }
                SaveCharToFamilySlot(i);
            }
            else
            {
                _gd.m_pFamilyConstructData->m_simCustomData[i].SetSimInSlot(false);
            }
        }
        if (nFirstSim < (int)NghResFile::GetNumSimsPerFamily())
        {
            StackString2<256>* pFamilyName = _gd.m_pFamilyConstructData->m_pFamilyName;
            if (pFamilyName)
            {
                if (m_strFamilyName.length() > 0)
                {
                    pFamilyName->copy(m_strFamilyName);
                }
                else
                {
                    CasSimDescription& simDesc =
                        _gd.m_pFamilyConstructData->m_simCustomData[nFirstSim].GetCustomSimDescription();
                    pFamilyName->copy(simDesc.m_lastName);
                }
            }
            if (_gd.SaveCreateAFamily(true, m_currentCharSlot))
            {
                m_nFlags.setFlag(kFlagFamilySaved, true);
                GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
            }
        }
        else
        {
            bResult = false;
        }
    }
    return bResult;
}

void CAFTarget::SaveCharToFamilySlot(int nCharNum)
{
    _gd.m_pFamilyConstructData->m_simCustomData[nCharNum].SetSimInSlot(true);
    ENeighborhoodCustomChar& simCustomData = _gd.m_pFamilyConstructData->m_simCustomData[nCharNum];
    CasSimDescription* pSimDesc = m_pCharState[nCharNum]->GetSimDescription();
    CasSimDescription* pNew = new CasSimDescription(true);
    pNew->CopyFrom(*pSimDesc);
    simCustomData.SetCustomSimDescription(pNew);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataAspiration, 0);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataOutgoing,
                                  pSimDesc->GetPersonalityValue(kPersonalityOutgoing) * 100);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataNice, pSimDesc->GetPersonalityValue(kPersonalityNice) * 100);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataPlayful,
                                  pSimDesc->GetPersonalityValue(kPersonalityPlayful) * 100);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataNeat, pSimDesc->GetPersonalityValue(kPersonalityNeat) * 100);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataActive,
                                  pSimDesc->GetPersonalityValue(kPersonalityActive) * 100);
    simCustomData.SetNeighborData(Neighbor::kNeighborDataArchetype, pSimDesc->GetArchetype());
    GetMediator()->SetSimState(m_pCharState[nCharNum]);
    simCustomData.SetThumbnailTexture(
        m_pSimRenderer[nCharNum]->CreateImage(Sim::kIMAGE_MODEL_SET_TYPE_PORTRAIT, 0x20, 0x20, 8, 0));
}

void CAFTarget::GotoGame()
{
    SaveCASDataToNeighborhood();
    _globals.SetTransitionType(Globs::kTTNewGame);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
    SetCAFMode(CAF_OFF_MODE);
}

void CAFTarget::EnterSimSelectorMode()
{
    m_currentCharSlot = LastFilledFamilyMemberSlot();
    HideFlashUIScreen();
}

void CAFTarget::ExitSimSelectorMode() { RefreshFlashUIScreen(); }

void CAFTarget::HideFlashUIScreen()
{
    if (m_nFlags[kFlagFlashUIScreenShown])
    {
        m_nFlags.setFlag(kFlagFlashUIScreenShown, false);
        UIObjectBase::AptViewer_CallFunction("cafHide", NULL, NULL, 0, NULL);
    }
}

void CAFTarget::RefreshFlashUIScreen()
{
    if (!m_nFlags[kFlagFlashUIScreenShown])
    {
        m_nFlags.setFlag(kFlagFlashUIScreenShown, true);
    }
    UIObjectBase::AptViewer_CallFunction("cafRefresh", NULL, NULL, 0, NULL);
}

void CAFTarget::SetCAFMode(CAFTarget::eCAFMode mode)
{
    m_CAFMode = mode;
    switch (mode)
    {
        case CAF_CAS_MODE:
            SetFidgetModeForAllSims(true);
            break;
        default:
            SetFidgetModeForAllSims(false);
            break;
    }
}

void CAFTarget::SetFidgetModeForAllSims(bool bFidgeting)
{
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (m_pSimRenderer[i])
        {
            m_pSimRenderer[i]->SetUseFidgetAnimations(bFidgeting);
        }
    }
}

void CAFTarget::DeleteAllClothingItemsInInventoryForAllSims()
{
    InventoryItems* pInventory = InventoryItems::GetInitialFamilyInventory();
    if (pInventory)
    {
        eastl::vector<ClothingItem*, eastl::allocator> itemList;
        pInventory->GetAllClothingItems(itemList);
        for (ClothingItem** iter = itemList.begin(); iter != itemList.end(); ++iter)
        {
            ClothingItem* pClothingItem = *iter;
            if (pClothingItem && pClothingItem->GetNeighborID() != 0)
            {
                Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(pClothingItem->GetNeighborID());
                if (pNeighbor && pNeighbor->GetSelector())
                {
                    CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
                    if (pSimDesc)
                    {
                        SimBodyPart* pSimBodyPart = pSimDesc->GetBodyPart(pClothingItem->GetBodyPart());
                        ClothingItem* pSimClothingItem = pSimBodyPart->GetClothingItem();
                        if (pSimClothingItem == pClothingItem)
                        {
                            pInventory->RemoveItemByInstanceID(pClothingItem->GetInstanceID(), 1);
                            pSimBodyPart->SetClothingItem(NULL);
                        }
                    }
                }
            }
        }
    }
}

void CAFTarget::SpawnYesNoDialog(CAFTarget::eCAFDialogNavOptions navOption,
                                 const unsigned short* msg,
                                 const unsigned short* title,
                                 int preselected)
{
    SetCAFMode(CAF_DIALOG_MODE);
    m_UIDialog.continueType = 1;
    m_UIDialog.number_of_selections = 2;
    m_UIDialog.selection0 = _globals.GetNewUIString("yes", NULL);
    m_UIDialog.selection1 = _globals.GetNewUIString("no", NULL);
    m_UIDialog.preselected = preselected;
    m_UIDialog.body = msg;
    m_UIDialog.title = title;
    m_UIDialog.closeCallbackEnabled = 0;
    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &CAFTarget::DialogYesNoSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &CAFTarget::DialogNoSelectionCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
    m_UIDialog.backoutEnabled = 1;
    m_DialogNavOption = navOption;
    m_UIDialog.SpawnDialog();
}

void CAFTarget::DialogYesNoSelectionCallback(int selection)
{
    switch (m_DialogNavOption)
    {
        case CAF_NAV_EXIT:
            if (selection == UIDialog::kSelection0)
            {
                int selectedFamily = _gd.GetSelectedFamily();
                Family* pFamily = GetNeighborhood()->GetFamily(selectedFamily);
                if (pFamily)
                {
                    HoodManager::EvictFamily(pFamily->GetHouseNumber(), true);
                    GetNeighborhood()->RemoveFamily(pFamily);
                }
                m_nFlags.setFlag(kFlagFamilySaved, false);
                SetCAFMode(CAF_OFF_MODE);
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_FREEPLAY_MANAGER);
            }
            else
            {
                SetCAFMode(CAF_MAIN_MODE);
                RefreshFlashUIScreen();
            }
            break;
        case CAF_NAV_DELETE_CHARACTER:
            if (selection == UIDialog::kSelection0)
            {
                m_mediator.RemoveListener(m_pCharState[m_currentCharSlot]);
                m_mediator.RemoveListener(m_pSimRenderer[m_currentCharSlot]);
                SAFE_DELETE(m_pCharState[m_currentCharSlot]);
                SAFE_DELETE(m_pSimRenderer[m_currentCharSlot]);
                SetHasCharacterInSlot(m_currentCharSlot, false);
                m_currentCharSlot = LastFilledFamilyMemberSlot();
                m_mediator.SetSimState(m_pCharState[m_currentCharSlot]);
                ExitSimSelectorMode();
            }
            else
            {
                ExitSimSelectorMode();
            }
            if (CountFamilyMembers() == 0)
            {
                m_CAFUIState = CAF_ADD_FAMILY_MEMBER;
            }
            else
            {
                m_CAFUIState = CAF_REMOVE_FAMILY_MEMBER;
            }
            break;
        case CAF_NAV_CHOOSE_INITIAL_SIM:
            if (selection == UIDialog::kSelection0)
            {
                GotoGame();
            }
            else
            {
                m_CAFUIState = CAF_DONE;
                ExitSimSelectorMode();
            }
            break;
        default:
            SetCAFMode(CAF_MAIN_MODE);
            break;
    }
}

void CAFTarget::DialogNoSelectionCallback()
{
    switch (m_DialogNavOption)
    {
        case CAF_NAV_EXIT:
            SetCAFMode(CAF_MAIN_MODE);
            RefreshFlashUIScreen();
            break;
        case CAF_NAV_DELETE_CHARACTER:
            ExitSimSelectorMode();
            if (CountFamilyMembers() == 0)
            {
                m_CAFUIState = CAF_ADD_FAMILY_MEMBER;
            }
            else
            {
                m_CAFUIState = CAF_REMOVE_FAMILY_MEMBER;
            }
            break;
        case CAF_NAV_CHOOSE_INITIAL_SIM:
            m_CAFUIState = CAF_DONE;
            ExitSimSelectorMode();
            break;
        default:
            SetCAFMode(CAF_MAIN_MODE);
            break;
    }
}

void CAFTarget::SpawnOKDialog(const unsigned short* msg, const unsigned short* title)
{
    SetCAFMode(CAF_DIALOG_MODE);
    m_UIDialog.continueType = 1;
    m_UIDialog.number_of_selections = 1;
    m_UIDialog.preselected = 0;
    m_UIDialog.selection0 = _globals.GetNewUIString("ok", NULL);
    m_UIDialog.body = msg;
    m_UIDialog.title = title;
    m_UIDialog.closeCallbackEnabled = 0;
    m_UIDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &CAFTarget::DialogOKSelectionCallback);
    m_UIDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &CAFTarget::DialogNoSelectionCallback);
    m_UIDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_UIDialog, &UIDialog::DialogClosedCallback);
    m_UIDialog.SpawnDialog();
}

void CAFTarget::DialogOKSelectionCallback(int)
{
    SetCAFMode(CAF_MAIN_MODE);
    m_UIDialog.HideDialog();
}

void CAFTarget::SetTargetState(Character::eSpecies species,
                               CAFTarget::eCharacterTargetMode mode,
                               CAFTarget::eCAFTargetState state,
                               int slot)
{
    m_TargetState.speciesType = species;
    m_TargetState.transState = state;
    m_TargetState.targetMode = mode;
    m_TargetState.charSlot = slot;
}

unsigned int CAFTarget::PickFreeSimPositionNum(CasSimRenderer* pCurrCharRenderer)
{
    if (!pCurrCharRenderer)
    {
        return 0;
    }
    for (unsigned int nPositionNum = 0; nPositionNum < NghResFile::GetNumSimsPerFamily(); nPositionNum++)
    {
        bool bPositionNumIsFree = true;
        for (unsigned int nCharSlot = 0; nCharSlot < NghResFile::GetNumSimsPerFamily(); nCharSlot++)
        {
            if (m_pSimRenderer[nCharSlot] && m_pSimRenderer[nCharSlot] != pCurrCharRenderer)
            {
                if (nPositionNum == m_pSimRenderer[nCharSlot]->GetPositionNum())
                {
                    bPositionNumIsFree = false;
                    break;
                }
            }
        }
        if (bPositionNumIsFree)
        {
            return nPositionNum;
        }
    }
    return 0;
}

void CAFTarget::DeallocateMorphResources(int iSimSlot)
{
    if (iSimSlot >= 0)
    {
        if (iSimSlot < (int)NghResFile::GetNumSimsPerFamily())
        {
            if (m_pSimRenderer[iSimSlot] && m_pSimRenderer[iSimSlot]->GetSimModel())
            {
                m_pSimRenderer[iSimSlot]->GetSimModel()->DeallocateMorphResources();
            }
        }
    }
    else
    {
        for (int iCurrentSim = 0; iCurrentSim < (int)NghResFile::GetNumSimsPerFamily(); iCurrentSim++)
        {
            if (m_pSimRenderer[iCurrentSim] && m_pSimRenderer[iCurrentSim]->GetSimModel())
            {
                m_pSimRenderer[iCurrentSim]->GetSimModel()->DeallocateMorphResources();
            }
        }
    }
}
