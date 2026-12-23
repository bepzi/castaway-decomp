#include "target/game/statemachine/loadingscreenstate.h"
#include "common/base/core/e_debug.h"
#include "target/game/loadingscreen.h"
#include "target/game/ui/targets/tirtarget.h"
#include "target/game/fader.h"
#include "common/engine/manager/e_ctrlmanager.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/statemachine/trcstate.h"
#include "target/game/Wii/homebuttonmenu.h"
#endif
#include "common/base/e_standard_macros.h"

LoadingScreenStateMachine* LoadingScreenStateMachine::s_pSM;

void LoadingScreenWaitingForLoadState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (IsReadyToLoad())
    {
        OwnerSetNextState(LoadingScreenStateMachine::kStateIrisTransitionIn, 0.0f);
    }
}

void LoadingScreenUpdateState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    CLoadingScreen* loadingScreen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (loadingScreen)
    {
        loadingScreen->Update(fDeltaSeconds);
    }
    if (IsLoadComplete())
    {
        OwnerSetNextState(LoadingScreenStateMachine::kStateIrisTransitionOut, 0.0f);
    }
}

void LoadingScreenUpdateState::DrawTopmost(ERC* prc)
{
    StateMachineState::DrawTopmost(prc);
    CLoadingScreen* loadingScreen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (!loadingScreen)
    {
        return;
    }

    E_ASSERT(loadingScreen->GetMode());
    float alpha = 1.0f;
    LssDummyPrintf("  LoadingScreenUpdateState() alpha=%3.1f\n", alpha);
    loadingScreen->DrawTopmost(prc, alpha);
}

void LssDummyPrintf(const char*, ...) {}

bool LoadingScreenStateMachine::IsIrisTransitionInComplete()
{
    if (GetCurStateId() == kStateUpdate)
    {
        return true;
    }
    if (m_pIrisTransition)
    {
        return m_pIrisTransition->IsTransitionInDone();
    }
    return false;
}

bool LoadingScreenStateMachine::IsIrisTransitionOutComplete()
{
    if (m_pIrisTransition)
    {
        return m_pIrisTransition->IsTransitionOutDone();
    }
    return false;
}

void LoadingScreenStateMachine::IrisTransitionIn()
{
    if (m_pIrisTransition)
    {
        m_pIrisTransition->TransitionIn();
    }
}

void LoadingScreenStateMachine::IrisTransitionOut()
{
    if (m_pIrisTransition)
    {
        m_pIrisTransition->TransitionOut();
    }
}

bool LoadingScreenStateMachine::IsIrisTransitionInProgress()
{
    if (m_pIrisTransition)
    {
        return m_pIrisTransition->IsInTransition();
    }
    return false;
}

bool LoadingScreenStateMachine::IsIrisLoaded()
{
    if (m_pIrisTransition)
    {
        return m_pIrisTransition->IsLoaded();
    }
    return false;
}

LoadingScreenStateMachine::LoadingScreenStateMachine(int id, int type)
    : StateMachine(id, type), m_pLoadingScreen(NULL), m_pIrisTransition(NULL), m_startLoad(false), m_finishLoad(false)
{ s_pSM = this; }

LoadingScreenStateMachine::~LoadingScreenStateMachine() { s_pSM = NULL; }

void LoadingScreenStateMachine::Startup()
{
    StateMachine::Startup();
    AddState(new LoadingScreenWaitingForLoadState(kStateWaitingForLoad));
    AddState(new LoadingScreenUpdateState(kStateUpdate));
    AddState(new IrisTransitionInState(kStateIrisTransitionIn));
    AddState(new IrisTransitionOutState(kStateIrisTransitionOut));
    SetNextState(kStateWaitingForLoad, 0.0f);
}

void LoadingScreenStateMachine::Update(float fDeltaSeconds) { StateMachine::Update(fDeltaSeconds); }

void LoadingScreenStateMachine::CreateLoadingScreen(const char* pLoadMessage)
{
    if (!m_pLoadingScreen)
    {
        m_pLoadingScreen = new CLoadingScreen(m_mode, pLoadMessage);
    }
}

void LoadingScreenStateMachine::DeleteLoadingScreen()
{
    if (m_pLoadingScreen)
    {
        SAFE_DELETE(m_pLoadingScreen);
        m_startLoad = false;
    }
}

