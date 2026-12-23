#include "target/game/statemachine/statemachine.h"
#include "common/base/core/e_debug.h"
#include "target/game/statemachine/mustates.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/interactor/interactor.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/statemachine/inlevel.h"
#include "common/engine/manager/e_ctrlmanager.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/statemachine/trcstate.h" // sets the function order
#endif
#include "target/game/statemachine/livemode.h"
#include "target/game/gamedata.h"
#include <EASTL/algorithm.h>
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>

StateMachineManager* StateMachineManager::s_pStateMachineManager;

void StateMachineState::OwnerSetNextState(int stateId, float delay)
{ m_parentStateMachine->SetNextState(stateId, delay); }
void StateMachineState::OwnerCallState(int stateId) { m_parentStateMachine->CallState(stateId); }
void StateMachineState::OwnerReturnFromState(int returnVal) { m_parentStateMachine->ReturnFromState(returnVal); }
int StateMachineState::OwnerGetReturnVal() const { return m_parentStateMachine->GetReturnVal(); }
void StateMachineState::OwnerResetReturnVal() { m_parentStateMachine->ResetReturnVal(); }

enum BaseCallFlag
{
    kBaseCallStartup = 1 << 0,
    kBaseCallShutdown = 1 << 1,
    kBaseCallReset = 1 << 2,
    kBaseCallUpdate = 1 << 3,
    kBaseCallDraw = 1 << 4,
    kBaseCallDrawTopmost = 1 << 5
};

void StateMachine::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (!IsEnabled())
        return;
    if (IsPausedUpdate())
        return;

    m_fDeltaSeconds = fDeltaSeconds;
    StateMachineState* pCurState;
    bool bSwitchedState = false;
    m_status.AddToSecondsInCurState(fDeltaSeconds);

    if (m_pPendingCall != NULL)
    {
        if (m_pPendingCall != NULL)
        {
            bSwitchedState = true;
            while ((pCurState = m_pPendingCall) != NULL)
            {
                m_pPendingCall = NULL;
                StateMachineState* pLastState = m_status.m_pCurState;
                PushStatus();
                m_status.StatusReset();
                m_status.SetCallingState(pLastState);
                SetState(pCurState);
                m_iReturnVal = kReturnNone;
            }
        }
    }

    if (m_bPendingReturn)
    {
        StateMachineState* pCurState = m_status.m_pCurState;
        m_status.ShutdownCurState();
        PopStatus();
        m_status.m_pLastState = pCurState;
        m_bPendingReturn = false;
        m_iReturnVal = m_iPendingReturnVal;
    }

    m_status.AddToSecondsBeforeNextState(fDeltaSeconds);
    StateMachineState* pNextState;
    while ((pNextState = m_status.m_pNextState) != NULL && 0.0f == m_status.m_fSecondsBeforeNextState)
    {
        m_status.m_pNextState = NULL;
        m_status.SetState(pNextState);
        bSwitchedState = true;
    }

    if (bSwitchedState)
    {
        m_status.m_pCurState->ClearBaseCallFlag(kBaseCallReset, "Reset");
        m_status.m_pCurState->Reset();
        m_status.m_pCurState->CheckBaseCallFlag(kBaseCallReset, "Reset");
    }

    if (!bSwitchedState || m_status.m_pCurState->m_bStateChangeDoesUpdate)
        m_status.UpdateCurState(fDeltaSeconds);
}

void StateMachine::Draw(ERC* pGraphicsState)
{
    StateMachineState::Draw(pGraphicsState);
    if (IsEnabled())
        m_status.DrawCurState(pGraphicsState);
}

void StateMachine::DrawTopmost(ERC* pGraphicsState)
{
    if (_gd.m_bPreDrawStatus)
    {
        StateMachineState::DrawTopmost(pGraphicsState);
        if (IsEnabled())
            m_status.DrawTopmostCurState(pGraphicsState);
    }
}

void StateMachine::SetNextState(int stateId, float fSecondsBeforeNextState)
{
    StateMachineState* pState = FindStateById(stateId);
    if (pState != NULL)
        m_status.SetNextState(pState, fSecondsBeforeNextState);
}

void StateMachine::CallState(int stateId)
{
    StateMachineState* pState = FindStateById(stateId);
    if (pState != NULL)
        m_pPendingCall = pState;
}

