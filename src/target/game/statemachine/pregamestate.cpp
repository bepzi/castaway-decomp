#include "target/game/statemachine/pregamestate.h"
#include "common/base/core/e_debug.h"
#include "target/game/ui/targets/caftarget.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/appmain.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/simulator/core/family.h"
#include "target/game/ui/targets/lsmtarget.h"
#include "target/game/hoodmanager.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/assets/datasets.h"
#include "common/base/e_standard_macros.h"
#include "target/game/cas/casmediator.h"
#include "target/game/interactor/interactormanager_enums.h"

enum PreGameStage
{
    kPreGameStart = 0,
    kPreGameLoadNeighborhood = 1,
    kPreGameWaitForNeighborhood = 2,
    kPreGameDone = 3
};

void PreGameState::Reset()
{
    _gd.SetGameState(GameData::kGameState_StoryMode);
    StateMachineState::Reset();
    UIDB::UIDBSetInt("PlayerNumber", 0);
    m_nASyncDatasetID = 0;
    SetStage(kPreGameStart);
    _gd.StageInitTiming(NULL, kPreGameDone);
}

void PreGameState::Update(float dt)
{
    StateMachineState::Update(dt);
    bool bDone = false;
    QTimer lqtimer;
    int iOldStage = GetStage();
    _gd.StageStartFrame();

    switch (iOldStage)
    {
        case kPreGameStart:
            _globals._playerInteractorType[0] = InteractorModule::DIRECT_INTERACTOR;
            _globals._playerInteractorType[1] = InteractorModule::DIRECT_INTERACTOR;

            if (_gd.m_bLoadDefaultNeighborhood)
            {
                _globals.m_playerFamilyNumber = 1;
                if (_gd.IsAuthorMode())
                {
                    _globals.SetAuthorModeCheats();
                }
            }
            NextStage(1);
            break;

        case kPreGameLoadNeighborhood:
            if (_gd.m_bLoadDefaultNeighborhood)
            {
                BGCall_LoadDefaultNeighborhood();
            }
            NextStage(1);
            break;

        case kPreGameWaitForNeighborhood:
            if (BGCall_IsComplete())
            {
                NextStage(1);
            }
            break;

        default:
            OwnerSetNextState(TheSimsStateMachine::kStatePreGameSetup, 0.0f);
            bDone = true;
            break;
    }

    _gd.StageEndFrame("PreGameState::Update()", iOldStage, GetStage());
    if (bDone)
    {
        if (_gd.m_bLoadDefaultNeighborhood)
        {
            _gd.StageEnd("PreGameState::Update()", "PreGameContinue", false);
        }
        else
        {
            _gd.StageEnd("PreGameState::Update()", "PreGameNew", false);
        }
    }
}

void PreGameCreateAFamilyState::Reset()
{
    CreateASimBaseState::Reset();
    _gd.PrepCreateAFamilyData(_globals.m_playerFamilyNumber);
}

void PreGameCreateAFamilyState::Update(float dt)
{
    CreateASimBaseState::Update(dt);
    if (CASAccepted() || CASCanceled())
    {
        if (!LoadingScreenStateMachine::LoadInProgress())
        {
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_freeplay);
        }
        else if (LoadingScreenStateMachine::IsFadedIn())
        {
            if (CASAccepted())
            {
                OwnerReturnFromState(kReturnSuccess);
            }
            else if (CASCanceled())
            {
                OwnerReturnFromState(kReturnFailed);
            }
        }
    }

    if (!StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    eGameState flowStateRequest = StateMachineFlow::GetFlowRequest();
    if (flowStateRequest != StateMachineFlow::GAMESTATE_ENTER_LEVEL)
    {
        return;
    }

    if (!LoadingScreenStateMachine::LoadInProgress())
    {
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
    }
    else if (LoadingScreenStateMachine::IsFadedIn())
    {
        if (!_gd.m_pCAFTarget)
        {
            return;
        }

        if (!_gd.m_pCAFTarget->IsShuttingdown())
        {
            _gd.m_pCAFTarget->Shutdown();
        }
        if (!_gd.m_pCAFTarget->IsShutdown())
        {
            return;
        }

        StateMachineFlow::AcceptFlowRequest();
        SAFE_DELETE(_gd.m_pCAFTarget);
        SAFE_DELETE(_gd.m_pM2MTarget);

        _globals.m_pOptionsRecon->m_bFreeplayUnlocked = false;
        _globals.m_StoryModeMoveIntoHouseNum = -1;
        _globals.SetUIUpdateEnable(false);
        _globals.SetUIDrawEnable(false);
        _gd.UseConfigOptions();
        _gd.PlayerEnterHouse();
        _gd.GotoLiveMode();
        OwnerSetNextState(TheSimsStateMachine::kStateInLevelStory, 0.0f);
    }
}

