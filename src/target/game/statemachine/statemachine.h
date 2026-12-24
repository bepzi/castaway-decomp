#ifndef TARGET_GAME_STATEMACHINE_STATEMACHINE_H
#define TARGET_GAME_STATEMACHINE_STATEMACHINE_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include <EASTL/stack.h>

class ERC;
class StateMachine;
class StateMachineManager;
class StateMachineState;

class StateMachineState
{
public:
    enum ReturnVal
    {
        kReturnNone = 0,
        kReturnFailed = 1,
        kReturnSuccess = 2
    };

    enum StateFlag
    {
        kFlagValidateHeapCheck = 1 << 0,
        kFlagAutoTestLog = 1 << 1
    };

    StateMachineState(int stateId, int nextStateId)
        : m_stateId(stateId)
        , m_nextStateId(nextStateId)
        , m_parentStateMachine(NULL)
        , m_stage(-1)
        , m_bitFlags(0)
        , m_bStateChangeDoesUpdate(true)
    {
    }
    virtual ~StateMachineState() {}
    virtual void Startup() {}
    virtual void Shutdown() {}
    virtual void Reset() {}
    virtual void Update(float) {}
    virtual void Draw(ERC*) {}
    virtual void DrawTopmost(ERC*) {}
    void OwnerSetNextState(int stateId, float delay);
    void OwnerCallState(int stateId);
    void OwnerReturnFromState(int returnVal);
    int OwnerGetReturnVal() const;
    void OwnerResetReturnVal();
    int GetStateId() const { return m_stateId; }
    StateMachine* GetStateMachine() { return m_parentStateMachine; }
    void SetStage(int stage) { m_stage = stage; }
    void NextStage(int stage) { m_stage += stage; }
    int GetStage() const { return m_stage; }
    bool EnableValidateHeapCheck(bool bEnable)
    {
        if (bEnable)
            return SetFlag(kFlagValidateHeapCheck) != 0;
        return UnsetFlag(kFlagValidateHeapCheck) != 0;
    }
    bool EnableAutoTestLog(bool bEnable)
    {
        if (bEnable)
            return SetFlag(kFlagAutoTestLog) != 0;
        return UnsetFlag(kFlagAutoTestLog) != 0;
    }
    unsigned int SetFlag(unsigned int flag)
    {
        unsigned int bitFlags = m_bitFlags;
        m_bitFlags |= flag;
        return bitFlags;
    }
    unsigned int UnsetFlag(unsigned int flag)
    {
        unsigned int bitFlags = m_bitFlags;
        m_bitFlags &= ~flag;
        return bitFlags;
    }

    void ClearBaseCallFlag(unsigned int, const char*) const {}

    void CheckBaseCallFlag(unsigned int, const char*) {}

private:
    friend class StateMachine;

    int m_stateId;
    int m_nextStateId;
    StateMachine* m_parentStateMachine;
    int m_stage;
    unsigned int m_bitFlags;

protected:
    bool m_bStateChangeDoesUpdate;
};

class StateMachineStatus
{
public:
    void StatusReset();
    void SetState(StateMachineState* pState);
    void AddToSecondsBeforeNextState(float fSeconds);
    void AddToSecondsInCurState(float fSeconds);
    void ShutdownCurState();
    void UpdateCurState(float fDeltaSeconds);
    void DrawCurState(ERC* pGraphicsState);
    void DrawTopmostCurState(ERC* pGraphicsState);
    StateMachineStatus()
        : m_pCurState(NULL)
        , m_pNextState(NULL)
        , m_pLastState(NULL)
        , m_pCallingState(NULL)
        , m_fSecondsBeforeNextState(0.0f)
        , m_fSecondsInCurState(0.0f)
    {
    }
    ~StateMachineStatus() {}

    StateMachineState* GetCurState() const { return m_pCurState; }

    StateMachineState* GetLastState() const { return m_pLastState; }

    StateMachineState* GetCallingState() const { return m_pCallingState; }

    void SetCallingState(StateMachineState* pState) { m_pCallingState = pState; }

    float GetSecondsInCurState() const { return m_fSecondsInCurState; }

    void SetNextState(StateMachineState* pState, float fSeconds)
    {
        m_pNextState = pState;
        m_fSecondsBeforeNextState = fSeconds;
    }

private:
    friend class StateMachine;

