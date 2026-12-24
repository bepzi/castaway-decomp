#include "target/game/simulator/core/interaction.h"
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/interactor/socialmodeinteractor.h"
#include "common/engine/manager/e_ctrlmanager.h"

InteractorModule::SocialModeInteractor::SocialModeInteractor() {}

InteractorModule::SocialModeInteractor::~SocialModeInteractor() {}

void InteractorModule::SocialModeInteractor::OnCreate()
{
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this);
#endif
    m_ChosenActionID = kNoActionChosen;
}

void InteractorModule::SocialModeInteractor::OnDestroy()
{
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this);
#endif
}

void InteractorModule::SocialModeInteractor::OnStart(const InteractorModule::Interactor::InteractorParams* params)
{
    m_playerId = params->iPlayerID;
    ResetChosenAction();

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    m_externalFilterId =
        pCtrl->AddFilter(~(E_BTN_L | E_BTN_R | E_BTN_DPAD_RIGHT | E_BTN_DPAD_LEFT | E_BTN_RSTICK_MASK),
                         "Social Mode: external ctrl filter EXCLUDING right analog stick and DPAD left,right",
                         EController::kDefaultFilterPriority);
    pCtrl->RemoveBtnFromFilter(m_externalFilterId, E_BTN_START);
    pCtrl->RemoveCmdFromFilter(m_externalFilterId, ECTRL_CMD_OPEN_XAM_BASE);

    m_internalFilterId = pCtrl->AddFilter(0, "Social Mode: internal ctrl filter", EController::kDefaultFilterPriority);
    ResetInputState();
}

void InteractorModule::SocialModeInteractor::OnStop()
{
    if (_gd.m_pHUDTarget)
    {
        _gd.m_pHUDTarget->CloseMenu(false);
    }

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    pCtrl->RemoveFilter(m_internalFilterId);
    pCtrl->RemoveFilter(m_externalFilterId);
    InteractorManager::GetInputManager()->CloseSession(m_playerId);
}

void InteractorModule::SocialModeInteractor::Update(float dt)
{
    Interactor::Update(dt);
    SAnimator2* animator = _globals._pSelectedSim->GetSAnimator();
    m_pos = animator->GetEngineFormatPos();
}

void InteractorModule::SocialModeInteractor::GetInteractorInfo(InteractorModule::InteractorInfo&) {}

void InteractorModule::SocialModeInteractor::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand,
    float)
{
}

void InteractorModule::SocialModeInteractor::OnCommandReleased(
    InteractorModule::InteractorInputManager::InteractorCommand)
{
}

void InteractorModule::SocialModeInteractor::OnCommandUpdate(
    InteractorModule::InteractorInputManager::InteractorCommand,
    float)
{
}

void InteractorModule::SocialModeInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    m_bAction = false;
}

void InteractorModule::SocialModeInteractor::PreDraw(InteractorModule::InteractorVisualizer& v) { v.PreDraw(*this); }

void InteractorModule::SocialModeInteractor::Draw(InteractorModule::InteractorVisualizer& v) { v.Draw(*this); }

float InteractorModule::SocialModeInteractor::GetSelectionRadius() { return 0; }

bool InteractorModule::SocialModeInteractor::ExecuteActionMenu(InteractionList& interactions)
{
    if (!_gd.m_pHUDTarget || !_gd.m_pHUDTarget->IsMenuAvailable())
    {
        return false;
    }

    ResetChosenAction();
    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
    return pPiMenu && pPiMenu->CreateInteractionMenu(_globals._pSelectedSim, interactions);
}

bool InteractorModule::SocialModeInteractor::ChooseAction(Interaction* pInteraction)
{
    if (!pInteraction)
    {
        m_ChosenActionID = kNullInteractionChosen;
        return true;
    }

    m_ChosenActionID = pInteraction->GetTreeTabEntryIndex();
    return true;
}

void InteractorModule::SocialModeInteractor::ResetChosenAction() { m_ChosenActionID = kNoActionChosen; }
