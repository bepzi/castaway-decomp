#ifndef TARGET_GAME_STATEMACHINE_TRCSTATE_H
#define TARGET_GAME_STATEMACHINE_TRCSTATE_H

#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/wii/e_wiipadinfo.h"
#include "target/game/statemachine/statemachine.h"
#include <revolution/wpad.h>

class EController;

struct ControllerStatus
{
    _WiiPadInfo vitalStats;
    bool coreConnected;
    unsigned int typeNotification;
    unsigned long extensionType;
    bool extensionConnected;
    unsigned int userTypeNotified;
};

class TRCStateMachine : public StateMachine
{
public:
    enum StateId
    {
        kStateReady = 0,
        kStateDelay = 1,
        kStateCoreDisconnect = 2,
        kStateNunchukDisconnect = 3,
        kStateNunchukReconnect = 4,
        kStateBatteryLow = 5
    };

public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    void UpdateControllers(int control);
    void EnableNotification(_PADDataType eType, long nController);
    void DisableNotification(_PADDataType eType, long nController);
    bool GetNotificationEnabled(_PADDataType eType, long nController);
    static void Monitor(bool enable, unsigned int delay);
    TRCStateMachine(int id, int tag) : StateMachine(id, tag)
    {
        m_checkBatteryDelay = 0.0f;
        m_checkNunchukDelay = 0.0f;
        mPadType = WPAD_DEV_NOT_FOUND;
    }

    u32 GetPadType() const { return mPadType; }

private:
    float m_checkBatteryDelay;
    float m_checkNunchukDelay;
    ControllerStatus mControllerStatus[EControllerManager::kMaxControllers];
    u32 mPadType;
};

#endif