void InLevelCreateASimState::Reset()
{
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 1");
    CreateASimBaseState::Reset();
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 2");
    int neighborId = UIDB::UIDBGetInt("CAS_neighborID");
    _gd.PrepareSimData(neighborId, 0);
    _globals.TraceStallTimer("InLevelCreateASimState::Reset 3");
}

void InLevelCreateASimState::Update(float dt)
{
    CreateASimBaseState::Update(dt);
    if (!CASAccepted() && !CASCanceled())
    {
        return;
    }

    if (!LoadingScreenStateMachine::LoadInProgress())
    {
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
    }
    else if (LoadingScreenStateMachine::IsFadedIn())
    {
        _gd.GotoLiveMode();
        _globals.SetUIUpdateEnable(false);
        _globals.SetUIDrawEnable(false);

        OwnerReturnFromState(CASAccepted() ? kReturnSuccess : kReturnFailed);
    }
}

void PreGameSetupState::Startup()
{
    StateMachineState::Startup();
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", NULL));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", NULL));
    UIDB::UIDBSetString("FamilyName", _globals.GetNewUIString("default_player1_last_name", NULL));

    if (_globals.Cheats.m_casEnable || _globals.InNPCEditorBasedToolMode())
    {
        UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeNewGame);
    }
    else
    {
        UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeCreateAFamily);
    }

    if (_gd.m_bLoadDefaultNeighborhood == true)
    {
        int startLot = kLotFirstBeach;
        _app.SetStartLot(startLot);
        _gd.SetSelectedFamily(kPlayerFamilyNumber);
        _globals.m_playerFamilyNumber = kPlayerFamilyNumber;
        LotManager::Instance()->LotEntered(startLot);
        UIDB::UIDBSetInt("CAS_lotnumber", startLot);

        Family* pFamily = GetNeighborhood()->GetFamily(kPlayerFamilyNumber);
        if (pFamily == NULL)
        {
            pFamily = GetNeighborhood()->MakeNewFreePlayFamily(kPlayerFamilyNumber);
        }

        Family* pLotFamily = GetNeighborhood()->GetFamilyInHouse(startLot);
        if (pLotFamily != NULL && pLotFamily->GetNumber() != kPlayerFamilyNumber)
        {
            HoodManager::EvictFamily(startLot, true);
            pLotFamily = NULL;
        }
        if (pLotFamily == NULL)
        {
            HoodManager::MoveInFamily(startLot, pFamily);
        }

        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_CREATEAFAMILY);
    }
    else
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_ENTER_LEVEL);
    }
}

void PreGameSetupState::Shutdown() { StateMachineState::Shutdown(); }

void PreGameSetupState::Reset()
{
    StateMachineState::Reset();
    _gd.SetBlackGraphicsBackgroundColor();
}

