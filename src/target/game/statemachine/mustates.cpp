#include "target/game/statemachine/mustates.h"
#include "target/game/simsmemcardwrap.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "common/engine/utility/e_memorycard.h"

class MUStatesProcessRequests : public StateMachineState
{
public:
    enum eReturnOperation
    {
        eReturnOperation_None = 0,

        eReturnOperation_LAST
    };

public:
    virtual ~MUStatesProcessRequests();
    virtual void Update(float fDeltaSeconds);
    MUStatesProcessRequests(int id);

    MUStatesProcessRequests::eReturnOperation m_returnOperation;
};

class MUStatesLoadHouse : public StateMachineState
{
public:
    enum eReturnOperation
    {
        eReturnOperation_None = 0,
        eReturnOperation_halfTime = 1,
        eReturnOperation_loadInfo = 2,
        eReturnOperation_2ndHalfTime = 3,
        eReturnOperation_retryError = 4,

        eReturnOperation_LAST
    };

public:
    virtual ~MUStatesLoadHouse();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC*);
    MUStatesLoadHouse(int id);

    MUStatesLoadHouse::eReturnOperation m_returnOperation;
    float m_fMinimumDisplayTime;
};

class MUStatesTransitionAutoSaveExisting : public StateMachineState
{
public:
    enum eReturnOperation
    {
        eReturnOperation_None = 0,
        eReturnOperation_saveNewGame = 1,
        eReturnOperation_saveFailed = 2,
        eReturnOperation_yesOrQuit = 3,

        eReturnOperation_LAST
    };

public:
    virtual ~MUStatesTransitionAutoSaveExisting();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    MUStatesTransitionAutoSaveExisting(int id);

    MUStatesTransitionAutoSaveExisting::eReturnOperation m_returnOperation;
};

class MUStatesTransitionSaveExistingGame : public StateMachineState
{
public:
    enum eReturnOperation
    {
        eReturnOperation_None = 0,
        eReturnOperation_saveFailedOk = 1,
        eReturnOperation_retryError = 2,

        eReturnOperation_LAST
    };

public:
    virtual ~MUStatesTransitionSaveExistingGame();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC*);
    MUStatesTransitionSaveExistingGame(int id);

    MUStatesTransitionSaveExistingGame::eReturnOperation m_returnOperation;
    float m_minimumDisplayTime;
};

eMUResult MUStateMachine::m_result;
MUStateMachine::eMURequest MUStateMachine::m_resultRequest;
MUStateMachine::eMURequest MUStateMachine::m_pendingRequest;

void MUStatesProcessRequests::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    int iRetVal = GetStateMachine()->GetReturnVal();
    if (iRetVal == kReturnNone)
    {
        m_returnOperation = eReturnOperation_None;
    }
    else if (iRetVal == kReturnSuccess)
    {
        MUStateMachine::m_result = eMUResult_Success;
        StateMachineManager::GetManager()->FindMachineById('SIMS')->UnpauseUpdate();
        GetStateMachine()->ResetReturnVal();
        return;
    }
    else if (iRetVal == kReturnFailed)
    {
        MUStateMachine::m_result = eMUResult_Failed;
        StateMachineManager::GetManager()->FindMachineById('SIMS')->UnpauseUpdate();
        GetStateMachine()->ResetReturnVal();
        return;
    }

    if (MUStateMachine::m_pendingRequest == MUStateMachine::eMURequest_None)
    {
        return;
    }
    if (MUStateMachine::m_pendingRequest >= MUStateMachine::eMURequest_LAST)
    {
        return;
    }

    MUStateMachine::m_resultRequest = MUStateMachine::m_pendingRequest;
    MUStateMachine::m_pendingRequest = MUStateMachine::eMURequest_None;
    StateMachineManager::GetManager()->FindMachineById('SIMS')->PauseUpdate();

    switch (MUStateMachine::m_resultRequest)
    {
        case MUStateMachine::eMURequest_loadHouse:
            OwnerCallState(MUStateMachine::kStateLoadHouse);
            break;
        case MUStateMachine::eMURequest_transitionAutoSaveExisting:
            StateMachineManager::GetManager()->FindMachineById('SIMS')->UnpauseUpdate();
            OwnerCallState(MUStateMachine::kStateTransitionAutoSaveExisting);
            break;
    }
}

void MUStatesLoadHouse::Reset()
{
    StateMachineState::Reset();
    m_returnOperation = eReturnOperation_None;
}

void MUStatesLoadHouse::Draw(ERC* p0) { StateMachineState::Draw(p0); }

static const float kLoadHouseDisplayTime = 0.01f;
static const float kLoadHouseHalfTime = 0.005f;

void MUStatesLoadHouse::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    int iRetVal = GetStateMachine()->GetReturnVal();
    if (iRetVal == kReturnNone)
    {
        if (m_returnOperation == eReturnOperation_None)
        {
            m_returnOperation = eReturnOperation_halfTime;
            m_fMinimumDisplayTime = kLoadHouseDisplayTime;
        }
        else if (m_returnOperation == eReturnOperation_halfTime)
        {
            m_fMinimumDisplayTime -= fDeltaSeconds;
            if (m_fMinimumDisplayTime > kLoadHouseHalfTime) {}
            else
            {
                m_returnOperation = eReturnOperation_loadInfo;
            }
        }
        else if (m_returnOperation == eReturnOperation_loadInfo)
        {
            SimsMemCardWrap::LoadHouse(_globals._pCurHouse->GetLotNum());
            m_returnOperation = eReturnOperation_2ndHalfTime;
        }
        else if (m_returnOperation == eReturnOperation_2ndHalfTime)
        {
            m_fMinimumDisplayTime -= fDeltaSeconds;
            if (m_fMinimumDisplayTime > 0.0f) {}
            else
            {
                GetStateMachine()->ReturnFromState(kReturnSuccess);
            }
        }
    }
    else if (iRetVal == kReturnFailed) {}
    else if (iRetVal == kReturnSuccess)
    {
        if (m_returnOperation == eReturnOperation_retryError)
        {
            m_returnOperation = eReturnOperation_None;
            GetStateMachine()->ResetReturnVal();
        }
    }
}

