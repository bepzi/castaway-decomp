#ifndef TARGET_GAME_STATEMACHINE_GAMESTATE_H
#define TARGET_GAME_STATEMACHINE_GAMESTATE_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "target/game/global.h"
#include "common/base/core/e_nodelist.h"

class EGameState;
class EGameStateMan;
class ERC;
class NLIteratorPtrType;

class EGameState
{
public:
    virtual ~EGameState();
    virtual void Init(int) = 0;
    virtual void Update() = 0;
    virtual void Draw(ERC* prc) = 0;
    virtual void Reset(int) = 0;
    EGameState() { m_state = EGameStateId(EGameStateId::kNone); }
    void* operator new(size_t size) { return MainHeap()->CallocWrapper(1, size, 0); }

    void operator delete(void* ptr) { MainHeap()->Free(ptr); }

    EGameStateId GetState() { return m_state; }

    virtual void PauseAllSounds() {}

protected:
    EGameStateId m_state;
    EGameStateMan* m_pStateMan;

    friend class EGameStateMan;
};

class EGameStateMan
{
public:
    EGameStateMan();
    ~EGameStateMan();
    void SetState(EGameStateId newState);
    void AddState(EGameState* pState);
    void KillState();
    void DeleteAllStates();
    void Update();
    void Draw(ERC* prc);

private:
    NLIteratorPtrType* m_nliCurGame;
    TNodeList<EGameState*> m_gameStateList;

protected:
    EGameStateId m_NextState;
};

#endif