void StateMachine::ReturnFromState(int returnVal)
{
    m_iPendingReturnVal = returnVal;
    m_bPendingReturn = true;
}

int StateMachine::GetCurStateId() const
{
    if (m_status.GetCurState() != NULL)
        return m_status.GetCurState()->GetStateId();
    return -1;
}

typedef eastl::stack<StateMachineStatus*, eastl::vector<StateMachineStatus*, eastl::allocator> >
    StateMachine_StatusStack;

bool ClearStateList(StateMachineState* pState,
                    StateMachine_StatusStack* pStack,
                    eastl::vector<StateMachineState*>* pList)
{
    pList->clear();
    bool bEmpty = pStack->empty();
    E_ASSERT(pState->GetStage());
    return bEmpty;
}

StateMachineState* StateMachine::AddState(StateMachineState* pState)
{
    if (FindState(pState) == NULL)
    {
        m_stateList.push_back(pState);
        pState->m_parentStateMachine = this;
    }
    return pState;
}

void StateMachine::DeleteAllStates()
{
    m_status.ShutdownCurState();
    m_status.SetNextState(NULL, 0.0f);

    for (StateMachineState** stateIter = m_stateList.begin(); stateIter != m_stateList.end(); ++stateIter)
    {
        StateMachineState* pThis = *stateIter;
        delete pThis;
        *stateIter = NULL;
    }

    eastl::vector<StateMachineState*> temp;
    temp.swap(m_stateList);
}

float StateMachine::GetTimeInState() const { return m_status.GetSecondsInCurState(); }

StateMachineState* StateMachine::FindStateById(int stateId)
{
    for (StateMachineState** stateIter = m_stateList.begin(); stateIter != m_stateList.end(); ++stateIter)
    {
        StateMachineState* pThis = *stateIter;
        if (pThis->GetStateId() == stateId)
            return pThis;
    }
    return NULL;
}

StateMachineState* StateMachine::FindState(const StateMachineState* pState)
{
    for (StateMachineState** stateIter = m_stateList.begin(); stateIter != m_stateList.end(); ++stateIter)
    {
        StateMachineState* pThis = *stateIter;
        if (pThis == pState)
            return pThis;
    }
    return NULL;
}

void StateMachine::SetState(StateMachineState* pState)
{
    m_status.SetState(pState);
    ResetReturnVal();
}

void StateMachine::PushStatus()
{
    StateMachineStatus* pStatus = new StateMachineStatus;
    *pStatus = m_status;
    m_statusStack.push(pStatus);
}

void StateMachine::PopStatus()
{
    StateMachineStatus* pStatus = m_statusStack.top();
    m_status = *pStatus;
    m_statusStack.pop();
    delete pStatus;
}

void StateMachineStatus::StatusReset()
{
    m_pCurState = NULL;
    m_pNextState = NULL;
    m_pLastState = NULL;
    m_pCallingState = NULL;
    m_fSecondsBeforeNextState = 0.0;
    m_fSecondsInCurState = 0.0;
}

void StateMachineStatus::SetState(StateMachineState* pState)
{
    if (pState == m_pCurState)
    {
        if (pState != NULL)
        {
            pState->ClearBaseCallFlag(kBaseCallReset, "Reset");
            pState->Reset();
            pState->CheckBaseCallFlag(kBaseCallReset, "Reset");
        }
        return;
    }

    if (m_pCurState != NULL)
    {
        m_pCurState->ClearBaseCallFlag(kBaseCallShutdown, "Shutdown");
        m_pCurState->Shutdown();
        m_pCurState->CheckBaseCallFlag(kBaseCallShutdown, "Shutdown");
    }

    m_pLastState = m_pCurState;
    m_pCurState = pState;

    if (pState != NULL)
    {
        pState->ClearBaseCallFlag(kBaseCallStartup, "Startup");
        m_pCurState->Startup();
        m_pCurState->CheckBaseCallFlag(kBaseCallStartup, "Startup");
        m_fSecondsInCurState = 0.0f;
    }
}

void StateMachineStatus::AddToSecondsBeforeNextState(float fSeconds)
{
    if (m_fSecondsBeforeNextState > 0.0f)
    {
        if ((m_fSecondsBeforeNextState += fSeconds) < 0.0f)
        {
            m_fSecondsBeforeNextState = 0.0f;
        }
    }
}