void MUStatesTransitionAutoSaveExisting::Reset() { StateMachineState::Reset(); }

void MUStatesTransitionAutoSaveExisting::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    int iRetVal = GetStateMachine()->GetReturnVal();
    if (iRetVal == kReturnNone)
    {
        OwnerCallState(MUStateMachine::kStateTransitionSaveExistingGame);
        m_returnOperation = eReturnOperation_saveNewGame;
    }
    else if (iRetVal == kReturnSuccess)
    {
        if (m_returnOperation == eReturnOperation_saveNewGame)
        {
            GetStateMachine()->ReturnFromState(kReturnSuccess);
        }
        else if (m_returnOperation == eReturnOperation_saveFailed || m_returnOperation == eReturnOperation_yesOrQuit)
        {
            GetStateMachine()->ResetReturnVal();
        }
    }
}

void MUStatesTransitionSaveExistingGame::Reset()
{
    StateMachineState::Reset();
    m_returnOperation = eReturnOperation_None;
}

void MUStatesTransitionSaveExistingGame::Draw(ERC* p0) { StateMachineState::Draw(p0); }

void MUStatesTransitionSaveExistingGame::Update(float fDeltaSeconds)
{
    StateMachineState::Update(fDeltaSeconds);
    int iRetVal = GetStateMachine()->GetReturnVal();
    if (iRetVal == kReturnNone)
    {
        if (m_returnOperation == eReturnOperation_None)
        {
            MemoryDevicePort_t port(DEVICE_CACHE, SAVENUM_EXCLUSIVE);
            SimsMemCardWrap::SaveGame(port, false);
            GetStateMachine()->ReturnFromState(kReturnSuccess);
        }
    }
    else if (iRetVal == kReturnFailed) {}
    else if (iRetVal == kReturnSuccess)
    {
        if (m_returnOperation == eReturnOperation_saveFailedOk)
        {
            GetStateMachine()->ReturnFromState(kReturnFailed);
        }
        else if (m_returnOperation == eReturnOperation_retryError)
        {
            m_returnOperation = eReturnOperation_None;
            GetStateMachine()->ResetReturnVal();
        }
    }
}

void MUStateMachine::Startup()
{
    SimsMemCardWrap::Init();
    StateMachine::Startup();
    AddState(new MUStatesProcessRequests(kStateProcessRequests));
    AddState(new MUStatesLoadHouse(kStateLoadHouse));
    AddState(new MUStatesTransitionAutoSaveExisting(kStateTransitionAutoSaveExisting));
    AddState(new MUStatesTransitionSaveExistingGame(kStateTransitionSaveExistingGame));
    Reset();
}

MUStatesTransitionSaveExistingGame::MUStatesTransitionSaveExistingGame(int id) : StateMachineState(id, -1) {}

MUStatesTransitionAutoSaveExisting::MUStatesTransitionAutoSaveExisting(int id) : StateMachineState(id, -1) {}

MUStatesLoadHouse::MUStatesLoadHouse(int id) : StateMachineState(id, -1) {}

MUStatesProcessRequests::MUStatesProcessRequests(int id) : StateMachineState(id, -1) {}

void MUStateMachine::Shutdown()
{
    StateMachine::Shutdown();
    DeleteAllStates();
}

void MUStateMachine::Reset()
{
    StateMachine::Reset();
    SetNextState(kStateProcessRequests, 0.0f);
}

void MUStateMachine::Update(float fDeltaSeconds) { StateMachine::Update(fDeltaSeconds); }

void MUStateMachine::Draw(ERC* prc)
{
    if (_gd.m_bPreDrawStatus)
    {
        StateMachine::Draw(prc);
    }
}

MUStateMachine::eMURequest MUStateMachine::MURequest(MUStateMachine::eMURequest eRequest)
{
    MUStateMachine::eMURequest rc = eMURequest_None;
    if (m_pendingRequest == eMURequest_None && eRequest > eMURequest_None && eRequest < eMURequest_LAST)
    {
        m_pendingRequest = eRequest;
        rc = eRequest;
        m_result = eMUResult_None;
        m_resultRequest = eMURequest_None;
    }
    return rc;
}

eMUResult MUStateMachine::MUPollForResult(MUStateMachine::eMURequest eRequest)
{
    eMUResult result = eMUResult_None;
    if (m_resultRequest == eRequest)
    {
        result = m_result;
    }
    return result;
}

MUStatesProcessRequests::~MUStatesProcessRequests() {}

MUStatesLoadHouse::~MUStatesLoadHouse() {}

MUStatesTransitionAutoSaveExisting::~MUStatesTransitionAutoSaveExisting() {}

MUStatesTransitionSaveExistingGame::~MUStatesTransitionSaveExistingGame() {}
