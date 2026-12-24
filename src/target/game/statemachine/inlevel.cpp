#include "common/engine/resource/e_rbinary.h"
#include "target/game/statemachine/inlevel.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/house.h"
#include "common/engine/core/e_app.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/ui/targets/pz2target.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/ui/targets/ingtarget.h"
#include "target/game/ui/targets/knltarget.h"
#include "target/game/ui/targets/goltarget.h"
#include "target/game/ui/targets/plntarget.h"
#include "target/game/ui/targets/prgtarget.h"
#include "target/game/ui/targets/nv5target.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactor.h"
#include "mustates.h"
#include "loadingscreenstate.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/statemachine/trcstate.h"
#include "target/game/Wii/homebuttonmenu.h"
#endif
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "gamestate.h"
#include "target/game/appmain.h"
#include "target/game/ui/targets/svqtarget.h"
#include "target/game/ui/targets/o2ttarget.h"
#include "target/game/ui/targets/coltarget.h"
#include "target/game/ui/targets/clptarget.h"
#include "target/game/ui/targets/ppctarget.h"
#include "target/game/ui/targets/kbxtarget.h"
#include "target/game/ui/targets/msotarget.h"
#include "target/game/ui/targets/pertarget.h"
#include "target/game/ui/targets/pcttarget.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

void InLevelBaseState::Reset()
{
    StateMachineState::Reset();
    m_bResumeSimulation = false;
    m_bPauseMenuActive = false;
    m_nPreloadingDataID = 0;
    SAFE_DEL_REF(m_pRandomPetsBin);
    _gd.SetInLevel(true);
    _gd.m_SimSwitcherLockout = false;
#if defined(EA_PLATFORM_REVOLUTION)
    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->SetPauseMenuActive(false);
    }
#endif
}

void InLevelBaseState::Shutdown()
{
    StateMachineState::Shutdown();
    SAFE_DELETE(_gd.m_pHUDTarget);
    m_nPreloadingDataID = 0;
    SAFE_DEL_REF(m_pRandomPetsBin);
    _gd.SetInLevel(false);
}

enum GoingToCasStage
{
    kGoingToCasPauseGame = 0,
    kGoingToCasStartLoading = 1,
    kGoingToCasSaveHouse = 2,
    kGoingToCasWaitForSave = 3,
    kGoingToCasKillHouse = 4
};

