#include "target/game/iobject.h"
#include "target/game/statemachine/statemachineflow.h"

StateMachineFlow::eGameState StateMachineFlow::m_stateRequest = GAMESTATE_NONE;
StateMachineFlow::eGameState StateMachineFlow::m_stateCurrent = GAMESTATE_NONE;
StateMachineFlow::eGameState StateMachineFlow::m_stateLast = GAMESTATE_NONE;

StateMachineFlow::StateMachineFlow(int id, int type) : StateMachine(id, type) {}

StateMachineFlow::~StateMachineFlow() {}