void PreGameSetupState::Update(float dt)
{
    StateMachineState::Update(dt);
    int callStateResult = GetStateMachine()->GetReturnVal();
    if (callStateResult != kReturnNone)
    {
        GetStateMachine()->ResetReturnVal();
        if (callStateResult == kReturnSuccess)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_ENTER_LEVEL);
        }
        else
        {
            LoadingScreenStateMachine::LoadFinishing();
            OwnerReturnFromState(kReturnFailed);
            return;
        }
    }

    if (!StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    StateMachineFlow::eGameState flowStateRequest = StateMachineFlow::GetFlowRequest();
    switch (flowStateRequest)
    {
        case StateMachineFlow::GAMESTATE_ENTER_LEVEL:
            if (!LoadingScreenStateMachine::LoadInProgress())
            {
                LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
            }
            else if (LoadingScreenStateMachine::IsFadedIn())
            {
                StateMachineFlow::AcceptFlowRequest();
                _globals.m_StoryModeMoveIntoHouseNum = -1;
                _globals.SetUIUpdateEnable(false);
                _globals.SetUIDrawEnable(false);
                _gd.UseConfigOptions();
                _gd.PlayerEnterHouse();
                _gd.GotoLiveMode();
                OwnerSetNextState(TheSimsStateMachine::kStateInLevelStory, 0.0f);
            }
            break;

        case StateMachineFlow::GAMESTATE_CREATEAFAMILY:
            if (!LoadingScreenStateMachine::LoadInProgress())
            {
                LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_caf);
            }
            else if (LoadingScreenStateMachine::IsFadedIn())
            {
                StateMachineFlow::AcceptFlowRequest();
                _globals.SetUIUpdateEnable(false);
                _globals.SetUIDrawEnable(false);
                OwnerCallState(TheSimsStateMachine::kStatePreGameCreateAFamily);
            }
            break;
    }
}

void PreGameSetupState::Draw(ERC* prc) { StateMachineState::Draw(prc); }

void NeighborhoodState::Startup()
{
    StateMachineState::Startup();
    _datasetman.AddRefAsync(kDataset_lot_select_map);
    m_datasetLoading = true;
    m_pLSMTarget = NULL;
}

void NeighborhoodState::Shutdown()
{
    SAFE_DELETE(m_pLSMTarget);
    _datasetman.DelRef(kDataset_lot_select_map, EResourceManager::ENABLE_CACHING);
    StateMachineState::Shutdown();
}

void NeighborhoodState::Reset() { StateMachineState::Reset(); }

void NeighborhoodState::Update(float dt)
{
    StateMachineState::Update(dt);
    if (m_datasetLoading)
    {
        if (_datasetman.GetRef(kDataset_lot_select_map) == NULL)
        {
            return;
        }

        m_datasetLoading = false;
        m_pLSMTarget = new LSMTarget();
        LoadingScreenStateMachine::LoadFinishing();
        _gd.SetBlackGraphicsBackgroundColor();
    }

    if (!StateMachineFlow::IsFlowRequestPending())
    {
        return;
    }

    E_ASSERT(StateMachineFlow::GetFlowRequest());
    if (!LoadingScreenStateMachine::LoadInProgress())
    {
        LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
    }
    else if (LoadingScreenStateMachine::IsFadedIn())
    {
        StateMachineFlow::AcceptFlowRequest();
        _globals.SetUIUpdateEnable(false);
        _globals.SetUIDrawEnable(false);

        int selectedFamily = _gd.GetSelectedFamily();
        Family* pFamily = GetNeighborhood()->GetFamily(selectedFamily);
        if (pFamily)
        {
            int lot_number = _app.GetStartLot();
            HoodManager::MoveInFamily(lot_number, pFamily);
        }

        _gd.UseConfigOptions();
        _gd.PlayerEnterHouse();
        _gd.GotoLiveMode();
        OwnerSetNextState(TheSimsStateMachine::kStateInLevelStory, 0.0f);
    }
}

void NeighborhoodState::Draw(ERC* prc) { StateMachineState::Draw(prc); }