void LoadingScreenStateMachine::CreateIris()
{
    if (!m_pIrisTransition)
    {
        m_pIrisTransition = new TIRTarget();
    }
}

void LoadingScreenStateMachine::DeleteIris()
{
    if (m_pIrisTransition)
    {
        SAFE_DELETE(m_pIrisTransition);
    }
}

bool LoadingScreenStateMachine::IsReadyToLoad() const { return m_startLoad; }

bool LoadingScreenStateMachine::IsLoading() const
{
    bool loading = false;
    if (GetCurStateId() != kStateWaitingForLoad || m_startLoad)
    {
        loading = true;
    }
    return loading;
}

void LoadingScreenStateMachine::StartLoad(CLoadingScreen::eLoadingScreenMode eMode, const char* pLoadMessage)
{
    m_mode = eMode;
    m_startLoad = true;
    m_finishLoad = false;

    if (GetCurStateId() != kStateWaitingForLoad)
    {
        if (IsIrisTransitionInProgress())
        {
            m_startLoad = false;
            LoadingScreenStateMachine::GetSingleton()->IrisTransitionIn();
            SetNextState(kStateIrisTransitionIn, 0.0f);
        }
        else if (IsIrisTransitionOutComplete())
        {
            SetNextState(kStateIrisTransitionIn, 0.0f);
        }
    }
    CreateLoadingScreen(pLoadMessage);
}

void LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode eMode)
{
    if (s_pSM)
    {
        s_pSM->StartLoad(eMode, NULL);
    }
}

void LoadingScreenStateMachine::LoadFinishing()
{
    if (s_pSM)
    {
        s_pSM->LoadFinished();
    }
}

bool LoadingScreenStateMachine::LoadInProgress()
{
    if (s_pSM)
        return s_pSM->IsLoading();
    return false;
}

void IrisTransitionInState::Startup()
{
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
    _wiiHomeButton.Disable(0, 0);
#endif
    StateMachineState::Startup();
    LoadingScreenStateMachine::GetSingleton()->CreateIris();
}

void IrisTransitionInState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (IsLoadComplete() || LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInComplete())
    {
        LoadingScreenStateMachine::GetSingleton()->LoadStarted();
        OwnerSetNextState(LoadingScreenStateMachine::kStateUpdate, 0.0f);
        return;
    }

    if (LoadingScreenStateMachine::GetSingleton()->IsIrisLoaded() &&
        !LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress())
    {
        LoadingScreenStateMachine::GetSingleton()->IrisTransitionIn();
    }
}

void IrisTransitionInState::Shutdown() { StateMachineState::Shutdown(); }

void IrisTransitionOutState::Startup()
{
    StateMachineState::Startup();
    LoadingScreenStateMachine::GetSingleton()->DeleteIris();
    LoadingScreenStateMachine::GetSingleton()->CreateIris();
}

void IrisTransitionOutState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionOutComplete())
    {
        LoadingScreenStateMachine::GetSingleton()->DeleteLoadingScreen();
        OwnerSetNextState(LoadingScreenStateMachine::kStateWaitingForLoad, 0.0f);
        return;
    }

    if (LoadingScreenStateMachine::GetSingleton()->IsIrisLoaded() &&
        !LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress())
    {
        LoadingScreenStateMachine::GetSingleton()->IrisTransitionOut();
        return;
    }

    CLoadingScreen* loadingScreen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (loadingScreen)
    {
        loadingScreen->Update(fDeltaSeconds);
    }
}

void IrisTransitionOutState::DrawTopmost(ERC* prc)
{
    StateMachineState::DrawTopmost(prc);
    if (LoadingScreenStateMachine::GetSingleton()->IsIrisTransitionInProgress())
    {
        return;
    }

    CLoadingScreen* loadingScreen = LoadingScreenStateMachine::GetSingleton()->GetLoadingScreen();
    if (loadingScreen)
    {
        loadingScreen->DrawTopmost(prc, 1.0f);
    }
}

void IrisTransitionOutState::Shutdown()
{
    StateMachineState::Shutdown();
    LoadingScreenStateMachine::GetSingleton()->DeleteIris();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}
