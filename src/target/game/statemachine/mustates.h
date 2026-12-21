#ifndef TARGET_GAME_STATEMACHINE_MUSTATES_H
#define TARGET_GAME_STATEMACHINE_MUSTATES_H

#include "target/game/statemachine/statemachine.h"

class ERC;

enum eMUResult
{
    eMUResult_None = 0,
    eMUResult_Success = 1,
    eMUResult_Failed = 2,
    eMUResult_Quit = 3
};

class MUStateMachine : public StateMachine
{
public:
    enum StateId
    {
        kStateProcessRequests = 0,
        kStateLoadHouse = 1,
        kStateTransitionAutoSaveExisting = 2,
        kStateTransitionSaveExistingGame = 3
    };

    enum eMURequest
    {
        eMURequest_None = 0,
        eMURequest_loadHouse = 1,
        eMURequest_transitionAutoSaveExisting = 2,

        eMURequest_LAST
    };

public:
    virtual ~MUStateMachine() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    static MUStateMachine::eMURequest MURequest(MUStateMachine::eMURequest eRequest);
    static eMUResult MUPollForResult(MUStateMachine::eMURequest eRequest);
    MUStateMachine(int id, int tag) : StateMachine(id, tag) {}

    static eMUResult m_result;
    static MUStateMachine::eMURequest m_resultRequest;
    static MUStateMachine::eMURequest m_pendingRequest;
};

#endif
