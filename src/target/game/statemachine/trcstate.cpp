#include "common/engine/wii/e_wiictrlmanager.h"
#include "target/game/statemachine/trcstate.h"
#include "target/game/statemachine/mustates.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "common/engine/core/e_engine.h"
#include "target/game/global.h"
#include "target/game/ui/targets/trctarget.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/utility/e_ctrl.h"
#include <string.h>
#include <revolution/wpad.h>

class TRCReadyState : public StateMachineState
{
public:
    TRCReadyState(int id);
};

class TRCDelayState : public StateMachineState
{
public:
    TRCDelayState(int id);
};

class TRCCoreDisconnectState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    TRCCoreDisconnectState(int id);
};

class TRCNunchukReconnectState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    TRCNunchukReconnectState(int id);

private:
    EController* m_pCtrl;
    unsigned int m_filterId;
};

class TRCNunchukDisconnectState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float);
    TRCNunchukDisconnectState(int id);
};

class TRCBatteryLowState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    TRCBatteryLowState(int id);
};

static const unsigned int kBatteryCheckTimeout = 15;
static const unsigned int kBatteryRecheckTimeout = 300;
static const float kNunchukCheckTimeout = 3.0f;

static unsigned int s_batteryTimeout = kBatteryCheckTimeout;
static unsigned int s_delayTimeout;

static bool IsTRCShowing()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    return !pUISM->IsUIScreenUnloaded(UIScreenID_TRC) && !pUISM->IsUIScreenMarkedForUnloading(UIScreenID_TRC);
}

void TRCStateMachine::Startup()
{
    StateMachine::Startup();
    memset(mControllerStatus, 0, sizeof(mControllerStatus));
    EnableNotification(PAD_DATA_TYPE_CORE, 0);
    EnableNotification(PAD_DATA_TYPE_NUNCHUK, 0);

    AddState(new TRCReadyState(kStateReady));
    AddState(new TRCDelayState(kStateDelay));
    AddState(new TRCCoreDisconnectState(kStateCoreDisconnect));
    AddState(new TRCNunchukDisconnectState(kStateNunchukDisconnect));
    AddState(new TRCNunchukReconnectState(kStateNunchukReconnect));
    AddState(new TRCBatteryLowState(kStateBatteryLow));
    SetNextState(kStateReady, 0.0f);
}

TRCBatteryLowState::TRCBatteryLowState(int id) : StateMachineState(id, -1) {}

TRCNunchukReconnectState::TRCNunchukReconnectState(int id) : StateMachineState(id, -1)
{ m_pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex()); }

TRCNunchukDisconnectState::TRCNunchukDisconnectState(int id) : StateMachineState(id, -1) {}

TRCCoreDisconnectState::TRCCoreDisconnectState(int id) : StateMachineState(id, -1) {}

TRCDelayState::TRCDelayState(int id) : StateMachineState(id, -1) {}

TRCReadyState::TRCReadyState(int id) : StateMachineState(id, -1) {}

void TRCStateMachine::Shutdown()
{
    StateMachine::Shutdown();
    DeleteAllStates();
}

void TRCStateMachine::Reset()
{
    StateMachine::Reset();
    s_batteryTimeout = kBatteryCheckTimeout;
    m_checkBatteryDelay = 0.0f;
    m_checkNunchukDelay = 0.0f;
    SetNextState(kStateReady, 0.0f);
}

void TRCStateMachine::Update(float fDeltaSeconds)
{
    if (LoadingScreenStateMachine::IsFadingIn())
    {
        if (_globals.m_pTRCTarget && _globals.m_pTRCTarget->IsShowing())
        {
            SetNextState(kStateReady, 0.0f);
        }
        return;
    }

    if (!IsEnabled())
    {
        return;
    }

    StateMachine::Update(fDeltaSeconds);
    m_checkBatteryDelay += _dt;
    m_checkNunchukDelay += _dt;

    bool bDialogPending = _globals.m_pG2DTarget->HasPendingTransition();
    if (bDialogPending)
    {
        return;
    }

    if (GetCurStateId() == kStateDelay)
    {
        if (GetTimeInState() > s_delayTimeout)
        {
            s_delayTimeout = 0;
            SetNextState(kStateReady, 0.0f);
        }
    }
    else
    {
        UpdateControllers(0);
    }
}

