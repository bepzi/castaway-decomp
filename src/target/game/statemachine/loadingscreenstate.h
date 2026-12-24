#ifndef TARGET_GAME_STATEMACHINE_LOADINGSCREENSTATE_H
#define TARGET_GAME_STATEMACHINE_LOADINGSCREENSTATE_H

#include "target/game/statemachine/statemachine.h"
#include "target/game/loadingscreen.h"
#include "target/game/fader.h"

class CLoadingScreen;
class ERC;
class TIRTarget;

class LoadingScreenStateMachine : public StateMachine
{
public:
    enum StateId
    {
        kStateWaitingForLoad = 0,
        kStateUpdate = 1,
        kStateIrisTransitionIn = 2,
        kStateIrisTransitionOut = 3
    };

public:
    virtual ~LoadingScreenStateMachine();
    virtual void Startup();
    virtual void Update(float fDeltaSeconds);
    CLoadingScreen* GetLoadingScreen() { return m_pLoadingScreen; }
    void LoadStarted() { m_startLoad = false; }
    bool IsLoadComplete() { return m_finishLoad; }
    static LoadingScreenStateMachine* GetSingleton() { return s_pSM; }
    static bool IsFadingIn() { return GetSingleton()->m_startLoad; }
    static bool IsFadedIn() { return GetSingleton()->IsIrisTransitionInComplete(); }
    static bool IsFadingOut() { return GetSingleton()->IsIrisTransitionInProgress(); }
    static bool IsFadedOut() { return GetSingleton()->IsIrisTransitionOutComplete(); }
    void LoadFinished() { m_finishLoad = true; }
    bool IsIrisTransitionInComplete();
    bool IsIrisTransitionOutComplete();
    void IrisTransitionIn();
    void IrisTransitionOut();
    bool IsIrisTransitionInProgress();
    bool IsIrisLoaded();
    LoadingScreenStateMachine(int id, int type);
    void CreateLoadingScreen(const char* pLoadMessage);
    void DeleteLoadingScreen();
    void CreateIris();
    void DeleteIris();
    bool IsReadyToLoad() const;
    bool IsLoading() const;
    void StartLoad(CLoadingScreen::eLoadingScreenMode eMode, const char* pLoadMessage);
    static void StartingLoad(CLoadingScreen::eLoadingScreenMode eMode);
    static void LoadFinishing();
    static bool LoadInProgress();

    static LoadingScreenStateMachine* s_pSM;

private:
    CLoadingScreen* m_pLoadingScreen;
    CLoadingScreen::eLoadingScreenMode m_mode;
    TIRTarget* m_pIrisTransition;
    bool m_startLoad;
    bool m_finishLoad;
    bool m_irisTransitionInComplete;
    bool m_irisTransitionOutComplete;
    Fader m_fader;
};

class LoadingScreenWaitingForLoadState : public StateMachineState
{
public:
    virtual void Update(float fDeltaSeconds);
    float IsReadyToLoad();
    LoadingScreenWaitingForLoadState(int id) : StateMachineState(id, -1) {}
};

class LoadingScreenUpdateState : public StateMachineState
{
public:
    virtual void Update(float fDeltaSeconds);
    virtual void DrawTopmost(ERC* prc);
    float IsLoadComplete();
    LoadingScreenUpdateState(int id) : StateMachineState(id, -1) {}
};

class IrisTransitionInState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    IrisTransitionInState(int id) : StateMachineState(id, -1) {}
    float IsLoadComplete();
};

class IrisTransitionOutState : public StateMachineState
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    virtual void DrawTopmost(ERC* prc);
    IrisTransitionOutState(int id) : StateMachineState(id, -1) {}
};

inline float LoadingScreenWaitingForLoadState::IsReadyToLoad()
{ return ((LoadingScreenStateMachine*)GetStateMachine())->IsReadyToLoad(); }

inline float LoadingScreenUpdateState::IsLoadComplete()
{ return ((LoadingScreenStateMachine*)GetStateMachine())->IsLoadComplete(); }

inline float IrisTransitionInState::IsLoadComplete()
{ return ((LoadingScreenStateMachine*)GetStateMachine())->IsLoadComplete(); }

#endif
