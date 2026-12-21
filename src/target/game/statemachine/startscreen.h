#ifndef TARGET_GAME_STATEMACHINE_STARTSCREEN_H
#define TARGET_GAME_STATEMACHINE_STARTSCREEN_H

#include "target/game/statemachine/statemachineflow.h"
#include "common/base/core/e_vec2.h"
#include "target/game/statemachine/statemachine.h"

class ERC;
class ERShader;
class EWindow;

class TheSimsStartScreenStateMachine : public StateMachine
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    TheSimsStartScreenStateMachine(int id, int tag) : StateMachine(id, tag) {}
};

class StartScreenVars
{
public:
    void Startup();
    void Shutdown();
    void Reset();
    void Update(float fDeltaSeconds);
    void DrawPressStart(ERC* prc) const;
    StartScreenVars();

    float m_fStartDoneTime;
    float m_fStartTimeout;
    float m_fFlashTimer;
    bool m_bDrawPrompt;
    EVec2 m_vBarPos;
    float m_fBarWidth;
    float m_fHighestProgress;
    EWindow* m_pClipWin;
    bool m_bDrawFirstTime;
    bool m_bMovieNeedsFading;
    bool m_bDelayStart;
    bool m_bAttractMode;
    float m_pressStartDelayTimer;
};

class StartScreenStartState : public StateMachineFlow
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    StartScreenStartState(int id);

private:
    ERShader* m_pBg;
    ERShader* m_pLogo;
};

#endif