void StateMachineStatus::AddToSecondsInCurState(float fSeconds) { m_fSecondsInCurState += fSeconds; }

void StateMachineStatus::ShutdownCurState()
{
    if (m_pCurState != NULL)
    {
        m_pCurState->ClearBaseCallFlag(kBaseCallShutdown, "Shutdown");
        m_pCurState->Shutdown();
        m_pCurState->CheckBaseCallFlag(kBaseCallShutdown, "Shutdown");
        m_pCurState = NULL;
    }
}

void StateMachineStatus::UpdateCurState(float fDeltaSeconds)
{
    if (m_pCurState != NULL)
    {
        m_pCurState->ClearBaseCallFlag(kBaseCallUpdate, "Update");
        m_pCurState->Update(fDeltaSeconds);
        m_pCurState->CheckBaseCallFlag(kBaseCallUpdate, "Update");
    }
}

void StateMachineStatus::DrawCurState(ERC* pGraphicsState)
{
    if (m_pCurState != NULL)
    {
        m_pCurState->ClearBaseCallFlag(kBaseCallDraw, "Draw");
        m_pCurState->Draw(pGraphicsState);
        m_pCurState->CheckBaseCallFlag(kBaseCallDraw, "Draw");
    }
}

void StateMachineStatus::DrawTopmostCurState(ERC* pGraphicsState)
{
    if (m_pCurState != NULL)
    {
        m_pCurState->ClearBaseCallFlag(kBaseCallDrawTopmost, "DrawTopmost");
        m_pCurState->DrawTopmost(pGraphicsState);
        m_pCurState->CheckBaseCallFlag(kBaseCallDrawTopmost, "DrawTopmost");
    }
}

StateMachine* StateMachineManager::FindMachineById(int machineId)
{
    for (StateMachine** iMachine = m_machineList.begin(); iMachine != m_machineList.end(); ++iMachine)
    {
        StateMachine* pThis = *iMachine;
        if (pThis->GetMachineId() == machineId)
            return pThis;
    }
    return NULL;
}

StateMachine* StateMachineManager::FindMachine(const StateMachine* pMachine)
{
    for (StateMachine** iMachine = m_machineList.begin(); iMachine != m_machineList.end(); ++iMachine)
    {
        StateMachine* pThis = *iMachine;
        if (pThis == pMachine)
            return pThis;
    }
    return NULL;
}

void StateMachineManager::Startup() { s_pStateMachineManager = new StateMachineManager; }

void StateMachineManager::Shutdown()
{
    RemoveAllMachines();
    s_pStateMachineManager = NULL;
}

void StateMachineManager::UpdateMachine(float fDeltaSeconds)
{
    for (StateMachine** iMachine = m_machineList.begin(); iMachine != m_machineList.end(); ++iMachine)
    {
        (*iMachine)->Update(fDeltaSeconds);
    }
}

void StateMachineManager::UpdateMachines(float fDeltaSeconds)
{
    if (s_pStateMachineManager != NULL)
        s_pStateMachineManager->UpdateMachine(fDeltaSeconds);
}

void StateMachineManager::DrawMachine(ERC* pGraphicsState)
{
    for (StateMachine** iMachine = m_machineList.begin(); iMachine != m_machineList.end(); ++iMachine)
    {
        (*iMachine)->Draw(pGraphicsState);
    }
}

void StateMachineManager::DrawTopmostMachine(ERC* pGraphicsState)
{
    for (StateMachine** iMachine = m_machineList.begin(); iMachine != m_machineList.end(); ++iMachine)
    {
        (*iMachine)->DrawTopmost(pGraphicsState);
    }
}

void StateMachineManager::DrawMachines(ERC* pGraphicsState)
{
    StateMachineManager* pManager = s_pStateMachineManager;
    if (pManager != NULL)
        pManager->DrawMachine(pGraphicsState);
}

void StateMachineManager::DrawTopmostMachines(ERC* pGraphicsState)
{
    StateMachineManager* pManager = s_pStateMachineManager;
    if (pManager != NULL)
        pManager->DrawTopmostMachine(pGraphicsState);
}
