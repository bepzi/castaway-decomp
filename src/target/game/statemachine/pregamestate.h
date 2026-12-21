#ifndef TARGET_GAME_STATEMACHINE_PREGAMESTATE_H
#define TARGET_GAME_STATEMACHINE_PREGAMESTATE_H

#include "target/game/statemachine/thesims.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/statemachine/statemachine.h"

class ERC;
class LSMTarget;

class PreGameState : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    PreGameState(int id) : StateMachineState(id, -1) {}

private:
    unsigned int m_nASyncDatasetID;
};

class PreGameCreateAFamilyState : public CreateASimBaseState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    PreGameCreateAFamilyState(int id) : CreateASimBaseState(id) {}
};

class InLevelCreateASimState : public CreateASimBaseState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    InLevelCreateASimState(int id) : CreateASimBaseState(id) {}
};

class PreGameSetupState : public StateMachineFlow
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float dt);
    virtual void Draw(ERC*);
    PreGameSetupState(int id) : StateMachineFlow(id, 'FPSU') {}
};

class NeighborhoodState : public StateMachineFlow
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float dt);
    virtual void Draw(ERC*);
    NeighborhoodState(int id) : StateMachineFlow(id, 'NBHD') { m_pLSMTarget = NULL; }

private:
    LSMTarget* m_pLSMTarget;
    bool m_datasetLoading;
};

#endif
