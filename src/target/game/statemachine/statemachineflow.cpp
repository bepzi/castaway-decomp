#include "target/game/statemachine/statemachineflow.h"

StateMachineFlow::eGameState StateMachineFlow::m_stateRequest;
StateMachineFlow::eGameState StateMachineFlow::m_stateCurrent;
StateMachineFlow::eGameState StateMachineFlow::m_stateLast;

StateMachineFlow::StateMachineFlow(int id, int type) : StateMachine(id, type) {}

StateMachineFlow::~StateMachineFlow() {}
