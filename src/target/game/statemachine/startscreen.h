#ifndef TARGET_GAME_STATEMACHINE_STARTSCREEN_H
#define TARGET_GAME_STATEMACHINE_STARTSCREEN_H

#include "target/game/statemachine/statemachineflow.h"
#include "target/game/statemachine/statemachine.h"

class TheSimsStartScreenStateMachine : public StateMachine
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    TheSimsStartScreenStateMachine(int id, int tag) : StateMachine(id, tag) {}
};

#endif
