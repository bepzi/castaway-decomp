#include "target/game/statemachine/gamestate.h"
#include "target/game/global.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/cheats.h"

EGameState::~EGameState() {}

EGameStateMan::EGameStateMan() : m_gameStateList(true) { m_nliCurGame = NULL; }

EGameStateMan::~EGameStateMan() {}

void EGameStateMan::SetState(EGameStateId newState)
{
    NLIteratorPtrType* nli;
    EGameState* pState;
    for (nli = m_gameStateList.Head(); nli; nli = m_gameStateList.Next(nli))
    {
        pState = TNodeList<EGameState*>::GetData(nli);
        if (pState->GetState() == newState)
        {
            if (m_nliCurGame)
            {
                TNodeList<EGameState*>::GetData(m_nliCurGame)->Reset(newState);
            }
            m_nliCurGame = nli;
            _globals._curGameState = newState;
            pState->Init(_globals._curGameState);
            break;
        }
    }
}

void EGameStateMan::AddState(EGameState* pState)
{
    m_gameStateList.AddTail(pState);
    pState->m_pStateMan = this;
}

void EGameStateMan::KillState()
{
    if (m_nliCurGame)
    {
        SetState(EGameStateId(EGameStateId::kDummyMode));
    }
}

void EGameStateMan::DeleteAllStates()
{
    if (m_nliCurGame)
    {
        TNodeList<EGameState*>::GetData(m_nliCurGame)->Reset(EGameStateId::kNone);
    }
    m_nliCurGame = NULL;
    m_gameStateList.DeleteAll();
    _globals.Reset();
}

void EGameStateMan::Update()
{
    if (_globals.m_pCheats)
    {
        _globals.m_pCheats->Update();
    }

    EGameState* pState = TNodeList<EGameState*>::GetData(m_nliCurGame);
    pState->Update();
}

void EGameStateMan::Draw(ERC* prc) { TNodeList<EGameState*>::GetData(m_nliCurGame)->Draw(prc); }