void TRCStateMachine::UpdateControllers(int control)
{
    mPadType = WPAD_DEV_NOT_FOUND;
    s32 wpadResult = WPADProbe(control, &mPadType);
    if (wpadResult == WPAD_ERR_NONE)
    {
        _WiiPadInfo* pInfo = EWiiControllerManager::GetWPADInfo(control);
        mControllerStatus[control].vitalStats = *pInfo;

        bool bNotifyCore = GetNotificationEnabled(PAD_DATA_TYPE_CORE, control);
        bool bCoreConnected = mControllerStatus[control].coreConnected;
        mControllerStatus[control].coreConnected = true;
        if (bNotifyCore && !bCoreConnected)
        {
            SetNextState(kStateReady, 0.0f);
            m_checkBatteryDelay = 0.0f;
            m_checkNunchukDelay = 0.0f;
        }

        bCoreConnected = GetCurStateId() == kStateReady && bNotifyCore && m_checkBatteryDelay > s_batteryTimeout;
        bool bBatteryLow = mControllerStatus[control].vitalStats.battery < PAD_BATTERY_LEVEL_MEDIUM;
        if (bCoreConnected && bBatteryLow)
        {
            SetNextState(kStateBatteryLow, 0.0f);
            m_checkBatteryDelay = 0.0f;
            s_batteryTimeout = kBatteryRecheckTimeout;
        }
        else if (!bBatteryLow)
        {
            s_batteryTimeout = kBatteryCheckTimeout;
        }

        bool bNunChukConnected = mPadType == WPAD_DEV_FREESTYLE;
        bCoreConnected = GetCurStateId() == kStateReady && GetNotificationEnabled(PAD_DATA_TYPE_NUNCHUK, control) &&
                         m_checkNunchukDelay > kNunchukCheckTimeout;
        GetNotificationEnabled(PAD_DATA_TYPE_UNKNOWN4, control);
        GetNotificationEnabled(PAD_DATA_TYPE_UNKNOWN0, control);

        if (bCoreConnected && !bNunChukConnected)
        {
            SetNextState(kStateNunchukDisconnect, 0.0f);
        }
        else if (bNunChukConnected && GetCurStateId() == kStateNunchukDisconnect)
        {
            SetNextState(kStateNunchukReconnect, 0.0f);
        }

        mControllerStatus[control].extensionType = mPadType;
        mControllerStatus[control].extensionConnected = true;
        if (mPadType == WPAD_DEV_CORE)
        {
            mControllerStatus[control].extensionConnected = false;
        }
    }
    else if (wpadResult == WPAD_ERR_NO_CONTROLLER)
    {
        bool bNotifyCore = GetNotificationEnabled(PAD_DATA_TYPE_CORE, control);
        bool bCurrentStateIsDisconnect = GetCurStateId() == kStateCoreDisconnect;
        if (bNotifyCore && !bCurrentStateIsDisconnect)
        {
            mControllerStatus[control].coreConnected = false;
            SetNextState(kStateCoreDisconnect, 0.0f);
        }
    }
}

void TRCStateMachine::EnableNotification(_PADDataType eType, long nController)
{ mControllerStatus[nController].typeNotification |= 1 << eType; }

void TRCStateMachine::DisableNotification(_PADDataType eType, long nController)
{ mControllerStatus[nController].typeNotification &= ~(1 << eType); }

bool TRCStateMachine::GetNotificationEnabled(_PADDataType eType, long nController)
{ return (1 << eType) & mControllerStatus[nController].typeNotification; }

inline void TRCCoreDisconnectState::Startup()
{
    StateMachineState::Startup();
    if (IsTRCShowing())
    {
        _globals.m_pTRCTarget->HideDialog(PAD_DATA_TYPE_UNKNOWN0, 0);
    }
    _globals.m_pTRCTarget->ShowCoreDialog(0);
}

inline void TRCCoreDisconnectState::Shutdown()
{
    StateMachineState::Shutdown();
    if (_globals.m_pTRCTarget->IsShowing())
    {
        _globals.m_pTRCTarget->HideDialog(PAD_DATA_TYPE_CORE, 0);
    }
}

inline void TRCNunchukReconnectState::Startup()
{
    StateMachineState::Startup();
    m_filterId = m_pCtrl->AddFilter(E_BTN_ALL_MASK, "TRCNunchukReconnectState", EController::kDefaultFilterPriority);
}

inline void TRCNunchukReconnectState::Shutdown()
{
    StateMachineState::Shutdown();
    _globals.m_pTRCTarget->HideDialog(PAD_DATA_TYPE_NUNCHUK, 0);
    m_pCtrl->RemoveFilter(m_filterId);
}

inline void TRCNunchukReconnectState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (!IsTRCShowing())
    {
        OwnerSetNextState(TRCStateMachine::kStateReady, 0.0f);
    }
}

inline void TRCNunchukDisconnectState::Startup()
{
    StateMachineState::Startup();
    if (_globals.m_pVibrate)
    {
        _globals.m_pVibrate->StopAllVibration();
    }
    if (!_globals.m_pTRCTarget->IsShowing())
    {
        _globals.m_pTRCTarget->ShowExtensionDialog(PAD_DATA_TYPE_NUNCHUK, 0);
    }
}

inline void TRCNunchukDisconnectState::Shutdown()
{
    StateMachineState::Shutdown();
    _globals.m_pTRCTarget->HideDialog(PAD_DATA_TYPE_NUNCHUK, 0);
}

inline void TRCNunchukDisconnectState::Update(float p0) { StateMachineState::Update(p0); }

inline void TRCBatteryLowState::Startup()
{
    StateMachineState::Startup();
    _globals.m_pTRCTarget->ShowBatteryLowDialog(0);
}

inline void TRCBatteryLowState::Shutdown()
{
    StateMachineState::Shutdown();
    if (IsTRCShowing())
    {
        _globals.m_pTRCTarget->HideDialog(PAD_DATA_TYPE_UNKNOWN0, 0);
    }
}

inline void TRCBatteryLowState::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    if (!IsTRCShowing())
    {
        OwnerSetNextState(TRCStateMachine::kStateReady, 0.0f);
    }
}

void TRCStateMachine::Monitor(bool enable, unsigned int delay)
{
    StateMachine* pTRCStateMachine = StateMachineManager::GetManager()->FindMachineById('TRCS');
    if (enable)
    {
        pTRCStateMachine->Enable();
    }
    else
    {
        pTRCStateMachine->Disable();
    }

    if (delay)
    {
        s_delayTimeout = delay;
        pTRCStateMachine->SetNextState(kStateDelay, 0.0f);
    }
}