void InLevelBaseState::Update(float dt)
{
    static int goingToCasStage = kGoingToCasPauseGame;

    StateMachineState::Update(dt);
    _app.m_pGameStateMan->Update();
    if (_gd.m_bQuitGamePlay)
    {
        _gd.m_bQuitGamePlay = false;
        OwnerReturnFromState(kReturnSuccess);
        _pApp->SetGameState(GAME_STATE_SINGLE_PLAYER);
    }

    int callStateResult = GetStateMachine()->GetReturnVal();
    if (callStateResult != kReturnNone)
    {
        GetStateMachine()->ResetReturnVal();
    }

    if (StateMachineFlow::IsFlowRequestPending())
    {
        StateMachineFlow::eGameState flowstaterequest = StateMachineFlow::GetFlowRequest();
        if (flowstaterequest == StateMachineFlow::GAMESTATE_HUD)
        {
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(m_pINGTarget);
            SAFE_DELETE(m_pMSOTarget);
            SAFE_DELETE(m_pNV5Target);
            SAFE_DELETE(m_pPPCTarget);
            SAFE_DELETE(m_pKNLTarget);
            m_nPreloadingDataID = 0;
            SAFE_DEL_REF(m_pRandomPetsBin);
            SAFE_DELETE(m_pKBXTarget);
            SAFE_DELETE(_gd.m_pPAZTarget);
            SAFE_DELETE(m_pPLNTarget);
            SAFE_DELETE(m_pCLPTarget);
            SAFE_DELETE(m_pCOLTarget);
            SAFE_DELETE(m_pGOLTarget);
            _gd.m_SimSwitcherLockout = false;

            if (m_bPauseMenuActive)
            {
                m_bPauseMenuActive = false;
#if defined(EA_PLATFORM_REVOLUTION)
                if (_gd.m_pH2DTarget)
                {
                    _gd.m_pH2DTarget->SetPauseMenuActive(false);
                }
#endif

                if (m_bResumeSimulation)
                {
                    if (_gd.m_pH2DTarget)
                    {
                        H2DTarget::ReleasePause(true);
                    }
                    UISimulatorSupport::play_sound(kSample_ui_speed_0_to_1);
                    m_bResumeSimulation = false;
                }
            }

            InteractorModule::Interactor::InteractorParams params;
            InteractorModule::Interactor* pActiveInteractor =
                InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                    0, InteractorModule::INVALID_TYPE);
            if (!pActiveInteractor)
            {
                if ((unsigned int)m_InteractorType <= InteractorModule::SIM_INTERACTOR)
                {
                    params.type = m_InteractorType;
                }
                else
                {
                    params.type = InteractorModule::DIRECT_INTERACTOR;
                }
                params.iPlayerID = 0;
                params.fnNotificationCallBack = NULL;
                params.uiCallbackUserData = 0;
                InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
            }

            SAFE_DELETE(_gd.m_pM2MTarget);
            if (!_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget = new HUDTarget();
            }

            UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
            if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_StartFire)
            {
                _gd.m_pH2DTarget->m_StartFire = false;
                StartFire();
            }
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_WARDROBE)
        {
            switch (goingToCasStage)
            {
                case kGoingToCasPauseGame:
                    m_bPauseMenuActive = false;
                    m_bResumeSimulation = false;
                    SAFE_DELETE(_gd.m_pPAZTarget);
                    SAFE_DELETE(_gd.m_pHUDTarget);
                    GetSimulator()->Pause();
                    goingToCasStage++;
                    _globals.SetStartStallTimer();
                case kGoingToCasStartLoading:
                    if (!_globals.m_pG2DTarget->ServiceG2DShutdown())
                    {
                        SavePlayerInteractorState();
                        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_cas);
                        goingToCasStage++;
                        _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 1");
                    }
                    break;
                case kGoingToCasSaveHouse:
                    if (LoadingScreenStateMachine::IsFadedIn())
                    {
                        _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2a");
                        GetNeighborhood()->SaveHouse(GetNghResFile());
                        _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2b");
                        MUStateMachine::MURequest(MUStateMachine::eMURequest_transitionAutoSaveExisting);
                        goingToCasStage++;
                        _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 2c");
                    }
                    break;
                case kGoingToCasWaitForSave:
                {
                    eMUResult result =
                        MUStateMachine::MUPollForResult(MUStateMachine::eMURequest_transitionAutoSaveExisting);
                    if (result == eMUResult_Success)
                    {
                        goingToCasStage++;
                        _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 3");
                    }
                    break;
                }
                case kGoingToCasKillHouse:
                    GetObjectModule()->KillAllObjects();
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4a");
                    GetHouse()->SetFamilyToNull();
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4b");
                    _app.m_pGameStateMan->KillState();
                    _globals.TraceStallTimer("GAMESTATE_WARDROBE goingToCasStage 4c");
                default:
                    goingToCasStage = kGoingToCasPauseGame;
                    StateMachineFlow::AcceptFlowRequest();
                    OwnerCallState(TheSimsStateMachine::kStateInLevelCreateASim);
                    break;
            }

            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU)
        {
            SAFE_DELETE(_gd.m_pPAZTarget);
            if (!PAZTarget::FlashScreenReady())
            {
                return;
            }

            bool bLaunchFromLiveMode = true;
            StateMachineFlow::eGameState currentState = StateMachineFlow::GetCurrentState();
            switch (currentState)
            {
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_INVENTORY:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_BUY:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_PERSONAL_INFO:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_OPTIONS:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT_NGH:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_OBJECT_CATALOG:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_PLANS:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_COLLECTIBLES:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_GOALS:
                    bLaunchFromLiveMode = false;
                    break;
                case StateMachineFlow::GAMESTATE_MEMORY_TARGET:
#if defined(EA_PLATFORM_REVOLUTION)
                    TRCStateMachine::Monitor(true, 3);
                    _wiiHomeButton.Enable();
#endif
                    break;
            }

            StateMachineFlow::AcceptFlowRequest();
            InteractorModule::Interactor* pInteractor =
                InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(
                    0, InteractorModule::INVALID_TYPE);
            if (pInteractor)
            {
                pInteractor->ResetInputState();
            }

            SAFE_DELETE(_gd.m_pM2MTarget);
            SAFE_DELETE(m_pPRGTarget);
            SAFE_DELETE(m_pO2TTarget);
            SAFE_DELETE(m_pNV5Target);
            SAFE_DELETE(_gd.m_pPDSTarget);
            SAFE_DELETE(m_pSVQTarget);
            SAFE_DELETE(m_pPLNTarget);
            SAFE_DELETE(m_pCLPTarget);
            SAFE_DELETE(m_pCOLTarget);
            SAFE_DELETE(m_pGOLTarget);

            if (!_gd.m_pPAZTarget)
            {
                _gd.m_pPAZTarget = new PAZTarget(bLaunchFromLiveMode);
                _gd.m_SimSwitcherLockout = true;
            }

            if (!m_bPauseMenuActive)
            {
                m_bPauseMenuActive = true;
#if defined(EA_PLATFORM_REVOLUTION)
                if (_gd.m_pH2DTarget)
                {
                    _gd.m_pH2DTarget->SetPauseMenuActive(true);
                }
#endif

                if (!m_bResumeSimulation)
                {
                    m_bResumeSimulation = true;
                    UISimulatorSupport::play_sound(kSample_ui_speed_1_to_0);
                    if (_gd.m_pH2DTarget)
                    {
                        H2DTarget::IncPause(true);
                    }
                }
                m_InteractorType = InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractorType(0);
            }

            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_MAINMENU)
        {
            StateMachineFlow::AcceptFlowRequest();
            _globals.m_bKeepCurrentNGHLoaded = false;
            HandleExitToMainMenu();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_MEMORY_TARGET)
        {
            StateMachineFlow::AcceptFlowRequest();
            if (!_gd.m_pM2MTarget)
            {
                _gd.m_pM2MTarget = new M2MTarget();
                _gd.m_SimSwitcherLockout = true;
                return;
            }
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_MIX_ING)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pINGTarget);
            m_pINGTarget = new INGTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_BAKERY)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreBakery();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_TOYSTORE)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreToystore();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_EMPORIUM)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreEmporium();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_SMOOTHIE)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreSmoothie();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_ICE_CREAM)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreIceCream();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PLAZASHOP_COFFEE)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pMSOTarget);
            m_pMSOTarget = new PlazaStoreCoffee();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_GIVESOCIAL_INVENTORY)
        {
            if (!NV5Target::FlashScreenReady())
            {
                return;
            }

            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pNV5Target);
            m_pNV5Target = new NV5Target(NV5_Mode_Give_Social);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_CULTIVATABLE_INVENTORY)
        {
            if (!NV5Target::FlashScreenReady())
            {
                return;
            }

            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pNV5Target);
            m_pNV5Target = new NV5Target(NV5_Mode_Cultivatable);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_FASTTOOLS_INVENTORY)
        {
            if (!NV5Target::FlashScreenReady())
            {
                return;
            }

            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pNV5Target);
            m_pNV5Target = new NV5Target(NV5_Mode_FastTools_Menu);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PET_POINTS_CONVERSION)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pPPCTarget);
            m_pPPCTarget = new PPCTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PET_KENNEL)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pKNLTarget);
            m_pKNLTarget = new KNLTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_INGAME_KEYBOARD)
        {
            HandleFlowToIngameDialog();
            SAFE_DELETE(m_pKBXTarget);
            m_pKBXTarget = new KBXTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_DEATH_TOMBSTONE_PLAYER1)
        {
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pM2MTarget);
            SAFE_DELETE(_gd.m_pPDSTarget);
            SAFE_DELETE(_gd.m_pPAZTarget);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_BUY)
        {
            if (!PCTTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            _gd.m_pPDSTarget = new PCTTarget(PCTTarget::kPCTMode_Tools);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_OBJECT_CATALOG)
        {
            if (!PCTTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            _gd.m_pPDSTarget = new PCTTarget(PCTTarget::kPCTMode_ObjectCatalog);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_INVENTORY)
        {
            if (!NV5Target::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPDSTarget);
            SAFE_DELETE(_gd.m_pPAZTarget);
            SAFE_DELETE(m_pNV5Target);
            m_pNV5Target = new NV5Target(NV5_Mode_Pause_Menu);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SUBMENU)
        {
            SAFE_DELETE(_gd.m_pPDSTarget);
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            if (!m_pO2TTarget && !m_pSVQTarget)
            {
                m_pO2TTarget = new O2TTarget(flowstaterequest);
                _gd.m_SimSwitcherLockout = true;
                return;
            }

            int savegame_result = UIDB::UIDBGetInt("MEM_result");
            switch (savegame_result)
            {
                case M2MTarget::kMemResultProceed:
                    if (m_pO2TTarget)
                    {
                        m_pO2TTarget->OnSaveGameComplete(true);
                    }
                    else if (m_pSVQTarget)
                    {
                        m_pSVQTarget->OnSaveGameComplete(true);
                    }
                    break;
                case M2MTarget::kMemResultCancelled:
                    if (m_pO2TTarget)
                    {
                        m_pO2TTarget->OnSaveGameComplete(false);
                    }
                    else if (m_pSVQTarget)
                    {
                        m_pSVQTarget->OnSaveGameComplete(false);
                    }
                    break;
                default:
                    // POTENTIAL RETAIL BUG: m_pO2TTarget may be NULL
                    m_pO2TTarget->OnSaveGameComplete(false);
                    break;
            }

            SAFE_DELETE(_gd.m_pM2MTarget);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SAVE)
        {
            StateMachineFlow::AcceptFlowRequest();
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
            SAFE_DELETE(_gd.m_pPAZTarget);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_PERSONAL_INFO)
        {
            if (!PERTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            _gd.m_pPDSTarget = new PERTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT)
        {
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            m_pSVQTarget = new SVQTarget(SVQTarget::SVQ_QuitToMainMenu);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT_NGH)
        {
            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            m_pSVQTarget = new SVQTarget(SVQTarget::SVQ_QuitToNeighborhoodScreen);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_OPTIONS)
        {
            if (!O2TTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            SAFE_DELETE(_gd.m_pPAZTarget);
            m_pO2TTarget = new O2TTarget(flowstaterequest);
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_NEIGHBORHOOD)
        {
            SAFE_DELETE(m_pO2TTarget);
            SAFE_DELETE(_gd.m_pPAZTarget);
            StateMachineFlow::AcceptFlowRequest();

            cSimulator* pSimulator = GetSimulator();
            Neighborhood* pNeighborhood = GetNeighborhood();
            if (pSimulator && pNeighborhood)
            {
                pNeighborhood->SetLastTransitionSimulatorTime(pSimulator->GetCurrentGameTime());
            }

            _globals.m_bKeepCurrentNGHLoaded = true;
            GetNeighborhood()->SaveHouse(GetNghResFile());
            GetNghResFile()->SaveToMemoryCardCache();
            HandleExitToMainMenu();
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_PLANS)
        {
            SAFE_DELETE(_gd.m_pPAZTarget);
            SAFE_DELETE(m_pCLPTarget);
            if (!CLPTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            m_pPLNTarget = new PLNTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_COLLECTIBLES)
        {
            SAFE_DELETE(_gd.m_pPAZTarget);
            StateMachineFlow::AcceptFlowRequest();
            m_pCOLTarget = new COLTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_GOALS)
        {
            SAFE_DELETE(_gd.m_pPAZTarget);
            StateMachineFlow::AcceptFlowRequest();
            m_pGOLTarget = new GOLTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
        else if (flowstaterequest == StateMachineFlow::GAMESTATE_PAUSE_MENU_CLOTHING_PLANS)
        {
            SAFE_DELETE(_gd.m_pPAZTarget);
            SAFE_DELETE(m_pPLNTarget);
            if (!PLNTarget::FlashScreenReady())
            {
                return;
            }

            StateMachineFlow::AcceptFlowRequest();
            m_pCLPTarget = new CLPTarget();
            _gd.m_SimSwitcherLockout = true;
            return;
        }
    }
    else if (_globals.m_pauseMenuLockout &&
             (StateMachineFlow::GetCurrentState() == StateMachineFlow::GAMESTATE_PAUSE_MENU ||
              StateMachineFlow::GetCurrentState() == StateMachineFlow::GAMESTATE_FASTTOOLS_INVENTORY))
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    }
}

void InLevelBaseState::HandleFlowToIngameDialog()
{
    StateMachineFlow::AcceptFlowRequest();
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        pInteractor->ResetInputState();
    }
    UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
}

void InLevelBaseState::HandleExitToMainMenu()
{
    SAFE_DELETE(_gd.m_pPAZTarget);
    SAFE_DELETE(_gd.m_pHUDTarget);
    SAFE_DELETE(_gd.m_pM2MTarget);
    SAFE_DELETE(m_pO2TTarget);
    SAFE_DELETE(m_pSVQTarget);
    PCTTarget::InitializeStaticData();
    _gd.m_bMUQuitBackToMainMenu = true;
}

void InLevelBaseState::Draw(ERC* prc)
{
    StateMachineState::Draw(prc);
    if (_gd.m_bInGamePlay)
    {
        _app.m_pGameStateMan->Draw(prc);
    }
}

void InLevelBaseState::SavePlayerInteractorState() const
{
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::RAY_INTERACTOR);
    if (pInteractor)
    {
        _globals._playerInteractorType[0] = InteractorModule::RAY_INTERACTOR;
    }
    else
    {
        _globals._playerInteractorType[0] = InteractorModule::DIRECT_INTERACTOR;
    }
}

void InLevelBaseState::RestorePlayerInteractorState()
{
    if (_globals._playerInteractorType[0] == InteractorModule::RAY_INTERACTOR)
    {
        m_InteractorType = InteractorModule::RAY_INTERACTOR;
    }
    else if (_globals._playerInteractorType[0] == InteractorModule::DIRECT_INTERACTOR)
    {
        m_InteractorType = InteractorModule::DIRECT_INTERACTOR;
    }
}

InLevelBaseState::InLevelBaseState(int id) : StateMachineFlow(id, 'FINL')
{
    m_pPRGTarget = NULL;
    m_pO2TTarget = NULL;
    m_pINGTarget = NULL;
    m_pMSOTarget = NULL;
    m_pNV5Target = NULL;
    m_pPPCTarget = NULL;
    m_pSVQTarget = NULL;
    m_pKNLTarget = NULL;
    m_pKBXTarget = NULL;
    m_pPLNTarget = NULL;
    m_pCLPTarget = NULL;
    m_pCOLTarget = NULL;
    m_pGOLTarget = NULL;
    m_nPreloadingDataID = 0;
    m_pRandomPetsBin = NULL;
    m_bPauseMenuActive = false;
    m_bResumeSimulation = false;
}

InLevelBaseState::~InLevelBaseState()
{
    SAFE_DELETE(m_pPRGTarget);
    SAFE_DELETE(m_pO2TTarget);
    SAFE_DELETE(m_pINGTarget);
    SAFE_DELETE(m_pMSOTarget);
    SAFE_DELETE(m_pNV5Target);
    SAFE_DELETE(m_pPPCTarget);
    SAFE_DELETE(m_pSVQTarget);
    SAFE_DELETE(m_pKNLTarget);
    m_nPreloadingDataID = 0;
    SAFE_DEL_REF(m_pRandomPetsBin);
    SAFE_DELETE(m_pKBXTarget);
}