    StateMachineState* m_pCurState;
    StateMachineState* m_pNextState;
    StateMachineState* m_pLastState;
    StateMachineState* m_pCallingState;
    float m_fSecondsBeforeNextState;
    float m_fSecondsInCurState;
};

class StateMachine : public StateMachineState
{
public:
    StateMachine(int stateId, int machId)
        : StateMachineState(stateId, -1)
        , m_machineId(machId)
        , m_parentStateMachineManager(NULL)
        , m_bPauseUpdate(false)
        , m_fDeltaSeconds(0.0f)
        , m_pPendingCall(NULL)
        , m_bPendingReturn(false)
        , m_iPendingReturnVal(kReturnNone)
        , m_iReturnVal(kReturnNone)
        , m_bEnabled(true)
    {
    }
    virtual ~StateMachine() {}
    virtual void Startup() { StateMachineState::Startup(); }
    virtual void Shutdown()
    {
        m_status.ShutdownCurState();
        StateMachineState::Shutdown();
    }
    virtual void Reset() { StateMachineState::Reset(); }
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* pGraphicsState);
    virtual void DrawTopmost(ERC* pGraphicsState);
    void SetNextState(int stateId, float fSecondsBeforeNextState);
    void CallState(int stateId);
    void ReturnFromState(int returnVal);
    int GetCurStateId() const;
    int GetCurStateStage() const;
    int GetPushedStateId() const;
    int GetLastStateId() const;
    int GetCallingStateId() const;
    StateMachineState* AddState(StateMachineState* pState);
    void RemoveAllStates();
    void DeleteAllStates();
    float GetTimeInState() const;
    StateMachineState* FindStateById(int stateId);
    StateMachineState* FindState(const StateMachineState* pState);
    void SetState(StateMachineState* pState);
    void PushStatus();
    void PopStatus();
    int GetMachineId() const { return m_machineId; }
    float GetFrameDeltaTime() const { return m_fDeltaSeconds; }
    int GetReturnVal() const { return m_iReturnVal; }
    void ResetReturnVal() { m_iReturnVal = kReturnNone; }
    void Enable() { m_bEnabled = true; }
    void Disable() { m_bEnabled = false; }
    void PauseUpdate() { m_bPauseUpdate = true; }
    void UnpauseUpdate() { m_bPauseUpdate = false; }
    bool IsEnabled() const { return m_bEnabled; }
    bool IsPausedUpdate() const { return m_bPauseUpdate; }

private:
    friend class StateMachineManager;

    int m_machineId;
    StateMachineManager* m_parentStateMachineManager;
    bool m_bPauseUpdate;
    float m_fDeltaSeconds;
    eastl::vector<StateMachineState*> m_stateList;
    StateMachineStatus m_status;
    eastl::stack<StateMachineStatus*, eastl::vector<StateMachineStatus*, eastl::allocator> > m_statusStack;
    StateMachineState* m_pPendingCall;
    bool m_bPendingReturn;
    int m_iPendingReturnVal;
    int m_iReturnVal;
    bool m_bEnabled;
};

class StateMachineManager
{
public:
    StateMachine* FindMachineById(int machineId);
    StateMachine* FindMachine(const StateMachine* pMachine);
    static void Startup();
    static void Shutdown();
    void UpdateMachine(float fDeltaSeconds);
    static void UpdateMachines(float fDeltaSeconds);
    void DrawMachine(ERC* pGraphicsState);
    void DrawTopmostMachine(ERC* pGraphicsState);
    static void DrawMachines(ERC* pGraphicsState);
    static void DrawTopmostMachines(ERC* pGraphicsState);
    StateMachineManager() {}
    StateMachine* AddMachine(StateMachine* pMachine)
    {
        if (pMachine != NULL && s_pStateMachineManager != NULL && s_pStateMachineManager->FindMachine(pMachine) == NULL)
        {
            s_pStateMachineManager->m_machineList.push_back(pMachine);
            pMachine->m_parentStateMachineManager = this;
            pMachine->Startup();
        }
        return pMachine;
    }
    static void RemoveAllMachines()
    {
        if (s_pStateMachineManager != NULL)
        {
            eastl::vector<StateMachine*> temp;
            temp.swap(s_pStateMachineManager->m_machineList);
        }
    }
    static StateMachineManager* GetManager() { return s_pStateMachineManager; }

private:
    eastl::vector<StateMachine*> m_machineList;

    static StateMachineManager* s_pStateMachineManager;
};

#endif
