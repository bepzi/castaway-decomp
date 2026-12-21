#ifndef TARGET_GAME_STATEMACHINE_URBZMODE_H
#define TARGET_GAME_STATEMACHINE_URBZMODE_H

#include "target/game/statemachine/statemachine.h"

class UrbzModeNewGameState : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    UrbzModeNewGameState(int id) : StateMachineState(id, -1) {}
};

#endif
